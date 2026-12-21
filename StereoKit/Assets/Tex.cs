using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>This is the texture asset class! This encapsulates 2D images,
	/// texture arrays, cubemaps, and rendertargets! It can load jpg, png,
	/// tga, bmp, psd, gif (first frame only), hdr, pic, qoi, and ktx2 files,
	/// and you can also create textures procedurally.
	///
	/// Loading from a file or from memory gives you a Tex right away, and
	/// that Tex is never null, even if the file is missing or broken! The
	/// image loads in the background, so check `AssetState` or use
	/// `OnLoaded` to find out how it went. A failed load reads as
	/// `AssetState.Error`, `ErrorNotFound`, or `ErrorUnsupported`, and draws
	/// with StereoKit's error texture.</summary>
	public unsafe class Tex : IAsset
	{
		#region Fields and Properties

		internal IntPtr                    _inst;
		private  List<Assets.CallbackData> _callbacks;

		// What SetColors did before it took flags, kept by the overloads without them
		const TexData Immediate = TexData.Blocking | TexData.CompressNone;
		const string  ImmediateNote = " Add TexData.Blocking | TexData.CompressNone for this overload's immediate, uncompressed upload.";

		/// <summary>Gets or sets the unique identifier of this asset resource!
		/// This can be helpful for debugging, managing your assets, or finding
		/// them later on!</summary>
		public string Id
		{
			get => Marshal.PtrToStringUTF8(NativeAPI.tex_get_id(_inst));
			set => NativeAPI.tex_set_id(_inst, value);
		}

		/// <summary> The width of the texture, in pixels. This will be a
		/// blocking call if AssetState is less than LoadedMeta. </summary>
		public int Width => NativeAPI.tex_get_width(_inst);
		/// <summary> The height of the texture, in pixels. This will be a
		/// blocking call if AssetState is less than LoadedMeta. </summary>
		public int Height => NativeAPI.tex_get_height(_inst);
		/// <summary> The depth of the texture, in pixels. Only meaningful
		/// for 3D (volume) textures created with TexType.Volume, for 2D,
		/// array, and cubemap textures this is 1. This will be a blocking
		/// call if AssetState is less than LoadedMeta. </summary>
		public int Depth => NativeAPI.tex_get_depth(_inst);
		/// <summary>The number of layers in this texture: 6 for a cubemap,
		/// the layer count for a texture array, and 1 otherwise. This will
		/// be a blocking call if AssetState is less than LoadedMeta.</summary>
		public int ArrayCount => NativeAPI.tex_get_array_count(_inst);
		/// <summary>The type flags this texture has, like whether it's a
		/// cubemap, has mips, or is a rendertarget. This will be a blocking
		/// call if AssetState is less than LoadedMeta.</summary>
		public TexType Type => NativeAPI.tex_get_type(_inst);
		/// <summary>The number of mip-map levels this texture has. This will
		/// be 1 if the texture doesn't have mip mapping enabled. This will be
		/// a blocking call if AssetState is less than LoadedMeta.</summary>
		public int Mips => NativeAPI.tex_get_mips(_inst);
		/// <summary> The format the texture's data has on the GPU. For a
		/// compressed texture, this is the compressed format, so it often
		/// differs from the format you loaded or created it with, see
		/// InputFormat for that. This will be a blocking call if AssetState
		/// is less than LoadedMeta.</summary>
		public TexFormat Format => NativeAPI.tex_get_format(_inst);
		/// <summary>The format SetColors and SetSize assume data comes in
		/// when the call doesn't say. This is the format the texture was
		/// created with, or the plain color format of a loaded file, and
		/// often differs from Format once a texture is compressed. None means
		/// data always needs an explicit format. This will be a blocking call
		/// if AssetState is less than LoadedMeta.</summary>
		public TexFormat InputFormat => NativeAPI.tex_get_input_format(_inst);

		/// <summary> Textures are loaded asyncronously, so this tells you the
		/// current state of this texture! This also can tell if an error
		/// occured, and what type of error it may have been. New data set on
		/// a loaded texture reads as LoadedMeta until it lands. In the
		/// meantime its metadata, like Format, already describes the new
		/// data, while the previous pixels are still what draws. </summary>
		public AssetState AssetState => NativeAPI.tex_asset_state(_inst);

		/// <summary> This will override the default fallback texutre that gets
		/// used before the Tex has finished loading. This is useful for
		/// textures with a specific purpose where the normal fallback texture
		/// would appear strange, such as a metal/rough map. </summary>
		public Tex FallbackOverride { set { NativeAPI.tex_set_fallback(_inst, value._inst); } }

		/// <summary>This event fires on the main thread, at the end of the
		/// frame the Tex finishes loading in, or right away if it's already
		/// loaded. It doesn't fire for a Tex that fails to load, check
		/// `AssetState` for that.</summary>
		public event Action<Tex> OnLoaded {
			add {
				if (_callbacks == null) _callbacks = new List<Assets.CallbackData>();

				AssetOnLoadCallback callback = (a, _) => { NativeAPI.tex_addref(a); value(new Tex(a)); };
				_callbacks.Add(new Assets.CallbackData { action = value, callback = callback });

				NativeAPI.tex_on_load(_inst, callback, IntPtr.Zero);
			}
			remove {
				if (_callbacks == null) throw new NullReferenceException();

				int i = _callbacks.FindIndex(d => (Action<Tex>)d.action == value);
				if (i<0) throw new KeyNotFoundException();

				NativeAPI.tex_on_load_remove(_inst, _callbacks[i].callback);
				_callbacks.RemoveAt(i);
			}
		}

		/// <summary>When looking at a UV texture coordinate on this texture,
		/// how do we handle values larger than 1, or less than zero? Do we
		/// Wrap to the other side? Clamp it between 0-1, or just keep
		/// Mirroring back and forth? Wrap is the default.</summary>
		public TexAddress AddressMode {
			get => NativeAPI.tex_get_address(_inst);
			set => NativeAPI.tex_set_address(_inst, value); }

		/// <summary>When sampling a texture that's stretched, or shrunk
		/// beyond its screen size, how do we handle figuring out which color
		/// to grab from the texture? Default is Linear.</summary>
		public TexSample SampleMode {
			get => NativeAPI.tex_get_sample(_inst);
			set => NativeAPI.tex_set_sample(_inst, value); }

		/// <summary>When sampling from a texture with comparison enabled, the
		/// sampler compares the sampled texel value against a reference value
		/// and returns a 0 or 1 based on the result. This is primarily useful
		/// for shadow mapping techniques, where a depth texture is sampled to
		/// determine if a surface is in shadow.</summary>
		public TexSampleComp SampleComp {
			get => NativeAPI.tex_get_sample_comp(_inst);
			set => NativeAPI.tex_set_sample_comp(_inst, value);
		}

		/// <summary>When SampleMode is set to Anisotropic, this is the number
		/// of samples the GPU takes to figure out the correct color. Default
		/// is 4, and 16 is pretty high.</summary>
		public int Anisoptropy {
			get => NativeAPI.tex_get_anisotropy(_inst);
			set => NativeAPI.tex_set_anisotropy(_inst, value); }

		/// <summary>ONLY valid for cubemap textures! This is a spherical
		/// harmonics representation of the cubemap for use with StereoKit's
		/// lighting. The first read calculates it, blocking for the result,
		/// and caches it. After new pixel content is uploaded, reads keep
		/// answering with the previous lighting while a fresh calculation
		/// runs in the background, swapping in once it's ready. Cubemaps
		/// over 32px per face need a mip chain to answer accurately, so a
		/// raw mip-less skybox will warn and return zeroes. Generate a
		/// reflection from it with `GenCubemapReflection` and query that
		/// instead, since it already carries the environment's lighting.
		///
		/// If you already know the lighting, from generating the cubemap
		/// yourself for example, assigning it here skips the calculation
		/// entirely. Assigning waits on a still-loading cubemap first, so
		/// the value sticks to its final content. Uploading new pixels
		/// afterwards replaces it with a calculated one, so assign after
		/// the content, not before.</summary>
		public SphericalHarmonics CubemapLighting {
			get => NativeAPI.tex_get_cubemap_lighting(_inst);
			set => NativeAPI.tex_set_cubemap_lighting(_inst, &value); }

		/// <summary>This allows you to attach or retreive a z/depth buffer
		/// from a rendertarget texture. This texture _must_ be a rendertarget
		/// to set this, and the zbuffer texture _must_ be a depth format (or
		/// null). For no-rendertarget textures, this will always be null.
		/// </summary>
		public Tex ZBuffer {
			get {
				IntPtr result = NativeAPI.tex_get_zbuffer(_inst);
				return result == IntPtr.Zero
					? null
					: new Tex(result);
			}
			set => NativeAPI.tex_set_zbuffer(_inst, value._inst == IntPtr.Zero ? IntPtr.Zero : value._inst);
		}
		#endregion

		#region Constructors

		/// <summary>Sets up an empty texture container! Fill it with data 
		/// using SetColors next! Creates a default unique asset Id.</summary>
		/// <param name="textureType">What type of texture is it? Just a 2D 
		/// Image? A Cubemap? Should it have mip-maps?</param>
		/// <param name="textureFormat">The InputFormat, which SetColors
		/// assumes for data that doesn't carry a format of its own, like
		/// byte arrays or pointers. Typed data like Color32 arrays doesn't
		/// need this to match, unless the texture is Dynamic.</param>
		public Tex(TexType textureType = TexType.Image, TexFormat textureFormat = TexFormat.Rgba32)
		{
			_inst = NativeAPI.tex_create(textureType, textureFormat);
		}
		/// <summary>Loads an image file into a texture, same as
		/// Tex.FromFile. Files share the asset cache, so the same file loaded
		/// twice is the same texture, and the first load's flags win.
		/// </summary>
		/// <param name="file">An absolute filename, or a filename relative
		/// to the assets folder. See `Tex` for the supported formats. This
		/// is also the Tex's id.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		public Tex(string file, TexData flags = TexData.Srgb, int priority = 10)
			: this(NativeAPI.tex_create_file(file, flags, priority)) { }
		/// <summary>Creates a texture from a color array, same as the
		/// Tex.FromColors overload with flags. This is asynchronous and
		/// compressed unless the flags say otherwise.</summary>
		/// <param name="colors">An array of 32 bit colors, should be a
		/// length of `width*height`.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. See TexData.</param>
		public Tex(Color32[] colors, int width, int height, TexData flags = TexData.Srgb)
			: this(CheckSize(colors, width, height, 1, 1, TexFormat.Rgba32)
				? NativeAPI.tex_create_color32(colors, width, height, flags)
				: NativeAPI.tex_create(TexType.Image, TexFormat.Rgba32)) { }
		/// <summary>Creates a texture from a full precision color array, same
		/// as the Tex.FromColors overload with flags. Colors over 1 are kept,
		/// and this is asynchronous and compressed unless the flags say
		/// otherwise.</summary>
		/// <param name="colors">An array of 128 bit colors, should be a
		/// length of `width*height`.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. With TexData.Srgb, colors are gamma space. See
		/// TexData.</param>
		public Tex(Color[] colors, int width, int height, TexData flags = TexData.Srgb)
			: this(CheckSize(colors, width, height, 1, 1, TexFormat.Rgba128)
				? NativeAPI.tex_create_color128(colors, width, height, flags)
				: NativeAPI.tex_create(TexType.Image, TexFormat.Rgba128)) { }
		/// <summary>Creates a texture from raw pixel bytes in any format, same
		/// as Tex.FromColors with a format. This is asynchronous and
		/// compressed unless the flags say otherwise.</summary>
		/// <param name="data">Tightly packed pixels in `format`, `width*height`
		/// pixels long. This is NOT an image file, see Tex.FromMemory for
		/// those.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="format">The format of `data`, which also becomes the
		/// InputFormat.</param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="type">The texture's type, TexType.Image generates
		/// mips.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public Tex(byte[] data, int width, int height, TexFormat format, TexData flags = TexData.Srgb, TexType type = TexType.Image, int priority = 10)
			: this(type, format) => SetColors(width, height, data, format, flags, priority);
		/// <summary>Creates a texture from a pointer to raw pixels in any
		/// format, same as Tex.FromColors with a format. The data is copied
		/// before an asynchronous call returns. This is asynchronous and
		/// compressed unless the flags say otherwise.</summary>
		/// <param name="data">A pointer to tightly packed pixels in `format`,
		/// `width*height` pixels long.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="format">The format of `data`, which also becomes the
		/// InputFormat.</param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="type">The texture's type, TexType.Image generates
		/// mips.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public Tex(IntPtr data, int width, int height, TexFormat format, TexData flags = TexData.Srgb, TexType type = TexType.Image, int priority = 10)
			: this(type, format) => SetColors(width, height, data, format, flags, priority);
		internal Tex(IntPtr tex)
		{
			_inst = tex;
			if (_inst == IntPtr.Zero)
				Log.Err("Received an empty texture!");
		}
		/// <summary>Release reference to the StereoKit asset.</summary>
		~Tex()
		{
			if (_inst != IntPtr.Zero)
			{
				if (_callbacks != null)
				{
					foreach (var c in _callbacks)
					{
						NativeAPI.tex_on_load_remove(_inst, c.callback);
					}
					_callbacks = null;
				}
				NativeAPI.assets_releaseref_threadsafe(_inst);
			}
		}

		#endregion

		#region Methods
		
		/// <summary>Copy the current texture into a new texture, with the
		/// option to convert it to a different format or type! This is a GPU
		/// blit operation, so the source texture does not need to be readable
		/// from the CPU. If the source texture doesn't have mip-maps but the
		/// destination type does, they'll be generated for you!</summary>
		/// <param name="textureType">What type of texture should the new
		/// texture be? Image types with mip-maps will have mips generated for
		/// them if the source doesn't have them.</param>
		/// <param name="textureFormat">What format should the new texture
		/// be in? If None is specified, the new texture will use the same
		/// format as the source.</param>
		/// <returns>A new texture copied from this one, or null if the copy
		/// failed.</returns>
		public Tex Copy(TexType textureType = TexType.Image, TexFormat textureFormat = TexFormat.None)
			=> Copy(textureType, textureFormat, TexData.CompressNone);
		/// <summary>This will copy the texture's pixels into a texture,
		/// optionally compressing it on the way. This is a GPU operation, so
		/// the source does not need to be readable from the CPU, and it's
		/// finished when this returns. If the source doesn't have mip-maps
		/// but the destination type does, they're generated before any
		/// compression. Copying a rendertarget into a compressed image is a
		/// good way to keep rendered or generated content cheap to draw.
		/// </summary>
		/// <param name="textureType">What type of texture should the copy
		/// be? Image types with mip-maps will have mips generated for them if
		/// the source doesn't have them.</param>
		/// <param name="textureFormat">The copy's format. None picks one from
		/// the flags, which means the default compression unless the flags
		/// say otherwise. A block compressed format is used exactly as
		/// given.</param>
		/// <param name="flags">Compression and content flags for picking the
		/// format. A copy always finishes before returning, and its color
		/// space comes from the source, so Blocking and Srgb don't apply.
		/// </param>
		/// <param name="into">An existing texture to copy into, instead of
		/// creating a new one. It takes on the copy's type, format, and size,
		/// and anything using it sees the new content.</param>
		/// <returns>The texture that was copied into, or null if the copy
		/// failed.</returns>
		public Tex Copy(TexType textureType, TexFormat textureFormat, TexData flags, Tex into = null)
		{
			IntPtr result = NativeAPI.tex_copy(_inst, textureType, textureFormat, flags, into == null ? IntPtr.Zero : into._inst);
			return result == IntPtr.Zero
				? null
				: new Tex(result);
		}

		/// <summary>Set the texture's pixels using a pointer to a chunk of
		/// memory! This is great if you're pulling in some color data from
		/// native code, and don't want to pay the cost of trying to marshal
		/// that data around.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="data">A pointer to a chunk of memory containing color
		/// data in the texture's InputFormat! Should be
		/// width*height*size_of_format bytes large. To pass data in another
		/// format, use the overload with a data format.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, data, TexFormat.Rgba32)." + ImmediateNote)]
		public void SetColors(int width, int height, IntPtr data)
			=> NativeAPI.tex_set_colors(_inst, width, height, data, Immediate, TexFormat.None, 10);
		/// <summary>Set the contents of a 3D (volume) texture from a
		/// contiguous block of memory. The texture must be created with
		/// TexType.Volume. Pass IntPtr.Zero to allocate an empty volume
		/// (e.g. for use as a compute UAV). Data is slice-major, so all of
		/// slice 0, then slice 1, etc., each slice being width*height
		/// pixels of the texture's format.</summary>
		/// <param name="width">Width in pixels.</param>
		/// <param name="height">Height in pixels.</param>
		/// <param name="depth">Depth in pixels (number of slices).</param>
		/// <param name="data">A pointer to width*height*depth pixels of
		/// the texture's format, or IntPtr.Zero to allocate an empty
		/// volume.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, depth, data, TexFormat.R8)." + ImmediateNote)]
		public void SetColors(int width, int height, int depth, IntPtr data)
			=> NativeAPI.tex_set_colors_3d(_inst, width, height, depth, data, Immediate, TexFormat.None, 10);
		/// <summary>Set the contents of a 3D (volume) texture from a byte
		/// array. The texture must be created with TexType.Volume and a
		/// single-channel format such as R8. Data is slice-major, so all
		/// of slice 0, then slice 1, etc., each slice being width*height
		/// bytes.</summary>
		/// <param name="width">Width in pixels.</param>
		/// <param name="height">Height in pixels.</param>
		/// <param name="depth">Depth in pixels (number of slices).</param>
		/// <param name="data">An array of width*height*depth bytes.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, depth, data, TexFormat.R8)." + ImmediateNote)]
		public void SetColors(int width, int height, int depth, in byte[] data)
			=> SetColors(width, height, depth, data, TexFormat.None, Immediate);
		/// <summary>Set the texture's pixels using a color array! This
		/// uploads as Rgba32, or Rgba32Linear when that's the InputFormat,
		/// and the texture takes on that format. You can call this as many
		/// times as you'd like, even with different widths and heights. Create
		/// it with TexType.Dynamic if you update it often, though Dynamic
		/// textures only take data in their own format. This blocks, and
		/// isn't compressed. Calling this function can also result in
		/// building mip-maps, which has a non-zero cost, so use
		/// TexType.ImageNomips when creating the Tex to avoid this.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="data">An array of 32 bit colors, should be a length
		/// of `width*height`.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, data, TexFormat.Rgba32)." + ImmediateNote)]
		public void SetColors(int width, int height, in Color32[] data)
			=> SetColors(width, height, data, Implied(TexFormat.Rgba32, TexFormat.Rgba32Linear), Immediate);
		/// <summary>Set the texture's pixels using a full precision color
		/// array! This uploads as Rgba128, and the texture takes on that
		/// format. Colors are linear, and values over 1 are kept. You can
		/// call this as many times as you'd like, even with different widths
		/// and heights. Create it with TexType.Dynamic if you update it often,
		/// though Dynamic textures only take data in their own format. This
		/// blocks, and isn't compressed. Calling this function can also
		/// result in building mip-maps, which has a non-zero cost, so use
		/// TexType.ImageNomips when creating the Tex to avoid this.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="data">An array of 128 bit colors, should be a length
		/// of `width*height`.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, data, TexFormat.Rgba128)." + ImmediateNote)]
		public void SetColors(int width, int height, in Color[] data)
			=> SetColors(width, height, data, TexFormat.Rgba128, Immediate);
		/// <summary>Set the texture's pixels using a byte array! Bytes don't
		/// say what format they are, so they're read as the texture's
		/// InputFormat, such as R8. To pass bytes in another format, use
		/// the overload with a data format. You can call this as many times
		/// as you'd like, even with different widths and heights. Create it
		/// with TexType.Dynamic if you update it often. This blocks, and isn't
		/// compressed. Calling this function can also result in building
		/// mip-maps, which has a non-zero cost, so use TexType.ImageNomips when
		/// creating the Tex to avoid this.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="data">Pixels in the InputFormat, `width*height`
		/// pixels long.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, data, TexFormat.R8)." + ImmediateNote)]
		public void SetColors(int width, int height, in byte[] data)
			=> SetColors(width, height, data, TexFormat.None, Immediate);
		/// <summary>Set the texture's pixels using a 16 bit array! This
		/// uploads as R16, or Rgba64 when that's the InputFormat, and the
		/// texture takes on that format. You can call this as many times as
		/// you'd like, even with different widths and heights. Create it with
		/// TexType.Dynamic if you update it often, though Dynamic textures
		/// only take data in their own format. This blocks, and isn't
		/// compressed. Calling this function can also result in building
		/// mip-maps, which has a non-zero cost, so use TexType.ImageNomips when
		/// creating the Tex to avoid this.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="data">An array of 16 bit values, one per pixel for
		/// R16, or four for Rgba64.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, data, TexFormat.R16)." + ImmediateNote)]
		public void SetColors(int width, int height, in ushort[] data)
			=> SetColors(width, height, data, Implied(TexFormat.R16, TexFormat.Rgba64), Immediate);
		/// <summary>Set the texture's pixels using a float array! This
		/// uploads as R32, or Rgba128 when that's the InputFormat, and the
		/// texture takes on that format. You can call this as many times as
		/// you'd like, even with different widths and heights. Create it with
		/// TexType.Dynamic if you update it often, though Dynamic textures
		/// only take data in their own format. This blocks, and isn't
		/// compressed. Calling this function can also result in building
		/// mip-maps, which has a non-zero cost, so use TexType.ImageNomips when
		/// creating the Tex to avoid this.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="data">An array of 32 bit values, one per pixel for
		/// R32, or four for Rgba128.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, data, TexFormat.R32)." + ImmediateNote)]
		public void SetColors(int width, int height, in float[] data)
			=> SetColors(width, height, data, Implied(TexFormat.R32, TexFormat.Rgba128), Immediate);
		/// <summary>Set the texture's pixels for a multi-layer and/or
		/// mip-mapped texture, using an array of pointers. Each pointer in
		/// `arrayData` represents one layer (face for cubemaps, slice for array
		/// textures), and points to a tightly packed block containing all mip
		/// levels for that layer in the order `[mip0][mip1][mip2]...`. The
		/// memory layout per mip should match the texture's format. This is the
		/// raw pointer variant for advanced use cases like uploading
		/// pre-decoded image data from native code.</summary>
		/// <param name="width">Width in pixels of mip 0. Powers of two are
		/// generally best!</param>
		/// <param name="height">Height in pixels of mip 0. Powers of two are
		/// generally best!</param>
		/// <param name="arrayData">An array of `arrayCount` pointers, one per
		/// layer. Each layer points to packed mip data
		/// `[mip0][mip1][mip2]...`.</param>
		/// <param name="mipCount">The number of mip levels packed into each
		/// layer's data. Use 1 if no mip data is provided beyond the base.
		/// </param>
		/// <param name="multisample">Multisample count, only relevant for
		/// rendertarget textures.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, arrayData, mipCount, TexFormat.Rgba32)." + ImmediateNote)]
		public void SetColors(int width, int height, IntPtr[] arrayData, int mipCount, int multisample = 1)
			=> NativeAPI.tex_set_color_arr_mips(_inst, width, height, arrayData, arrayData.Length, mipCount, multisample, Immediate, TexFormat.None, 10);
		/// <summary>Set the texture's pixels for a multi-layer and/or
		/// mip-mapped texture using a jagged color array. Each entry in
		/// `arrayData` is one layer (face for cubemaps, slice for array
		/// textures), packed as `[mip0][mip1][mip2]...`. This uploads as
		/// Rgba32, or Rgba32Linear when that's the InputFormat.</summary>
		/// <param name="width">Width in pixels of mip 0. Powers of two are
		/// generally best!</param>
		/// <param name="height">Height in pixels of mip 0. Powers of two are
		/// generally best!</param>
		/// <param name="arrayData">A jagged array where each `arrayData[layer]`
		/// contains all mip levels for that layer, packed as
		/// `[mip0][mip1][mip2]...` with mip 0 sized `width*height`, mip 1
		/// sized `(width/2)*(height/2)`, and so on.</param>
		/// <param name="mipCount">The number of mip levels packed into each
		/// layer's data. Use 1 if no mip data is provided beyond the base.
		/// </param>
		/// <param name="multisample">Multisample count, only relevant for
		/// rendertarget textures.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, arrayData, mipCount, TexFormat.Rgba32)." + ImmediateNote)]
		public void SetColors(int width, int height, in Color32[][] arrayData, int mipCount, int multisample = 1)
			=> SetColorsPinned(width, height, arrayData, mipCount, multisample, Immediate, Implied(TexFormat.Rgba32, TexFormat.Rgba32Linear), 10);
		/// <summary>Set the texture's pixels for a multi-layer and/or
		/// mip-mapped texture using a jagged byte array. Each entry in
		/// `arrayData` is one layer (face for cubemaps, slice for array
		/// textures), packed as `[mip0][mip1][mip2]...`. The bytes are read as
		/// the texture's InputFormat.</summary>
		/// <param name="width">Width in pixels of mip 0. Powers of two are
		/// generally best!</param>
		/// <param name="height">Height in pixels of mip 0. Powers of two are
		/// generally best!</param>
		/// <param name="arrayData">A jagged array where each `arrayData[layer]`
		/// contains all mip levels for that layer as bytes, packed as
		/// `[mip0][mip1][mip2]...`.</param>
		/// <param name="mipCount">The number of mip levels packed into each
		/// layer's data. Use 1 if no mip data is provided beyond the base.
		/// </param>
		/// <param name="multisample">Multisample count, only relevant for
		/// rendertarget textures.</param>
		[Obsolete("Pass the data's format, like SetColors(width, height, arrayData, mipCount, TexFormat.R8)." + ImmediateNote)]
		public void SetColors(int width, int height, in byte[][] arrayData, int mipCount, int multisample = 1)
			=> SetColorsPinned(width, height, arrayData, mipCount, multisample, Immediate, TexFormat.None, 10);

		// Typed data carries its own format, with one variant the texture can opt into
		TexFormat Implied(TexFormat usual, TexFormat variant)
			=> InputFormat == variant ? variant : usual;

		// None means native reads the data as the InputFormat.
		TexFormat OrInput(TexFormat dataFormat)
			=> dataFormat != TexFormat.None ? dataFormat : InputFormat;

		// Native reads the full image size, so a short array would over-read.
		static bool CheckSize<T>(T[] data, int width, int height, int depth, int mipCount, TexFormat format) where T : unmanaged
		{
			if (format == TexFormat.None) return true;
			ulong needed = 0;
			for (int m = 0; m < mipCount; m++)
				needed += (ulong)NativeAPI.tex_format_size(format, Math.Max(1, width >> m), Math.Max(1, height >> m));
			if ((ulong)data.LongLength * (ulong)sizeof(T) >= needed * (ulong)Math.Max(1, depth)) return true;
			Log.Err("Tex data array is too small for its size and format.");
			return false;
		}

		void SetColorsPinned<T>(int width, int height, T[][] arrayData, int mipCount, int multisample, TexData flags, TexFormat dataFormat, int priority) where T : unmanaged
		{
			foreach (T[] layer in arrayData)
				if (!CheckSize(layer, width, height, 1, mipCount, OrInput(dataFormat))) return;
			GCHandle[] handles = new GCHandle[arrayData.Length];
			IntPtr  [] ptrs    = new IntPtr  [arrayData.Length];
			for (int i = 0; i < arrayData.Length; i++)
			{
				handles[i] = GCHandle.Alloc(arrayData[i], GCHandleType.Pinned);
				ptrs   [i] = handles[i].AddrOfPinnedObject();
			}
			NativeAPI.tex_set_color_arr_mips(_inst, width, height, ptrs, arrayData.Length, mipCount, multisample, flags, dataFormat, priority);
			for (int i = 0; i < handles.Length; i++) handles[i].Free();
		}

		/// <summary>Set the texture's pixels from data in any format. You
		/// can call this as many times as you'd like, even with different
		/// sizes and formats, and Tex.Format follows. Dynamic textures only
		/// take data in their own format. Without TexData.Blocking this
		/// returns right away, the data is copied, and the texture keeps its
		/// previous content until the new pixels are ready. Unless the flags
		/// say otherwise, the texture is compressed using the default
		/// compression. Tex.Format is final as soon as this returns. If you
		/// call this again before an earlier upload starts, only the newest
		/// one is uploaded.</summary>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="data">Tightly packed pixels in `dataFormat`, should
		/// be `width*height` pixels long.</param>
		/// <param name="dataFormat">The format of `data`, such as
		/// TexFormat.Rgba32 for Color32 or TexFormat.Rgba128 for Color.
		/// </param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetColors<T>(int width, int height, T[] data, TexFormat dataFormat, TexData flags = TexData.Srgb, int priority = 10) where T : unmanaged
		{
			if (!CheckSize(data, width, height, 1, 1, OrInput(dataFormat))) return;
			GCHandle handle = GCHandle.Alloc(data, GCHandleType.Pinned);
			NativeAPI.tex_set_colors(_inst, width, height, handle.AddrOfPinnedObject(), flags, dataFormat, priority);
			handle.Free();
		}
		/// <summary>Set the texture's pixels from a pointer to data in any
		/// format. See the array overload for how flags and formats behave.
		/// The data is copied before an asynchronous call returns.</summary>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="data">A pointer to tightly packed pixels in
		/// `dataFormat`, `width*height` pixels long.</param>
		/// <param name="dataFormat">The format of `data`.</param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetColors(int width, int height, IntPtr data, TexFormat dataFormat, TexData flags = TexData.Srgb, int priority = 10)
			=> NativeAPI.tex_set_colors(_inst, width, height, data, flags, dataFormat, priority);
		/// <summary>Set the pixels of a multi-layer and/or mip-mapped
		/// texture. Each entry in `arrayData` is one layer (face for
		/// cubemaps, slice for array textures), packed as
		/// `[mip0][mip1][mip2]...`. See the single image overload for how flags
		/// and formats behave.</summary>
		/// <param name="width">Width in pixels of mip 0.</param>
		/// <param name="height">Height in pixels of mip 0.</param>
		/// <param name="arrayData">One array per layer, each holding that
		/// layer's packed mips.</param>
		/// <param name="mipCount">The number of mip levels packed into each
		/// layer's data. Use 1 to have mips generated if the texture has
		/// them.</param>
		/// <param name="dataFormat">The format of the data.</param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetColors<T>(int width, int height, T[][] arrayData, int mipCount, TexFormat dataFormat, TexData flags = TexData.Srgb, int priority = 10) where T : unmanaged
			=> SetColorsPinned(width, height, arrayData, mipCount, 1, flags, dataFormat, priority);
		/// <summary>Set the pixels of a multi-layer and/or mip-mapped
		/// texture from pointers, one per layer, each pointing to that
		/// layer's mips packed as `[mip0][mip1][mip2]...`. See the single
		/// image overload for how flags and formats behave.</summary>
		/// <param name="width">Width in pixels of mip 0.</param>
		/// <param name="height">Height in pixels of mip 0.</param>
		/// <param name="arrayData">One pointer per layer, each to that
		/// layer's packed mips.</param>
		/// <param name="mipCount">The number of mip levels packed into each
		/// layer's data. Use 1 to have mips generated if the texture has
		/// them.</param>
		/// <param name="dataFormat">The format of the data.</param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetColors(int width, int height, IntPtr[] arrayData, int mipCount, TexFormat dataFormat, TexData flags = TexData.Srgb, int priority = 10)
			=> NativeAPI.tex_set_color_arr_mips(_inst, width, height, arrayData, arrayData.Length, mipCount, 1, flags, dataFormat, priority);
		/// <summary>Set the contents of a 3D (volume) texture, with control
		/// over when the upload happens. Volumes are never compressed. Data
		/// is slice-major, so all of slice 0, then slice 1, and so on.
		/// </summary>
		/// <param name="width">Width in pixels.</param>
		/// <param name="height">Height in pixels.</param>
		/// <param name="depth">Depth in pixels (number of slices).</param>
		/// <param name="data">`width*height*depth` pixels in `dataFormat`.
		/// </param>
		/// <param name="dataFormat">The format of `data`.</param>
		/// <param name="flags">Whether this call blocks. See TexData.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetColors<T>(int width, int height, int depth, T[] data, TexFormat dataFormat, TexData flags = TexData.Srgb, int priority = 10) where T : unmanaged
		{
			if (!CheckSize(data, width, height, depth, 1, OrInput(dataFormat))) return;
			GCHandle handle = GCHandle.Alloc(data, GCHandleType.Pinned);
			NativeAPI.tex_set_colors_3d(_inst, width, height, depth, handle.AddrOfPinnedObject(), flags, dataFormat, priority);
			handle.Free();
		}
		/// <summary>Set the contents of a 3D (volume) texture from a
		/// pointer. Volumes are never compressed. Pass IntPtr.Zero to
		/// allocate an empty volume, such as for a compute UAV. Data is
		/// slice-major, so all of slice 0, then slice 1, and so on.</summary>
		/// <param name="width">Width in pixels.</param>
		/// <param name="height">Height in pixels.</param>
		/// <param name="depth">Depth in pixels (number of slices).</param>
		/// <param name="data">A pointer to `width*height*depth` pixels in
		/// `dataFormat`, or IntPtr.Zero.</param>
		/// <param name="dataFormat">The format of `data`.</param>
		/// <param name="flags">Whether this call blocks. See TexData.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetColors(int width, int height, int depth, IntPtr data, TexFormat dataFormat, TexData flags = TexData.Srgb, int priority = 10)
			=> NativeAPI.tex_set_colors_3d(_inst, width, height, depth, data, flags, dataFormat, priority);

		/// <summary>Loads an image file stored in memory directly into
		/// the created texture! See `Tex` for the supported formats. By
		/// default this is part of the asynchronous asset pipeline, add
		/// TexData.Blocking to wait for the image to fully load before this
		/// returns.</summary>
		/// <param name="imageFileData">The binary data of an image file,
		/// this is NOT a raw RGB color array!</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression, or
		/// TexData.Blocking to load before returning.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		public void SetMemory(in byte[] imageFileData, TexData flags = TexData.Srgb, int priority = 10)
		{
			NativeAPI.tex_set_mem(_inst, imageFileData, (UIntPtr)imageFileData.Length, flags, priority);
		}
		/// <summary>Loads an image file stored in memory directly into
		/// the created texture! See `Tex` for the supported formats.</summary>
		/// <param name="imageFileData">The binary data of an image file,
		/// this is NOT a raw RGB color array!</param>
		/// <param name="sRGBData">Is the data in the image file sRGB color
		/// data? This is the same as TexData.Srgb.</param>
		/// <param name="blocking">Will this method wait for the image to
		/// load. This is the same as adding TexData.Blocking.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None, and blocking is TexData.Blocking.")]
		public void SetMemory(in byte[] imageFileData, bool sRGBData, bool blocking = false, int priority = 10)
			=> SetMemory(imageFileData, (sRGBData ? TexData.Srgb : TexData.None) | (blocking ? TexData.Blocking : TexData.None), priority);

		/// <summary>Wraps a native texture from the graphics backend, a
		/// `VkImage` on Vulkan, so StereoKit can draw with it or render to it.
		/// StereoKit only borrows the image, and never destroys it. To free it
		/// safely, detach it by passing `IntPtr.Zero`, then destroy the image
		/// once `Renderer.GPUFuture()` completes. This is a bit of an advanced
		/// feature.</summary>
		/// <param name="nativeTexture">A `VkImage` handle, cast to an
		/// IntPtr. `IntPtr.Zero` detaches the current image, leaving this Tex
		/// empty like a freshly created one.</param>
		/// <param name="type">The image flags that tell SK how to treat the
		/// texture, this should match up with the settings the texture was
		/// originally created with. If SK can figure the appropriate settings,
		/// it _may_ override the value provided here.</param>
		/// <param name="native_fmt">The texture's format using the graphics
		/// backend's value, not SK's. This should match up with the settings
		/// the texture was originally created with. If SK can figure the
		/// appropriate settings, it _may_ override the value provided here.
		/// </param>
		/// <param name="width">Width of the texture. This should match up with
		/// the settings the texture was originally created with. If SK can
		/// figure the appropriate settings, it _may_ override the value
		/// provided here.</param>
		/// <param name="height">Height of the texture. This should match up
		/// with the settings the texture was originally created with. If SK
		/// can figure the appropriate settings, it _may_ override the value
		/// provided here.</param>
		/// <param name="surface_count">Texture array surface count. This
		/// should match up with the settings the texture was originally
		/// created with. If SK can figure the appropriate settings, it _may_
		/// override the value provided here.</param>
		public void SetNativeSurface(IntPtr nativeTexture, TexType type=TexType.Image, long native_fmt=0, int width=0, int height=0, int surface_count=1)
			=> NativeAPI.tex_set_surface(_inst, nativeTexture, type, native_fmt, width, height, surface_count, 1);

		/// <summary>StereoKit no longer takes ownership of native textures,
		/// it always borrows them and `owned` is ignored. Use the overload
		/// without `owned`.</summary>
		[Obsolete("StereoKit always borrows native textures now, so owned is ignored. Drop the owned argument, and destroy the image yourself once Renderer.GPUFuture() completes after detaching it with IntPtr.Zero.")]
		public void SetNativeSurface(IntPtr nativeTexture, TexType type, long native_fmt, int width, int height, int surface_count, bool owned)
			=> SetNativeSurface(nativeTexture, type, native_fmt, width, height, surface_count);

		/// <summary>This will return the texture's native resource for use
		/// with external libraries, a `VkImage` on Vulkan. This call will
		/// block execution until the texture is loaded, if it is not
		/// already.</summary>
		/// <returns>A `VkImage` handle, cast to an IntPtr.</returns>
		public IntPtr GetNativeSurface()
			=> NativeAPI.tex_get_surface(_inst);

		/// <summary>Imports an Android AHardwareBuffer as an external
		/// texture, YCbCr camera or decoder buffers come in via sampler
		/// conversion. This allows zero-copy access to hardware decoder or
		/// camera output. This is only functional on Android, and requires
		/// device support for hardware buffer import.</summary>
		/// <param name="hardwareBuffer">An AHardwareBuffer* coerced into an
		/// IntPtr.</param>
		/// <param name="ownsBuffer">Should ownership of the hardware buffer
		/// be passed on to StereoKit? If so, StereoKit will release it when
		/// the texture is destroyed.</param>
		/// <returns>A Tex asset wrapping the hardware buffer, or null if the
		/// buffer is null, the device doesn't support importing hardware
		/// buffers, or the import failed.</returns>
		public static Tex FromHardwareBuffer(IntPtr hardwareBuffer, bool ownsBuffer = false)
		{
			IntPtr inst = NativeAPI.tex_create_from_hardware_buffer(hardwareBuffer, ownsBuffer);
			if (inst == IntPtr.Zero) return null;
			if (NativeAPI.tex_asset_state(inst) < AssetState.None)
			{
				NativeAPI.assets_releaseref_threadsafe(inst);
				return null;
			}
			return new Tex(inst);
		}

		/// <summary>This will return the AHardwareBuffer* backing this
		/// texture, if it was created from one. This call will block
		/// execution until the texture is loaded, if it is not already.
		/// </summary>
		/// <returns>An AHardwareBuffer* coerced into an IntPtr, or
		/// IntPtr.Zero if the texture is not backed by a hardware buffer, or
		/// when not on Android.</returns>
		public IntPtr GetHardwareBuffer()
			=> NativeAPI.tex_get_hardware_buffer(_inst);

		/// <summary>Retrieve the color data of the texture from the GPU. This
		/// can be a very slow operation, so use it cautiously. Textures are
		/// compressed by default, and a compressed texture gives back its raw
		/// compressed blocks rather than pixels, so check Tex.Format. Load or
		/// set a texture with TexData.CompressNone if you plan to read its
		/// pixels.</summary>
		/// <typeparam name="T">This should be a struct or basic type used to
		/// represent your color/pixel data. Structs should use
		/// `[StructLayout(LayoutKind.Sequential)]`.</typeparam>
		/// <param name="mipLevel">Retrieves the color data for a specific
		/// mip-mapping level. This function will log a fail and return a black
		/// array if an invalid mip-level is provided.</param>
		/// <param name="structPerPixel">The number of `T` that fit in a single
		/// pixel. For example, if your texture format is RGBA128, and your T
		/// is float, this value would be 4.</param>
		/// <returns>The texture's color values in an array sized
		/// Width*Height*structPerPixel.</returns>
		public T[] GetColorData<T>(int mipLevel = 0, int structPerPixel = 1) where T:struct
		{
			T[] result = null;
			GetColorData(ref result, mipLevel, structPerPixel);
			return result;
		}

		/// <summary>Retrieve the color data of the texture from the GPU. This
		/// can be a very slow operation, so use it cautiously. Textures are
		/// compressed by default, and a compressed texture gives back its raw
		/// compressed blocks rather than pixels, so check Tex.Format. Load or
		/// set a texture with TexData.CompressNone if you plan to read its
		/// pixels.</summary>
		/// <typeparam name="T">This should be a struct or basic type used to
		/// represent your color/pixel data. Structs should use
		/// `[StructLayout(LayoutKind.Sequential)]`.</typeparam>
		/// <param name="colorData">An array of colors that will be filled out
		/// with the texture's data. It can be null, or an incorrect size. If
		/// so, it will be reallocated to the correct size.</param>
		/// <param name="mipLevel">Retrieves the color data for a specific
		/// mip-mapping level. This function will log a fail and return a black
		/// array if an invalid mip-level is provided.</param>
		/// <param name="structPerPixel">The number of `T` that fit in a single
		/// pixel. For example, if your texture format is RGBA128, and your T
		/// is float, this value would be 4. Values of 0 or less throw an
		/// ArgumentException.</param>
		/// <exception cref="ArgumentException">structPerPixel must be larger
		/// than 0</exception>
		public void GetColorData<T>(ref T[] colorData, int mipLevel = 0, int structPerPixel = 1) where T:struct
		{
			int structSize  = Marshal.SizeOf<T>();
			int pixelSize   = structPerPixel * structSize;

			if (structPerPixel <= 0)
				throw new ArgumentException("structPerPixel must be larger than 0");

			int width      = Width  >> mipLevel;
			int height     = Height >> mipLevel;
			int dataLength = width * height * structPerPixel;
			if (colorData == null || colorData.Length != dataLength) colorData = new T[dataLength];

			GCHandle  pinnedArray = GCHandle.Alloc(colorData, GCHandleType.Pinned);
			IntPtr    pointer     = pinnedArray.AddrOfPinnedObject();
			NativeAPI.tex_get_data(_inst, pointer, (UIntPtr)(width * height * pixelSize), mipLevel);
			pinnedArray.Free();
		}

		/// <summary>Set the texture's size without providing any color data.
		/// In most cases, you should probably just call SetColors instead,
		/// but this can be useful if you're adding color data some other
		/// way, such as when blitting or rendering to it.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="arrayCount">How many surfaces are in this texture? A
		/// normal texture only has 1, but it can be useful to have multiple
		/// for certain rendering techniques or effects.</param>
		/// <param name="msaa">Multisample anti-aliasing, this is only
		/// important for render target type textures! This is the number of
		/// fragments that are drawn for each pixel to reduce sparkling /
		/// aliasing artifacts.</param>
		public void SetSize(int width, int height, int arrayCount = 1, int msaa = 1)
			=> NativeAPI.tex_set_size(_inst, width, height, 1, arrayCount, msaa);
		/// <summary>Set the texture's size without providing any color data.
		/// This overload also takes a depth, for Volume textures.</summary>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="depth">Depth in pixels, only used by Volume
		/// textures. Use 1 for everything else.</param>
		/// <param name="arrayCount">How many surfaces are in this texture? A
		/// normal texture only has 1. Volume textures ignore this.</param>
		/// <param name="msaa">Multisample anti-aliasing, this is only
		/// important for render target type textures! Volume textures ignore
		/// this.</param>
		public void SetSize(int width, int height, int depth, int arrayCount, int msaa)
			=> NativeAPI.tex_set_size(_inst, width, height, depth, arrayCount, msaa);

		/// <summary>Only applicable if this texture is a rendertarget!
		/// This creates and attaches a zbuffer surface to the texture for
		/// use when rendering to it, which you can then get from `ZBuffer`.
		/// If a matching zbuffer is already attached, it's kept.</summary>
		/// <param name="depthFormat">The format of the depth texture, must
		/// be a depth format type!</param>
		public void AddZBuffer(TexFormat depthFormat)
			=> NativeAPI.tex_add_zbuffer(_inst, depthFormat);
		#endregion

		#region Static Methods

		/// <summary>This is the texture that all Tex objects will fall back to
		/// by default if they are still loading. Assigning a texture here that
		/// isn't fully loaded will cause the app to block until it is loaded.
		/// </summary>
		/// <param name="loadingTexture">Any _valid_ texture here is fine.
		/// Preferably loaded already, but doesn't have to be.</param>
		public static void SetLoadingFallback(Tex loadingTexture)
			=> NativeAPI.tex_set_loading_fallback(loadingTexture._inst);

		/// <summary>This is the texture that all Tex objects with errors will
		/// fall back to. Assigning a texture here that isn't fully loaded will
		/// cause the app to block until it is loaded. </summary>
		/// <param name="errorTexture">Any _valid_ texture here is fine.
		/// Preferably loaded already, but doesn't have to be.</param>
		public static void SetErrorFallback(Tex errorTexture)
			=> NativeAPI.tex_set_error_fallback(errorTexture._inst);

		/// <summary>Finds a texture that matches the given Id! Check out the
		/// DefaultIds static class for some built-in ids.</summary>
		/// <param name="id">Id of the texture asset.</param>
		/// <returns>A Tex asset with the given id, or null if none is found.
		/// </returns>
		public static Tex Find(string id)
		{
			IntPtr tex = NativeAPI.tex_find(id);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}

		/// <summary>Creates a cubemap texture from a single equirectangular 
		/// image! You know, the ones that look like an unwrapped globe with
		/// the poles all stretched out. It uses some fancy shaders and
		/// texture blitting to create 6 faces from the equirectangular 
		/// image.</summary>
		/// <param name="equirectangularCubemap">Filename of the
		/// equirectangular image.</param>
		/// <param name="sRGBData">Is this image color data in sRGB format,
		/// or is it normal/metal/rough/data that's not for direct display?
		/// sRGB colors get converted to linear color space on the graphics
		/// card, so getting this right can have a big impact on visuals.
		/// </param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading sooner.
		/// </param>
		/// <returns>A Cubemap texture asset!</returns>
		[Obsolete("Use FromCubemap instead")]
		public static Tex FromCubemapEquirectangular(string equirectangularCubemap, bool sRGBData = true, int loadPriority = 10)
			=> FromCubemap(equirectangularCubemap, sRGBData ? TexData.Srgb : TexData.None, loadPriority);

		/// <summary>Creates a cubemap texture from a single file! This will
		/// load KTX2 files with 6 surfaces, or convert equirectangular images
		/// into cubemap images. KTX2 files are the _fastest_ way to load a
		/// cubemap, but equirectangular images can be acquired quite easily!
		/// Equirectangular images look like an unwrapped globe with the poles
		/// all stretched out, and are sometimes referred to as HDRIs. See
		/// `Tex` for the supported formats. Loading the same file again gives
		/// you the same Tex, where the first load's flags win.</summary>
		/// <param name="cubemapFile">Filename of the cubemap image.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading sooner.
		/// </param>
		/// <returns>A Cubemap texture asset! This is never null, check
		/// `AssetState` to see if it failed to load.</returns>
		public static Tex FromCubemap(string cubemapFile, TexData flags = TexData.Srgb, int loadPriority = 10)
		{
			IntPtr tex = NativeAPI.tex_create_cubemap_file(cubemapFile, flags, loadPriority);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}
		/// <summary>Loads a cubemap from an equirectangular image or a
		/// cubemap image file.</summary>
		/// <param name="cubemapFile">The image file to load.</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading
		/// sooner.</param>
		/// <returns>A cubemap texture asset.</returns>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None.")]
		public static Tex FromCubemap(string cubemapFile, bool sRGBData, int loadPriority = 10)
			=> FromCubemap(cubemapFile, (sRGBData ? TexData.Srgb : TexData.None), loadPriority);

		/// <summary>Creates a cubemap texture from a single equirectangular
		/// image! You know, the ones that look like an unwrapped globe with
		/// the poles all stretched out. It uses some fancy shaders and
		/// texture blitting to create 6 faces from the equirectangular image.
		/// </summary>
		/// <param name="equirectangularCubemap">Filename of the
		/// equirectangular image.</param>
		/// <param name="lightingInfo">An out value that represents the
		/// lighting information scraped from the cubemap! This can then be
		/// passed to `Lighting.Ambient`.</param>
		/// <param name="sRGBData">Is this image color data in sRGB format,
		/// or is it normal/metal/rough/data that's not for direct display?
		/// sRGB colors get converted to linear color space on the graphics
		/// card, so getting this right can have a big impact on visuals.
		/// </param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading sooner.
		/// </param>
		/// <returns>A Cubemap texture asset!</returns>
		[Obsolete("Use overload without lightingInfo. Lighting data comes from a reflection now: Tex.GenCubemapReflection(cubemap).CubemapLighting, or let Lighting.SetEnvironment set up lighting from the cubemap for you.")]
		public static Tex FromCubemapEquirectangular(string equirectangularCubemap, out SphericalHarmonics lightingInfo, bool sRGBData = true, int loadPriority = 10)
		{
			IntPtr tex    = NativeAPI.tex_create_cubemap_file(equirectangularCubemap, sRGBData ? TexData.Srgb : TexData.None, loadPriority);
			Tex    result = tex == IntPtr.Zero ? null : new Tex(tex);
			lightingInfo = result == null ? default : result.CubemapLighting;
			return result;
		}

		/// <summary>Loads an image file directly into a texture! See `Tex`
		/// for the supported formats. Asset Id will be the same as the
		/// filename, and loading the same file again gives you the same Tex,
		/// where the first load's flags win.</summary>
		/// <param name="file">An absolute filename, or a filename relative
		/// to the assets folder.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading sooner.
		/// </param>
		/// <returns>A Tex asset from the given file. This is never null,
		/// check `AssetState` to see if it failed to load.</returns>
		public static Tex FromFile(string file, TexData flags = TexData.Srgb, int loadPriority = 10)
		{
			IntPtr inst = NativeAPI.tex_create_file(file, flags, loadPriority);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}
		/// <summary>Loads an image file into a texture.</summary>
		/// <param name="file">The image file to load.</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <param name="loadPriority">The priority sort order for this asset
		/// in the async loading system. Lower values mean loading
		/// sooner.</param>
		/// <returns>A texture asset.</returns>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None.")]
		public static Tex FromFile(string file, bool sRGBData, int loadPriority = 10)
			=> FromFile(file, (sRGBData ? TexData.Srgb : TexData.None), loadPriority);

		/// <summary>Loads an array of image files directly into a single
		/// array texture! Array textures are often useful for shader
		/// effects, layering, material merging, weird stuff, and will
		/// generally need a specific shader to support it. See `Tex` for the
		/// supported formats. Asset Id will be "sk/tex/array/" followed by a
		/// hash of all the filenames, and loading the same list again gives
		/// you the same Tex, where the first load's flags win.</summary>
		/// <param name="files">Absolute filenames, or filenames relative
		/// to the assets folder.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		/// <returns>A Tex asset from the given files. This is never null,
		/// check `AssetState` to see if it failed to load.</returns>
		public static Tex FromFiles(string[] files, TexData flags = TexData.Srgb, int priority = 10)
		{
			IntPtr inst = NativeAPI.tex_create_file_arr(files, files.Length, flags, priority);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}
		/// <summary>Loads several same-sized image files into one array
		/// texture.</summary>
		/// <param name="files">The image files to load, one per
		/// layer.</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading
		/// sooner.</param>
		/// <returns>An array texture asset.</returns>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None.")]
		public static Tex FromFiles(string[] files, bool sRGBData, int priority = 10)
			=> FromFiles(files, (sRGBData ? TexData.Srgb : TexData.None), priority);

		/// <summary>Loads an image file stored in memory directly into a
		/// texture! See `Tex` for the supported formats. The Tex gets an
		/// auto-generated Asset Id, and each call makes a new Tex.</summary>
		/// <param name="imageFileData">The binary data of an image file,
		/// this is NOT a raw RGB color array!</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		/// <returns>A Tex asset from the given data. This is never null,
		/// check `AssetState` to see if it failed to load.</returns>
		public static Tex FromMemory(in byte[] imageFileData, TexData flags = TexData.Srgb, int priority = 10)
		{
			IntPtr inst = NativeAPI.tex_create_mem(null, imageFileData, (UIntPtr)imageFileData.Length, flags, priority);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}

		/// <summary>Loads an image file stored in memory directly into a
		/// texture, under an Id of your choosing! See `Tex` for the supported
		/// formats.</summary>
		/// <param name="uniqueId">The Tex's asset Id. Loading with an Id
		/// that's already in use returns that existing Tex instead, and
		/// ignores the new data, so each different image needs its own Id.
		/// </param>
		/// <param name="imageFileData">The binary data of an image file,
		/// this is NOT a raw RGB color array!</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		/// <returns>A Tex asset from the given data. This is never null,
		/// check `AssetState` to see if it failed to load.</returns>
		public static Tex FromMemory(string uniqueId, in byte[] imageFileData, TexData flags = TexData.Srgb, int priority = 10)
		{
			IntPtr inst = NativeAPI.tex_create_mem(uniqueId, imageFileData, (UIntPtr)imageFileData.Length, flags, priority);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}
		/// <summary>Loads an image file stored in memory into a
		/// texture.</summary>
		/// <param name="imageFileData">The binary data of an image file, this
		/// is NOT a raw RGB color array!</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading
		/// sooner.</param>
		/// <returns>A texture asset.</returns>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None.")]
		public static Tex FromMemory(in byte[] imageFileData, bool sRGBData, int priority = 10)
			=> FromMemory(imageFileData, (sRGBData ? TexData.Srgb : TexData.None), priority);

		/// <summary>Creates a texture and sets the texture's pixels using a
		/// color array! This will be an image of type `TexType.Image`, with
		/// `TexFormat.Rgba32` or `TexFormat.Rgba32Linear` data depending on
		/// whether the flags include TexData.Srgb. Like SetColors with flags,
		/// this is asynchronous and compressed unless the flags say
		/// otherwise.</summary>
		/// <param name="colors">An array of 32 bit colors, should be a
		/// length of `width*height`.</param>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <returns>A Tex asset with TexType.Image from the given array of
		/// colors.</returns>
		public static Tex FromColors(in Color32[] colors, int width, int height, TexData flags)
		{
			if (colors.Length < width*height) throw new ArgumentException("colors.Length < width*height");

			IntPtr inst = NativeAPI.tex_create_color32(colors, width, height, flags);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}
		/// <summary>Creates an sRGB texture from a color array, uploaded
		/// immediately and uncompressed. Pass TexData flags to compress it or
		/// load it asynchronously instead.</summary>
		/// <param name="colors">An array of colors, should be a length of
		/// `width*height`.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <returns>A Tex asset with TexType.Image and TexFormat.Rgba32 from
		/// the given array of colors.</returns>
		public static Tex FromColors(in Color32[] colors, int width, int height)
			=> FromColors(colors, width, height, TexData.Srgb | Immediate);
		/// <summary>Creates a texture from a color array, uploaded
		/// immediately and uncompressed.</summary>
		/// <param name="colors">An array of colors, should be a length of
		/// `width*height`.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <returns>A Tex asset from the given array of colors.</returns>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None, plus TexData.Blocking | TexData.CompressNone for the old behavior.")]
		public static Tex FromColors(in Color32[] colors, int width, int height, bool sRGBData)
			=> FromColors(colors, width, height, (sRGBData ? TexData.Srgb : TexData.None) | Immediate);

		/// <summary>Creates a texture and sets the texture's pixels using a
		/// full precision color array! Colors over 1 are kept, so this works
		/// for HDR data. This will be an image of type `TexType.Image` with
		/// `TexFormat.Rgba128` data. With TexData.Srgb the colors are gamma
		/// space, and convert to linear first. Like SetColors with flags,
		/// this is asynchronous and compressed unless the flags say
		/// otherwise. Compressed full precision data follows HDR rules, so
		/// add TexData.Opaque if alpha doesn't matter.</summary>
		/// <param name="colors">An array of 128 bit colors, should be a
		/// length of `width*height`.</param>
		/// <param name="width">Width in pixels of the texture. Powers of two
		/// are generally best!</param>
		/// <param name="height">Height in pixels of the texture. Powers of
		/// two are generally best!</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <returns>A Tex asset with TexType.Image from the given array of
		/// colors.</returns>
		public static Tex FromColors(in Color[] colors, int width, int height, TexData flags)
		{
			if (colors.Length < width*height) throw new ArgumentException("colors.Length < width*height");

			IntPtr inst = NativeAPI.tex_create_color128(colors, width, height, flags);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}
		/// <summary>Creates an sRGB texture from a color array, uploaded
		/// immediately and uncompressed. Pass TexData flags to compress it or
		/// load it asynchronously instead.</summary>
		/// <param name="colors">An array of colors, should be a length of
		/// `width*height`.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <returns>A Tex asset with TexType.Image and TexFormat.Rgba32 from
		/// the given array of colors.</returns>
		[Obsolete("Use the TexData overload, which keeps full precision as Rgba128. TexData.Srgb | TexData.Blocking | TexData.CompressNone matches this overload's immediate, uncompressed upload.")]
		public static Tex FromColors(in Color[] colors, int width, int height)
			=> FromColors(ToColor32(colors), width, height, TexData.Srgb | Immediate);
		/// <summary>Creates a texture from a color array, uploaded
		/// immediately and uncompressed.</summary>
		/// <param name="colors">An array of colors, should be a length of
		/// `width*height`.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <returns>A Tex asset from the given array of colors.</returns>
		[Obsolete("Use the TexData overload, which keeps full precision as Rgba128. A sRGBData of true is TexData.Srgb, false is TexData.None, plus TexData.Blocking | TexData.CompressNone for the old immediate, uncompressed upload.")]
		public static Tex FromColors(in Color[] colors, int width, int height, bool sRGBData)
			=> FromColors(ToColor32(colors), width, height, (sRGBData ? TexData.Srgb : TexData.None) | Immediate);

		// The legacy Color overloads promise Rgba32
		static Color32[] ToColor32(Color[] colors)
		{
			Color32[] result = new Color32[colors.Length];
			for (int i = 0; i < colors.Length; i++) result[i] = (Color32)colors[i];
			return result;
		}


		/// <summary>Creates a texture from raw pixel data in any format, such
		/// as R16 heights or Rgba64 color. The format also becomes the
		/// InputFormat. Like SetColors with flags, this is asynchronous and
		/// compressed by default, and Tex.Format is final as soon as this
		/// returns.</summary>
		/// <param name="data">Tightly packed pixels in `format`, should be
		/// `width*height` pixels long.</param>
		/// <param name="width">Width in pixels of the texture.</param>
		/// <param name="height">Height in pixels of the texture.</param>
		/// <param name="format">The format of `data`.</param>
		/// <param name="flags">How this data should be stored, and whether
		/// this call blocks. See TexData.</param>
		/// <param name="type">The texture's type, TexType.Image generates
		/// mips.</param>
		/// <param name="priority">The priority sort order for the upload in
		/// the async loading system. Lower values mean loading sooner.</param>
		/// <returns>A new Tex asset holding the data.</returns>
		public static Tex FromColors<T>(T[] data, int width, int height, TexFormat format, TexData flags = TexData.Srgb, TexType type = TexType.Image, int priority = 10) where T : unmanaged
		{
			Tex result = new Tex(type, format);
			result.SetColors(width, height, data, format, flags, priority);
			return result;
		}

		/// <summary>Creates a cubemap texture from 6 different image files!
		/// If you have a single equirectangular image, use `Tex.FromCubemap`
		/// instead. Asset Id will be "sk/tex/array/" followed by a hash of
		/// all six filenames, and loading the same files again gives you the
		/// same Tex, where the first load's flags win.</summary>
		/// <param name="cubeFaceFiles_xxyyzz">6 image filenames, in order of
		/// +X, -X, +Y, -Y, +Z, -Z.</param>
		/// <param name="flags">What this image holds, and how StereoKit should
		/// store it. TexData.Srgb suits most color images, while
		/// normal/metal/rough/data images want TexData.None. Add a
		/// compression flag to override the default compression.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		/// <returns>A Tex asset from the given files. This is never null,
		/// check `AssetState` to see if it failed to load.</returns>
		public static Tex FromCubemapFile(string[] cubeFaceFiles_xxyyzz, TexData flags = TexData.Srgb, int priority = 10)
		{
			if (cubeFaceFiles_xxyyzz.Length != 6)
				Log.Err("To create a cubemap, you must have exactly 6 images!");
			IntPtr inst = NativeAPI.tex_create_cubemap_files(cubeFaceFiles_xxyyzz, flags, priority);
			return inst == IntPtr.Zero ? null : new Tex(inst);
		}
		/// <summary>Loads a cubemap from 6 image files, one per
		/// face.</summary>
		/// <param name="cubeFaceFiles_xxyyzz">The 6 face images, in +X -X +Y
		/// -Y +Z -Z order.</param>
		/// <param name="sRGBData">Is the data sRGB color data? This is the
		/// same as TexData.Srgb.</param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading
		/// sooner.</param>
		/// <returns>A cubemap texture asset.</returns>
		[Obsolete("Use the TexData overload. A sRGBData of true is TexData.Srgb, false is TexData.None.")]
		public static Tex FromCubemapFile(string[] cubeFaceFiles_xxyyzz, bool sRGBData, int priority = 10)
			=> FromCubemapFile(cubeFaceFiles_xxyyzz, (sRGBData ? TexData.Srgb : TexData.None), priority);

		/// <summary>Creates a cubemap texture from 6 different image files!
		/// If you have a single equirectangular image, use `Tex.FromCubemap`
		/// instead. Asset Id will be "sk/tex/array/" followed by a hash of
		/// all six filenames.</summary>
		/// <param name="cubeFaceFiles_xxyyzz">6 image filenames, in order of
		/// +X, -X, +Y, -Y, +Z, -Z.</param>
		/// <param name="lightingInfo">An out value that represents the
		/// lighting information scraped from the cubemap! This can then be
		/// passed to `Lighting.Ambient`.</param>
		/// <param name="sRGBData">Is this image color data in sRGB format,
		/// or is it normal/metal/rough/data that's not for direct display?
		/// sRGB colors get converted to linear color space on the graphics
		/// card, so getting this right can have a big impact on visuals.
		/// </param>
		/// <param name="priority">The priority sort order for this asset in
		/// the async loading system. Lower values mean loading sooner.</param>
		/// <returns>A Tex asset from the given files. This is never null,
		/// check `AssetState` to see if it failed to load.</returns>
		[Obsolete("Use overload without lightingInfo. Lighting data comes from a reflection now: Tex.GenCubemapReflection(cubemap).CubemapLighting, or let Lighting.SetEnvironment set up lighting from the cubemap for you.")]
		public static Tex FromCubemapFile(string[] cubeFaceFiles_xxyyzz, out SphericalHarmonics lightingInfo, bool sRGBData = true, int priority = 10)
		{
			if (cubeFaceFiles_xxyyzz.Length != 6)
				Log.Err("To create a cubemap, you must have exactly 6 images!");
			IntPtr inst   = NativeAPI.tex_create_cubemap_files(cubeFaceFiles_xxyyzz, sRGBData ? TexData.Srgb : TexData.None, priority);
			Tex    result = inst == IntPtr.Zero ? null : new Tex(inst);
			lightingInfo = result == null ? default : result.CubemapLighting;
			return result;
		}

		/// <summary>This will assemble a texture ready for rendering to! It
		/// creates a render target texture with no mip maps and a depth buffer
		/// attached.</summary>
		/// <param name="width">Width in pixels.</param>
		/// <param name="height">Height in pixels</param>
		/// <param name="multisample">Multisample level, or MSAA. This should
		/// be 1, 2, 4, 8, or 16. The results will have moother edges with
		/// higher values, but will cost more RAM and time to render. Note that
		/// GL platforms cannot trivially draw a multisample > 1 texture in a
		/// shader.</param>
		/// <param name="colorFormat">The format of the color surface.</param>
		/// <param name="depthFormat">The format of the depth buffer. If this
		/// is None, no depth buffer will be attached to this rendertarget.</param>
		/// <returns>Returns a texture set up as a rendertarget.</returns>
		public static Tex RenderTarget(int width, int height, int multisample = 1, TexFormat colorFormat = TexFormat.Rgba32, TexFormat depthFormat = TexFormat.Depth16)
		{
			IntPtr tex =  NativeAPI.tex_create_rendertarget(width, height, multisample, colorFormat, depthFormat);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}

		/// <summary>This generates a solid color texture of the given
		/// dimensions. Can be quite nice for creating placeholder textures!
		/// Make sure to match linear/gamma colors with the correct format.
		/// </summary>
		/// <param name="color">The color to use for the texture. This is
		/// interpreted slightly differently based on what TexFormat gets used.
		/// </param>
		/// <param name="width">Width of the final texture, in pixels.</param>
		/// <param name="height">Height of the final texture, in pixels.
		/// </param>
		/// <param name="type">Not all types here are applicable, but
		/// TexType.Image or TexType.ImageNomips are good options here.</param>
		/// <param name="format">Not all formats are supported, but this does
		/// support a decent range. The provided color is interpreted slightly
		/// different depending on this format.</param>
		/// <returns>A solid color image of width x height pixels.</returns>
		public static Tex GenColor(Color color, int width, int height, TexType type = TexType.Image, TexFormat format = TexFormat.Rgba32)
		{
			IntPtr tex = NativeAPI.tex_gen_color(color, width, height, type, format);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}

		/// <summary>Generates a 'radial' gradient that works well for
		/// particles, blob shadows, glows, or various other things. The
		/// roundness can be used to change the shape from round, '1', to
		/// star-like, '0'. Default color is transparent white to opaque white,
		/// but this can be configured by providing a Gradient of your own.
		/// </summary>
		/// <param name="width">Width of the desired texture, in pixels.
		/// </param>
		/// <param name="height">Width of the desired texture, in pixels.
		/// </param>
		/// <param name="roundness0to1">Where 0 is a cross, or star-like shape,
		/// and 1 is a circle. This is clamped to a minimum of 0.00001, but
		/// values above 1 are still valid, and will just make the shape a
		/// square near infinity.</param>
		/// <param name="gradientLinear">A color gradient that starts with the
		/// background/outside at 0, and progresses to the center at 1.</param>
		/// <returns>A texture object containing an RGBA linear texture.
		/// </returns>
		public static Tex GenParticle(int width, int height, float roundness0to1= 1, Gradient gradientLinear = null)
		{
			IntPtr tex = NativeAPI.tex_gen_particle(width, height, roundness0to1, gradientLinear==null?IntPtr.Zero:gradientLinear._inst);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}

		/// <summary>Generates a cubemap texture from a gradient and a
		/// direction! These are entirely suitable for skyboxes, which you
		/// can set via Renderer.SkyboxTex.</summary>
		/// <param name="gradient">A color gradient the generator will sample
		/// from! This looks at the 0-1 range of the gradient.</param>
		/// <param name="gradientDirection">This vector points to where the
		/// 'top' of the color gradient will go. Conversely, the 'bottom' of
		/// the gradient will be opposite, and it'll blend along that axis.
		/// </param>
		/// <param name="resolution">The square size in pixels of each cubemap
		/// face! This generally doesn't need to be large, unless you have a
		/// really complicated gradient.</param>
		/// <returns>A procedurally generated cubemap texture!</returns>
		public static Tex GenCubemap(Gradient gradient, Vec3 gradientDirection, int resolution = 16)
		{
			IntPtr tex = NativeAPI.tex_gen_cubemap(gradient._inst, gradientDirection, resolution);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}

		/// <summary>Generates a cubemap texture from a gradient and a
		/// direction! These are entirely suitable for skyboxes, which you
		/// can set via `Renderer.SkyboxTex`.</summary>
		/// <param name="gradient">A color gradient the generator will sample
		/// from! This looks at the 0-1 range of the gradient.</param>
		/// <param name="lightingInfo">An out value that represents the
		/// lighting information scraped from the cubemap! This can then be
		/// passed to `Lighting.Ambient`.</param>
		/// <param name="gradientDirection">This vector points to where the
		/// 'top' of the color gradient will go. Conversely, the 'bottom' of
		/// the gradient will be opposite, and it'll blend along that axis.
		/// </param>
		/// <param name="resolution">The square size in pixels of each cubemap
		/// face! This generally doesn't need to be large, unless you have a
		/// really complicated gradient.</param>
		/// <returns>A procedurally generated cubemap texture!</returns>
		[Obsolete("Use the overload without lightingInfo, and read the result's CubemapLighting property instead.")]
		public static Tex GenCubemap(Gradient gradient, out SphericalHarmonics lightingInfo, Vec3 gradientDirection, int resolution = 16)
		{
			Tex result = GenCubemap(gradient, gradientDirection, resolution);
			lightingInfo = result == null ? default : result.CubemapLighting;
			return result;
		}

		/// <summary>Creates a cubemap from SphericalHarmonics lookups! These
		/// are entirely suitable for skyboxes, which you can set via
		/// `Renderer.SkyboxTex`.</summary>
		/// <param name="lighting">Lighting information stored in a
		/// SphericalHarmonics.</param>
		/// <param name="resolution">The square size in pixels of each cubemap
		/// face! This generally doesn't need to be large, as
		/// SphericalHarmonics typically contain pretty low frequency
		/// information.</param>
		/// <param name="lightSpotSizePct">The size of the glowing spot added
		/// in the primary light direction. You can kinda think of the unit
		/// as a percentage of the cubemap face's size, but it's technically
		/// a Chebyshev distance from the light's point on a 2m cube.</param>
		/// <param name="lightSpotIntensity">The glowing spot's color is the
		/// primary light direction's color, but multiplied by this value.
		/// Since this method generates a 128bpp texture, this is not clamped
		/// between 0-1, so feel free to go nuts here! Remember that 
		/// reflections will often cut down some reflection intensity.</param>
		/// <returns>A procedurally generated cubemap texture!</returns>
		public static Tex GenCubemap(in SphericalHarmonics lighting, int resolution = 16, float lightSpotSizePct = 0, float lightSpotIntensity = 6)
		{
			IntPtr tex;
			fixed (SphericalHarmonics* l = &lighting) tex = NativeAPI.tex_gen_cubemap_sh(l, resolution, lightSpotSizePct, lightSpotIntensity);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}

		/// <summary>Generates a specular reflection cubemap from an
		/// environment cubemap, which is a GGX convolved mip chain suitable
		/// for `Lighting.Reflection`. Skybox cubemaps carry only raw radiance
		/// at mip 0, so reflections must be generated from them here. The
		/// result also carries the environment's lighting data, ready in
		/// `CubemapLighting` as soon as the reflection finishes loading.
		///
		/// This is asynchronous, so a still-loading source returns a pending
		/// texture right away, and generates when the load finishes. If the
		/// source fails to load, a new result switches to the error
		/// fallback, while a reused `into` keeps its previous
		/// content.</summary>
		/// <param name="sourceCubemap">The environment cubemap to convolve.
		/// It does not need to be loaded yet, generation chains off the
		/// load.</param>
		/// <param name="into">When null, a new reflection texture is
		/// created. Otherwise this should be a reflection cubemap from an
		/// earlier call, whose contents are regenerated from the source,
		/// the fast path for frequently updated environments. The source
		/// itself is not a valid destination.</param>
		/// <param name="maxResolution">Cap for the reflection texture's face
		/// resolution when a new texture is created. Reflection data is
		/// low frequency, so this can stay small.</param>
		/// <param name="flags">Compression and Blocking are used here,
		/// since a reflection is always opaque color in a known format.
		/// TexData.None uses the default compression, and CompressNone
		/// keeps the convolved texture as is, which can still be rendered
		/// into. Blocking waits for the source to load and the reflection
		/// to finish before returning.</param>
		/// <returns>The reflection cubemap, or null on failure.</returns>
		public static Tex GenCubemapReflection(Tex sourceCubemap, Tex into = null, int maxResolution = 64, TexData flags = TexData.None)
		{
			IntPtr tex = NativeAPI.tex_gen_cubemap_reflection(sourceCubemap?._inst ?? IntPtr.Zero, into?._inst ?? IntPtr.Zero, maxResolution, flags);
			return tex == IntPtr.Zero ? null : new Tex(tex);
		}
		#endregion

		#region Static Properties
		/// <summary>The compression textures use when their TexData doesn't
		/// include one. Only the compression flags (CompressNone,
		/// CompressQuality, CompressSmall) are kept, and TexData.None behaves
		/// like CompressNone. This starts as TexData.CompressQuality.</summary>
		public static TexData DefaultCompression {
			get => NativeAPI.tex_get_compression_default();
			set => NativeAPI.tex_set_compression_default(value); }

		/// <inheritdoc cref="Default.Tex" />
		public static Tex White => Default.Tex;
		/// <inheritdoc cref="Default.TexBlack" />
		public static Tex Black => Default.TexBlack;
		/// <inheritdoc cref="Default.TexFlat" />
		public static Tex Flat => Default.TexFlat;
		/// <inheritdoc cref="Default.TexGray" />
		public static Tex Gray => Default.TexGray;
		/// <inheritdoc cref="Default.TexRough" />
		public static Tex Rough => Default.TexRough;
		/// <inheritdoc cref="Default.TexDevTex" />
		public static Tex DevTex => Default.TexDevTex;
		/// <inheritdoc cref="Default.TexError" />
		public static Tex Error => Default.TexError;
		#endregion
	}
}
