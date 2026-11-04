using StereoKit;

class TestSettingsStrings : ITest
{
	// Setting strings on a copy of SK.Settings used to free memory
	// StereoKit was still using (CORE-002).
	bool TestCopyIsIndependent()
	{
		string folder = SK.Settings.assetsFolder;
		string name   = SK.Settings.appName;

		SKSettings copy = SK.Settings;
		copy.assetsFolder = "SomewhereElse";
		copy.appName      = "Something Else";
		copy.assetsFolder = "AndAgain";

		if (SK.Settings.assetsFolder != folder) return false;
		if (SK.Settings.appName      != name  ) return false;
		if (copy.assetsFolder != "AndAgain") return false;

		Tex tex = Tex.FromFile("floor.png");
		Assets.BlockForPriority(int.MaxValue);
		return tex.AssetState == AssetState.Loaded;
	}

	public void Initialize() => Tests.Test(TestCopyIsIndependent);
	public void Shutdown  () { }
	public void Step      () { }
}
