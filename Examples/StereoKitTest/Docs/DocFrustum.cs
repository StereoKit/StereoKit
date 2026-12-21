using StereoKit;

class DocFrustum : ITest
{
	/// :CodeSample: Frustum Frustum.Contains Device.DisplayFrustum
	/// ### Culling Models against the display frustum
	/// Grab `Device.DisplayFrustum` once before the loop, then pass each
	/// Model's local `Bounds` alongside the `Matrix` you're drawing it with.
	///
	/// Avoid `frustum.Contains(model.Bounds.Transformed(transform))`!
	/// Re-wrapping a rotated box into a world space `Bounds` makes it bigger
	/// than the real object, so things get drawn when they didn't need to be.
	/// `Contains(Bounds, Matrix)` checks the rotated, scaled box directly
	/// without inflating it or inverting the Matrix.
	Model    propModel      = Model.FromMesh(Mesh.GenerateRoundedCube(new Vec3(0.2f, 0.1f, 0.4f), 0.02f), Material.Default);
	Matrix[] propTransforms = new Matrix[] {
		Matrix.TR(new Vec3(-0.6f, 0, -1.5f), Quat.FromAngles(0,  45, 0)),
		Matrix.TR(new Vec3( 0.0f, 0, -1.5f), Quat.FromAngles(0,   0, 0)),
		Matrix.TR(new Vec3( 0.6f, 0, -1.5f), Quat.FromAngles(0, -45, 0)),
		Matrix.TR(new Vec3( 0.0f, 0,  2.0f), Quat.Identity), // Behind the user
	};
	int propsDrawn;

	void StepCullModels()
	{
		Frustum frustum = Device.DisplayFrustum;
		Bounds  bounds  = propModel.Bounds;
		propsDrawn = 0;

		for (int i = 0; i < propTransforms.Length; i++)
		{
			if (frustum.Contains(bounds, propTransforms[i]))
			{
				propModel.Draw(propTransforms[i]);
				propsDrawn++;
			}
		}
	}
	/// :End:

	/// :CodeSample: Frustum.Transformed
	/// ### Culling a group that shares one transform
	/// When lots of objects live inside the same parent space (like a chunk,
	/// scene node, or instanced group), bring the world space Frustum into
	/// that space once with `parent.Inverse`, then test each object's local
	/// `Bounds` directly. If your parent is a rigid `Pose` without scale,
	/// `Transformed(parentPose.Inverse)` does the same while skipping the
	/// matrix inverse and plane renormalization.
	Matrix   chunkTransform = Matrix.TR(0, 0, -2, Quat.FromAngles(0, 30, 0));
	Bounds[] chunkBounds    = new Bounds[] {
		new Bounds(new Vec3(-0.4f, 0, 0), Vec3.One * 0.25f),
		new Bounds(new Vec3( 0.0f, 0, 0), Vec3.One * 0.25f),
		new Bounds(new Vec3( 0.4f, 0, 0), Vec3.One * 0.25f),
	};
	int chunkDrawn;

	void StepCullGroup()
	{
		Frustum localFrustum = Device.DisplayFrustum.Transformed(chunkTransform.Inverse);
		chunkDrawn = 0;

		Hierarchy.Push(chunkTransform);
		for (int i = 0; i < chunkBounds.Length; i++)
		{
			Bounds b = chunkBounds[i];
			if (localFrustum.Contains(b))
			{
				Mesh.Cube.Draw(Material.Default, Matrix.TS(b.center, b.dimensions));
				chunkDrawn++;
			}
		}
		Hierarchy.Pop();
	}
	/// :End:

	static bool TestCustomFrustum()
	{
		/// :CodeSample: Frustum.FromView Frustum.FromMatrix Device.DisplayFrustumOverlap
		/// ### Building a Frustum for a single eye or custom camera
		/// `Device.DisplayFrustum` and `Device.DisplayFrustumOverlap` cover
		/// the main display, and you can build a `Frustum` for anything else
		/// too! Use `FromView` for an individual eye or depth sensor view, or
		/// `FromMatrix` for a custom camera's `view * projection` Matrix, like
		/// one you pass to `RenderList.DrawNow`.
		Renderer.GetClip(out float nearPlane, out float farPlane);
		ViewInfo eye        = Device.GetDisplayView(0);
		Frustum  eyeFrustum = Frustum.FromView(eye, nearPlane, farPlane);

		Matrix  view      = Matrix.LookAt(new Vec3(0, 1, 2), Vec3.Zero);
		Matrix  proj      = Matrix.Perspective(60, 16f / 9f, 0.1f, 50f);
		Frustum camVolume = Frustum.FromMatrix(view * proj);

		bool eyeSeesAhead = eyeFrustum.Contains(Input.Head.position + Input.Head.Forward);
		bool camSeesOrigin = camVolume.Contains(new Sphere(Vec3.Zero, 0.5f));
		/// :End:

		return eyeSeesAhead && camSeesOrigin;
	}

	bool tested;
	public void Initialize() => Tests.Test(TestCustomFrustum);
	public void Shutdown  () { }
	public void Step()
	{
		StepCullModels();
		StepCullGroup();

		if (tested) return;
		tested = true;
		Tests.Test(() => propsDrawn == 3 && chunkDrawn == 3);
	}
}
