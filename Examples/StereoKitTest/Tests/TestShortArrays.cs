using StereoKit;

// Short arrays log an error instead of letting native read past their end.
class TestShortArrays : ITest
{
	bool ShortTexArrays()
	{
		Log.Info("Expected errors:");
		Tex fromCtor = new Tex(new Color32[4], 4, 4);
		Tex fromSet  = new Tex(TexType.Image, TexFormat.Rgba32);
		fromSet.SetColors(4, 4, new byte[8], TexFormat.Rgba32);
		fromSet.SetColors(4, 4, new byte[8], TexFormat.None);
		Tex fromVolume = new Tex(TexType.Volume, TexFormat.R8);
		fromVolume.SetColors(4, 4, 4, new byte[16], TexFormat.R8);
		return fromCtor != null;
	}

	bool ShortSampleCounts()
	{
		Log.Info("Expected errors:");
		Sound stream = Sound.CreateStream(1);
		stream.WriteSamples(new float[4], 100);
		stream.WriteSamples(new float[4], -1);
		return stream.UnreadSamples == 0;
	}

	public void Initialize()
	{
		Tests.Test(ShortTexArrays);
		Tests.Test(ShortSampleCounts);
	}

	public void Shutdown() { }
	public void Step() { }
}
