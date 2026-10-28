using System;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>For use with World.FromSpatialNode, this indicates the type of
	/// node that's being bridged with OpenXR.</summary>
	public enum SpatialNodeType 
	{
		/// <summary>Static spatial nodes track the pose of a fixed location in
		/// the world relative to reference spaces. The tracking of static
		/// nodes may slowly adjust the pose over time for better accuracy but
		/// the pose is relatively stable in the short term, such as between
		/// rendering frames. For example, a QR code tracking library can use a
		/// static node to represent the location of the tracked QR code.
		/// </summary>
		Static,
		/// <summary>Dynamic spatial nodes track the pose of a physical object
		/// that moves continuously relative to reference spaces. The pose of
		/// dynamic spatial nodes can be very different within the duration of
		/// a rendering frame. It is important for the application to use the
		/// correct timestamp to query the space location. For example, a color
		/// camera mounted in front of a HMD is also tracked by the HMD so a
		/// web camera library can use a dynamic node to represent the camera
		/// location.</summary>
		Dynamic
	}

	/// <summary>World contains information about the real world around the
	/// user. This includes things like play boundaries, the tracking origin,
	/// and occlusion or raycasting against the world mesh. For detecting
	/// specific things in the user's space, like planes, markers, or
	/// anchors, see `Spatial` and `SpatialEntity`.</summary>
	public static class World
	{
		/// <summary>This refers to the play boundary, or guardian system
		/// that the system may have! Not all systems have this, so it's
		/// always a good idea to check this first! The Simulator always
		/// reports a 3x2 meter boundary for testing, and the Window and
		/// Offscreen app modes never have one.</summary>
		public static bool HasBounds  => NativeAPI.world_has_bounds();
		/// <summary>This is the size of a rectangle within the play
		/// boundary/guardian's space, in meters if one exists. Check
		/// `World.BoundsPose` for the center point and orientation of the
		/// boundary, and check `World.HasBounds` to see if it exists at all!
		/// </summary>
		public static Vec2 BoundsSize => NativeAPI.world_get_bounds_size();
		/// <summary>This is the orientation and center point of the system's
		/// boundary/guardian. This can be useful to find the floor height!
		/// Not all systems have a boundary, so be sure to check 
		/// `World.HasBounds` first.</summary>
		public static Pose BoundsPose => NativeAPI.world_get_bounds_pose();

		/// <summary>The mode or "reference space" that StereoKit uses for
		/// determining its base origin. This is determined by the initial
		/// value provided in SKSettings.origin, as well as by support from the
		/// underlying runtime. The mode reported here will _not_ necessarily
		/// be the one requested in initialization, as fallbacks are
		/// implemented using different available modes.</summary>
		public static OriginMode OriginMode => NativeAPI.world_get_origin_mode();

		/// <summary>This reports the status of the device's positional
		/// tracking. If the room is too dark, or a hand is covering tracking
		/// sensors, or some other similar 6dof tracking failure, this would
		/// report as not tracked.
		/// 
		/// Note that this does not factor in the status of rotational
		/// tracking. Rotation is typically done via gyroscopes/accelerometers,
		/// which don't really fail the same way positional tracking system
		/// can.</summary>
		public static BtnState Tracked => NativeAPI.world_get_tracked();

		/// <summary>This is relative to the base reference point and is NOT
		/// in world space! The origin StereoKit uses is actually a base
		/// reference point combined with an offset! You can use this to read
		/// or set the offset from the OriginMode reference point. Setting
		/// this only works in XR and the Simulator, and currently crashes in
		/// the Window and Offscreen app modes!</summary>
		public static Pose OriginOffset
		{
			get => NativeAPI.world_get_origin_offset();
			set => NativeAPI.world_set_origin_offset(value);
		}

		/// <summary>What information should StereoKit use to determine when
		/// the next world data refresh happens? See the `WorldRefresh` enum
		/// for details.</summary>
		public static WorldRefresh RefreshType { 
			get => NativeAPI.world_get_refresh_type(); 
			set => NativeAPI.world_set_refresh_type(value); }

		/// <summary>Radius, in meters, of the area that StereoKit should
		/// scan for world data. Default is 4. When using the 
		/// `WorldRefresh.Area` refresh type, the world data will refresh
		/// when the user has traveled half this radius from the center of
		/// where the most recent refresh occurred. </summary>
		public static float RefreshRadius {
			get => NativeAPI.world_get_refresh_radius();
			set => NativeAPI.world_set_refresh_radius(value); }

		/// <summary>The refresh interval speed, in seconds. This is only
		/// applicable when using `WorldRefresh.Timer` for the refresh type.
		/// Note that the system may not be able to refresh as fast as you
		/// wish, and in that case, StereoKit will always refresh as soon as 
		/// the previous refresh finishes.</summary>
		public static float RefreshInterval {
			get => NativeAPI.world_get_refresh_interval();
			set => NativeAPI.world_set_refresh_interval(value);
		}

		/// <summary>Converts a Windows spatial graph node GUID into a Pose
		/// based on its current position and rotation! Windows only, and the
		/// OpenXR runtime must provide XR_MSFT_spatial_graph_bridge, so check
		/// `SK.System.spatialBridgePresent` first. This is good for use with
		/// the Windows QR code package.</summary>
		/// <param name="spatialNodeGuid">A Windows spatial graph node GUID
		/// acquired from a Windows MR API call. This is passed in Windows' own
		/// GUID byte layout (`Guid.ToByteArray`), which is what those APIs
		/// expect, and is _not_ the RFC 4122 order `SpatialEntity` uses.
		/// </param>
		/// <param name="spatialNodeType">Type of spatial node to locate.</param>
		/// <param name="qpcTime">A windows performance counter timestamp at
		/// which the node should be located, obtained from another API or
		/// with System.Diagnostics.Stopwatch.GetTimestamp().</param>
		/// <returns>The spatial node's current world space Pose, or identity
		/// (with a logged warning) if it couldn't be located.</returns>
		public static Pose FromSpatialNode(Guid spatialNodeGuid, SpatialNodeType spatialNodeType = SpatialNodeType.Static, long qpcTime = 0)
			=> NativeAPI.world_from_spatial_graph(spatialNodeGuid.ToByteArray(), spatialNodeType == SpatialNodeType.Dynamic, qpcTime);

		/// <summary>Converts a Windows spatial graph node GUID into a Pose
		/// based on its current position and rotation! Windows only, and the
		/// OpenXR runtime must provide XR_MSFT_spatial_graph_bridge, so check
		/// `SK.System.spatialBridgePresent` first. This is good for use with
		/// the Windows QR code package.</summary>
		/// <param name="spatialNodeGuid">A Windows spatial graph node GUID
		/// acquired from a Windows MR API call. This is passed in Windows' own
		/// GUID byte layout (`Guid.ToByteArray`), which is what those APIs
		/// expect, and is _not_ the RFC 4122 order `SpatialEntity` uses.
		/// </param>
		/// <param name="pose">A resulting Pose representing the current
		/// orientation of the spatial node.</param>
		/// <param name="spatialNodeType">Type of spatial node to locate.</param>
		/// <param name="qpcTime">A windows performance counter timestamp at
		/// which the node should be located, obtained from another API or
		/// with System.Diagnostics.Stopwatch.GetTimestamp().</param>
		/// <returns>True if FromSpatialNode succeeded, and false if it failed.
		/// </returns>
		public static bool FromSpatialNode(Guid spatialNodeGuid, out Pose pose, SpatialNodeType spatialNodeType = SpatialNodeType.Static, long qpcTime = 0)
			=> NativeAPI.world_try_from_spatial_graph(spatialNodeGuid.ToByteArray(), spatialNodeType == SpatialNodeType.Dynamic, qpcTime, out pose);

		/// <summary>Converts a Windows.Perception.Spatial.SpatialAnchor's pose
		/// into SteroKit's coordinate system. This can be great for
		/// interacting with some of the UWP spatial APIs such as WorldAnchors.
		/// 
		/// This method only works on UWP platforms, check 
		/// SK.System.perceptionBridgePresent to see if this is available.
		/// </summary>
		/// <param name="perceptionSpatialAnchor">A valid
		/// Windows.Perception.Spatial.SpatialAnchor.</param>
		/// <returns>A Pose representing the current orientation of the
		/// SpatialAnchor.</returns>
		[Obsolete("UWP is no longer supported")]
		public static Pose FromPerceptionAnchor(object perceptionSpatialAnchor)
		{
			if (!OperatingSystem.IsWindows()) return Pose.Identity;
			IntPtr unknown = Marshal.GetIUnknownForObject(perceptionSpatialAnchor);
			Pose   result  = NativeAPI.world_from_perception_anchor(unknown);
			Marshal.Release(unknown);
			return result;
		}

		/// <summary>Converts a Windows.Perception.Spatial.SpatialAnchor's pose
		/// into SteroKit's coordinate system. This can be great for
		/// interacting with some of the UWP spatial APIs such as WorldAnchors.
		/// 
		/// This method only works on UWP platforms, check 
		/// SK.System.perceptionBridgePresent to see if this is available.
		/// </summary>
		/// <param name="perceptionSpatialAnchor">A valid
		/// Windows.Perception.Spatial.SpatialAnchor.</param>
		/// <param name="pose">A resulting Pose representing the current
		/// orientation of the spatial node.</param>
		/// <returns>A Pose representing the current orientation of the
		/// SpatialAnchor.</returns>
		[Obsolete("UWP is no longer supported")]
		public static bool FromPerceptionAnchor(object perceptionSpatialAnchor, out Pose pose)
		{
			if (!OperatingSystem.IsWindows()) { pose = Pose.Identity; return false; }
			IntPtr unknown = Marshal.GetIUnknownForObject(perceptionSpatialAnchor);
			bool   result  = NativeAPI.world_try_from_perception_anchor(unknown, out pose);
			Marshal.Release(unknown);
			return result;
		}

		/// <summary>World.RaycastEnabled must be set to true first, and
		/// SK.System.worldRaycastPresent must also be true! This does a ray
		/// intersection with whatever represents the environment at the
		/// moment. Today, the only provider is OpenXR's
		/// XR_MSFT_scene_understanding extension, which gives a watertight
		/// collection of low resolution meshes. Without it, including in the
		/// Simulator, this always returns false.</summary>
		/// <param name="ray">A world space ray that you'd like to try
		/// intersecting with the world mesh.</param>
		/// <param name="intersection">The location of the intersection, and
		/// direction of the world's surface at that point. This is only
		/// valid if the method returns true.</param>
		/// <returns>True if an intersection is detected, false if raycasting
		/// is disabled, or there was no intersection.</returns>
		public static bool Raycast(Ray ray, out Ray intersection)
			=> NativeAPI.world_raycast(ray, out intersection);

		/// <summary>Gets or sets the active occlusion methods using flags.
		/// Use `World.OcclusionCapabilities` to check what the current device
		/// supports, since this reports whatever you set, supported or not.
		/// `OcclusionCaps.Depth` starts `Sensor.Depth` for you, which needs
		/// `PermissionType.DepthSensing` granted first (see
		/// `Permission.Request`). `OcclusionCaps.Mesh` comes from OpenXR's
		/// XR_MSFT_scene_understanding extension.</summary>
		public static OcclusionCaps Occlusion {
			get => NativeAPI.world_get_occlusion();
			set => NativeAPI.world_set_occlusion(value); }

		/// <summary>Reports which occlusion methods are available on the
		/// current device. For example, on Quest this may return
		/// `OcclusionCaps.Depth | OcclusionCaps.Hands`. This is always None in
		/// the Simulator, Window and Offscreen app modes.</summary>
		public static OcclusionCaps OcclusionCapabilities
			=> NativeAPI.world_occlusion_capabilities();

		/// <summary>Off by default. This tells StereoKit to load up and
		/// display an occlusion surface that allows the real world to
		/// occlude the application's digital content! Most systems may allow
		/// you to customize the visual appearance of this occlusion surface
		/// via the World.OcclusionMaterial.
		/// Check SK.System.worldOcclusionPresent to see if occlusion can be
		/// enabled. This will reset itself to false if occlusion isn't
		/// possible. Loading occlusion data is asynchronous, so occlusion
		/// may not occur immediately after setting this flag.</summary>
		[Obsolete("Use World.Occlusion with OcclusionCaps.Mesh instead")]
		public static bool OcclusionEnabled {
			get => NativeAPI.world_get_occlusion_enabled();
			set => NativeAPI.world_set_occlusion_enabled(value); }

		/// <summary>Off by default. This tells StereoKit to load up
		/// collision meshes for the environment, for use with World.Raycast.
		/// Only OpenXR's XR_MSFT_scene_understanding extension provides these
		/// today, so check SK.System.worldRaycastPresent to see if raycasting
		/// can be enabled. This will reset itself to false if raycasting isn't
		/// possible. Loading raycasting data is asynchronous, so collision
		/// surfaces may not be available immediately after setting this
		/// flag.</summary>
		public static bool RaycastEnabled {
			get => NativeAPI.world_get_raycast_enabled();
			set => NativeAPI.world_set_raycast_enabled(value); }

		/// <summary>By default, this is a black(0,0,0,0) opaque unlit
		/// material that will occlude geometry, but won't show up as visible
		/// anywhere. You can override this with whatever material you would
		/// like.</summary>
		[Obsolete("Use World.Occlusion instead")]
		public static Material OcclusionMaterial {
			get => new Material(NativeAPI.world_get_occlusion_material());
			set => NativeAPI.world_set_occlusion_material(value._inst); }


	}
}
