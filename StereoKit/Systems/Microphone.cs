using System;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>This class provides access to the hardware's microphone, and
	/// stores it in a Sound stream. Start and Stop recording, and read the
	/// stream that Start hands back for the results! Remember to ensure your
	/// application has microphone permissions enabled!</summary>
	public unsafe static class Microphone
	{
		private static Sound micSound;

		/// <summary>The stream from the most recent successful `Start`, or
		/// null before the first one.</summary>
		[Obsolete("Use the stream that Microphone.Start(out stream) hands back.")]
		public static Sound Sound { get {
			IntPtr stream = NativeAPI.mic_get_stream();
			if (stream == IntPtr.Zero) return null;
			if (micSound == null || micSound._inst != stream) micSound = new Sound(stream);
			else NativeAPI.sound_release(stream);
			return micSound;
		} }
		/// <summary>Tells if the Microphone is currently recording audio.
		/// </summary>
		public static bool IsRecording => NativeAPI.mic_is_recording();

		/// <summary>Constructs a list of valid Microphone devices attached
		/// to the system. These names can be passed into Start to select
		/// a specific device to record from. It's recommended to cache this
		/// list if you're using it frequently, as this list is constructed 
		/// each time you call it.
		/// 
		/// It's good to note that a user might occasionally plug or unplug
		/// microphone devices from their system, so this list may
		/// occasionally change.</summary>
		/// <returns>List of human readable microphone device names.</returns>
		public static string[] GetDevices()
		{
			int      count  = NativeAPI.mic_device_count();
			string[] result = new string[count];
			for (int i = 0; i < count; i++)
				result[i] = Marshal.PtrToStringUTF8(NativeAPI.mic_device_name(i));

			return result;
		}

		/// <summary>This begins recording audio from the Microphone! Audio
		/// goes into a Sound stream, which Start hands back for you to read.
		/// If the Microphone is already recording with a different
		/// device, rate, or flags, it will stop the previous recording and
		/// start again.
		/// 
		/// If null is provided as the device, then the system's default
		/// input device will be used. Some systems may not provide access
		/// to devices other than the system's default.
		/// 
		/// On Android, this function requires user approved permissions to
		/// use. If these permissions are not already granted when Start is
		/// called, but the permission is available to the app, then this call
		/// will request permission and fail. You can check Permission.State
		/// and explicitly manage the permission yourself if you want to avoid
		/// this function failing the first time.</summary>
		/// <param name="deviceName">The name of the microphone device to
		/// use, as seen in the GetDevices list. null will use the system's
		/// default device preference.</param>
		/// <param name="sampleRate">Requested capture rate. SoundSampleRate
		/// names the common, well-supported rates with notes on each. Default
		/// uses StereoKit's native 48,000, and speech pipelines often want
		/// Speech (16,000). The enum value is the rate in Hz, so cast any
		/// integer rate to it for something off this list, and the device is
		/// resampled as needed. Each rate gets its own stream, so starting at
		/// a new rate makes a new stream, and an older one stops filling.
		/// </param>
		/// <param name="flags">Options for how the audio is processed. Use
		/// MicFlag.VoiceChat for talking with other people (Android only),
		/// and None for everything else.</param>
		/// <param name="stream">The stream the Microphone records into, at
		/// `sampleRate`. Read it with `Sound.ReadSamples`. This is null if
		/// Start fails. Its read cursor is shared with every other holder of
		/// the same stream, so only one part of your app should read it.
		/// </param>
		/// <returns>True if recording started successfully, false for failure.
		/// This could fail if the app does not have mic permissions. Note that
		/// a deviceName that doesn't match any current device falls back to the
		/// default device, rather than failing.</returns>
		public static bool Start(string deviceName, SoundSampleRate sampleRate, MicFlag flags, out Sound stream)
		{
			IntPtr inst;
			bool   result = NativeAPI.mic_start(deviceName, sampleRate, flags, &inst);
			stream = inst == IntPtr.Zero ? null : new Sound(inst);
			return result;
		}

		/// <summary>Starts recording with the platform's default audio
		/// processing, see `Start(deviceName, sampleRate, flags, out stream)`
		/// for details.</summary>
		/// <param name="deviceName">The name of the microphone device to
		/// use, or null for the system's default.</param>
		/// <param name="sampleRate">Requested capture rate.</param>
		/// <param name="stream">The stream the Microphone records into. Read
		/// it with `Sound.ReadSamples`. This is null if Start fails.</param>
		/// <returns>True if recording started successfully, false for
		/// failure, such as missing mic permissions.</returns>
		public static bool Start(string deviceName, SoundSampleRate sampleRate, out Sound stream)
			=> Start(deviceName, sampleRate, MicFlag.None, out stream);

		/// <summary>Starts recording from the system's default Microphone at
		/// StereoKit's native 48kHz, see
		/// `Start(deviceName, sampleRate, flags, out stream)` for details.
		/// </summary>
		/// <param name="stream">The stream the Microphone records into. Read
		/// it with `Sound.ReadSamples`. This is null if Start fails.</param>
		/// <returns>True if recording started successfully, false for
		/// failure, such as missing mic permissions.</returns>
		public static bool Start(out Sound stream)
			=> Start(null, SoundSampleRate.Default, MicFlag.None, out stream);

		/// <summary>Starts recording without handing back the stream, so
		/// there's nothing to read the Microphone with. See
		/// `Start(deviceName, sampleRate, flags, out stream)`.</summary>
		/// <param name="deviceName">The name of the microphone device to
		/// use, or null for the system's default.</param>
		/// <param name="sampleRate">Requested capture rate.</param>
		/// <returns>True if recording started successfully.</returns>
		[Obsolete("Use Start(out stream) or Start(deviceName, sampleRate, out stream), the stream is how you read the Microphone.")]
		public static bool Start(string deviceName = null, SoundSampleRate sampleRate = SoundSampleRate.Default)
			=> NativeAPI.mic_start(deviceName, sampleRate, MicFlag.None, null);

		/// <summary>If the Microphone is recording, this will stop it.
		/// </summary>
		public static void Stop()
			=> NativeAPI.mic_stop();
	}
}
