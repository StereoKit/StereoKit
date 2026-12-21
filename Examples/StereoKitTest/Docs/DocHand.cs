using StereoKit;

class DocHand : ITest
{
	static void HandInBounds()
	{
		/// :CodeSample: Input.Hand Bounds.Contains Lines.AddAxis Hand Handed FingerId JointId
		/// Here's a small example of checking to see if a finger joint is inside
		/// a box, and drawing an axis gizmo when it is!
		// A volume for checking inside of! 10cm on each side, at the origin
		Bounds testArea = new Bounds(Vec3.One * 0.1f);

		// This is a decent way to show we're working with both hands
		for (int h = 0; h < (int)Handed.Max; h++)
		{
			// Get the pose for the index fingertip
			Hand hand      = Input.Hand((Handed)h);
			Pose fingertip = hand[FingerId.Index, JointId.Tip].Pose;

			// Skip this hand if it's not tracked
			if (!hand.IsTracked) continue;

			// Draw the fingertip pose axis if it's inside the volume
			if (testArea.Contains(fingertip.position))
				Lines.AddAxis(fingertip);
		}
		/// :End:
	}

	/// :CodeSample: Hand.IsJustPinched Hand.IsPinched Hand.pinchPt
	/// ### Grabbing with a pinch
	/// `Hand.pinchPt` is the most stable spot StereoKit can find for a pinch,
	/// so it's a good point to grab from! This grabs the cube when a pinch
	/// starts near it, and drags it along until the pinch lets go.
	static Pose cubePose = new Pose(0, 0, -0.4f);
	static bool cubeHeld = false;
	static void PinchGrab()
	{
		Hand hand = Input.Hand(Handed.Right);
		if (hand.IsJustPinched && Vec3.Distance(hand.pinchPt, cubePose.position) < 0.05f)
			cubeHeld = true;
		if (!hand.IsPinched)
			cubeHeld = false;

		if (cubeHeld)
			cubePose.position = hand.pinchPt;
		Mesh.Cube.Draw(Material.Default, cubePose.ToMatrix(0.05f));
	}
	/// :End:

	/// :CodeSample: Input.HandSimPoseAdd Input.HandSimPoseRemove HandSimId
	/// ### Custom simulated hand poses
	/// When StereoKit simulates a hand from a mouse or controller, it picks a
	/// hand shape based on which buttons are held. You can add your own!
	/// Poses are 25 joints relative to the palm, so a simple way to make one
	/// is to capture a real hand. Here, F1 captures the right hand, and from
	/// then on, holding F2 shows that pose. When several poses match, the one
	/// added last wins.
	static HandSimId capturedPose = HandSimId.None;
	static void CaptureHandPose()
	{
		Hand hand = Input.Hand(Handed.Right);
		if (!hand.IsTracked || !Input.Key(Key.F1).IsJustActive()) return;

		Matrix toPalm = hand.palm.ToMatrixInv();
		Pose[] joints = new Pose[25];
		for (int i = 0; i < joints.Length; i++)
			joints[i] = toPalm.Transform(hand.fingers[i].Pose);

		// Replace any earlier capture, instead of piling them up
		Input.HandSimPoseRemove(capturedPose);
		capturedPose = Input.HandSimPoseAdd(joints, ControllerKey.None, ControllerKey.None, Key.F2);
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown() => Input.HandSimPoseRemove(capturedPose);
	public void Step() {
		HandInBounds();
		PinchGrab();
		CaptureHandPose();

		Hand hand = Input.Hand(Handed.Right);
		hand.Visible = hand.IsGripped;
	}
}