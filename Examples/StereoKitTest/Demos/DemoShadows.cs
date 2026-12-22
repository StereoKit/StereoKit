using StereoKit;
using System;
using System.Runtime.InteropServices;

class DemoShadows : ITest
{
	string title       = "Dynamic ShadowMaps";
	string description = "Using StereoKit's Renderer.RenderTo, SetGlobalTexture, MaterialBuffers, and a bit of ingenuity, you can also add shadow mapping to your app!\n\nThis is a very basic single cascade implementation of shadow mapping to illustrate the idea.";

	[StructLayout(LayoutKind.Sequential)]
	struct ShadowBuffer
	{
		public Matrix shadowMapTransform;
		public Vec3   lightDirection;
		public float  shadowMapBias;
		public Vec3   lightColor;
		public float  shadowMapPixelSize;
	}

	Tex                          shadowMap;
	MaterialBuffer<ShadowBuffer> shadowBuffer;

	const float ShadowMapSize       = 2;
	const int   ShadowMapResolution = 1024;
	const float ShadowMapNearClip   = 0.01f;
	const float ShadowMapFarClip    = 20.0f;
	const int   ShadowMapVariant    = 1;

	Model model;
	Pose  modelPose = Matrix.T(0,-0.2f,0) * Demo.contentPose.Pose;

	SphericalHarmonics oldLighting;
	Tex                oldTex;
	Tex                oldReflection;

	public void Initialize()
	{
		shadowBuffer = new MaterialBuffer<ShadowBuffer>();
		shadowMap = new Tex(TexType.Depthtarget, TexFormat.Depth16);
		shadowMap.SetSize(ShadowMapResolution, ShadowMapResolution);
		shadowMap.SampleMode  = TexSample.Linear;
		shadowMap.SampleComp  = TexSampleComp.LessOrEq;
		shadowMap.AddressMode = TexAddress.Clamp;
		
		Material casterMat = new Material("Shaders/basic_shadow_caster.hlsl");
		casterMat.DepthClamp = true;
		casterMat.DepthTest = DepthTest.LessOrEq;
		// This can help with shadow acne if biasing isn't working out, but can introduce peter-panning.
		//casterMat.FaceCull  = Cull.Front;

		Material shadowMat = new Material("Shaders/basic_shadow.hlsl");
		shadowMat.SetVariant(ShadowMapVariant, casterMat);

		/// :CodeSample: Material.SetVariant
		/// ### A shadow variant for foliage
		/// A variant brings its own shader and render state, and finds its
		/// textures and parameters on the Material it's attached to. Here the
		/// caster picks up `diffuse` from the leaves, so their shadow has the
		/// right shape. Only the caster's shader has a `cutoff`, but it can
		/// still be set per Material.
		Material leafCaster = new Material("Shaders/basic_shadow_caster_clip.hlsl");
		leafCaster.FaceCull   = Cull.None;
		leafCaster.DepthClamp = true;

		Material leafMat = new Material("Shaders/basic_shadow.hlsl");
		leafMat.FaceCull     = Cull.None;
		leafMat.Transparency = Transparency.MSAA;
		leafMat.SetVariant(ShadowMapVariant, leafCaster);
		leafMat[MatParamName.DiffuseTex] = GenerateLeaves(512);
		leafMat["cutoff"] = 0.5f;
		/// :End:

		Material floorMat = shadowMat.Copy();
		floorMat[MatParamName.DiffuseTex] = Tex.FromFile("floor.png");
		floorMat[MatParamName.TexTransform] = new Vec4(0, 0, 2, 2);
		model = GenerateModel(floorMat, shadowMat, leafMat);

		oldLighting   = Lighting.Ambient;
		oldTex        = Renderer.SkyboxTex;
		oldReflection = Lighting.Reflection;

		// The environment provides visuals and lighting, we can pull the
		// shadow direction from Lighting.MainLight once the cubemap is done
		// loading!
		Lighting.SetEnvironment(Tex.FromCubemap(@"old_depot.hdr"));

		Renderer.SetGlobalBuffer("shadow_buffer", shadowBuffer);
	}

	public void Shutdown()
	{
		Renderer.SkyboxTex  = oldTex;
		Lighting.Reflection = oldReflection;
		Lighting.Ambient    = oldLighting;
		Renderer.SetGlobalBuffer ("shadow_buffer", null);
		Renderer.SetGlobalTexture("shadow_map",    null);
	}
	public void Step()
	{
		SetupShadowMap();

		UI.Handle("Model", ref modelPose, model.Bounds);
		model.Draw(modelPose.ToMatrix());

		Tests.Screenshot("Demos/Shadows.jpg", 600, 600, 60, modelPose.position + V.XYZ(0.15f, 0.5f, 0.8f), modelPose.position);
		Demo.ShowSummary(title, description,
			new Bounds(V.XY0(0, -0.05f), V.XYZ(.6f, .4f, 0.6f)));
	}

	void SetupShadowMap()
	{
		// Position the center of the shadow map in front of the user.
		Pose    head  = Input.Head;
		SHLight light = Lighting.MainLight;
		Vec3 forwardPos       = head.position.X0Z + head.Forward.X0Z.Normalized * 0.5f * ShadowMapSize;
		Quat lightOrientation = Quat.LookAt(Vec3.Zero, -light.directionTo, Vec3.Up);
		Vec3 lightPos         = QuantizeLightPos( forwardPos + light.directionTo * 10, lightOrientation, ShadowMapSize/ShadowMapResolution );

		// Create rendering matrices for the shadow map
		Matrix view = Matrix.TR(lightPos, lightOrientation);
		Matrix proj = Matrix.Orthographic(ShadowMapSize, ShadowMapSize, ShadowMapNearClip, ShadowMapFarClip);

		// Send information about the shadow map parameters to the renderer,
		// these are used by the basic_shadow.hlsl shader.
		shadowBuffer.Set(new ShadowBuffer {
			shadowMapTransform = (view.Inverse * proj).Transposed,
			shadowMapBias      = 2 * MathF.Max(((ShadowMapFarClip - ShadowMapNearClip) / ushort.MaxValue), ShadowMapSize / ShadowMapResolution),
			lightDirection     = light.directionTo,
			lightColor         =  V.XYZ(1,1,1),
			shadowMapPixelSize = 1.0f / ShadowMapResolution
		});

		/// :CodeSample: Renderer.SetGlobalTexture Renderer.RenderTo
		/// ### Rendering a shadow map, and binding it globally
		/// A global texture is visible to every shader that declares a
		/// texture with the same name, so one shadow map can feed all your
		/// Materials. You can't render into a texture while it's bound as a
		/// global, so unbind it first, render, and then bind it again. This
		/// is from the shadow mapping demo, where `view` and `proj` come from
		/// the light's direction, and `ShadowMapVariant` picks the depth-only
		/// variant of each Material.
		Renderer.SetGlobalTexture("shadow_map", null); // Can't draw to it if it's bound
		Renderer.RenderTo(shadowMap, view, proj, RenderLayer.All &~ RenderLayer.Vfx, ShadowMapVariant);
		Renderer.SetGlobalTexture("shadow_map", shadowMap);
		/// :End:
	}

	static Model GenerateModel(Material floorMat, Material material, Material leafMat)
	{
		
		const float width  = 0.5f;
		const float height = 0.5f;
		Vec3  sizeMin = new Vec3(0.04f, 0.04f, 0.04f);
		Vec3  sizeMax = new Vec3(.06f, .2f, .06f);
		float genWidth  = width - sizeMax.x;
		float genHeight = height - sizeMax.z;
		Model model = new Model();
		model.AddNode("Floor", Matrix.S(width, 0.02f, height), Mesh.Cube, floorMat);

		Random r = new Random(1);
		for (int i = 0; i < 20; i++)
		{
			float x = (r.NextSingle() - 0.5f) * genWidth;
			float y = (r.NextSingle() - 0.5f) * genHeight;
			Vec3 size = new Vec3(
				sizeMin.x + r.NextSingle() * (sizeMax.x - sizeMin.x),
				sizeMin.y + r.NextSingle() * (sizeMax.y - sizeMin.y),
				sizeMin.z + r.NextSingle() * (sizeMax.z - sizeMin.z));
			// Sunk 5mm into the floor so the bottom faces don't z-fight with it
			model.AddNode("Cube"+i, Matrix.TS(x, 0.005f + size.y/2, y, size), Mesh.Cube, i % 2 == 0 ? material : leafMat);
		}

		return model;
	}

	// Round leaves with soft edges, 2 across and 5 down to suit a tall column
	static Tex GenerateLeaves(int size)
	{
		Color32[] colors = new Color32[size * size];
		for (int y = 0; y < size; y++)
		for (int x = 0; x < size; x++)
		{
			Vec2  cell  = new Vec2((x * 2.0f / size) % 1, (y * 5.0f / size) % 1) - new Vec2(0.5f, 0.5f);
			float alpha = Math.Clamp((0.42f - cell.Length) * 40 + 0.5f, 0, 1);
			colors[x + y * size] = new Color32(90, 160, 70, (byte)(alpha * 255));
		}
		return Tex.FromColors(colors, size, size);
	}

	static Vec3 QuantizeLightPos(Vec3 pos, Quat lightOrientation, float texelSize)
	{
		Vec3  right = lightOrientation * Vec3.UnitX;
		Vec3  up    = lightOrientation * Vec3.UnitY;
		Plane p     = new Plane(lightOrientation * Vec3.UnitZ, 0);

		Vec3 localP   = p.Closest(pos);
		Vec3 localOff = pos - localP;
		Vec2 planeCoords = new Vec2(Vec3.Dot(localP, right), Vec3.Dot(localP, up));
		Vec2 texCoords   = planeCoords / texelSize;
		texCoords = new Vec2((float)Math.Round(texCoords.x), (float)Math.Round(texCoords.y));
		Vec2 quantizedPlaneCoords = texCoords * texelSize;
		return localOff +
			right * quantizedPlaneCoords.x +
			up    * quantizedPlaneCoords.y;
	}
}