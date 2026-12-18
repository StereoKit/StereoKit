using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>This class describes the device that is running this
	/// application! It contains identifiers, capabilities, and a few
	/// adjustable settings here and there.</summary>
	public static class Device
	{
		/// <summary>What type of display is this? Most XR headsets will report
		/// stereo, but the Simulator will report flatscreen.</summary>
		public static DisplayType DisplayType => NativeAPI.device_display_get_type ();
		/// <summary>Allows you to set and get the current blend mode of the
		/// device! Setting this may not succeed if the blend mode is not
		/// valid.</summary>
		public static DisplayBlend DisplayBlend
		{
			get => NativeAPI.device_display_get_blend();
			set => NativeAPI.device_display_set_blend(value);
		}
		/// <summary>Tells if a particular blend mode is valid on this device.
		/// Some devices may be capable of more than one blend mode.</summary>
		/// <param name="blend">The blend mode to check agains! AnyTransparent
		/// will check against additive and blend.</param>
		/// <returns>True if valid, false if not.</returns>
		public static bool ValidBlend(DisplayBlend blend)
			=> NativeAPI.device_display_valid_blend(blend);

		/// <summary>The tracking capabilities of this device! Is it 3DoF,
		/// rotation only? Or is it 6DoF, with positional tracking as well?
		/// Maybe it can't track at all!</summary>
		public static DeviceTracking Tracking => NativeAPI.device_get_tracking();
		/// <summary>This is the name of the active device! From OpenXR, this
		/// is the same as systemName from XrSystemProperties. The Simulator,
		/// Window and Offscreen app modes say "Simulator", "Window" and
		/// "Offscreen".</summary>
		public static string Name => Marshal.PtrToStringUTF8(NativeAPI.device_get_name());
		/// <summary>This is the name of the OpenXR runtime that powers the
		/// current device! This can help you determine which implementation
		/// quirks to expect based on the codebase used. On the simulator, this
		/// will be "Simulator", and in other non-XR modes this will be "None".
		/// </summary>
		public static string Runtime => Marshal.PtrToStringUTF8(NativeAPI.device_get_runtime());
		/// <summary>This is the multi-part version of the active OpenXR runtime
		/// packed into a 64-bit integer. The major version number is a 16-bit
		/// integer packed into bits 63-48. The minor version number is a 16-bit
		/// integer packed into bits 47-32. The patch version number is a 32-bit
		/// integer packed into bits 31-0. On the simulator and other non-XR modes,
		/// this will be 0.</summary>
		public static ulong RuntimeVersion => NativeAPI.device_get_runtime_version();
		/// <summary>The name of the GPU StereoKit is rendering with, as the
		/// graphics driver reports it.</summary>
		public static string GPU => Marshal.PtrToStringUTF8(NativeAPI.device_get_gpu());
		/// <summary>The refresh rate of the display in Hz. In XR this comes
		/// from OpenXR's predictedDisplayPeriod, and in the Simulator and
		/// Window app modes it follows the monitor the window is on. Before
		/// the first real value arrives, and always in Offscreen, this is a
		/// placeholder 90.</summary>
		public static float DisplayRefreshRate => NativeAPI.device_display_get_refresh_rate();

		/// <summary>Does the device we're on have eye tracking support present
		/// for input purposes? This is _not_ an indicator that the user has
		/// given the application permission to access this information. See
		/// `Input.Eyes` for how to use this data.</summary>
		public static bool HasEyeGaze => NativeAPI.device_has_eye_gaze();

		/// <summary>Tells if the device is capable of tracking hands. This
		/// does not tell if the user is actually using their hands for input,
		/// merely that it's possible to!</summary>
		public static bool HasHandTracking => NativeAPI.device_has_hand_tracking();

		/// <summary>The display's full field of view, everything either eye
		/// can see, as angles away from the direction `Input.Head` faces.
		/// Without an XR headset, this is the camera's field of view, and it
		/// is all zeros for an orthographic projection or before the display
		/// is ready. Angles are measured from the center of the head, so
		/// content close to the face can be visible slightly past them.
		/// </summary>
		public static FOVInfo DisplayFOV => NativeAPI.device_display_get_fov();

		/// <summary>The part of the field of view that both eyes can see,
		/// as angles away from the direction `Input.Head` faces. Content in
		/// here has full stereo depth, so it's a good region for placing
		/// things the user should focus on. This narrows slightly for content
		/// close to the face. Without stereo, this is the same as `DisplayFOV`.
		/// </summary>
		public static FOVInfo DisplayFOVOverlap => NativeAPI.device_display_get_fov_overlap();

		/// <summary>How many viewpoints the display renders from. Stereo
		/// headsets have 2, flatscreen has 1, and some headsets have more
		/// for higher detail insets. This is 0 before the display is ready.
		/// </summary>
		public static int DisplayViewCount => NativeAPI.device_display_view_count();

		/// <summary>Gets one of the display's viewpoints in world space, with
		/// its own field of view. For stereo, 0 is the left eye and 1 is the
		/// right. Eyes can be offset and rotated from `Input.Head`, so this is
		/// the detail behind `DisplayFOV`. In orthographic projection the
		/// `fov` is all zeros, so use `DisplayFrustum` for the ortho volume
		/// instead.</summary>
		/// <param name="index">Which viewpoint, below `DisplayViewCount`.
		/// </param>
		/// <returns>The viewpoint, or an identity pose with a zero field of
		/// view if the index is out of range.</returns>
		public static ViewInfo GetDisplayView(int index) => NativeAPI.device_display_get_view(index);

		/// <summary>The smallest six plane volume in world space that holds
		/// everything either eye can see, out to the Renderer's clip planes.
		/// Use this to cull both eyes with a single test. This is built on
		/// each access, so grab it once before a culling loop rather than
		/// reading it for every object. Contains everything before the
		/// display is ready.</summary>
		public static Frustum DisplayFrustum => NativeAPI.device_display_get_frustum();

		/// <summary>A world space volume of what both eyes can see, out to
		/// the Renderer's clip planes. Everything inside it is visible to
		/// both eyes. With parallel eyes it is exact, and with canted eyes it
		/// leaves out some of the overlap to stay inside both. This is built
		/// on each access, so grab it once before a culling loop rather than
		/// reading it for every object.</summary>
		public static Frustum DisplayFrustumOverlap => NativeAPI.device_display_get_frustum_overlap();
	}
}
