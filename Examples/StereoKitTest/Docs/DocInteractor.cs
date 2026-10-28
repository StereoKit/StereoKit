using StereoKit;
using StereoKit.Framework;

class DocInteractor : ITest
{
	FingertipPoke poke;

	public void Initialize() => poke = SK.AddStepper<FingertipPoke>();
	public void Shutdown  () => SK.RemoveStepper(poke);
	public void Step      () { }
}

/// :CodeSample: Interactor Interactor.Create Interactor.Update Interactor.Destroy BtnStateExtensions.Make IStepper
/// ### A custom poke interactor
/// StereoKit's UI reacts to Interactors, and you can add your own! This
/// one turns the right hand's middle fingertip into a second poking point.
/// Create it once, `Update` it every frame before any UI happens, and
/// `Destroy` it when you're done. An `IStepper` steps before your app's
/// code by default, which makes it a nice home for this.
///
/// `Update` wants button states that include their JustActive and
/// JustInactive edges, so this remembers last frame's tracking and builds
/// the state with `BtnStateExtensions.Make`.
class FingertipPoke : IStepper
{
	Interactor poke;
	bool       wasTracked;

	public bool Enabled => true;

	public bool Initialize()
	{
		// A 5mm point that activates elements by pushing through them
		poke = Interactor.Create(InteractorType.Point, InteractorEvent.Poke, InteractorActivation.Position, InteractorSource.HandRight, 0.005f, 0);
		return true;
	}

	public void Step()
	{
		Hand      hand    = Input.Hand(Handed.Right);
		HandJoint tip     = hand[FingerId.Middle, JointId.Tip];
		bool      tracked = hand.IsTracked;

		// A point interactor's capsule starts and ends at the same spot.
		// Position activation means 'active' is unused, so it stays inactive.
		poke.Update(tip.position, tip.position, tip.Pose, tip.position, Vec3.Zero,
			BtnState.Inactive,
			BtnStateExtensions.Make(wasTracked, tracked));
		wasTracked = tracked;
	}

	public void Shutdown() => poke.Destroy();
}
/// :End:
