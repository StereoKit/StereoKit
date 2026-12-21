using StereoKit;

class DocTex : ITest
{
	TexData  oldCompression;
	Tex      floorTex;
	Tex      target;
	Material targetMat;
	Sprite   logo;

	public void Initialize()
	{
		oldCompression = Tex.DefaultCompression;

		/// :CodeSample: Tex.DefaultCompression TexData
		/// ### Picking the default compression
		/// Textures loaded without a compression flag in their `TexData`
		/// use `Tex.DefaultCompression`, which starts as
		/// `TexData.CompressQuality`. Set it once at startup, before you load
		/// anything, if you'd rather save more memory.
		Tex.DefaultCompression = TexData.CompressSmall;
		/// :End:
		Tex.DefaultCompression = oldCompression;

		/// :CodeSample: Tex.FromFile TexData Tex.OnLoaded Tex.AssetState AssetState
		/// ### Loading a texture
		/// `Tex.FromFile` returns right away, and the image loads in the
		/// background. The Tex is never null, even when the file is missing,
		/// so watch `AssetState` (errors are negative) or `OnLoaded` to find
		/// out how it went. `TexData` describes the data: `Srgb` is right for
		/// color images, `None` for data like roughness or masks, and
		/// `CompressNone` keeps a texture pixel exact.
		floorTex = Tex.FromFile("floor.png", TexData.Srgb);
		floorTex.OnLoaded += tex => Log.Info($"Loaded a {tex.Width}x{tex.Height} texture!");
		/// :End:

		/// :CodeSample: Tex.RenderTarget Renderer.RenderTo
		/// ### Rendering into a texture
		/// A rendertarget is a texture that StereoKit can draw a scene into,
		/// which you can then use on a Material like any other texture!
		target    = Tex.RenderTarget(512, 512);
		targetMat = Material.Unlit.Copy();
		targetMat[MatParamName.DiffuseTex] = target;
		/// :End:

		/// :CodeSample: Sprite.FromFile Sprite.Draw Pivot
		/// ### Drawing an image
		/// Sprites keep their image's aspect ratio, and the scale you give
		/// them is their height, so this one is 10cm tall. The `Pivot` says
		/// which part of the image sits at the transform's position.
		logo = Sprite.FromFile("StereoKitWide.png");
		/// :End:
	}

	public void Shutdown() { }

	public void Step()
	{
		/// :CodeSample: Tex.FromFile TexData Tex.OnLoaded Tex.AssetState AssetState
		/// And then, each frame, you can check on it:
		if (floorTex.AssetState < 0)
			Text.Add("Couldn't load floor.png!", Matrix.TR(0, 0, -0.5f, Quat.LookDir(-Vec3.Forward)));
		/// :End:

		/// :CodeSample: Tex.RenderTarget Renderer.RenderTo
		/// Each frame, render a viewpoint into it, and show the result.
		/// `RenderTo` takes the camera's transform, and happens when the
		/// frame renders. Keep the quad that shows the texture out of the
		/// render itself! A texture can't be drawn into and sampled at the
		/// same time, so the quad goes on its own layer, and the filter
		/// leaves that layer out.
		Vec3 cameraAt = new Vec3(0, 0.5f, 1);
		Renderer.RenderTo(target,
			Matrix.TR(cameraAt, Quat.LookAt(cameraAt, Vec3.Zero)),
			Matrix.Perspective(60, 1, 0.01f, 50),
			RenderLayer.All & ~RenderLayer.Layer1);
		Mesh.Quad.Draw(targetMat, Matrix.TRS(new Vec3(0.3f, 0, -0.5f), Quat.LookDir(-Vec3.Forward), 0.2f), Color.White, RenderLayer.Layer1);
		/// :End:

		/// :CodeSample: Sprite.FromFile Sprite.Draw Pivot
		logo.Draw(Matrix.TRS(new Vec3(-0.3f, 0, -0.5f), Quat.LookDir(-Vec3.Forward), 0.1f), Pivot.TopLeft);
		/// :End:
	}
}
