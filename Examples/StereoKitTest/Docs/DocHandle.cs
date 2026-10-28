using StereoKit;

class DocHandle : ITest
{
	/// :CodeSample: Model Model.FromFile UI.HandleBegin UI.HandleEnd Bounds Mesh.Bounds Material.UIBox
	/// ### An Interactive Model
	/// 
	/// ![A grabbable GLTF Model using UI.Handle]({{site.screen_url}}/HandleBox.jpg)
	/// 
	/// If you want to grab a Model and move it around, then you can use a
	/// `UI.Handle` to do it! Here's an example of loading a GLTF from file,
	/// and using its information to create a Handle and a UI 'cage' box that
	/// indicates an interactive element.
	/// 
	Model model      = Model.FromFile("DamagedHelmet.gltf");
	Pose  handlePose = new Pose(0,0,0, Quat.Identity);
	float scale      = .15f;

	public void StepHandle() {
		UI.HandleBegin("Model Handle", ref handlePose, model.Bounds*scale);

		model.Draw(Matrix.S(scale));
		Mesh.Cube.Draw(Material.UIBox, Matrix.TS(model.Bounds.center*scale, model.Bounds.dimensions*scale));

		UI.HandleEnd();
	}
	/// :End:

	/// :CodeSample: UI.HandleBegin UI.HandleEnd
	/// ### A Handle you can scale
	/// Pass a `ref float` scale to `UI.HandleBegin`, and when the user
	/// grabs it with two hands (or any two interactors), they can scale it
	/// too! A Pose has no scale, so applying the scale to your content is up
	/// to you. Give the handle your _unscaled_ bounds, and it scales those
	/// for you.
	/// 
	Model scaleModel  = Model.FromFile("DamagedHelmet.gltf");
	Pose  scalePose   = new Pose(1, 0, 0, Quat.Identity);
	float scaleAmount = 0.15f;

	public void StepScaleHandle() {
		UI.HandleBegin("Scalable Handle", ref scalePose, scaleModel.Bounds, ref scaleAmount, true);
		scaleModel.Draw(Matrix.S(scaleAmount));
		UI.HandleEnd();
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown() { }
	public void Step()
	{
		StepHandle();
		StepScaleHandle();

		Tests.Screenshot("HandleBox.jpg", 500, 500, 60, V.XYZ(.2f,.2f,-.4f), Vec3.Zero);
	}
}