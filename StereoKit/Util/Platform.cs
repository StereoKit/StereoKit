using System;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;

namespace StereoKit
{
	internal struct FileFilter
	{
		[MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string ext;

		public static FileFilter[] List(params string[] list)
			=> list.Select(i => new FileFilter { ext = i }).ToArray();
	}

	/// <summary>This class provides some platform related code that runs
	/// cross-platform. You might be able to do many of these things with C#,
	/// but you might not be able to do them in as portable a manner as these
	/// methods do!</summary>
	public unsafe static class Platform
	{
		#region Keyboard
		/// <summary>Makes `Platform.KeyboardShow` always open StereoKit's
		/// built-in soft keyboard instead of the OS's, and skips the checks
		/// that normally keep it closed on flatscreen and after recent
		/// physical keyboard use. Handy for testing! Defaults to false.
		/// </summary>
		public static bool ForceFallbackKeyboard
		{
			get => NativeAPI.platform_keyboard_get_force_fallback();
			set => NativeAPI.platform_keyboard_set_force_fallback(value);
		}

		/// <summary>Is a soft keyboard currently open, either the OS's or
		/// StereoKit's built-in one? This doesn't indicate the presence of a
		/// physical keyboard.</summary>
		public static bool KeyboardVisible
			=> NativeAPI.platform_keyboard_visible();

		/// <summary>Request or hide a soft keyboard for the user to type on.
		/// StereoKit shows the OS's soft keyboard where the platform provides
		/// one, and its own built-in keyboard everywhere else. Showing is
		/// skipped on flatscreen displays (including the Simulator), and for
		/// 5 minutes after the user last pressed a key on a physical
		/// keyboard, unless `Platform.ForceFallbackKeyboard` is on.</summary>
		/// <param name="show">True to open the soft keyboard, false to close
		/// it. Closing always works.</param>
		/// <param name="inputType">Picks the keyboard layout that best fits
		/// the text you need, like a number pad for `TextContext.Number`.
		/// The OS's keyboard gets this as a hint, and
		/// `Platform.KeyboardSetLayout` can replace the built-in keyboard's
		/// layouts.</param>
		public static void KeyboardShow(bool show, TextContext inputType = TextContext.Text)
			=> NativeAPI.platform_keyboard_show(show, inputType);

		/// <summary>Replaces the layout StereoKit's built-in soft keyboard
		/// uses for one `TextContext`.</summary>
		/// <param name="keyboardType">Which `TextContext`'s keyboard layout
		/// to replace.</param>
		/// <param name="keyboardLayout">One string per keyboard layer, in
		/// StereoKit's keyboard layout format. `DemoTextInput` in the
		/// StereoKit repository has an example.</param>
		/// <returns>True if every layer parsed and the layout was replaced.
		/// If any layer fails to parse, a warning is logged and the old
		/// layout stays.</returns>
		public static bool KeyboardSetLayout(TextContext keyboardType, string[] keyboardLayout)
			=> NativeAPI.platform_keyboard_set_layout(keyboardType, keyboardLayout, keyboardLayout.Length);
		#endregion

		#region File Picker
		static Action<string>       _filePickerOnSelect;
		static Action               _filePickerOnCancel;
		static Action<bool, string> _filePickerOnComplete;
		static PickerCallback       _filePickerCallback;
		private static void FilePickerCallback(IntPtr data, int confirmed, IntPtr file, int fileLength)
		{
			string filename = Marshal.PtrToStringUTF8(file);

			if (confirmed > 0) {
				_filePickerOnSelect?.Invoke(filename);
			} else {
				_filePickerOnCancel?.Invoke();
			}
			_filePickerOnComplete?.Invoke(confirmed>0, filename);
		}

		/// <summary>Starts a file picker window! This uses the OS's own file
		/// picker wherever the platform has one, and a fallback picker built
		/// from StereoKit's UI everywhere else. Neither one blocks, and the
		/// result arrives through your callback once the user is done.
		/// 
		/// The OS picker is used even in XR. Windows, macOS, Linux (with
		/// zenity or kdialog installed) and Android Activities all have one,
		/// so on a PC-tethered headset the picker shows up on the desktop
		/// monitor rather than in the headset.</summary>
		/// <param name="mode">Are we trying to Open a file, or Save a file?
		/// This changes the appearance and behavior of the picker to support
		/// the specified action.</param>
		/// <param name="onSelectFile">This Action will be called with the
		/// proper filename when the picker has successfully completed! On a
		/// cancel or close event, this Action is not called.</param>
		/// <param name="onCancel">If the user cancels the file picker, or 
		/// the picker is closed via FilePickerClose, this Action is called.
		/// </param>
		/// <param name="filters">A list of file extensions that the picker
		/// should filter for. This is in the format of ".glb" and is case
		/// insensitive.</param>
		public static void FilePicker(PickerMode mode, Action<string> onSelectFile, Action onCancel, params string[] filters)
		{
			_filePickerCallback   = FilePickerCallback;
			_filePickerOnSelect   = onSelectFile;
			_filePickerOnCancel   = onCancel;
			_filePickerOnComplete = null;
			NativeAPI.platform_file_picker_sz(mode, IntPtr.Zero, _filePickerCallback, FileFilter.List(filters), filters.Length);
		}
		/// <summary>Starts a file picker window! This uses the OS's own file
		/// picker wherever the platform has one, and a fallback picker built
		/// from StereoKit's UI everywhere else. Neither one blocks, and the
		/// result arrives through your callback once the user is done.
		/// 
		/// The OS picker is used even in XR. Windows, macOS, Linux (with
		/// zenity or kdialog installed) and Android Activities all have one,
		/// so on a PC-tethered headset the picker shows up on the desktop
		/// monitor rather than in the headset.</summary>
		/// <param name="mode">Are we trying to Open a file, or Save a file?
		/// This changes the appearance and behavior of the picker to support
		/// the specified action.</param>
		/// <param name="onComplete">This action will be called when the file
		/// picker has finished, either via a cancel event, or from a confirm
		/// event. First parameter is a bool, where true indicates the 
		/// presence of a valid filename, and false indicates a failure or 
		/// cancel event.</param>
		/// <param name="filters">A list of file extensions that the picker
		/// should filter for. This is in the format of ".glb" and is case
		/// insensitive.</param>
		public static void FilePicker(PickerMode mode, Action<bool, string> onComplete, params string[] filters)
		{
			_filePickerCallback = FilePickerCallback;
			_filePickerOnSelect = null;
			_filePickerOnCancel = null;
			_filePickerOnComplete = onComplete;
			NativeAPI.platform_file_picker_sz(mode, IntPtr.Zero, _filePickerCallback, FileFilter.List(filters), filters.Length);
		}
		/// <summary>If the picker is visible, this will close it and 
		/// immediately trigger a cancel event for the active picker.</summary>
		public static void FilePickerClose() => NativeAPI.platform_file_picker_close();
		/// <summary>This will check if the file picker interface is
		/// currently visible. Some pickers will never show this, as they
		/// block the application until the picker has completed.</summary>
		public static bool FilePickerVisible => NativeAPI.platform_file_picker_visible();
		#endregion

		#region File Save & Load
		/// <summary>Writes a UTF-8 text file to the filesystem, taking
		/// advantage of any permissions that may have been granted by
		/// Platform.FilePicker.</summary>
		/// <param name="filename">Path to the new file. Relative paths are
		/// relative to the working directory, and _don't_ use the Assets
		/// folder the way `Platform.ReadFile` does.</param>
		/// <param name="data">A string to write to the file. This gets
		/// converted to a UTF-8 encoding.</param>
		/// <returns>True on success, False on failure.</returns>
		public static bool WriteFile(string filename, string data)
			=> NativeAPI.platform_write_file_text(filename, data);

		/// <summary>Writes an array of bytes to the filesystem, taking
		/// advantage of any permissions that may have been granted by
		/// Platform.FilePicker.</summary>
		/// <param name="filename">Path to the new file. Relative paths are
		/// relative to the working directory, and _don't_ use the Assets
		/// folder the way `Platform.ReadFile` does.</param>
		/// <param name="data">An array of bytes to write to the file.</param>
		/// <returns>True on success, False on failure.</returns>
		public static bool WriteFile(string filename, byte[] data)
		{
			var handle = GCHandle.Alloc(data, GCHandleType.Pinned);
			try {
				return NativeAPI.platform_write_file(filename, handle.AddrOfPinnedObject(), (UIntPtr)data.Length);
			} finally {
				handle.Free();
			}
		}

		/// <summary>Reads the entire contents of the file as a UTF-8 string,
		/// taking advantage of any permissions that may have been granted by
		/// Platform.FilePicker.</summary>
		/// <param name="filename">Path to the file. On desktop,
		/// relative paths are read from the Assets folder
		/// (`SKSettings.assetsFolder`), first relative to the working
		/// directory and then to the executable's folder. On Android, files
		/// packaged in the APK come before the filesystem. Note that
		/// `Platform.WriteFile` _doesn't_ use the Assets folder, so the same
		/// relative path can point at different files!</param>
		/// <param name="data">A UTF-8 decoded string representing the
		/// contents of the file. Will be null on failure.</param>
		/// <returns>True on success, False on failure.</returns>
		public static bool ReadFile (string filename, out string data) {
			data = null;
			IntPtr  fileData;
			UIntPtr length;
			if (!NativeAPI.platform_read_file(filename, &fileData, &length))
				return false;

			data = Marshal.PtrToStringUTF8(fileData, (int)length);
			return true;
		}

		/// <summary>Reads the entire contents of the file as a UTF-8 string,
		/// taking advantage of any permissions that may have been granted by
		/// Platform.FilePicker. Returns null on failure.</summary>
		/// <param name="filename">Path to the file. On desktop,
		/// relative paths are read from the Assets folder
		/// (`SKSettings.assetsFolder`), first relative to the working
		/// directory and then to the executable's folder. On Android, files
		/// packaged in the APK come before the filesystem. Note that
		/// `Platform.WriteFile` _doesn't_ use the Assets folder, so the same
		/// relative path can point at different files!</param>
		/// <returns>A UTF-8 decoded string if successful, null if not.</returns>
		public static string ReadFileText(string filename)
		{
			ReadFile(filename, out string data);
			return data;
		}

		/// <summary>Reads the entire contents of the file as a byte array,
		/// taking advantage of any permissions that may have been granted by
		/// Platform.FilePicker.</summary>
		/// <param name="filename">Path to the file. On desktop,
		/// relative paths are read from the Assets folder
		/// (`SKSettings.assetsFolder`), first relative to the working
		/// directory and then to the executable's folder. On Android, files
		/// packaged in the APK come before the filesystem. Note that
		/// `Platform.WriteFile` _doesn't_ use the Assets folder, so the same
		/// relative path can point at different files!</param>
		/// <param name="data">A raw byte array representing the contents of
		/// the file. Will be null on failure.</param>
		/// <returns>True on success, False on failure.</returns>
		public static bool ReadFile (string filename, out byte[] data)
		{
			data = null;
			IntPtr  fileData;
			UIntPtr length;
			if (!NativeAPI.platform_read_file(filename, &fileData, &length))
				return false;

			data = new byte[(uint)length];
			Marshal.Copy(fileData, data, 0, data.Length);
			return true;
		}

		/// <summary>Reads the entire contents of the file as a byte array,
		/// taking advantage of any permissions that may have been granted by
		/// Platform.FilePicker. Returns null on failure.</summary>
		/// <param name="filename">Path to the file. On desktop,
		/// relative paths are read from the Assets folder
		/// (`SKSettings.assetsFolder`), first relative to the working
		/// directory and then to the executable's folder. On Android, files
		/// packaged in the APK come before the filesystem. Note that
		/// `Platform.WriteFile` _doesn't_ use the Assets folder, so the same
		/// relative path can point at different files!</param>
		/// <returns>A raw byte array if successful, null if not.</returns>
		public static byte[] ReadFileBytes(string filename)
		{
			ReadFile(filename, out byte[] data);
			return data;
		}
		#endregion
	}
}
