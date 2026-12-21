using System;

namespace StereoKit
{
	/// <summary>This class contains time information for the current session
	/// and frame! Where StereoKit can see the display's timing, steps and
	/// totals follow when frames reach the screen rather than when their
	/// code ran, so animation lands where the display shows it.</summary>
	public static class Time
	{
		/// <summary> How many seconds have elapsed since StereoKit was
		/// initialized? 64 bit time precision, calculated at the start of the
		/// frame. This is a sum of every `Time.Step`, so after a standby
		/// Pause it jumps forward by the whole pause.</summary>
		public static double Total => NativeAPI.time_total();
		/// <summary> How many seconds have elapsed since StereoKit was
		/// initialized? 32 bit time precision, calculated at the start of the
		/// frame. </summary>
		public static float  Totalf => NativeAPI.time_totalf();
		/// <summary> How many seconds have elapsed since StereoKit was
		/// initialized? 64 bit time precision, calculated at the start of the
		/// frame. This version is unaffected by the Time.Scale value!
		/// </summary>
		public static double TotalUnscaled => NativeAPI.time_total_unscaled();
		/// <summary> How many seconds have elapsed since StereoKit was
		/// initialized? 32 bit time precision, calculated at the start of the
		/// frame. This version is unaffected by the Time.Scale value!
		/// </summary>
		public static float  TotalUnscaledf => NativeAPI.time_totalf_unscaled();
		/// <summary>The number of frames/steps since the app started.
		/// </summary>
		public static ulong  Frame => NativeAPI.time_frame();

		/// <summary> How many seconds have elapsed since the last frame? 64
		/// bit time precision, calculated at the start of the frame. Where
		/// StereoKit can see the display's timing, this is the gap between
		/// when the previous frame and this one reach the screen, rather
		/// than between when their code ran.
		///
		/// The first step after resuming from a standby Pause (see
		/// `StandbyMode`) contains the whole pause, which can be minutes!
		/// If a big step would break your physics or animation, clamp it in
		/// your own code.</summary>
		public static double Step => NativeAPI.time_step();
		/// <summary> How many seconds have elapsed since the last frame? 32
		/// bit time precision, calculated at the start of the frame. Like
		/// `Time.Step`, the first step after a standby Pause contains the
		/// whole pause, so clamp it if that would cause trouble.</summary>
		public static float  Stepf => NativeAPI.time_stepf();
		/// <summary> How many seconds have elapsed since the last frame? 64
		/// bit time precision, calculated at the start of the frame. This
		/// version is unaffected by the Time.Scale value! </summary>
		public static double StepUnscaled => NativeAPI.time_step_unscaled();
		/// <summary> How many seconds have elapsed since the last frame? 32
		/// bit time precision, calculated at the start of the frame. This
		/// version is unaffected by the Time.Scale value! </summary>
		public static float  StepUnscaledf => NativeAPI.time_stepf_unscaled();

		/// <summary>Time is scaled by this value! Want time to pass slower?
		/// Set it to 0.5! Faster? Try 2!</summary>
		public static double Scale { set { NativeAPI.time_scale(value); } }

		/// <summary>This allows you to override the application time! The
		/// application will progress from this time using the current
		/// timescale.</summary>
		/// <param name="totalSeconds">What time should it now be? The app will
		/// progress from this point in time.</param>
		/// <param name="frameElapsedSeconds">How long was the previous frame,
		/// in seconds? This becomes `Time.Step` for the rest of this frame,
		/// so the default of 0 means a zero step. Pass a negative value to
		/// keep the previous frame's step instead, or one display refresh if
		/// that was also zero.</param>
		public static void SetTime(double totalSeconds, double frameElapsedSeconds = 0)
			=> NativeAPI.time_set_time(totalSeconds, frameElapsedSeconds);

		/// <summary>Microseconds of CPU work the renderer did for the most
		/// recently completed frame, or 0 for the first few frames before
		/// timing data exists. This is the time from command buffer
		/// acquisition through queue submission, minus any waiting on GPU
		/// fences, vsync, or the XR runtime. Handy for spotting CPU-side
		/// rendering costs like draw call overhead or resource uploads!
		/// </summary>
		public static ulong PerfCPUus => NativeAPI.time_perf_cpu_us();
		
		/// <summary>Microseconds the GPU spent executing rendering commands
		/// for the most recently completed frame, or 0 for the first few
		/// frames before timing data exists. This comes from GPU timestamp
		/// queries, so it's real GPU execution time, independent of CPU
		/// pacing or vsync. Handy for spotting GPU-bound work like expensive
		/// shaders or overdraw!</summary>
		public static ulong PerfGPUus => NativeAPI.time_perf_gpu_us();

		/// <summary>How frames have been reaching the display recently, with
		/// the latency from the last present call to its pixels, and how many
		/// recent frames were shown twice. This is all zeros in XR (the
		/// runtime owns presentation) and Offscreen (there's no display).
		/// StereoKit paces itself against the display in the Simulator and
		/// Window app modes, and this is the readout of that.</summary>
		public static PresentStats PerfPresent => NativeAPI.time_perf_present();
	}
}
