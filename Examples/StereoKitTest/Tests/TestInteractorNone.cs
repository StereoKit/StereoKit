using StereoKit;

class TestInteractorNone : ITest
{
	int  frame;
	bool checkedVolume;

	// 0 is the only "no interactor" value, so a zeroed handle is None (INPUT-003).
	bool TestDefaultIsNone() => default(Interactor) == Interactor.None;

	public void Initialize() => Tests.Test(TestDefaultIsNone);
	public void Shutdown  () { }

	public void Step()
	{
		// Far from anything that could interact with it.
		UI.VolumeAt("interactor_none", new Bounds(new Vec3(0, 100, 0), Vec3.One * 0.1f), UIConfirm.Push, out Interactor who);
		if (!checkedVolume && ++frame > 2) {
			checkedVolume = true;
			Tests.Test(() => who == Interactor.None);
		}
		if (!checkedVolume) Tests.RunContinue();
	}
}
