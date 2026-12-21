// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

using StereoKit;

class DocSound : ITest
{
	public void Initialize()
	{
		/// :CodeSample: Sound Sound.FromFile Sound.Play
		/// ### Basic usage
		/// `Sound.FromFile` looks in your app's Assets folder, so swap in a
		/// .wav or .mp3 of your own here!
		Sound sound = Sound.FromFile("BlipNoise.wav");
		sound.Play(Vec3.Zero);
		/// :End:

		/// :CodeSample: Sound Sound.Generate
		/// ### Generating a sound via generator
		/// Making a procedural sound is pretty straightforward! Here's
		/// an example of building a 500ms sound from two frequencies of
		/// sin wave.
		Sound genSound = Sound.Generate((t) =>
		{
			float band1 = SKMath.Sin(t * 523.25f * SKMath.Tau); // a 'C' tone
			float band2 = SKMath.Sin(t * 659.25f * SKMath.Tau); // an 'E' tone
			const float volume = 0.1f;
			return (band1*0.6f + band2*0.4f) * volume;
		}, 0.5f);
		genSound.Play(Vec3.Zero);
		/// :End:

		/// :CodeSample: Sound Sound.FromSamples
		/// ### Generating a sound via samples
		/// Making a procedural sound is pretty straightforward! Here's
		/// an example of building a 500ms sound from two frequencies of
		/// sin wave.
		float[] samples = new float[(int)(48000*0.5f)];
		for (int i = 0; i < samples.Length; i++)
		{
			float t = i/48000.0f;
			float band1 = SKMath.Sin(t * 523.25f * SKMath.Tau); // a 'C' tone
			float band2 = SKMath.Sin(t * 659.25f * SKMath.Tau); // an 'E' tone
			const float volume = 0.1f;
			samples[i] = (band1 * 0.6f + band2 * 0.4f) * volume;
		}
		Sound sampleSound = Sound.FromSamples(samples);
		sampleSound.Play(Vec3.Zero);
		/// :End:

		/// :CodeSample: Audio.Environment AudioEnvironment
		/// ### Acoustic environments
		/// Spatial sounds can play inside an acoustic environment, which adds
		/// shared reverb and early reflections so your sounds feel like
		/// they're in a real space! This is off by default, and costs nothing
		/// while it's off. That's what you want for AR, but for VR scenes the
		/// preset constants cover a few common spaces:
		Audio.Environment = AudioEnvironment.Forest;

		// Or start from a preset and adjust it to taste:
		AudioEnvironment env = AudioEnvironment.Room;
		env.decay   = 0.6f;
		env.reflect = 0.7f;
		Audio.Environment = env;
		/// :End:
		Audio.Environment = AudioEnvironment.Off;

		oldVolume      = Audio.Volume;
		oldMusicVolume = Audio.GetBusVolume(SoundBus.Music);
		StreamStart();
		Tests.RunForFrames(2);
	}

	public void Step()
	{
		StreamStep();
		ShowVolumeSettings();
	}

	public void Shutdown()
	{
		streamInst.Stop();
		Audio.Volume = oldVolume;
		Audio.SetBusVolume(SoundBus.Music, oldMusicVolume);
	}

	float oldVolume;
	float oldMusicVolume;

	/// :CodeSample: Sound.CreateStream Sound.WriteSamples SoundInst.Cursor Sound.TotalSamples
	/// ### Streaming audio
	/// A stream Sound is a buffer you keep topped up with samples, which is
	/// great for audio from the network, or from your own synth! Here we
	/// play a stream once, and then each frame write just enough of a 440Hz
	/// sine wave to keep a tenth of a second queued ahead of playback.
	Sound     stream;
	SoundInst streamInst;
	float[]   streamBuffer = new float[4800]; // 0.1s at 48,000 samples a second
	long      streamWritten;

	void StreamStart()
	{
		stream     = Sound.CreateStream(0.5f);
		streamInst = stream.Play(Vec3.Zero);
	}

	void StreamStep()
	{
		long queued = stream.TotalSamples - (long)streamInst.Cursor;
		int  count  = (int)(streamBuffer.Length - queued);
		if (count <= 0) return;

		for (int i = 0; i < count; i++)
		{
			float t = (streamWritten + i) / 48000.0f;
			streamBuffer[i] = SKMath.Sin(t * 440 * SKMath.Tau) * 0.1f;
		}
		stream.WriteSamples(streamBuffer, count);
		streamWritten += count;
	}
	/// :End:

	/// :CodeSample: Audio.Volume Audio.SetBusVolume Audio.GetBusVolume SoundBus
	/// ### Volume settings
	/// Every sound plays on a bus (`SoundPlay.bus` picks which), so a
	/// settings menu can give music, effects, UI and voice their own
	/// sliders! `Audio.Volume` sits over all of them.
	Pose windowPoseVolume = new Pose(0, 0, -0.5f, Quat.LookDir(0, 0, 1));
	void ShowVolumeSettings()
	{
		UI.WindowBegin("Volume", ref windowPoseVolume, new Vec2(0.25f, 0));

		float master = Audio.Volume;
		UI.Label("Master");
		if (UI.HSlider("Master", ref master, 0, 1))
			Audio.Volume = master;

		float music = Audio.GetBusVolume(SoundBus.Music);
		UI.Label("Music");
		if (UI.HSlider("Music", ref music, 0, 1))
			Audio.SetBusVolume(SoundBus.Music, music);

		UI.WindowEnd();
	}
	/// :End:
}
