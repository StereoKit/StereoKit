using StereoKit;

class DocSphericalHarmonics : ITest
{
	SphericalHarmonics oldAmbient;

	public void Initialize()
	{
		oldAmbient = Lighting.Ambient;

		/// :CodeSample: SphericalHarmonics SphericalHarmonics.FromLights SHLight Lighting.Ambient
		/// ### Lighting from a few directional lights
		/// A quick way to make ambient lighting is to describe a few lights
		/// and let StereoKit fit them into SphericalHarmonics! Here's a warm
		/// key light from above, and a dim blue fill from below. Colors are
		/// linear, and can go above 1 for brighter light.
		SphericalHarmonics lighting = SphericalHarmonics.FromLights(new SHLight[] {
			new SHLight { directionTo = new Vec3( 0.5f,  1, 0.5f).Normalized, color = new Color(1.0f, 0.9f, 0.7f) * 2 },
			new SHLight { directionTo = new Vec3(-0.5f, -1, 0   ).Normalized, color = new Color(0.1f, 0.2f, 0.4f) } });
		Lighting.Ambient = lighting;
		/// :End:

		Tests.Test(() => lighting.Sample(Vec3.Up).r > lighting.Sample(-Vec3.Up).r);
	}

	public void Shutdown() => Lighting.Ambient = oldAmbient;
	public void Step    () { }
}
