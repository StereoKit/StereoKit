using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace StereoKit {
	/// <summary> An Anchor in StereoKit is a completely virtual pose that is
	/// pinned to a real-world location. They are creatable via code, generally
	/// can persist across sessions, may provide additional stability beyond
	/// the system's 6dof tracking, and are not physical objects!
	/// 
	/// This is backed by OpenXR's spatial entity anchors where the runtime
	/// has them, or by Microsoft's spatial anchor extension. **Without
	/// either, `Anchor.FromPose` returns null**, so check
	/// `Anchor.Capabilities` first! The only fallback is in the Simulator,
	/// which uses stage-relative anchors so you can test anchor code on
	/// your desktop. `SpatialEntity` can also make anchors, through the same
	/// spatial entity extensions.
	/// 
	/// A conceptual guide to Anchors:
	/// - A cloud anchor is an Anchor
	/// - A QR code is _not_ an Anchor (it's physical)
	/// - That spot around where your coffee usually sits can be an Anchor
	/// - A semantically labeled floor plane is _not_ an Anchor (it's physical)
	/// </summary>
	public unsafe class Anchor : IAsset
	{
		internal IntPtr _inst;

		/// <summary>Gets or sets the unique identifier of this asset resource!
		/// This can be helpful for debugging, managing your assets, or finding
		/// them later on! This is StereoKit's asset ID, and not the system's
		/// unique Name for the anchor.</summary>
		public string Id
		{
			get => Marshal.PtrToStringUTF8(NativeAPI.anchor_get_id(_inst));
			set => NativeAPI.anchor_set_id(_inst, value);
		}
		/// <summary>The most recently identified Pose of the Anchor. While an
		/// Anchor will generally be in the same position once discovered, it
		/// may shift slightly to compensate for drift in the device's 6dof
		/// tracking. Anchor Poses when tracked are more accurate than
		/// world-space positions.</summary>
		public Pose Pose => NativeAPI.anchor_get_pose(_inst);
		/// <summary>Does the device consider this Anchor to be tracked? This
		/// doesn't require the Anchor to be visible, just that the device
		/// knows where this Anchor is located.</summary>
		public BtnState Tracked => NativeAPI.anchor_get_tracked(_inst);
		/// <summary>Will this Anchor persist across multiple app sessions? You
		/// can use `TrySetPersistent` to change this value.</summary>
		public bool Persistent => NativeAPI.anchor_get_persistent(_inst);
		/// <summary>A name StereoKit generates to identify this Anchor. It's
		/// only stable across sessions once the Anchor is persisted, since
		/// that's when StereoKit saves it.</summary>
		public string Name => Marshal.PtrToStringUTF8(NativeAPI.anchor_get_name(_inst));
		
		/// <summary>Tries to get the underlying perception spatial anchor 
		/// for platforms using Microsoft spatial anchors.</summary>
		/// <typeparam name="T">The type of the spatial anchor. Must be an instance 
		/// of Windows.Perception.Spatial.SpatialAnchor.</typeparam>
		/// <param name="spatialAnchor">The spatial anchor.</param>
		/// <returns>True if the perception spatial anchor was successfully obtained, false otherwise.</returns>
		public bool TryGetPerceptionAnchor<T>(out T spatialAnchor) where T : class
		{
			spatialAnchor = null;
			if (!OperatingSystem.IsWindows()) return false;
			IntPtr pointer;
			bool   result = NativeAPI.anchor_get_perception_anchor(_inst, &pointer);
			if (result)
			{
				spatialAnchor = Marshal.GetObjectForIUnknown(pointer) as T;
			}
			return result;
		}

		/// <summary>Tries to get the underlying perception spatial anchor as a COM pointer.
		/// Use this when you need the raw IntPtr for interop or custom marshalling.</summary>
		/// <param name="spatialAnchor">The raw COM pointer to the spatial anchor.</param>
		/// <returns>True if the pointer was successfully obtained, false otherwise.</returns>
		public bool TryGetPerceptionAnchor(out IntPtr spatialAnchor)
		{
			bool result;
			fixed (IntPtr* p = &spatialAnchor) result = NativeAPI.anchor_get_perception_anchor(_inst, p);
			if (!result)
			{
				spatialAnchor = IntPtr.Zero;
			}
			return result;
		}
		
		internal Anchor(IntPtr anchor)
		{
			_inst = anchor;
			if (_inst == IntPtr.Zero)
				Log.Err("Received an empty Anchor!");
		}
		/// <summary>Release reference to the StereoKit asset.</summary>
		~Anchor()
		{
			if (_inst != IntPtr.Zero)
				NativeAPI.assets_releaseref_threadsafe(_inst);
		}

		/// <summary>This requests that this Anchor start or stop persisting
		/// across app sessions. With spatial entity anchors this is
		/// asynchronous, so watch `Anchor.Persistent` for the outcome. You may
		/// want to check `Anchor.Capabilities` for `AnchorCaps.Storable`
		/// first, but it's possible for this to fail on the OpenXR runtime's
		/// side as well.</summary>
		/// <param name="persistent">Whether this should or shouldn't persist
		/// across sessions.</param>
		/// <returns>True if the request was accepted, which isn't the same as
		/// it succeeding. `Anchor.Persistent` catches up once the runtime
		/// finishes.</returns>
		public bool TrySetPersistent(bool persistent) => NativeAPI.anchor_try_set_persistent(_inst, persistent);

		/// <summary>Removes this Anchor from the world. It's unpersisted if
		/// persistent, the system stops tracking it, and it's removed from
		/// `Anchor.Anchors`. This Anchor object remains safe to use, but
		/// reports as untracked.</summary>
		public void Delete() => NativeAPI.anchor_delete(_inst);

		/// <summary>This creates a new Anchor from a world space pose.</summary>
		/// <param name="pose">A world space pose for the new Anchor.</param>
		/// <returns>A new Anchor at the Pose provided, or null if there's no
		/// anchoring system (see `Anchor.Capabilities`). This Anchor is not
		/// guaranteed to be tracked, but will start at the Pose provided.
		/// </returns>
		public static Anchor FromPose(Pose pose)
		{
			IntPtr anchor = NativeAPI.anchor_create(pose);
			return anchor == IntPtr.Zero ? null : new Anchor(anchor);
		}

		/// <summary>This describes the anchoring capabilities of the current
		/// XR anchoring backend. If this is empty (no flags), there's no
		/// anchoring system at all and `Anchor.FromPose` returns null. Spatial
		/// entity and Microsoft anchors provide stability, and can persist
		/// across sessions where the runtime allows it. The Simulator's
		/// stage-relative anchors can persist, but don't add any stability.
		/// </summary>
		public static AnchorCaps Capabilities => NativeAPI.anchor_get_capabilities();

		/// <summary>This will remove persistence from all Anchors the app
		/// knows about, even if they aren't tracked. With spatial entity
		/// anchors, that means the ones named in StereoKit's local names file
		/// (`spatial_anchor_names.txt` in the app's data folder). Persisted
		/// anchors whose names were lost, like after the app's data was
		/// cleared, can't be reached from here.</summary>
		public static void ClearStored() => NativeAPI.anchor_clear_stored();

		/// <summary>This is an enumeration of all Anchors that exist in
		/// StereoKit at the current moment.</summary>
		public static IEnumerable<Anchor> Anchors { get
		{
			int count = NativeAPI.anchor_get_count();
			for (int i = 0; i < count; i++)
			{
				IntPtr inst   = NativeAPI.anchor_get_index(i);
				Anchor anchor = new Anchor(inst);
				if (anchor != null)
					yield return anchor;
			}
		}}

		/// <summary>This is an enumeration of all Anchors that are new to
		/// StereoKit this frame.</summary>
		public static IEnumerable<Anchor> NewAnchors { get
		{
			int count = NativeAPI.anchor_get_new_count();
			for (int i = 0; i < count; i++)
			{
				IntPtr inst   = NativeAPI.anchor_get_new_index(i);
				Anchor anchor = new Anchor(inst);
				if (anchor != null)
					yield return anchor;
			}
		}}
	}
}
