using StereoKit;

class DocRay : ITest
{
	/// :CodeSample: Ray Ray.Intersect Model.Intersect Matrix.Inverse
	/// ### Picking a point on a Model
	/// Intersection works in the Model's own space, so bring a world space
	/// Ray in with the inverse of the Model's transform, and send any hit
	/// back out with the transform itself. `Ray.Intersect(Bounds)` is a
	/// cheap box test that's great for a quick "is it close", while
	/// `Model.Intersect` finds the exact point on the Model's Solid Meshes.
	Model  model     = Model.FromMesh(Mesh.GenerateRoundedCube(Vec3.One * 0.2f, 0.04f), Material.Default);
	Matrix transform = Matrix.TR(0, 0, -0.5f, Quat.FromAngles(0, 45, 0));
	Vec3   worldHit;
	bool   hit;

	void StepPicking()
	{
		model.Draw(transform);

		// Any world space Ray works here, like one from a hand or
		// controller's aim.
		Ray worldRay = new Ray(new Vec3(0, 0.05f, 0), Vec3.Forward);
		Ray modelRay = transform.Inverse.Transform(worldRay);

		hit = false;
		if (modelRay.Intersect(model.Bounds, out _) &&
		    model.Intersect(modelRay, out Ray modelAt))
		{
			hit      = true;
			worldHit = transform.Transform(modelAt.position);
			Mesh.Sphere.Draw(Material.Default, Matrix.TS(worldHit, 0.02f), new Color(1, 0, 0));
		}
		Lines.Add(worldRay, 1, Color32.White, 0.002f);
	}
	/// :End:

	bool tested;
	public void Step()
	{
		StepPicking();

		if (tested) return;
		tested = true;
		Log.Info($"Model pick: {hit} at {worldHit}");
		Tests.Test(() => hit && worldHit.z > -0.5f && worldHit.z < -0.3f);
	}

	public void Initialize() { }
	public void Shutdown  () { }
}
