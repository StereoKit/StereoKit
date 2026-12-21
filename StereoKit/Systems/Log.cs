using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>A class for logging errors, warnings and information!
	/// Different levels of information can be filtered out, and supports
	/// coloration via &lt;~[colorCode]&gt; and &lt;~clr&gt; tags.
	/// 
	/// Text colors can be set with a tag, and reset back to default with
	/// &lt;~clr&gt;. Color codes are as follows:
	/// 
	/// | Dark | Bright | Description |
	/// |------|--------|-------------|
	/// | blk  | BLK    | Black       |
	/// | red  | RED    | Red         |
	/// | grn  | GRN    | Green       |
	/// | ylw  | YLW    | Yellow      |
	/// | blu  | BLU    | Blue        |
	/// | mag  | MAG    | Magenta     |
	/// | cyn  | CYN    | Cyan        |
	/// | wht  | WHT    | White       |
	/// </summary>
	public static class Log
	{
		#region Console Color Setup
		const int  STD_OUTPUT_HANDLE = -11;
		const uint ENABLE_VIRTUAL_TERMINAL_PROCESSING = 4;

		[DllImport("kernel32.dll", SetLastError = true)]
		static extern IntPtr GetStdHandle(int nStdHandle);

		[DllImport("kernel32.dll")]
		static extern bool GetConsoleMode(IntPtr hConsoleHandle, out uint lpMode);

		[DllImport("kernel32.dll")]
		static extern bool SetConsoleMode(IntPtr hConsoleHandle, uint dwMode);
		internal static void SetupConsoleWin32()
		{
			IntPtr handle = GetStdHandle(STD_OUTPUT_HANDLE);
			uint mode;
			GetConsoleMode(handle, out mode);
			mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
			SetConsoleMode(handle, mode);
		}
		internal static void SetupConsole()
		{
			if (RuntimeInformation.IsOSPlatform(OSPlatform.Windows))
				SetupConsoleWin32();
		}
		#endregion

		static Dictionary<LogCallback, LogCallbackData> callbacks = new Dictionary<LogCallback, LogCallbackData>();

		/// <summary>What's the lowest level of severity logs to show? This
		/// applies to the console and to `Log.Subscribe` callbacks alike.
		/// Default is `LogLevel.Diagnostic`. `SK.Initialize` resets this to
		/// `SKSettings.logFilter`, so set that instead if you want to filter
		/// from startup.</summary>
		public static LogLevel Filter { set{ SetFilter(value); } }
		private static void SetFilter(LogLevel level)
			=> NativeAPI.log_set_filter(level);

		/// <summary>Writes a formatted line to the log with the specified
		/// severity level!</summary>
		/// <param name="level">Severity level of this log message.</param>
		/// <param name="text">Formatted text with color tags! See the Log
		/// class docs for guidance on color tags.</param>
		public static void Write(LogLevel level, string text)
			=> NativeAPI.log_write(level, text);

		/// <summary>Writes a formatted line to the log using a
		/// LogLevel.Diagnostic severity level!</summary>
		/// <param name="text">Formatted text with color tags! See the Log
		/// class docs for guidance on color tags.</param>
		public static void Diag(string text)
			=> NativeAPI.log_write(LogLevel.Diagnostic, text);

		/// <summary>Writes a formatted line to the log using a LogLevel.Info
		/// severity level!</summary>
		/// <param name="text">Formatted text with color tags! See the Log
		/// class docs for guidance on color tags.</param>
		public static void Info(string text)
			=> NativeAPI.log_write(LogLevel.Info, text);

		/// <summary>Writes a formatted line to the log using a LogLevel.Warn
		/// severity level!</summary>
		/// <param name="text">Formatted text with color tags! See the Log
		/// class docs for guidance on color tags.</param>
		public static void Warn(string text)
			=> NativeAPI.log_write(LogLevel.Warning, text);

		/// <summary>Writes a formatted line to the log using a
		/// LogLevel.Error severity level!</summary>
		/// <param name="text">Formatted text with color tags! See the Log
		/// class docs for guidance on color tags.</param>
		public static void Err(string text)
			=> NativeAPI.log_write(LogLevel.Error, text);


		/// <summary>Allows you to listen in on log events! Callbacks run on
		/// whichever thread wrote the log, which is often an asset loading
		/// thread, so keep them thread-safe. This honors `Log.Filter`, so
		/// filtered logs won't arrive here. `SK.Shutdown` clears native
		/// subscriptions, but call `Log.Unsubscribe` yourself if you want to
		/// subscribe the same callback again later.</summary>
		/// <param name="onLog">The function to call when a log event occurs.
		/// The text arrives with its color tags removed. Subscribing the
		/// same callback twice throws.</param>
		public static void Subscribe(LogCallback onLog)
		{
			callbacks.Add(onLog, (IntPtr context, LogLevel level, string text) => onLog(level, text)); // This prevents the callback from getting GCed
			NativeAPI.log_subscribe(callbacks[onLog], IntPtr.Zero);
		}

		/// <summary>If you subscribed to the log callback, you can
		/// unsubscribe that callback here!</summary>
		/// <param name="onLog">The subscribed callback to remove. This
		/// throws if it isn't currently subscribed.</param>
		public static void Unsubscribe(LogCallback onLog)
		{
			NativeAPI.log_unsubscribe(callbacks[onLog], IntPtr.Zero);
			callbacks.Remove(onLog);
		}
	}
}
