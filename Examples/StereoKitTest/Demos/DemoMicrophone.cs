// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2019-2023 Nick Klingensmith
// Copyright (c) 2023 Qualcomm Technologies, Inc.

using StereoKit;
using System;

class DemoMicrophone : ITest
{
	string title       = "Microphone";
	string description = "Sometimes you need direct access to the microphone data! Maybe for a special effect, or maybe you just need to stream it to someone else. Well, there's an easy API for that!\n\nThis demo shows how to grab input from the microphone, and use it to drive an indicator that tells users that you're listening!";

	Sprite   micSprite;
	Material micMaterial;

	public void Initialize()
	{
		micSprite   = Sprite.FromFile("mic_icon.png", SpriteType.Single);
		micMaterial = Default.MaterialUnlit.Copy();
		micMaterial.Transparency = Transparency.Blend;

		Microphone.Start(null, SoundSampleRate.Default, out micStream);

		Tests.RunForFrames(2);
	}

	public void Shutdown()
	{
		Microphone.Stop();
	}

	/// :CodeSample: Microphone Sound Microphone.Start Microphone.IsRecording Sound.UnreadSamples Sound.ReadSamples
	/// ### Getting streaming sound intensity
	/// This example shows how to read data from a Sound stream such as the
	/// microphone! In this case, we're just finding the average 'intensity'
	/// of the audio, and returning it as a value approximately between 0 and 1.
	/// `Microphone.Start` should be called before this example, with the
	/// stream it hands back stored in `micStream` :)
	Sound   micStream;
	float[] micBuffer    = new float[0];
	float   micIntensity = 0;
	float GetMicIntensity()
	{
		if (!Microphone.IsRecording || micStream == null) return 0;

		// Ensure our buffer of samples is large enough to contain all the
		// data the mic has ready for us this frame
		if (micStream.UnreadSamples > micBuffer.Length)
			micBuffer = new float[micStream.UnreadSamples];

		// Read data from the microphone stream into our buffer, and track 
		// how much was actually read. Since the mic data collection runs in
		// a separate thread, this will often be a little inconsistent. Some
		// frames will have nothing ready, and others may have a lot!
		int samples = micStream.ReadSamples(ref micBuffer);

		// This is a cumulative moving average over the last 1000 samples! We
		// Abs() the samples since audio waveforms are half negative.
		for (int i = 0; i < samples; i++)
			micIntensity = (micIntensity*999.0f + Math.Abs(micBuffer[i]))/1000.0f;

		return micIntensity;
	}
	/// :End:

	/// :CodeSample: Microphone Microphone.GetDevices Microphone.Start
	/// ### Choosing a microphone device
	/// While generally you'll prefer to use the default device, it can be
	/// nice to allow users to pick which mic they're using! This is
	/// especially important on PC, where users may have complicated or
	/// interesting setups.
	/// 
	/// ![Microphone device selection window]({{site.screen_url}}/MicrophoneSelector.jpg)
	/// 
	/// This sample is a very simple window that allows users to start
	/// recording with a device other than the default. NOTE: this example
	/// is designed with the assumption that Microphone.Start() has been
	/// called already.
	Pose     micSelectPose   = new Pose(Demo.contentPose.Translation + V.XYZ(0,-0.12f,0), Demo.contentPose.Rotation);
	string[] micDevices      = null;
	string   micDeviceActive = null;
	void ShowMicDeviceWindow()
	{
		// Let the user choose a microphone device
		UI.WindowBegin("Available Microphones:", ref micSelectPose);

		// User may plug or unplug a mic device, so it's nice to be able to
		// refresh this list.
		if (UI.Button("Refresh") || micDevices == null)
			micDevices = Microphone.GetDevices();
		UI.HSeparator();

		// Display the list of potential microphones. Some systems may only
		// have the default (null) device available.
		Vec2 size = V.XY(0.25f, UI.LineHeight);
		if (UI.Radio("Default", micDeviceActive == null, size))
		{
			micDeviceActive = null;
			Microphone.Start(micDeviceActive, SoundSampleRate.Default, out micStream);
		}
		foreach (string device in micDevices)
		{
			if (UI.Radio(device, micDeviceActive == device, size))
			{
				micDeviceActive = device;
				Microphone.Start(micDeviceActive, SoundSampleRate.Default, out micStream);
			}
		}

		UI.WindowEnd();
	}
	/// :End:

	public void Step()
	{
		ShowMicDeviceWindow();
		Tests.Screenshot("MicrophoneSelector.jpg", 1, 400, 400, 90, micSelectPose.position+V.XYZ(0, -0.1f, 0.18f), micSelectPose.position+V.XYZ(0,-0.1f,0));

		Hierarchy.Push(Demo.contentPose);
		if (Microphone.IsRecording)
		{
			// Squaring a 0-1 value gives an extra slow initial response, but
			// squaring the inverse of a 0-1 value and then inverting it back
			// gives a fast initial response! Try graphing "y = 1-(1-x)^2"
			// versus "y = x^2" for the x 0-1 range.
			float intensity = GetMicIntensity();
			intensity = 1 - intensity;
			intensity = 1 - (intensity * intensity);

			float scale = 0.1f + 0.06f * intensity;
			Color color = new Color(1,1,1, Math.Max(0.1f, intensity));
			Default.MeshSphere.Draw(micMaterial, Matrix.S(scale), color);
			micSprite.Draw(Matrix.S(0.06f), Pivot.Center);
		}
		else
		{
			// Draw it in red if we're not recording
			Default.MeshSphere.Draw(micMaterial, Matrix.S(0.1f), new Color(1,0,0,0.1f));
			micSprite.Draw(Matrix.S(0.06f), Pivot.Center);
		}
		Hierarchy.Pop();

		Demo.ShowSummary(title, description, new Bounds(V.XY0(0,-0.13f), V.XYZ(.32f, .5f, .1f)));
	}
}