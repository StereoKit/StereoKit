using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>
	/// A Mesh is a single collection of triangular faces with extra surface
	/// information to enhance rendering! StereoKit meshes are composed of a
	/// list of vertices, and a list of indices to connect the vertices into
	/// faces. Nothing more than that is stored here, so typically meshes are
	/// combined with Materials, or added to Models in order to draw them.
	/// 
	/// Mesh vertices are usually composed of a position, a normal (direction
	/// of the vert), a uv coordinate (for mapping a texture to the mesh's
	/// surface), and a 32 bit color containing red, green, blue, and alpha
	/// (transparency). That's what a `Vertex` holds, and StereoKit stores it
	/// in a smaller packed layout (see `VertexPacked`). You can also bring
	/// your own layout with the generic `Mesh.SetVerts`.
	/// 
	/// Meshes are main thread objects. The exception is intersection, which
	/// is safe from other threads once its collision data exists.
	/// 
	/// Mesh indices can be unsigned ints, so you can have a mesh with a
	/// fudgeton of verts! 4 billion or so :) Meshes with few enough verts
	/// can use 16 bit indices instead, see `IndType`.
	/// </summary>
	public unsafe class Mesh : IAsset
	{
		internal IntPtr                    _inst;
		private  List<Assets.CallbackData> _callbacks;

		/// <summary>Gets or sets the unique identifier of this asset resource!
		/// This can be helpful for debugging, managing your assets, or finding
		/// them later on!</summary>
		public string Id
		{
			get => Marshal.PtrToStringUTF8(NativeAPI.mesh_get_id(_inst));
			set => NativeAPI.mesh_set_id(_inst, value);
		}

		/// <summary>This is a bounding box that encapsulates the Mesh! It's
		/// used for collision, visibility testing, UI layout, and probably 
		/// other things. While it's normally calculated from the mesh vertices,
		/// you can also override this to suit your needs.</summary>
		public Bounds Bounds { 
			get => NativeAPI.mesh_get_bounds(_inst);
			set => NativeAPI.mesh_set_bounds(_inst, &value);
		}

		/// <summary>Should StereoKit keep the mesh data on the CPU for later
		/// access, or collision detection? Defaults to true. If you set this 
		/// to false before setting data, the data won't be stored. If you 
		/// call this after setting data, that stored data will be freed! If 
		/// you set this to true again later on, it will not contain data 
		/// until it's set again.</summary>
		public bool KeepData {
			get => NativeAPI.mesh_get_keep_data(_inst);
			set => NativeAPI.mesh_set_keep_data(_inst, value);
		}

		/// <summary>The number of vertices stored in this Mesh! This is
		/// available to you regardless of whether or not KeepData is set.
		/// </summary>
		public int VertCount => NativeAPI.mesh_get_vert_count(_inst);

		/// <summary>The number of indices stored in this Mesh! This is
		/// available to you regardless of whether or not KeepData is set.
		/// </summary>
		public int IndCount => NativeAPI.mesh_get_ind_count(_inst);

		/// <summary>The type this Mesh stores its indices as, which is
		/// either VertFmt.U16 or VertFmt.U32. A Mesh stores what it was
		/// given, so ushort indices are U16 and uint indices are U32, and
		/// Meshes that StereoKit generates or loads use U16 when they have
		/// few enough vertices for it.</summary>
		public VertFmt IndType => NativeAPI.mesh_get_ind_type(_inst);

		/// <summary>This tells you the current state of the Mesh asset. A
		/// Mesh from `Mesh.FromFile` or an async `SetData` goes from Loading
		/// to LoadedMeta (bounds are ready) to Loaded once it's on the GPU.
		/// A Mesh filled synchronously becomes Loaded when its indices are
		/// set, so one with only vertices stays at None.</summary>
		public AssetState AssetState => NativeAPI.mesh_asset_state(_inst);

		/// <summary>This event fires on the main thread, at the end of the
		/// frame the Mesh finished loading in, once it has data ready for
		/// rendering. If the Mesh is already Loaded when you subscribe, it
		/// fires right away. A Mesh you fill yourself counts as loaded once
		/// its indices are set.</summary>
		public event Action<Mesh> OnLoaded {
			add {
				if (_callbacks == null) _callbacks = new List<Assets.CallbackData>();
				AssetOnLoadCallback callback = (a, _) => { NativeAPI.mesh_addref(a); value(new Mesh(a)); };
				_callbacks.Add(new Assets.CallbackData { action = value, callback = callback });
				NativeAPI.mesh_on_load(_inst, callback, IntPtr.Zero);
			}
			remove {
				if (_callbacks == null) throw new NullReferenceException();
				int i = _callbacks.FindIndex(d => (Action<Mesh>)d.action == value);
				if (i < 0) throw new KeyNotFoundException();
				NativeAPI.mesh_on_load_remove(_inst, _callbacks[i].callback);
				_callbacks.RemoveAt(i);
			}
		}

		/// <summary>Creates an empty Mesh asset. Use SetVerts and SetInds to
		/// add data to it!</summary>
		public Mesh()
		{
			_inst = NativeAPI.mesh_create();
			if (_inst == IntPtr.Zero)
				Log.Err("Couldn't create empty mesh!");
		}
		/// <summary>Creates a Mesh asset and sets its vertex and index
		/// data with control over upload behavior. This is a shorthand
		/// for creating a Mesh and calling `SetData` on it.</summary>
		/// <param name="vertices">An array of vertices for the mesh.
		/// Null is okay here, but may require a special shader.</param>
		/// <param name="indices">A list of face indices, must be a
		/// multiple of 3.</param>
		/// <param name="flags">Defaults to `MeshData.CalcBounds`. Add
		/// `MeshData.Async` to upload on a background thread, in which case
		/// the Mesh won't draw until the upload finishes.</param>
		/// <param name="priority">Only used with `MeshData.Async`. Lower
		/// values load sooner.</param>
		public Mesh(Vertex[] vertices, uint[] indices, MeshData flags = MeshData.CalcBounds, int priority = 0) : this()
			=> SetData(vertices, indices, flags, priority);
		/// <summary>Creates a Mesh asset and sets its vertex and index
		/// data with control over upload behavior, using 16 bit indices.
		/// These take half the memory of uint indices, and work for any Mesh
		/// with 65,536 vertices or fewer.</summary>
		/// <param name="vertices">An array of vertices for the mesh.
		/// Null is okay here, but may require a special shader.</param>
		/// <param name="indices">A list of face indices, must be a
		/// multiple of 3.</param>
		/// <param name="flags">Flags controlling upload behavior. See
		/// MeshData for options.</param>
		/// <param name="priority">Loading priority for async upload.
		/// Lower values load sooner.</param>
		public Mesh(Vertex[] vertices, ushort[] indices, MeshData flags = MeshData.CalcBounds, int priority = 0) : this()
			=> SetData(vertices, indices, flags, priority);
		internal Mesh(IntPtr mesh)
		{
			_inst = mesh;
			if (_inst == IntPtr.Zero)
				Log.Err("Received an empty mesh!");
		}
		/// <summary>Release reference to the StereoKit asset.</summary>
		~Mesh()
		{
			if (_callbacks != null)
			{
				foreach (var cb in _callbacks)
					NativeAPI.mesh_on_load_remove(_inst, cb.callback);
				_callbacks = null;
			}
			if (_inst != IntPtr.Zero)
				NativeAPI.assets_releaseref_threadsafe(_inst);
		}

		/// <summary>Assigns the vertices and indices for this Mesh! This will
		/// create a vertex buffer and index buffer object on the graphics
		/// card. If you're calling this a second time, the buffers will be
		/// marked as dynamic and re-allocated. If you're calling this a third
		/// time, the buffer will only re-allocate if the buffer is too small,
		/// otherwise it just copies in the data!
		/// 
		/// Remember to set all the relevant values! Your material will often
		/// show black if the Normals or Colors are left at their default
		/// values.
		/// 
		/// Calling SetData is slightly more efficient than calling SetVerts
		/// and SetInds separately.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// Remember to set all the relevant values! Your material will often
		/// show black if the Normals or Colors are left at their default
		/// values. Null is okay here, but may require a special shader.</param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="calculateBounds">If true, this will also update the
		/// Mesh's bounds based on the vertices provided. Since this does
		/// require iterating through all the verts with some logic, there is
		/// performance cost to doing this. If you're updating a mesh
		/// frequently or need all the performance you can get, setting this to
		/// false is a nice way to gain some speed!</param>
		public void SetData(Vertex[] vertices, uint[] indices, bool calculateBounds = true)
			=> NativeAPI.mesh_set_data(_inst, vertices, vertices?.Length ?? 0, indices, indices.Length,
				calculateBounds ? MeshData.CalcBounds : MeshData.None, 0);

		/// <summary>Assigns the vertices and indices for this Mesh with
		/// control over upload behavior via flags. Upload is synchronous
		/// unless you pass `MeshData.Async`, which copies your data and
		/// uploads it on a background thread. An async Mesh doesn't draw
		/// until the upload finishes.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// Remember to set all the relevant values! Your material will often
		/// show black if the Normals or Colors are left at their default
		/// values. Null is okay here, but may require a special shader.</param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="flags">Whether to calculate bounds, and whether to
		/// upload asynchronously. `MeshData.CalcBounds` is what the other
		/// overload uses.</param>
		/// <param name="priority">Only used with `MeshData.Async`. Lower
		/// values load sooner.</param>
		public void SetData(Vertex[] vertices, uint[] indices, MeshData flags, int priority = 0)
			=> NativeAPI.mesh_set_data(_inst, vertices, vertices?.Length ?? 0, indices, indices.Length, flags, priority);

		/// <summary>Assigns the vertices and indices for this Mesh, using 16
		/// bit indices. These take half the memory of uint indices, and work
		/// for any Mesh with 65,536 vertices or fewer.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// Remember to set all the relevant values! Your material will often
		/// show black if the Normals or Colors are left at their default
		/// values. Null is okay here, but may require a special shader.</param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="calculateBounds">If true, this will also update the
		/// Mesh's bounds based on the vertices provided.</param>
		public void SetData(Vertex[] vertices, ushort[] indices, bool calculateBounds = true)
			=> SetDataRaw(null, vertices, VertFmt.U16, indices, calculateBounds ? MeshData.CalcBounds : MeshData.None, 0);

		/// <summary>Assigns the vertices and indices for this Mesh with
		/// control over upload behavior via flags, using 16 bit indices.
		/// These take half the memory of uint indices, and work for any Mesh
		/// with 65,536 vertices or fewer.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// Null is okay here, but may require a special shader.</param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="flags">Flags controlling upload behavior. See
		/// MeshData for options.</param>
		/// <param name="priority">Loading priority for async upload. Lower
		/// values load sooner.</param>
		public void SetData(Vertex[] vertices, ushort[] indices, MeshData flags, int priority = 0)
			=> SetDataRaw(null, vertices, VertFmt.U16, indices, flags, priority);

		// A null format means the vertices are Vertex, which get converted
		// to whatever the Mesh stores.
		void SetDataRaw(VertComponent[] format, Array vertices, VertFmt indexFormat, Array indices, MeshData flags, int priority)
		{
			GCHandle pinVerts = vertices == null ? default : GCHandle.Alloc(vertices, GCHandleType.Pinned);
			GCHandle pinInds  = GCHandle.Alloc(indices, GCHandleType.Pinned);
			try
			{
				NativeAPI.mesh_set_data_as(_inst, format, format?.Length ?? 0,
					vertices == null ? IntPtr.Zero : pinVerts.AddrOfPinnedObject(), vertices?.Length ?? 0,
					indexFormat, pinInds.AddrOfPinnedObject(), indices.Length, flags, priority);
			}
			finally
			{
				if (vertices != null) pinVerts.Free();
				pinInds.Free();
			}
		}

		/// <summary>Assigns vertices with a custom vertex format along with
		/// face indices for this Mesh in a single call! The format is derived
		/// from T's [VertComponent] tagged fields, see SetVerts for details.
		///
		/// Calling SetData is slightly more efficient than calling SetVerts
		/// and SetInds separately.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// </param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="calculateBounds">If true, this will also update the
		/// Mesh's bounds based on the vertices provided. This requires the
		/// format to contain a float3 position component.</param>
		public void SetData<T>(T[] vertices, uint[] indices, bool calculateBounds = true) where T : unmanaged
			=> SetData(vertices, indices, calculateBounds ? MeshData.CalcBounds : MeshData.None, 0);

		/// <summary>Assigns vertices with a custom vertex format along with
		/// face indices for this Mesh in a single call, with control over
		/// upload behavior via flags! Upload is synchronous unless you pass
		/// `MeshData.Async`, which copies your data and uploads it on a
		/// background thread. The format is derived from T's
		/// [VertComponent] tagged fields, see the generic `SetVerts` for
		/// details.
		/// </summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// </param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="flags">Whether to calculate bounds, and whether to
		/// upload asynchronously. Calculating bounds needs a float3
		/// position component in the format.</param>
		/// <param name="priority">Only used with `MeshData.Async`. Lower
		/// values load sooner.</param>
		public void SetData<T>(T[] vertices, uint[] indices, MeshData flags, int priority = 0) where T : unmanaged
			=> SetDataRaw(VertLayout<T>.Components, vertices, VertFmt.U32, indices, flags, priority);

		/// <summary>Assigns vertices with a custom vertex format along with
		/// 16 bit face indices for this Mesh in a single call! These indices
		/// take half the memory of uint indices, and work for any Mesh with
		/// 65,536 vertices or fewer. The format is derived from T's
		/// [VertComponent] tagged fields, see SetVerts for details.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// </param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="calculateBounds">If true, this will also update the
		/// Mesh's bounds based on the vertices provided. This requires the
		/// format to contain a float3 position component.</param>
		public void SetData<T>(T[] vertices, ushort[] indices, bool calculateBounds = true) where T : unmanaged
			=> SetData(vertices, indices, calculateBounds ? MeshData.CalcBounds : MeshData.None, 0);

		/// <summary>Assigns vertices with a custom vertex format along with
		/// 16 bit face indices for this Mesh in a single call, with control
		/// over upload behavior via flags! These indices take half the memory
		/// of uint indices, and work for any Mesh with 65,536 vertices or
		/// fewer.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// </param>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the provided vertex array.
		/// </param>
		/// <param name="flags">Flags controlling upload behavior. See
		/// MeshData for options.</param>
		/// <param name="priority">Loading priority for async upload. Lower
		/// values load sooner.</param>
		public void SetData<T>(T[] vertices, ushort[] indices, MeshData flags, int priority = 0) where T : unmanaged
			=> SetDataRaw(VertLayout<T>.Components, vertices, VertFmt.U16, indices, flags, priority);

		/// <summary>Assigns the vertices for this Mesh! This will create a
		/// vertex buffer object on the graphics card. If you're
		/// calling this a second time, the buffer will be marked as dynamic
		/// and re-allocated. If you're calling this a third time, the buffer
		/// will only re-allocate if the buffer is too small, otherwise it 
		/// just copies in the data!
		///
		/// These get converted to whatever format the Mesh already stores,
		/// see VertType. `SetVerts&lt;Vertex&gt;` stores them as-is instead.
		///
		/// Remember to set all the relevant values! Your material will often
		/// show black if the Normals or Colors are left at their default
		/// values.</summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// Remember to set all the relevant values! Your material will often
		/// show black if the Normals or Colors are left at their default
		/// values.</param>
		/// <param name="calculateBounds">If true, this will also update the
		/// Mesh's bounds based on the vertices provided. Since this does
		/// require iterating through all the verts with some logic, there is
		/// performance cost to doing this. If you're updating a mesh
		/// frequently or need all the performance you can get, setting this to
		/// false is a nice way to gain some speed!</param>
		public void SetVerts(Vertex[] vertices, bool calculateBounds = true)
			=> NativeAPI.mesh_set_verts(_inst, vertices, vertices.Length, calculateBounds);

		/// <summary>This copies the Mesh's vertex data into a new array. If
		/// KeepData is false, then the Mesh is _not_ storing verts on the CPU,
		/// and this information will _not_ be available.
		///
		/// Most Meshes store their vertices in the packed format, see
		/// VertexPacked. For those, normals come back normalized, and normals
		/// and UVs may differ very slightly from the ones you provided.</summary>
		/// <returns>An array of vertices representing the Mesh, or null if
		/// KeepData is false.</returns>
		public Vertex[] GetVerts()
		{
			Vertex[] result = new Vertex[NativeAPI.mesh_get_vert_count(_inst)];
			return NativeAPI.mesh_get_verts(_inst, result, result.Length)
				? result
				: null;
		}

		/// <summary>Assigns vertices with a custom vertex format to this Mesh!
		/// The format is derived from T's fields, each of which must be tagged
		/// with a [VertComponent] attribute describing what it is. The shader
		/// this Mesh is drawn with must be one that works with the components
		/// this format provides, StereoKit's built-in shaders all expect
		/// position, normal, texcoord and color. The Mesh takes on T's format,
		/// and keeps it for any plain Vertex data it gets afterwards.
		///
		/// A T that doesn't exactly describe its own memory layout will throw
		/// an ArgumentException here, see [VertComponent] docs for the rules.
		/// </summary>
		/// <param name="vertices">An array of vertices to add to the mesh.
		/// </param>
		/// <param name="calculateBounds">If true, this will also update the
		/// Mesh's bounds based on the vertices provided. This requires the
		/// format to contain a float3 position component.</param>
		public void SetVerts<T>(T[] vertices, bool calculateBounds = true) where T : unmanaged
		{
			VertComponent[] format = VertLayout<T>.Components;
			GCHandle        pin    = GCHandle.Alloc(vertices, GCHandleType.Pinned);
			try     { NativeAPI.mesh_set_verts_as(_inst, format, format.Length, pin.AddrOfPinnedObject(), vertices.Length, calculateBounds); }
			finally { pin.Free(); }
		}

		/// <summary>This copies the Mesh's vertex data into a new array of T,
		/// converting from whatever format the Mesh stores if that isn't T's.
		/// Components T has that the Mesh doesn't get default values, like
		/// white for a color. KeepData must be true for vertex data to be
		/// available.</summary>
		/// <returns>An array of vertices representing the Mesh, or null if
		/// KeepData is false.</returns>
		public T[] GetVerts<T>() where T : unmanaged
		{
			VertComponent[] format = VertLayout<T>.Components;
			T[]             result = new T[NativeAPI.mesh_get_vert_count(_inst)];
			GCHandle        pin    = GCHandle.Alloc(result, GCHandleType.Pinned);
			try     { return NativeAPI.mesh_get_verts_as(_inst, format, format.Length, pin.AddrOfPinnedObject(), result.Length) ? result : null; }
			finally { pin.Free(); }
		}

		/// <summary>The vertex type this Mesh stores its vertices as, as a
		/// list of components in the order they're stored. A Mesh takes on
		/// the type of the vertices it's given through
		/// `SetVerts&lt;T&gt;`, and Vertex data given without a T gets
		/// converted to the type the Mesh already has.
		///
		/// A new Mesh starts with a 24 byte type, and picks between two of
		/// them based on its UVs, so this can change when Vertex data is
		/// set. Each get makes a new array.</summary>
		public VertComponent[] VertType
		{
			get
			{
				VertComponent[] result = new VertComponent[NativeAPI.mesh_get_vert_type(_inst, null, 0)];
				NativeAPI.mesh_get_vert_type(_inst, result, result.Length);
				return result;
			}
		}

		/// <summary>Assigns the face indices for this Mesh! Faces are always
		/// triangles, there are only ever three indices per face. This
		/// function will create a index buffer object on the graphics card. If
		/// you're calling this a second time, the buffer will be marked as
		/// dynamic and re-allocated. If you're calling this a third time, the
		/// buffer will only re-allocate if the buffer is too small, otherwise
		/// it just copies in the data!</summary>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the array assigned using
		/// SetVerts.</param>
		public void SetInds (uint[] indices)
			=>NativeAPI.mesh_set_inds(_inst, indices, indices.Length);

		/// <summary>This copies the Mesh's index data into a new array. If
		/// KeepData is false, then the Mesh is _not_ storing indices on the
		/// CPU, and this information will _not_ be available.</summary>
		/// <returns>An array of indices representing the Mesh, or null if
		/// KeepData is false.</returns>
		public uint[] GetInds()
		{
			uint[] result = new uint[NativeAPI.mesh_get_ind_count(_inst)];
			return NativeAPI.mesh_get_inds(_inst, result, result.Length)
				? result
				: null;
		}

		/// <summary>Assigns 16 bit face indices for this Mesh! These take
		/// half the memory of uint indices, and work for any Mesh with 65,536
		/// vertices or fewer. Faces are always triangles, there are only ever
		/// three indices per face.</summary>
		/// <param name="indices">A list of face indices, must be a multiple of
		/// 3. Each index represents a vertex from the array assigned using
		/// SetVerts.</param>
		public void SetInds(ushort[] indices)
		{
			GCHandle pin = GCHandle.Alloc(indices, GCHandleType.Pinned);
			try     { NativeAPI.mesh_set_inds_as(_inst, VertFmt.U16, pin.AddrOfPinnedObject(), indices.Length); }
			finally { pin.Free(); }
		}

		/// <summary>This copies the Mesh's index data into a new array of 16
		/// bit indices. This only works for a Mesh that's storing 16 bit
		/// indices, which is one that was given them, or one StereoKit
		/// generated or loaded with few enough vertices. `GetInds` works for
		/// every Mesh.</summary>
		/// <returns>An array of indices representing the Mesh, or null if
		/// the Mesh isn't storing 16 bit indices, or KeepData is false.
		/// </returns>
		public ushort[] GetInds16()
		{
			ushort[] result = new ushort[NativeAPI.mesh_get_ind_count(_inst)];
			GCHandle pin    = GCHandle.Alloc(result, GCHandleType.Pinned);
			try     { return NativeAPI.mesh_get_inds_as(_inst, VertFmt.U16, pin.AddrOfPinnedObject(), result.Length) ? result : null; }
			finally { pin.Free(); }
		}

		/// <summary>Checks the intersection point of a ray and this Mesh,
		/// using collision data on the CPU. That needs `KeepData` and a float3
		/// position, and without them this always returns false. Triangles
		/// facing away from the ray are skipped.
		/// 
		/// The collision data is built on the first call (an allocation
		/// about the size of the index buffer), and built again on the next
		/// call after the Mesh's vertices or indices change. Skinned Meshes
		/// test against their rest pose. A call that builds collision data
		/// isn't thread-safe, but the rest are fine from any thread.</summary>
		/// <param name="modelSpaceRay">Ray must be in model space, the
		/// intersection point will be in model space too. You can use the
		/// inverse of the mesh's world transform matrix to bring the ray
		/// into model space, see the example in the docs!</param>
		/// <param name="modelSpaceAt">The intersection point and surface
		/// direction of the ray and the mesh, if an intersection occurs.
		/// This is in model space, and must be transformed back into world
		/// space later. Direction is not guaranteed to be normalized,
		/// especially if your own model->world transform contains scale/skew
		/// in it.</param>
		/// <returns>True if an intersection occurs, false otherwise!
		/// </returns>
		public bool Intersect(Ray modelSpaceRay, out Ray modelSpaceAt)
			{ fixed (Ray* p = &modelSpaceAt) return NativeAPI.mesh_ray_intersect(_inst, modelSpaceRay, Cull.Back, p, null); }

		/// <summary>Checks the intersection point of a ray and this Mesh,
		/// using collision data on the CPU. That needs `KeepData` and a float3
		/// position, and without them this always returns false. Triangles
		/// facing away from the ray are skipped.
		/// 
		/// The collision data is built on the first call (an allocation
		/// about the size of the index buffer), and built again on the next
		/// call after the Mesh's vertices or indices change. Skinned Meshes
		/// test against their rest pose. A call that builds collision data
		/// isn't thread-safe, but the rest are fine from any thread.</summary>
		/// <param name="modelSpaceRay">Ray must be in model space, the
		/// intersection point will be in model space too. You can use the
		/// inverse of the mesh's world transform matrix to bring the ray
		/// into model space, see the example in the docs!</param>
		/// <param name="modelSpaceAt">The intersection point and surface
		/// direction of the ray and the mesh, if an intersection occurs.
		/// This is in model space, and must be transformed back into world
		/// space later. Direction is not guaranteed to be normalized,
		/// especially if your own model->world transform contains scale/skew
		/// in it.</param>
		/// <param name="outStartInds">Where the hit triangle starts in the
		/// Mesh's index list, so the triangle is `inds[outStartInds]`
		/// through `inds[outStartInds+2]`. This overload also builds and
		/// uses a BVH, which is much faster on large Meshes.</param>
		/// <returns>True if an intersection occurs, false otherwise!
		/// </returns>
		public bool Intersect(Ray modelSpaceRay, out Ray modelSpaceAt, out uint outStartInds)
			{ fixed (Ray* p = &modelSpaceAt) fixed (uint* i = &outStartInds) return NativeAPI.mesh_ray_intersect_bvh(_inst, modelSpaceRay, Cull.Back, p, i); }

		/// <summary>Checks the intersection point of a ray and this Mesh,
		/// using collision data on the CPU. That needs `KeepData` and a float3
		/// position, and without them this always returns false. Triangles
		/// facing away from the ray are skipped.
		/// 
		/// The collision data is built on the first call (an allocation
		/// about the size of the index buffer), and built again on the next
		/// call after the Mesh's vertices or indices change. Skinned Meshes
		/// test against their rest pose. A call that builds collision data
		/// isn't thread-safe, but the rest are fine from any thread.</summary>
		/// <param name="modelSpaceRay">Ray must be in model space, the
		/// intersection point will be in model space too. You can use the
		/// inverse of the mesh's world transform matrix to bring the ray
		/// into model space, see the example in the docs!</param>
		/// <param name="modelSpaceAt">The intersection point of the ray and
		/// the mesh, if an intersection occurs. This is in model space, and
		/// must be transformed back into world space later.</param>
		/// <returns>True if an intersection occurs, false otherwise!
		/// </returns>
		public bool Intersect(Ray modelSpaceRay, out Vec3 modelSpaceAt)
		{
			Ray  intersection;
			bool result = NativeAPI.mesh_ray_intersect(_inst, modelSpaceRay, Cull.Back, &intersection, null);
			modelSpaceAt = intersection.position;
			return result;
		}
		
		/// <summary>Indicates whether this Mesh has CPU skinning data
		/// attached. A Mesh gains skin data when SetSkin is called, or
		/// when it's loaded from a skinned glTF.</summary>
		public bool HasSkin => NativeAPI.mesh_has_skin(_inst);

		/// <summary>Creates an independent duplicate of this Mesh. The
		/// source Mesh must have `KeepData` set to true, otherwise you get
		/// an empty Mesh and an error in the log.
		/// 
		/// Vertices, indices, bounds, and (if present) skin data are copied,
		/// and the new Mesh has its own GPU buffers. A skinned Mesh copies
		/// its rest pose, not its current deformation.
		///
		/// This is useful when one source mesh is shared across several
		/// animated entities. `UpdateSkin` changes the Mesh's vertex buffer
		/// in place, so each entity needs its own Mesh to deform
		/// independently.</summary>
		/// <returns>A new Mesh that shares no GPU state with this one.
		/// </returns>
		public Mesh Copy()
			=> new Mesh(NativeAPI.mesh_copy(_inst));

		/// <summary>Attaches CPU skinning data to this Mesh. Once skin
		/// data is set, call `UpdateSkin` each frame with the current
		/// bone palette to deform the vertex buffer.
		///
		/// `KeepData` must be true and vertex data must already be set
		/// before calling this, since the deformation runs on the CPU from
		/// a copy of the rest pose vertices. If anything doesn't line up,
		/// this logs an error and does nothing.
		///
		/// The skinning matrix for bone `i` is
		/// `inverse(boneRestingTransforms[i]) * bonePalette[i]` in
		/// StereoKit's Matrix order, so each vertex moves from its rest pose
		/// into bone space, then out to the bone's current transform.
		/// </summary>
		/// <param name="boneIds">Per-vertex bone indices, packed 4 per
		/// vertex (so this array has length VertCount * 4). Each index
		/// references a slot in the bone palette and resting transforms.
		/// </param>
		/// <param name="boneWeights">Per-vertex bone weights, one Vec4
		/// per vertex (length must equal VertCount). The four
		/// components correspond to the four bone ids for that vertex.
		/// These get normalized for you and stored at 8 bit precision, so
		/// they don't need to sum to 1, but each vertex needs at least one
		/// non-zero weight.</param>
		/// <param name="boneRestingTransforms">Bind-pose transform for
		/// each bone, expressed in the mesh's model space. StereoKit
		/// inverts these internally to produce the inverse-bind
		/// matrices used by the skinning math.</param>
		public void SetSkin(ushort[] boneIds, Vec4[] boneWeights, Matrix[] boneRestingTransforms)
			=> NativeAPI.mesh_set_skin(_inst, boneIds, boneIds.Length / 4, boneWeights, boneWeights.Length, boneRestingTransforms, boneRestingTransforms.Length);

		/// <summary>Drives the per-frame CPU deformation for a skinned
		/// Mesh. `SetSkin` must have been called first. This walks every
		/// vertex, blends the bone transforms by weight, recalculates the
		/// Bounds, and re-uploads the deformed vertices to the GPU, so the
		/// cost grows with vertex count.
		///
		/// Because deformation changes this Mesh's vertex buffer in place,
		/// two entities driven by different bone palettes each need their
		/// own Mesh. Use `Copy` on a shared source Mesh to get one.
		/// </summary>
		/// <param name="bonePalette">Each bone's transform for this frame,
		/// in the Mesh's model space (the same space as the resting
		/// transforms given to `SetSkin`). The length must match the bone
		/// count supplied to `SetSkin`.</param>
		public void UpdateSkin(Matrix[] bonePalette)
			=> NativeAPI.mesh_update_skin(_inst, bonePalette, bonePalette.Length);

		/// <summary>Retrieves the vertices associated with a particular
		/// triangle on the Mesh.</summary>
		/// <param name="triangleIndex">Starting index of the triangle, should
		/// be a multiple of 3.</param>
		/// <param name="a">The first vertex of the found triangle</param>
		/// <param name="b">The second vertex of the found triangle</param>
		/// <param name="c">The third vertex of the found triangle</param>
		/// <returns>Returns true if triangle index was valid</returns>
		public bool GetTriangle(uint triangleIndex, out Vertex a, out Vertex b, out Vertex c)
			{ fixed (Vertex* pa = &a) fixed (Vertex* pb = &b) fixed (Vertex* pc = &c) return NativeAPI.mesh_get_triangle(_inst, triangleIndex, pa, pb, pc); }

		/// <inheritdoc cref="Mesh.Draw(Material, Matrix)"/>
		/// <param name="material">A Material to apply to the Mesh.</param>
		/// <param name="transform">A Matrix that will transform the mesh 
		/// from Model Space into the current Hierarchy Space.</param>
		/// <param name="colorLinear">A per-instance linear space color value
		/// to pass into the shader! Normally this gets used like a material
		/// tint. If you're  adventurous and don't need per-instance colors,
		/// this is a great spot to pack in extra per-instance data for the
		/// shader!</param>
		/// <param name="layer">All visuals are rendered using a layer 
		/// bit-flag. By default, every layer except ThirdPerson is rendered,
		/// but this can be useful for filtering out objects for different
		/// rendering purposes! For example: rendering a mesh over the user's
		/// head from a 3rd person perspective, but filtering it out from the
		/// 1st person perspective.</param>
		public void Draw(Material material, Matrix transform, Color colorLinear, RenderLayer layer = RenderLayer.Layer0)
			=> NativeAPI.render_add_mesh(_inst, material._inst, &transform, colorLinear, layer);

		/// <summary>Adds a mesh to the render queue for this frame! If the
		/// Hierarchy has a transform on it, that transform is combined with
		/// the Matrix provided here.</summary>
		/// <param name="material">A Material to apply to the Mesh.</param>
		/// <param name="transform">A Matrix that will transform the mesh 
		/// from Model Space into the current Hierarchy Space.</param>
		public void Draw(Material material, Matrix transform)
			=> NativeAPI.render_add_mesh(_inst, material._inst, &transform, Color.White, RenderLayer.Layer0);

		/// <summary>Loads a single Mesh from a .stl, .ply (ASCII or binary
		/// little-endian), or .svg file. These are formats that hold one
		/// mesh and no materials, so unlike Model there's no scene to
		/// unpack. Anything richer, like .obj or .gltf, needs to come in
		/// through Model.FromFile. Loading
		/// happens asynchronously, so the Mesh returns right away and draws
		/// nothing until it finishes. Check AssetState or OnLoaded if you
		/// need to know when, and note that Bounds stays empty until then.
		/// 
		/// SVG files become flat, vertex colored geometry, see the "Working
		/// with 3D Assets" guide for what's supported and how they're sized.
		/// </summary>
		/// <param name="file">A mesh file, an absolute filename, or a
		/// filename relative to the assets folder.</param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading sooner.
		/// </param>
		/// <returns>A Mesh asset, or null if the file type is unrecognized!
		/// A file that exists but fails to load returns a Mesh in an error
		/// AssetState instead.</returns>
		public static Mesh FromFile(string file, int loadPriority = 10)
		{
			IntPtr inst = NativeAPI.mesh_create_file(file, loadPriority);
			return inst == IntPtr.Zero ? null : new Mesh(inst);
		}

		/// <summary>Loads a single Mesh from the contents of a .stl, .ply
		/// (ASCII or binary little-endian), or .svg file already in memory.
		/// This loads asynchronously, just like `Mesh.FromFile`.</summary>
		/// <param name="uniqueId">The Mesh's asset Id. Loading with an Id
		/// that's already in use returns that existing Mesh instead, so each
		/// different mesh needs its own Id, like "logo_02.svg". .ply data is
		/// recognized from its contents, other formats need their extension
		/// at the end of the Id.</param>
		/// <param name="data">The contents of the mesh file.</param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading sooner.
		/// </param>
		/// <returns>A Mesh asset, or null if the file type is unrecognized!
		/// Data that fails to load returns a Mesh in an error AssetState
		/// instead.</returns>
		public static Mesh FromMemory(string uniqueId, in byte[] data, int loadPriority = 10)
		{
			IntPtr inst = NativeAPI.mesh_create_mem(uniqueId, data, (UIntPtr)data.Length, loadPriority);
			return inst == IntPtr.Zero ? null : new Mesh(inst);
		}

		/// <summary>Generates a plane on the XZ axis facing up that is
		/// optionally subdivided, pre-sized to the given dimensions. UV
		/// coordinates start at 0,0 at the -X,-Z corner, and go to 1,1 at the
		/// +X,+Z corner!
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene. You may
		/// also be interested in using the pre-generated `Mesh.Quad` asset
		/// if it already meets your needs.</summary>
		/// <param name="dimensions">How large is this plane on the XZ axis,
		/// in meters?</param>
		/// <param name="subdivisions">Use this to add extra slices of 
		/// vertices across the plane. This can be useful for some types of
		/// vertex-based effects!</param>
		/// <param name="doubleSided">Should both sides of the plane be 
		/// rendered?</param>
		/// <returns>A plane mesh, pre-sized to the given dimensions.</returns>
		public static Mesh GeneratePlane(Vec2 dimensions, int subdivisions = 0, bool doubleSided = false)
			=> new Mesh(NativeAPI.mesh_gen_plane(dimensions, Vec3.Up, Vec3.Forward, subdivisions, doubleSided));

		/// <summary>Generates a plane with an arbitrary orientation that is
		/// optionally subdivided, pre-sized to the given dimensions. UV 
		/// coordinates start at the top left indicated with 
		/// 'planeTopDirection'.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene. You may
		/// also be interested in using the pre-generated `Mesh.Quad` asset
		/// if it already meets your needs.</summary>
		/// <param name="dimensions">How large is this plane, in meters? X
		/// is the width across the plane, and Y is the height along
		/// planeTopDirection.</param>
		/// <param name="planeNormal">What is the normal of the surface this
		/// plane is generated on?</param>
		/// <param name="planeTopDirection">A normal defines the plane, but 
		/// this is technically a rectangle on the 
		/// plane. So which direction is up? It's important for UVs, but 
		/// doesn't need to be exact. This function takes the planeNormal as
		/// law, and uses this vector to find the right and up vectors via
		/// cross-products.</param>
		/// <param name="subdivisions">Use this to add extra slices of 
		/// vertices across the plane. This can be useful for some types of
		/// vertex-based effects!</param>
		/// <param name="doubleSided">Should both sides of the plane be 
		/// rendered?</param>
		/// <returns>A plane mesh, pre-sized to the given dimensions.</returns>
		public static Mesh GeneratePlane(Vec2 dimensions, Vec3 planeNormal, Vec3 planeTopDirection, int subdivisions = 0, bool doubleSided = false)
			=> new Mesh(NativeAPI.mesh_gen_plane(dimensions, planeNormal, planeTopDirection, subdivisions, doubleSided));

		/// <summary>Generates a circle on the XZ axis facing up that is 
		/// pre-sized to the given diameter. UV coordinates correspond to a unit 
		/// circle centered at 0.5, 0.5! That is, the right-most point on the 
		/// circle has UV coordinates 1, 0.5 and the top-most point has UV 
		/// coordinates 0.5, 1.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene.</summary>
		/// <param name="diameter">The diameter of the circle in meters, or 
		/// 2*radius. This is the full length from one side to the other.
		/// </param>
		/// <param name="spokes">How many vertices compose the circumference of 
		/// the circle? Clamps to a minimum of 3. More is smoother, but less 
		/// performant.</param>
		/// <param name="doubleSided">Should both sides of the circle be 
		/// rendered?</param>
		/// <returns>A circle mesh, pre-sized to the given dimensions.</returns>
		public static Mesh GenerateCircle(float diameter, int spokes = 16, bool doubleSided = false)
			=> new Mesh(NativeAPI.mesh_gen_circle(diameter, Vec3.Up, Vec3.Forward, spokes, doubleSided));

		/// <summary>Generates a circle with an arbitrary orientation that is
		/// pre-sized to the given diameter. UV coordinates start at the top 
		/// left indicated with 'planeTopDirection' and correspond to a unit 
		/// circle centered at 0.5, 0.5.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene.</summary>
		/// <param name="diameter">The diameter of the circle in meters, or 
		/// 2*radius. This is the full length from one side to the other.
		/// </param>
		/// <param name="planeNormal">What is the normal of the surface this
		/// circle is generated on?</param>
		/// <param name="planeTopDirection">A normal defines the plane, but 
		/// this is technically a rectangle on the 
		/// plane. So which direction is up? It's important for UVs, but 
		/// doesn't need to be exact. This function takes the planeNormal as
		/// law, and uses this vector to find the right and up vectors via
		/// cross-products.</param>
		/// <param name="spokes">How many vertices compose the circumference of 
		/// the circle? Clamps to a minimum of 3. More is smoother, but less 
		/// performant.</param>
		/// <param name="doubleSided">Should both sides of the circle be 
		/// rendered?</param>
		/// <returns>A circle mesh, pre-sized to the given dimensions.</returns>
		public static Mesh GenerateCircle(float diameter, Vec3 planeNormal, Vec3 planeTopDirection, int spokes = 16, bool doubleSided = false)
			=> new Mesh(NativeAPI.mesh_gen_circle(diameter, planeNormal, planeTopDirection, spokes, doubleSided));

		/// <summary>Generates a flat-shaded cube mesh, pre-sized to the
		/// given dimensions. UV coordinates are projected flat on each face,
		/// 0,0 -> 1,1.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene. You may
		/// also be interested in using the pre-generated `Mesh.Cube` asset
		/// if it already meets your needs.</summary>
		/// <param name="dimensions">How large is this cube on each axis, in 
		/// meters?</param>
		/// <param name="subdivisions">Use this to add extra slices of
		/// vertices across the cube's 
		/// faces. This can be useful for some types of vertex-based effects
		/// !</param>
		/// <returns>A flat-shaded cube mesh, pre-sized to the given 
		/// dimensions.</returns>
		public static Mesh GenerateCube(Vec3 dimensions, int subdivisions = 0)
			=> new Mesh(NativeAPI.mesh_gen_cube(dimensions, subdivisions));

		/// <summary>Generates a cube mesh with rounded corners, pre-sized to
		/// the given dimensions. UV coordinates are 0,0 -> 1,1 on each face,
		/// meeting at the middle of the rounded corners.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene.</summary>
		/// <param name="dimensions">How large is this cube on each axis, in
		/// meters?</param>
		/// <param name="edgeRadius">Radius of the corner rounding, in
		/// meters.</param>
		/// <param name="subdivisions">How many subdivisions should be used
		/// for creating the corners? 
		/// A larger value results in smoother corners, but can decrease
		/// performance.</param>
		/// <returns>A cube mesh with rounded corners, pre-sized to the given
		/// dimensions.</returns>
		public static Mesh GenerateRoundedCube(Vec3 dimensions, float edgeRadius, int subdivisions = 4)
			=> new Mesh(NativeAPI.mesh_gen_rounded_cube(dimensions, edgeRadius, subdivisions));

		/// <summary>Generates a sphere mesh, pre-sized to the given
		/// diameter, created by sphereifying a subdivided cube! UV
		/// coordinates are taken from the initial unspherified cube.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene. You may
		/// also be interested in using the pre-generated `Mesh.Sphere` asset
		/// if it already meets your needs.
		/// </summary>
		/// <param name="diameter">The diameter of the sphere in meters, or 
		/// 2*radius. This is the full length from one side to the other.
		/// </param>
		/// <param name="subdivisions">How many times should the initial cube
		/// be subdivided?</param>
		/// <returns>A sphere mesh, pre-sized to the given diameter, created
		/// by sphereifying a subdivided cube! UV coordinates are taken from
		/// the initial unspherified cube.</returns>
		public static Mesh GenerateSphere(float diameter, int subdivisions = 4)
			=> new Mesh(NativeAPI.mesh_gen_sphere(diameter, subdivisions));

		/// <summary>Generates a cylinder mesh, pre-sized to the given 
		/// diameter and depth, UV coordinates are from a flattened top view
		/// right now. Additional development is needed for making better UVs
		/// for the edges.
		/// 
		/// NOTE: This generates a completely new Mesh asset on the GPU, and
		/// is best done during 'initialization' of your app/scene.</summary>
		/// <param name="diameter">Diameter of the circular part of the
		/// cylinder in meters. Diameter is 2*radius.</param>
		/// <param name="depth">How tall is this cylinder, in meters?</param>
		/// <param name="direction">What direction do the circular surfaces 
		/// face? This is the surface normal for the top, it does not need to
		/// be normalized.</param>
		/// <param name="subdivisions">How many vertices compose the edges of
		/// the cylinder? More is smoother, but less performant.</param>
		/// <returns>Returns a cylinder mesh, pre-sized to the given diameter
		/// and depth, UV coordinates are from a flattened top view right 
		/// now.</returns>
		public static Mesh GenerateCylinder(float diameter, float depth, Vec3 direction, int subdivisions = 16)
			=> new Mesh(NativeAPI.mesh_gen_cylinder(diameter, depth, direction, subdivisions));

		/// <summary>Finds the Mesh with the matching id, and returns a 
		/// reference to it. If no Mesh is found, it returns null.</summary>
		/// <param name="meshId">Id of the Mesh we're looking for.</param>
		/// <returns>A Mesh with a matching id, or null if none is found.
		/// </returns>
		public static Mesh Find(string meshId)
		{
			IntPtr mesh = NativeAPI.mesh_find(meshId);
			return mesh == IntPtr.Zero ? null : new Mesh(mesh);
		}

		/// <inheritdoc cref="Default.MeshSphere" />
		public static Mesh Sphere => Default.MeshSphere;
		/// <inheritdoc cref="Default.MeshCube" />
		public static Mesh Cube => Default.MeshCube;
		/// <inheritdoc cref="Default.MeshQuad" />
		public static Mesh Quad => Default.MeshQuad;
	}
}
