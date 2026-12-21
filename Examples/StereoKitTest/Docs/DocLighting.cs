using StereoKit;

class DocLighting : ITest
{
	SphericalHarmonics oldAmbient;

	public void Initialize()
	{
		oldAmbient = Lighting.Ambient;

		/// :CodeSample: Lighting Lighting.Ambient SphericalHarmonics.FromLights SHLight
		/// ### Lighting from a few directional lights
		/// You don't need a cubemap to light a scene! `FromLights` builds
		/// the ambient lighting probe from a handful of directional lights.
		/// `directionTo` points _toward_ the light, and colors are linear,
		/// so they can go above 1 for a brighter light.
		Lighting.Ambient = SphericalHarmonics.FromLights(new SHLight[] {
			new SHLight { directionTo = new Vec3( 1, 1, 1).Normalized, color = new Color(1.0f, 0.9f, 0.8f) * 1.5f }, // Warm key light
			new SHLight { directionTo = new Vec3(-1, 0, 0).Normalized, color = new Color(0.2f, 0.3f, 0.5f) },        // Cool fill
		});
		/// :End:
	}

	/// :CodeSample: Lighting.RequestSource Lighting.SourceAvailable Lighting.SourcePending Lighting.Source LightingSource
	/// ### Lighting from the user's surroundings
	/// Some devices can estimate lighting from the real world, which helps
	/// your content blend into passthrough! Check that it's available, then
	/// request it. This may show a permission dialog, so the switch isn't
	/// instant. `SourcePending` is true until it settles, and `Source` then
	/// says whether you got it.
	bool worldRequested = false;
	void StepWorldLighting()
	{
		if (!worldRequested && Lighting.SourceAvailable(LightingSource.World))
		{
			Lighting.RequestSource(LightingSource.World);
			worldRequested = true;
		}

		if (worldRequested && !Lighting.SourcePending && Lighting.Source != LightingSource.World)
		{
			// The user declined, so the app's own lighting stays in charge.
		}
	}
	/// :End:

	public void Shutdown()
	{
		if (worldRequested) Lighting.RequestSource(LightingSource.Manual);
		Lighting.Ambient = oldAmbient;
	}

	public void Step() => StepWorldLighting();
}
