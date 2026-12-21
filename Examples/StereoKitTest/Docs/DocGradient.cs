using StereoKit;

class DocGradient : ITest
{
	static bool TestGradient()
	{
		/// :CodeSample: Gradient GradientKey Gradient.Gradient Gradient.Get
		/// ### Coloring a value with a Gradient
		/// Here's a little heat map that goes from blue, through green, to
		/// red! Keys get sorted by position, so they can go in any order, and
		/// sampling outside the keys' range just clamps to the first or last
		/// color. Use linear colors here, since gamma colors don't blend
		/// correctly.
		Gradient heat = new Gradient(
			new GradientKey(new Color(0, 0, 1), 0.0f),
			new GradientKey(new Color(0, 1, 0), 0.5f),
			new GradientKey(new Color(1, 0, 0), 1.0f));

		float temperature = 0.75f;
		Color color       = heat.Get(temperature); // Halfway from green to red
		/// :End:

		Log.Info($"Gradient at 0.75: {color}, expected 0.5,0.5,0,1");
		return System.Math.Abs(color.r - 0.5f) < 0.001f
			&& System.Math.Abs(color.g - 0.5f) < 0.001f
			&& System.Math.Abs(color.b       ) < 0.001f;
	}

	public void Initialize() => Tests.Test(TestGradient);
	public void Shutdown  () { }
	public void Step      () { }
}
