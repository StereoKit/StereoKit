using StereoKit;

class TestSyncOnLoaded : ITest
{
	Tex  tex;
	bool fired;
	int  frame;
	bool checkedFired;

	// A texture filled synchronously after subscribing still fires OnLoaded.
	public void Initialize()
	{
		tex = new Tex(TexType.Image, TexFormat.Rgba32);
		tex.OnLoaded += t => fired = true;
		tex.SetColors(2, 2, new Color32[] { Color32.White, Color32.White, Color32.White, Color32.White }, TexFormat.Rgba32, TexData.Blocking | TexData.CompressNone);
	}

	public void Step()
	{
		if (!checkedFired && ++frame > 3) {
			checkedFired = true;
			Tests.Test(() => fired);
		}
		if (!checkedFired) Tests.RunContinue();
	}

	public void Shutdown() { }
}
