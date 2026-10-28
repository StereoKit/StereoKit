using StereoKit;

class DocDevice : ITest
{
	/// :CodeSample: Device.DisplayBlend Device.ValidBlend DisplayBlend
	/// ### Toggling passthrough
	/// On headsets with passthrough or a see-through display, changing the
	/// display blend mode lets the real world show through! Not every device
	/// can do this, so check `Device.ValidBlend` first. Outside of OpenXR,
	/// only `DisplayBlend.Opaque` is ever valid. StereoKit hides the skybox
	/// for you whenever the blend mode isn't opaque.
	static Pose windowPose = new Pose(0, 0, -0.5f, Quat.LookDir(0, 0, 1));
	static void PassthroughWindow()
	{
		UI.WindowBegin("Display", ref windowPose);
		if (Device.ValidBlend(DisplayBlend.AnyTransparent))
		{
			bool passthrough = Device.DisplayBlend != DisplayBlend.Opaque;
			if (UI.Toggle("Passthrough", ref passthrough))
				Device.DisplayBlend = passthrough
					? DisplayBlend.AnyTransparent
					: DisplayBlend.Opaque;
		}
		else
		{
			UI.Label("No passthrough on this device!");
		}
		UI.WindowEnd();
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown  () { }
	public void Step      () => PassthroughWindow();
}
