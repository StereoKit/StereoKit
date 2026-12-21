using StereoKit;

class DocWorld : ITest
{
	/// :CodeSample: World.Tracked
	/// ### Reacting to lost tracking
	/// When positional tracking fails (a dark room, or a hand over the
	/// sensors), content anchored to the world can drift or freeze. This
	/// checks for the moment tracking is lost or found again, which is a good
	/// time to pause gameplay or let the user know. Rotation keeps working,
	/// so this only covers position.
	void StepTracking()
	{
		if (World.Tracked.IsJustInactive()) Log.Warn("Lost positional tracking!");
		if (World.Tracked.IsJustActive  ()) Log.Info("Positional tracking is back.");

		if (!World.Tracked.IsActive())
			Text.Add("Tracking lost, try turning on a light!", Matrix.TR(0, 0, -0.5f, Quat.LookDir(-Vec3.Forward)));
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown  () { }
	public void Step      () => StepTracking();
}
