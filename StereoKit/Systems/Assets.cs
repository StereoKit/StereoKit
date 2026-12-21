using System;
using System.Collections.Generic;

namespace StereoKit
{
	/// <summary>If you want to manage loading assets, this is the class for
	/// you!</summary>
	public static class Assets
	{
		internal struct CallbackData
		{
			public object              action;
			public AssetOnLoadCallback callback;
		}

		/// <summary>The number of asset loading tasks that have finished since
		/// StereoKit started. Together with `TotalTasks`, this makes a handy
		/// progress bar, where progress is
		/// `(CurrentTask - startCount) / (TotalTasks - startCount)` from a
		/// `startCount` you grab when loading begins. Most assets load as a
		/// single task, though some (like a Model's textures) add more.
		/// </summary>
		public static int CurrentTask => NativeAPI.assets_current_task();

		/// <summary>This is the total number of tasks that have been added to
		/// the loading system since StereoKit started, including all completed
		/// and pending tasks. See `CurrentTask` for using this as a progress
		/// bar.</summary>
		public static int TotalTasks => NativeAPI.assets_total_tasks();

		/// <summary>StereoKit processes tasks in order of priority. This
		/// returns the priority of the most urgent task still waiting, or
		/// int.MaxValue when nothing is queued. It can be used to wait until
		/// all tasks within a certain priority range have been completed.
		/// </summary>
		public static int CurrentTaskPriority => NativeAPI.assets_current_task_priority();

		/// <summary>This will block the execution of the application until
		/// all asset tasks at or below the priority value have completed
		/// loading. To block until all assets are loaded, pass in
		/// int.MaxValue for the priority. `OnLoaded` callbacks don't fire
		/// from inside this call, they run at the end of the frame. Calling
		/// it from an asset loading thread logs an error and returns right
		/// away.</summary>
		/// <param name="priority">Block the app until this priority level,
		/// and every more urgent (lower) one, is complete.</param>
		public static void BlockForPriority(int priority) => NativeAPI.assets_block_for_priority(priority);

		/// <summary>Sets the vertex type that new Meshes store their
		/// vertices as, for the whole app! This must be called before
		/// `SK.Initialize`, and applies to every Mesh that's created,
		/// generated, or loaded as part of a Model. A type is also a
		/// request, so loading a GLTF with a type that has a tangent or a
		/// second texture coordinate will fill those in from the file.
		///
		/// StereoKit's default is a 24 byte type, see VertexPacked. A
		/// single Mesh can use a different type through
		/// `Mesh.SetVerts&lt;T&gt;`.</summary>
		public static void SetVertType<T>() where T : unmanaged
			=> SetVertType(VertLayout<T>.Components);

		/// <summary>Sets the vertex type that new Meshes store their
		/// vertices as, for the whole app! This must be called before
		/// `SK.Initialize`, and applies to every Mesh that's created,
		/// generated, or loaded as part of a Model. A single Mesh can use a
		/// different type through `Mesh.SetVerts&lt;T&gt;`.</summary>
		/// <param name="type">The components of the vertex type, in the
		/// order they're stored. Null goes back to StereoKit's default.
		/// </param>
		public static void SetVertType(VertComponent[] type)
			=> NativeAPI.assets_set_vert_type(type, type == null ? 0 : type.Length);

		/// <summary>This will block execution until the given asset reaches
		/// the specified loading state. If the asset has already reached or
		/// passed that state, this returns immediately. If the asset is in
		/// an error state, this also returns immediately. `OnLoaded`
		/// callbacks don't fire from inside this call, they run at the end
		/// of the frame. MaterialBuffer and ComputeBuffer are ignored, and
		/// calling this from an asset loading thread logs an error and
		/// returns right away.</summary>
		/// <param name="asset">The asset to wait on.</param>
		/// <param name="state">The state to wait for, such as
		/// AssetState.Loaded or AssetState.LoadedMeta.</param>
		public static void BlockUntil(IAsset asset, AssetState state)
		{
			IntPtr inst = asset switch {
				Font       a => a._inst,
				Material   a => a._inst,
				Mesh       a => a._inst,
				Model      a => a._inst,
				Shader     a => a._inst,
				Sound      a => a._inst,
				Sprite     a => a._inst,
				Tex        a => a._inst,
				Anchor     a => a._inst,
				RenderList a => a._inst,
				Compute    a => a._inst,
				_ => IntPtr.Zero,
			};
			if (inst != IntPtr.Zero)
				NativeAPI.assets_block_until(inst, state);
		}

		/// <summary>A list of supported model format extensions. This pairs
		/// pretty well with `Platform.FilePicker` when attempting to load a
		/// `Model`!</summary>
		public static readonly string[] ModelFormats = { ".gltf", ".glb", ".obj", ".stl", ".ply", ".svg" };
		/// <summary>A list of file format extensions that `Mesh.FromFile`
		/// can load, formats that hold a single mesh and no materials.
		/// </summary>
		public static readonly string[] MeshFormats  = { ".stl", ".ply", ".svg" };
		/// <summary>A list of supported texture format extensions. This pairs
		/// pretty well with `Platform.FilePicker` when attempting to load a
		/// `Tex`!</summary>
		public static readonly string[] TextureFormats = { ".jpg", ".png", ".hdr", ".tga", ".bmp", ".psd", ".pic", ".qoi", ".gif", ".ktx2" };

		private static AssetType TypeToAssetType(Type t)
		{
			// MaterialBuffer<T> and ComputeBuffer<T> are generic, so we match
			// on the open generic definition rather than the closed type.
			if (t.IsGenericType)
			{
				Type def = t.GetGenericTypeDefinition();
				if (def == typeof(MaterialBuffer<>)) return AssetType.MaterialBuffer;
				if (def == typeof(ComputeBuffer<> )) return AssetType.ComputeBuffer;
			}
			switch (t)
			{
				case Type _ when t == typeof(Font      ): return AssetType.Font;
				case Type _ when t == typeof(Material  ): return AssetType.Material;
				case Type _ when t == typeof(Mesh      ): return AssetType.Mesh;
				case Type _ when t == typeof(Model     ): return AssetType.Model;
				case Type _ when t == typeof(Shader    ): return AssetType.Shader;
				case Type _ when t == typeof(Sound     ): return AssetType.Sound;
				case Type _ when t == typeof(Sprite    ): return AssetType.Sprite;
				case Type _ when t == typeof(Tex       ): return AssetType.Tex;
				case Type _ when t == typeof(Anchor    ): return AssetType.Anchor;
				case Type _ when t == typeof(RenderList): return AssetType.RenderList;
				case Type _ when t == typeof(Compute   ): return AssetType.Compute;
				case Type _ when t == typeof(IAsset    ): return AssetType.None;
				default: throw new ArgumentException("Not a valid asset type!");
			}
		}

		private static IAsset AssetTypeToAsset(AssetType currType, IntPtr inst)
		{
			switch ( currType )
			{
				case AssetType.Font:           return new Font      (inst);
				case AssetType.Material:       return new Material  (inst);
				case AssetType.Mesh:           return new Mesh      (inst);
				case AssetType.Model:          return new Model     (inst);
				case AssetType.Shader:         return new Shader    (inst);
				case AssetType.Sound:          return new Sound     (inst);
				case AssetType.Sprite:         return new Sprite    (inst);
				case AssetType.Tex:            return new Tex       (inst);
				case AssetType.Anchor:         return new Anchor    (inst);
				case AssetType.RenderList:     return new RenderList(inst);
				case AssetType.Compute:        return new Compute   (inst);
				// MaterialBuffer<T> and ComputeBuffer<T> are generic on the C#
				// side, so we can't wrap them from a bare IntPtr without knowing
				// T. Skip silently in enumeration.
				case AssetType.MaterialBuffer: return null;
				case AssetType.ComputeBuffer:  return null;
				default: Log.Err("Found an invalid asset type!"); return null;
			}
		}

		// assets_get_index hands back a reference, which a wrapper takes over or
		// this releases. The list can shift between calls, so the type is rechecked.
		private static IAsset AssetAtIndex(int index, AssetType type)
		{
			IntPtr inst = NativeAPI.assets_get_index(index);
			if (inst == IntPtr.Zero) return null;
			IAsset asset = NativeAPI.asset_get_type(inst) == type ? AssetTypeToAsset(type, inst) : null;
			if (asset == null) NativeAPI.assets_releaseref_threadsafe(inst);
			return asset;
		}

		/// <summary>Allows for enumerating all StereoKit assets matching the
		/// specified type.</summary>
		/// <typeparam name="T">Any `IAsset` type.</typeparam>
		/// <returns>An enumeration of all loaded asset objects that match the
		/// given type.</returns>
		public static IEnumerable<T> Type<T>() where T : IAsset
		{
			AssetType assetType = TypeToAssetType(typeof(T));
			int       count     = NativeAPI.assets_count();
			for (int i = 0; i < count; i++)
			{
				AssetType currType = NativeAPI.assets_get_type(i);
				if (assetType == AssetType.None || currType == assetType)
				{
					IAsset asset = AssetAtIndex(i, currType);
					if (asset != null)
						yield return (T)asset;
				}
			}
		}

		/// <summary>Allows for enumerating all StereoKit assets matching the
		/// specified type.</summary>
		/// <param name="type">Any `IAsset` type.</param>
		/// <returns>An enumeration of all loaded asset objects that match the
		/// given type.</returns>
		public static IEnumerable<IAsset> Type(Type type)
		{
			AssetType assetType = TypeToAssetType(type);
			int       count     = NativeAPI.assets_count();
			for (int i = 0; i < count; i++)
			{
				AssetType currType = NativeAPI.assets_get_type(i);
				if (assetType == AssetType.None || currType == assetType)
				{
					IAsset asset = AssetAtIndex(i, currType);
					if (asset != null)
						yield return asset;
				}
			}
		}
		
		/// <summary>This is an enumeration of all asset object loaded by
		/// StereoKit at the current moment.</summary>
		public static IEnumerable<IAsset> All { get
		{
			int count = NativeAPI.assets_count();
			for (int i = 0; i < count; i++)
			{
				IAsset asset = AssetAtIndex(i, NativeAPI.assets_get_type(i));
				if (asset != null)
					yield return asset;
			}
		}}
	}
}
