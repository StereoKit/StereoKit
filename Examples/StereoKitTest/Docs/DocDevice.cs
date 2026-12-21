using System;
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

	/// :CodeSample: Device.DisplayFOV Device.DisplayFOVOverlap Device.DisplayViewCount Device.GetDisplayView FOVInfo ViewInfo
	/// ### Placing HUD elements where both eyes can see them
	/// `Device.DisplayFOVOverlap` gives the part of the field of view that
	/// both eyes share, which is the comfortable zone for head-locked HUD
	/// indicators. On stereo headsets, `Device.DisplayViewCount` is 2 (or more
	/// on headsets with foveated insets), and `Device.GetDisplayView` hands
	/// you each eye's exact pose and field of view.
	static void StereoSafeHud()
	{
		FOVInfo overlap = Device.DisplayFOVOverlap;
		if (overlap.Horizontal > 0 && overlap.Vertical > 0)
		{
			const float dist = 1.0f;
			float centerX = (overlap.left   + overlap.right) * 0.5f;
			float centerY = (overlap.bottom + overlap.top  ) * 0.5f;
			float topY    = overlap.top - (overlap.top - centerY) / 3f;
			Vec3  spot    = new Vec3(
				MathF.Tan(centerX * Units.deg2rad) * dist,
				MathF.Tan(topY    * Units.deg2rad) * dist,
				-dist);
			Matrix at = Matrix.TRS(spot, Quat.FromAngles(0, 180, 0), 1.5f) * Input.Head.ToMatrix();
			Text.Add("Stereo safe", at, Pivot.TopCenter, Align.TopCenter);
		}
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown  () { }
	public void Step()
	{
		PassthroughWindow();
		StereoSafeHud();
	}
}
