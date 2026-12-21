// Hand-written overloads and alternate signatures for generated P/Invoke bindings.
// Some signatures just aren't worth trying to build into the binding system!

using System;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;

namespace StereoKit
{
	internal static unsafe partial class NativeAPI
	{
		static NativeAPI()
		{
			NativeLibrary.SetDllImportResolver(
				typeof(NativeAPI).Assembly,
				ResolveStereoKit);
		}

		static nint ResolveStereoKit(string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
		{
			if (libraryName != dll)
				return 0;

			string arch     = RuntimeInformation.OSArchitecture == Architecture.Arm64 ? "arm64" : "x64";
			string basePath = AppContext.BaseDirectory;

			// On macOS, MoltenVK must be present in the process before sk_renderer
			// initializes, so volk/sk_app's dlopen("libMoltenVK.dylib") (by leaf
			// name) finds the already-loaded image.
			if (RuntimeInformation.IsOSPlatform(OSPlatform.OSX))
				NativeLibrary.TryLoad(Path.Combine(basePath, "runtimes", $"osx-{arch}", "native", "libMoltenVK.dylib"), out _);

			// The default resolver handles runtimes/{rid}/native/ automatically
			if (NativeLibrary.TryLoad(libraryName, assembly, searchPath, out nint handle))
				return handle;

			// Fallback: try platform-specific paths from the app base directory
			if (RuntimeInformation.IsOSPlatform(OSPlatform.Windows))
				NativeLibrary.TryLoad(Path.Combine(basePath, "runtimes", $"win-{arch}", "native", "StereoKitC.dll"), out handle);
			else if (RuntimeInformation.IsOSPlatform(OSPlatform.Linux))
				NativeLibrary.TryLoad(Path.Combine(basePath, "runtimes", $"linux-{arch}", "native", "libStereoKitC.so"), out handle);
			else if (RuntimeInformation.IsOSPlatform(OSPlatform.OSX))
				NativeLibrary.TryLoad(Path.Combine(basePath, "runtimes", $"osx-{arch}", "native", "libStereoKitC.dylib"), out handle);

			return handle;
		}


		// The public SoundPlay holds a managed shape array, so this marshals the native layout.
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern SoundInst sound_play(IntPtr sound, Vec3 at, sound_play_t* opt_settings);
		// sound_generate's C callback is the batch form (float*, frame_start,
		// frame_count) - the generator can't infer that delegate type.
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern IntPtr sound_generate([MarshalAs(UnmanagedType.FunctionPtr)] AudioGeneratorBatch audio_generator, float duration, SoundChannels channels);
		// sound_create_mem takes a raw byte blob; the generator types void*
		// arrays as IntPtr[], so the byte[] form is hand-bound here.
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern IntPtr sound_create_mem([MarshalAs(UnmanagedType.LPUTF8Str)] string id, [In] byte[] in_arr_data, UIntPtr data_size);

		// render_list_draw_now overloads - a single camera + projection passes
		// by pointer (ABI-equivalent to a 1-element array) so the
		// common single-view call path doesn't have to allocate a temporary
		// array, and settings pass as a typed struct pointer rather than
		// the generated binding's IntPtr.
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void render_list_draw_now(IntPtr list, IntPtr to_rendertarget, Matrix* in_arr_cameras, Matrix* in_arr_projections, int view_count, RenderSettingsNative* opt_settings);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void render_list_draw_now(IntPtr list, IntPtr to_rendertarget, [In] Matrix[] in_arr_cameras, [In] Matrix[] in_arr_projections, int view_count, in RenderSettingsNative opt_settings);

		// render_to overloads - same tricks as render_list_draw_now above.
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void render_to(IntPtr to_rendertarget, int to_target_index, Matrix* in_arr_cameras, Matrix* in_arr_projections, int view_count, RenderSettingsNative* opt_settings);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void render_to(IntPtr to_rendertarget, int to_target_index, [In] Matrix[] in_arr_cameras, [In] Matrix[] in_arr_projections, int view_count, in RenderSettingsNative opt_settings);

		// backend_vulkan_request takes arrays of extension strings and feature
		// structs, so it's marshaled by hand in Backend.Vulkan.Request rather
		// than through the generated binding.
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void backend_vulkan_request(in BackendVulkanRequestT request);

		// mesh_create_mem with byte array
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern IntPtr mesh_create_mem([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, [In] byte[] data, UIntPtr data_size, int priority);

		// tex_create_mem with byte array
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern IntPtr tex_create_mem([In] byte[] data, UIntPtr data_size, TexData flags, int priority);

		// tex_set_mem overload with byte[] data
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void tex_set_mem(IntPtr texture, [In] byte[] data, UIntPtr data_size, TexData flags, int priority);


		// tex_add_zbuffer with byte array
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void tex_add_zbuffer(IntPtr texture, TexFormat format, [In] byte[] data);

		// tex_set_color_arr_mips overload accepting an array of per-layer pointers
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void tex_set_color_arr_mips(IntPtr texture, int width, int height, [In] IntPtr[] array_data, int array_count, int mip_count, int multisample, TexData flags, TexFormat data_format, int priority);

		// shader_create_mem with byte array
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern IntPtr shader_create_mem([In] byte[] data, UIntPtr data_size);

		// model_create_mem with byte array data
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern IntPtr model_create_mem([MarshalAs(UnmanagedType.LPUTF8Str)] string unique_id_utf8, [In] byte[] data, UIntPtr data_size, IntPtr shader, int priority, TexData tex_flags);

		// sound_write_samples with IntPtr (for native buffers)
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void sound_write_samples(IntPtr sound, IntPtr in_arr_samples, ulong sample_count);

		// sound_read_samples with IntPtr (for native buffers)
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern ulong sound_read_samples(IntPtr sound, IntPtr out_arr_samples, ulong sample_count);

		// bounds_ray_contains with Matrix pointer (for transform chains)
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern bool bounds_ray_contains(Bounds bounds, Ray ray, IntPtr transform);


		// Log callback overloads using LogCallbackData (internal delegate with context)
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void log_subscribe([MarshalAs(UnmanagedType.FunctionPtr)] LogCallbackData log_callback, IntPtr context);

		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void log_unsubscribe([MarshalAs(UnmanagedType.FunctionPtr)] LogCallbackData log_callback, IntPtr context);

		// File picker overload using PickerCallback (same sig as PickerCallbackSz)
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern void platform_file_picker_sz(PickerMode mode, IntPtr callback_data, [MarshalAs(UnmanagedType.FunctionPtr)] PickerCallback picker_callback_sz, [In] FileFilter[] in_arr_filters, int filter_count);


		// Hands back a pointer to registry-owned vertices, not a caller array
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)]
		public static extern bool spatial_entity_get_polygon(ulong entity, Pose* out_origin, IntPtr* out_verts, int* out_count);
	}
}
