// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

using StereoKit;

class DocSoundInst : ITest
{
	public void Initialize()
	{
		HumStart();
		Tests.RunForFrames(2);
	}
	public void Step    () => HumStep();
	public void Shutdown() => hum.Stop();

	/// :CodeSample: SoundInst Sound.Play SoundPlay SoundFlags SoundInst.Position SoundInst.Pitch SoundInst.Volume SoundInst.IsPlaying SoundInst.Stop
	/// ### Adjusting a sound while it plays
	/// `Sound.Play` hands back a SoundInst, a handle to that one playback,
	/// so you can keep adjusting it as it goes! Here a looping hum circles
	/// around the origin, rising in pitch and fading out over 5 seconds,
	/// and then we stop it. Once it's stopped, `IsPlaying` turns false.
	SoundInst hum;
	float     humTime;

	void HumStart()
	{
		// A 1 second, 220Hz tone loops seamlessly.
		Sound tone = Sound.Generate(t => SKMath.Sin(t * 220 * SKMath.Tau) * 0.2f, 1);
		hum     = tone.Play(Vec3.Zero, new SoundPlay { flags = SoundFlags.Loop });
		humTime = 0;
	}

	void HumStep()
	{
		if (!hum.IsPlaying) return;

		humTime += Time.Stepf;
		hum.Position = new Vec3(SKMath.Cos(humTime), 0, SKMath.Sin(humTime));
		hum.Pitch    = 1 + humTime * 0.1f;
		hum.Volume   = 1 - humTime / 5;

		if (humTime > 5)
			hum.Stop();
	}
	/// :End:
}
