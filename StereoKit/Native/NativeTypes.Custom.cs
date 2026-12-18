using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>StereoKit initialization settings! Fill one out and pass it
	/// to `SK.Initialize`. A default struct is a good start, since StereoKit
	/// replaces zero fields with its defaults. `SK.Settings` gives you the
	/// resolved values after initialization.</summary>
	[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
	public struct SKSettings
	{
		private IntPtr _appName;
		private IntPtr _assetsFolder;
		private IntPtr _defaultFontFamily;

		/// <summary>Which operation mode should we use for this app? Default
		/// is XR, and by default the app will fall back to Simulator if XR
		/// fails or is unavailable.</summary>
		public AppMode      mode;
		/// <summary>What type of background blend mode do we prefer for this
		/// application? Are you trying to build an Opaque/Immersive/VR app,
		/// or would you like the display to be AnyTransparent, so the world 
		/// will show up behind your content, if that's an option? Note that
		/// this is a preference only, and if it's not available on this 
		/// device, the app will fall back to the runtime's preference 
		/// instead! By default, (DisplayBlend.None) this uses the runtime's
		/// preference.</summary>
		public DisplayBlend blendPreference;
		/// <summary>If the requested mode fails, StereoKit normally falls back
		/// to the Simulator. Set this to true to make `SK.Initialize` return
		/// false instead. Default is false.</summary>
		public  bool        noFlatscreenFallback { get { return _noFlatscreenFallback>0; } set { _noFlatscreenFallback = value?1:0; } }
		private int        _noFlatscreenFallback;
		/// <summary>What kind of depth buffer should StereoKit use? A fast
		/// one, a detailed one, one that uses stencils? By default StereoKit
		/// will let the XR runtime choose, which typically results in fast, 
		/// 16bit depth buffers for battery powered devices, and detailed 32bit
		/// depth buffers on PCs. If the requested mode is not available,
		/// StereoKit will fall back to the XR runtime's preference.</summary>
		public DepthMode    depthMode;
		/// <summary> What kind of color buffer should StereoKit use for the
		/// primary display surface? By default StereoKit will let the XR
		/// runtime choose from a list that StereoKit likes, and uses Bgra32
		/// in the Simulator and Window modes. Letting the runtime choose is
		/// generally the best choice, as it can pick surface formats that
		/// improve performance. If XR can't provide the requested format,
		/// StereoKit will fall back to the XR runtime's preference.</summary>
		public TexFormat    colorFormat;
		/// <summary> The default log filtering level. This can be changed at
		/// runtime, but this allows you to set the log filter before
		/// Initialization occurs, so you can choose to get information from
		/// that. Default is LogLevel.Diagnostic.</summary>
		public LogLevel     logFilter;
		/// <summary>If the runtime supports it, should this application run
		/// as an overlay above existing applications? If `blendPreference`
		/// is None, an overlay app uses Blend. Check `SK.System.overlayApp`
		/// after initialization to see whether it worked.</summary>
		public  bool        overlayApp { get { return _overlayApp > 0; } set { _overlayApp = value?1:0; } }
		private int        _overlayApp;
		/// <summary>For overlay applications, this is the order in which
		/// apps should be composited together. 0 means first, bottom of the
		/// stack, and uint.MaxValue is last, on top of the stack.</summary>
		public uint         overlayPriority;
		/// <summary>Pixel position of the desktop window in the Simulator and
		/// Window modes. Setting any of the four flatscreen fields uses them
		/// instead of the window location StereoKit saved from the last run.
		/// </summary>
		public int flatscreenPosX;
		/// <summary>Pixel position of the desktop window in the Simulator and
		/// Window modes. Setting any of the four flatscreen fields uses them
		/// instead of the window location StereoKit saved from the last run.
		/// </summary>
		public int flatscreenPosY;
		/// <summary>Pixel width of the desktop window in the Simulator and
		/// Window modes. Defaults to 1280. Setting any of the four flatscreen
		/// fields uses them instead of the window location StereoKit saved
		/// from the last run.</summary>
		public int flatscreenWidth;
		/// <summary>Pixel height of the desktop window in the Simulator and
		/// Window modes. Defaults to 720. Setting any of the four flatscreen
		/// fields uses them instead of the window location StereoKit saved
		/// from the last run.</summary>
		public int flatscreenHeight;
		/// <summary>In the Simulator and Window app modes, ask for the
		/// desktop window to start out fullscreen! Like
		/// `AppWindow.RequestFullscreen`, this is only ever a request. Window
		/// managers can refuse it, and browsers wait for a user gesture, so
		/// check `AppWindow.Main.Fullscreen` for the window's real state.
		/// Default is false.</summary>
		public  bool fullscreen { get { return _fullscreen > 0; } set { _fullscreen = value ? 1 : 0; } }
		private int _fullscreen;
		/// <summary>This has no effect. StereoKit no longer opens a desktop
		/// input window.</summary>
		[Obsolete("No effect, StereoKit no longer opens a desktop input window.")]
		public  bool disableDesktopInputWindow { get { return _disableDesktopInputWindow > 0; } set { _disableDesktopInputWindow = value ? 1 : 0; } }
		private int _disableDesktopInputWindow;
		/// <summary>This is ignored. Use `standbyMode` with
		/// `StandbyMode.None` to keep running while the app is out of focus.
		/// </summary>
		[Obsolete("Use SKSettings.standbyMode with StandbyMode.None instead.")]
		public bool disableUnfocusedSleep { get { return _disableUnfocusedSleep > 0; } set { _disableUnfocusedSleep = value ? 1 : 0; } }
		private int _disableUnfocusedSleep;

		/// <summary>If you know in advance that you need this feature, this
		/// setting allows you to set `Renderer.Scaling` before initialization.
		/// This avoids creating and discarding a large and unnecessary
		/// swapchain object. Default value is 1.</summary>
		public float renderScaling;

		/// <summary>If you know in advance that you need this feature, this
		/// setting allows you to set `Renderer.Multisample` before
		/// initialization. This avoids creating and discarding a large and
		/// unnecessary swapchain object. Leave this at 0 to use the default,
		/// which is 4.</summary>
		public int renderMultisample;

		/// <summary>Set the behavior of StereoKit's initial origin. Default
		/// behavior is OriginMode.Local, which is the most universally
		/// supported origin mode. Different origin modes have varying levels
		/// of support on different XR runtimes, and StereoKit will provide
		/// reasonable fallbacks for each. NOTE that when falling back,
		/// StereoKit will use a different root origin mode plus an offset. You
		/// can check World.OriginMode and World.OriginOffset to inspect what
		/// StereoKit actually landed on.</summary>
		public OriginMode origin;

		/// <summary>If there's nothing in the primary render list for a
		/// frame, skip submitting a projection layer to OpenXR for it.
		/// Default is false.</summary>
		public bool omitEmptyFrames { get { return _omitEmptyFrames > 0; } set { _omitEmptyFrames = value ? 1 : 0; } }
		private int _omitEmptyFrames;

		/// <summary>How StereoKit behaves while the XR device is in standby,
		/// and while a flatscreen window is unfocused. See `StandbyMode` for
		/// what each mode does. The default is currently Pause, which pauses
		/// the main thread and audio.</summary>
		public StandbyMode standbyMode;

		/// <summary>A pointer to the JNI's JavaVM structure, only used for
		/// Android applications. This is optional, even for Android.</summary>
		public IntPtr androidJavaVm;
		/// <summary>Android only, and required there, since initialization
		/// fails without a Context. A JNI reference to an
		/// android.content.Context for the application, usually your
		/// Activity's Handle. Setting `SK.AndroidActivity` instead fills this
		/// in for you. Any Context works, but a Service or other non-Activity
		/// Context loses the keyboard, window, file picker and permission
		/// features.</summary>
		public IntPtr androidActivity;

		// One native copy per distinct value for the life of the process, so
		// no copy of this struct ever frees memory another copy still uses.
		static readonly Dictionary<string, IntPtr> _strings = new Dictionary<string, IntPtr>();
		static IntPtr InternString(string value)
		{
			if (string.IsNullOrEmpty(value)) return IntPtr.Zero;
			lock (_strings)
			{
				if (_strings.TryGetValue(value, out IntPtr existing)) return existing;
				IntPtr ptr = Marshal.StringToCoTaskMemUTF8(value);
				_strings.Add(value, ptr);
				return ptr;
			}
		}
		// Settings from native point at StereoKit's own copies, which it
		// frees at shutdown, so swap them for interned ones.
		internal void OwnStrings()
		{
			appName           = appName;
			assetsFolder      = assetsFolder;
			defaultFontFamily = defaultFontFamily;
		}

		/// <summary>Name of the application, and also its identity, so pick
		/// something stable and filesystem-safe! It names the folder for
		/// saved data like the window position, the Wayland app_id and X11
		/// window class, and the Windows registry key, so renaming it later
		/// loses that data. It's also the desktop window's title and the log
		/// name, and it's submitted to OpenXR, which caps it at 128
		/// characters. Defaults to the entry assembly's name.</summary>
		public string appName {
			set => _appName = InternString(value);
			get => Marshal.PtrToStringUTF8(_appName);
		}
		/// <summary>Where to look for assets when loading files! Final path
		/// will look like '[assetsFolder]/[file]', so a trailing '/' is
		/// unnecessary.</summary>
		public string assetsFolder {
			set => _assetsFolder = InternString(value);
			get => Marshal.PtrToStringUTF8(_assetsFolder);
		}
		/// <summary>A CSS-style comma-separated list of font families to use
		/// for StereoKit's default font, e.g. "Segoe UI, Arial, sans-serif".
		/// The first family that resolves on the host system is used, with
		/// the remainder acting as fallbacks for missing glyphs. If null,
		/// empty, or unresolvable, StereoKit falls back to its built-in
		/// per-platform default font selection.</summary>
		public string defaultFontFamily {
			set => _defaultFontFamily = InternString(value);
			get => Marshal.PtrToStringUTF8(_defaultFontFamily);
		}
	}

	public partial struct SystemInfo
	{
		/// <summary>Obsolete, please use Device.DisplayBlend</summary>
		[Obsolete("Obsolete, please use Device.DisplayBlend", true)]
		public DisplayBlend displayType { get => DisplayBlend.None;  set { } }
	}

	public partial struct FOVInfo
	{
		/// <summary>Total horizontal field of view in degrees, `right - left`.</summary>
		public float Horizontal => right - left;
		/// <summary>Total vertical field of view in degrees, `top - bottom`.</summary>
		public float Vertical   => top - bottom;

		/// <summary>Creates a field of view from edge angles away from
		/// forward, in degrees. Left and bottom are usually negative.</summary>
		/// <param name="left">Left edge angle, in degrees.</param>
		/// <param name="right">Right edge angle, in degrees.</param>
		/// <param name="top">Top edge angle, in degrees.</param>
		/// <param name="bottom">Bottom edge angle, in degrees.</param>
		public FOVInfo(float left, float right, float top, float bottom)
		{
			this.left   = left;
			this.right  = right;
			this.top    = top;
			this.bottom = bottom;
		}
	}

	public partial struct ViewInfo
	{
		/// <summary>Creates a viewpoint from a world space Pose and a field
		/// of view relative to it.</summary>
		/// <param name="pose">Where this viewpoint is, in world space.</param>
		/// <param name="fov">Field of view relative to its pose, in degrees.</param>
		public ViewInfo(Pose pose, FOVInfo fov)
		{
			this.pose = pose;
			this.fov  = fov;
		}
	}

	public partial struct AudioEnvironment
	{
		// Built-in presets: starting points in the environment parameter
		// space, from enclosed halls to open outdoor spaces. Grab one, tweak
		// a field or two, and assign it to Audio.Environment.

		/// <summary>No environmental acoustics at all, sounds play dry. This
		/// is the default, and it costs nothing. It's the right choice for
		/// AR, where synthetic reverb would fight the real room's acoustics.
		/// </summary>
		public static readonly AudioEnvironment Off    = new AudioEnvironment { wet = 0,     decay = 0.4f,  damp = 0.55f, size = 7,  scatter = 0.6f, reflect = 0.55f };
		/// <summary>A small furnished room, with a short, balanced tail.
		/// </summary>
		public static readonly AudioEnvironment Room   = new AudioEnvironment { wet = 0.17f, decay = 0.4f,  damp = 0.55f, size = 7,  scatter = 0.6f, reflect = 0.55f };
		/// <summary>A large hall, with a long, bright, spacious tail.
		/// </summary>
		public static readonly AudioEnvironment Hall   = new AudioEnvironment { wet = 0.22f, decay = 1.4f,  damp = 0.45f, size = 16, scatter = 0.7f, reflect = 0.55f };
		/// <summary>A cavern, with a very long, dense tail off hard
		/// surfaces.</summary>
		public static readonly AudioEnvironment Cave   = new AudioEnvironment { wet = 0.3f,  decay = 2.6f,  damp = 0.2f,  size = 22, scatter = 0.8f, reflect = 0.7f  };
		/// <summary>A forest has no walls, just a short dark scatter off
		/// trunks and foliage. It's quiet, but you can tell you're outdoors
		/// somewhere with stuff around you.</summary>
		public static readonly AudioEnvironment Forest = new AudioEnvironment { wet = 0.11f, decay = 0.5f,  damp = 0.9f,  size = 12, scatter = 0.9f, reflect = 0.12f };
		/// <summary>An open field is nearly dry, with the faintest hint of
		/// ground scatter. The openness itself is the cue.</summary>
		public static readonly AudioEnvironment Field  = new AudioEnvironment { wet = 0.05f, decay = 0.25f, damp = 0.9f,  size = 8,  scatter = 0.7f, reflect = 0.06f };
	}

	// Hand-written mirror of the C header's vert_t (@noimpl in APIGen) so
	// the fields can carry VertComponent attributes. The doc comments here
	// are duplicated from stereokit.h, keep them in sync!
	/// <summary>This represents a single vertex in a Mesh, and is the easiest
	/// way to describe one! StereoKit converts these into a smaller 24 byte
	/// layout when storing them, see VertexPacked for the details and for a
	/// way to skip the conversion.
	///
	/// The normal is normalized during that conversion, and UVs are stored
	/// at 16 bit precision. If you're using the normal to carry some other
	/// kind of data to your shader, `Mesh.SetVerts&lt;Vertex&gt;` stores
	/// them exactly as given, and `Assets.SetVertType` can do that for
	/// every new Mesh.
	///
	/// It's good to fill out all values of a Vertex explicitly, as default
	/// values for the normal (0,0,0) and color (0,0,0,0) will cause your
	/// mesh to appear completely black, or even transparent in most shaders!</summary>
	[StructLayout(LayoutKind.Sequential)]
	public partial struct Vertex
	{
		/// <summary>Position of the vertex, in model space coordinates.</summary>
		[VertComponent(VertSemantic.Position, VertFmt.F32, 3)]
		public Vec3 pos;
		/// <summary>The normal of this vertex, or the direction the vertex is
		/// facing. Converting to the packed format, or any other integer
		/// normal, normalizes this. Float formats store it as given.</summary>
		[VertComponent(VertSemantic.Normal, VertFmt.F32, 3)]
		public Vec3 norm;
		/// <summary>The texture coordinates at this vertex.</summary>
		[VertComponent(VertSemantic.Texcoord, VertFmt.F32, 2)]
		public Vec2 uv;
		/// <summary>The color of the vertex. If you aren't using it, set it to
		/// white.</summary>
		[VertComponent(VertSemantic.Color, VertFmt.U8Normalized, 4)]
		public Color32 col;

		/// <summary>Create a new Vertex, use the overloads to take advantage
		/// of default values. Vertex color defaults to White. UV defaults to
		/// (0,0).</summary>
		/// <param name="position">Location of the Vertex, this is typically
		/// meters in Model space.</param>
		/// <param name="normal">The direction the Vertex is facing. Never
		/// leave this as zero, or your lighting may turn out black! A good
		/// default value if you _don't_ know what to put here is (0,1,0),
		/// but a Mesh composed entirely of this value will have flat
		/// lighting.</param>
		public Vertex(Vec3 position, Vec3 normal)
			: this(position, normal, Vec2.Zero, Color32.White) { }
		/// <summary>Create a new Vertex, use the overloads to take advantage
		/// of default values. Vertex color defaults to White.</summary>
		/// <param name="position">Location of the Vertex, this is typically
		/// meters in Model space.</param>
		/// <param name="normal">The direction the Vertex is facing. Never
		/// leave this as zero, or your lighting may turn out black! A good
		/// default value if you _don't_ know what to put here is (0,1,0),
		/// but a Mesh composed entirely of this value will have flat
		/// lighting.</param>
		/// <param name="textureCoordinates">What part of a texture is this
		/// Vertex anchored to? (0,0) is top left of the texture, and (1,1)
		/// is the bottom right.</param>
		public Vertex(Vec3 position, Vec3 normal, Vec2 textureCoordinates)
			: this(position, normal, textureCoordinates, Color32.White) { }
		/// <summary>Create a new Vertex, use the overloads to take advantage
		/// of default values.</summary>
		/// <param name="position">Location of the Vertex, this is typically
		/// meters in Model space.</param>
		/// <param name="normal">The direction the Vertex is facing. Never
		/// leave this as zero, or your lighting may turn out black! A good
		/// default value if you _don't_ know what to put here is (0,1,0),
		/// but a Mesh composed entirely of this value will have flat
		/// lighting.</param>
		/// <param name="textureCoordinates">What part of a texture is this
		/// Vertex anchored to? (0,0) is top left of the texture, and (1,1)
		/// is the bottom right.</param>
		/// <param name="color">The color of the Vertex, StereoKit's default
		/// shaders treat this as a multiplicative modifier for the
		/// Material's albedo/diffuse color, but different shaders sometimes
		/// treat this value differently. A good default here is white, black
		/// will cause your model to turn out completely black.</param>
		public Vertex(Vec3 position, Vec3 normal, Vec2 textureCoordinates, Color32 color)
		{
			pos  = position;
			norm = normal;
			uv   = textureCoordinates;
			col  = color;
		}
	}

	// Hand-written mirror of the C header's vert_packed_t (@noimpl in APIGen)
	// so the fields can carry VertComponent attributes. The doc comments here
	// are duplicated from stereokit.h, keep them in sync!
	/// <summary>A 24 byte vertex, and the layout StereoKit stores most Meshes
	/// in! Filling these out yourself and sending them through
	/// `Mesh.SetVerts&lt;VertexPacked&gt;` skips the conversion that Vertex
	/// goes through, which is nice for a Mesh that changes every frame.
	///
	/// Texture coordinates here only cover the 0-1 range. A Mesh that tiles
	/// or mirrors its texture needs a vertex type with float or half float
	/// texture coordinates instead.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct VertexPacked
	{
		/// <summary>Position of the vertex, in model space coordinates.</summary>
		[VertComponent(VertSemantic.Position, VertFmt.F32, 3)]
		public Vec3 pos;
		/// <summary>The normal of this vertex as signed normalized bytes,
		/// where -127 is -1 and 127 is 1. The w value is unused padding. The
		/// Normal property reads and writes this as a Vec3.</summary>
		[VertComponent(VertSemantic.Normal, VertFmt.I8Normalized, 4)]
		public SByte4 norm;
		/// <summary>The texture coordinates at this vertex as unsigned
		/// normalized values, where 0 is 0 and 65535 is 1. The UV property
		/// reads and writes this as a Vec2.</summary>
		[VertComponent(VertSemantic.Texcoord, VertFmt.U16Normalized, 2)]
		public UShort2 uv;
		/// <summary>The color of the vertex. If you aren't using it, set it to
		/// white.</summary>
		[VertComponent(VertSemantic.Color, VertFmt.U8Normalized, 4)]
		public Color32 col;

		/// <summary>The normal of this vertex as a Vec3. Setting this clamps
		/// each axis to -1 to 1, so normalize it first!</summary>
		public Vec3 Normal
		{
			get => new Vec3(
				MathF.Max(norm.x / 127.0f, -1),
				MathF.Max(norm.y / 127.0f, -1),
				MathF.Max(norm.z / 127.0f, -1));
			set => norm = new SByte4(PackSNorm8(value.x), PackSNorm8(value.y), PackSNorm8(value.z), 0);
		}

		/// <summary>The texture coordinates at this vertex as a Vec2. Setting
		/// this clamps each axis to 0 to 1.</summary>
		public Vec2 UV
		{
			get => new Vec2(uv.x / 65535.0f, uv.y / 65535.0f);
			set => uv = new UShort2(PackUNorm16(value.x), PackUNorm16(value.y));
		}

		/// <summary>Create a new VertexPacked from the same values a Vertex
		/// uses.</summary>
		/// <param name="position">Location of the Vertex, this is typically
		/// meters in Model space.</param>
		/// <param name="normal">The direction the Vertex is facing. This
		/// should be normalized, each axis gets clamped to -1 to 1.</param>
		/// <param name="textureCoordinates">What part of a texture is this
		/// Vertex anchored to? (0,0) is top left of the texture, and (1,1)
		/// is the bottom right. Values outside of 0-1 get clamped.</param>
		/// <param name="color">The color of the Vertex, a good default here
		/// is white.</param>
		public VertexPacked(Vec3 position, Vec3 normal, Vec2 textureCoordinates, Color32 color)
		{
			pos    = position;
			norm   = default;
			uv     = default;
			col    = color;
			Normal = normal;
			UV     = textureCoordinates;
		}

		static sbyte  PackSNorm8 (float value) { value = Math.Clamp(value, -1, 1); return (sbyte )(value * 127.0f   + (value < 0 ? -0.5f : 0.5f)); }
		static ushort PackUNorm16(float value) { value = Math.Clamp(value,  0, 1); return (ushort)(value * 65535.0f + 0.5f); }
	}

	/// <summary>4 signed bytes, for vertex components like a normal that's
	/// stored as VertFmt.I8Normalized, where -127 is -1 and 127 is 1. This
	/// is here so a vertex struct can hold such a component in a single
	/// field, see VertexPacked for an example.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct SByte4
	{
		/// <summary>X component.</summary>
		public sbyte x;
		/// <summary>Y component.</summary>
		public sbyte y;
		/// <summary>Z component.</summary>
		public sbyte z;
		/// <summary>W component.</summary>
		public sbyte w;

		/// <summary>Creates an SByte4 from its components.</summary>
		/// <param name="x">X component.</param>
		/// <param name="y">Y component.</param>
		/// <param name="z">Z component.</param>
		/// <param name="w">W component.</param>
		public SByte4(sbyte x, sbyte y, sbyte z, sbyte w)
		{
			this.x = x;
			this.y = y;
			this.z = z;
			this.w = w;
		}
	}

	/// <summary>2 unsigned 16 bit values, for vertex components like a
	/// texture coordinate that's stored as VertFmt.U16Normalized, where 0 is
	/// 0 and 65535 is 1. This is here so a vertex struct can hold such a
	/// component in a single field, see VertexPacked for an example.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct UShort2
	{
		/// <summary>X component.</summary>
		public ushort x;
		/// <summary>Y component.</summary>
		public ushort y;

		/// <summary>Creates a UShort2 from its components.</summary>
		/// <param name="x">X component.</param>
		/// <param name="y">Y component.</param>
		public UShort2(ushort x, ushort y)
		{
			this.x = x;
			this.y = y;
		}
	}

	/// <summary>A pretty straightforward 2D rectangle, defined by the top left
	/// corner of the rectangle, and its width/height.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct Rect
	{
		/// <summary>The X axis position of the top left corner of the
		/// rectangle.</summary>
		public float x;
		/// <summary>The Y axis position of the top left corner of the
		/// rectangle.</summary>
		public float y;
		/// <summary>The width of the rectangle.</summary>
		public float width;
		/// <summary>The height of the rectangle.</summary>
		public float height;
		/// <summary>Create a 2D rectangle, defined by the top left  corner of
		/// the rectangle, and its width/height.</summary>
		/// <param name="x">The X axis position of the top left corner of the
		/// rectangle.</param>
		/// <param name="y">The Y axis position of the top left corner of the
		/// rectangle.</param>
		/// <param name="width">The width of the rectangle.</param>
		/// <param name="height">The height of the rectangle.</param>
		public Rect(float x, float y, float width, float height)
		{
			this.x = x;
			this.y = y;
			this.width = width;
			this.height = height;
		}
	}

	public partial struct LinePoint
	{
		/// <summary>This creates and fills out a LinePoint.</summary>
		/// <param name="point">The location of this point on a line.</param>
		/// <param name="color">The Color for this line vertex.</param>
		/// <param name="thickness">The thickness of the line at this vertex.
		/// </param>
		public LinePoint(Vec3 point, Color32 color, float thickness)
		{
			this.pt = point;
			this.thickness = thickness;
			this.color = color;
		}
	}

	/// <summary>A collection of extension methods for the BtnState enum that makes
	/// bit-field checks a little easier.</summary>
	public static class BtnStateExtensions
	{
		/// <summary>Is the button pressed?</summary>
		/// <returns>True if pressed, false if not.</returns>
		public static bool IsActive      (this BtnState state) => (state & BtnState.Active      ) > 0;
		/// <summary>Has the button just been pressed this frame?</summary>
		/// <returns>True if pressed, false if not.</returns>
		public static bool IsJustActive  (this BtnState state) => (state & BtnState.JustActive  ) > 0;
		/// <summary>Has the button just been released this frame?</summary>
		/// <returns>True if released, false if not.</returns>
		public static bool IsJustInactive(this BtnState state) => (state & BtnState.JustInactive) > 0;
		/// <summary>Was a button activation just canceled this frame, ending
		/// without firing because the interactor moved too far away?</summary>
		/// <returns>True if just canceled, false if not.</returns>
		public static bool IsJustCanceled(this BtnState state) => (state & BtnState.JustCanceled) > 0;
		/// <summary>Was the button pressed, released, or canceled this
		/// frame?</summary>
		/// <returns>True if the state just changed this frame, false if not.
		/// </returns>
		public static bool IsChanged(this BtnState state) => (state & BtnState.Changed) > 0;

		/// <summary>Creates a Button State using the current and previous
		/// frame's state! These two states allow us to add the "JustActive"
		/// and "JustInactive" bitflags when changes happen.</summary>
		/// <param name="wasActive">Was it active previously?</param>
		/// <param name="isActive">And is it active currently?</param>
		/// <returns>A bitflag with "Just" events added in!</returns>
		public static BtnState Make(bool wasActive, bool isActive)
		{
			BtnState result = isActive ? BtnState.Active : BtnState.Inactive;
			if (wasActive && !isActive)
				result |= BtnState.JustInactive;
			if (isActive && !wasActive)
				result |= BtnState.JustActive;
			return result;
		}
	}

	/// <summary>A collection of extension methods for the PoseState enum that
	/// makes bit-field checks a little easier.</summary>
	public static class PoseStateExtensions
	{
		/// <summary>Is the pose tracked at all, on either position or
		/// orientation?</summary>
		/// <returns>True if any tracking is present, false if fully lost.</returns>
		public static bool IsTracked    (this PoseState state) => (state & PoseState.Any        ) > 0;
		/// <summary>Is the position an educated guess rather than directly
		/// tracked?</summary>
		/// <returns>True if inferred, false if not.</returns>
		public static bool IsPosInferred(this PoseState state) => (state & PoseState.PosInferred) > 0;
		/// <summary>Is the position actively tracked by the hardware?</summary>
		/// <returns>True if directly known, false if not.</returns>
		public static bool IsPosKnown   (this PoseState state) => (state & PoseState.PosKnown   ) > 0;
		/// <summary>Is the orientation an educated guess rather than directly
		/// tracked?</summary>
		/// <returns>True if inferred, false if not.</returns>
		public static bool IsRotInferred(this PoseState state) => (state & PoseState.RotInferred) > 0;
		/// <summary>Is the orientation actively tracked by the hardware?</summary>
		/// <returns>True if directly known, false if not.</returns>
		public static bool IsRotKnown   (this PoseState state) => (state & PoseState.RotKnown   ) > 0;
	}

	public partial struct Pointer
	{
		/// <summary>Convenience property that turns ray.position and orientation
		/// into a Pose.</summary>
		public Pose Pose => new Pose(ray.position, orientation);
	}

	public unsafe partial struct Mouse
	{
		/// <summary>Ray representing the position and orientation that the
		/// current Input.Mouse.pos is pointing in.</summary>
		public Ray Ray
		{
			get
			{
				Ray ray;
				NativeAPI.ray_from_mouse(pos, &ray);
				return ray;
			}
		}
	}

	/// <summary>A callback for when log events occur.</summary>
	/// <param name="level">The level of severity of this log event.</param>
	/// <param name="text">The text contents of the log event.</param>
	public delegate void LogCallback(LogLevel level, string text);

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	internal delegate void LogCallbackData(IntPtr context, LogLevel level, string text);

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	internal delegate void XRPreSessionCreateCallback(IntPtr context);

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	internal delegate void XRPollEventCallback(IntPtr context, IntPtr XrEventDataBuffer);

	/// <summary>A callback for receiving the pixel data of a screenshot, instead
	/// of saving it directly to a file.</summary>
	/// <param name="data">The pointer to the pixel data, laid out according to
	/// format. A fair warning that the memory *will* be freed once this callback
	/// completes, so if you need to reference this data elsewhere, be sure to
	/// store a copy of it! This is mapped GPU memory and often uncached, so
	/// copy it out before doing any random-access reads.</param>
	/// <param name="format">The pixel format of the data, matching the texFormat
	/// requested when the screenshot was scheduled.</param>
	/// <param name="width">The width of the image, in pixels.</param>
	/// <param name="height">The height of the image, in pixels.</param>
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	public delegate void ScreenshotCallback(IntPtr data, TexFormat format, int width, int height);

	// Internal callback delegate for render_screenshot_capture/viewpoint
	// Takes IntPtr for the pixel buffer since it's a pointer to array data
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	internal delegate void RenderOnScreenshotCallback(IntPtr data, TexFormat format, int width, int height, IntPtr context);

	// Callback for platform_file_picker - uses IntPtr for confirmed and filename
	// because the wrapper handles manual string conversion from pointer+length
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	internal delegate void PickerCallback(IntPtr callback_data, int confirmed, IntPtr filename, int filename_length);

	// Alias for PickerCallback (same signature, used interchangeably)
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	internal delegate void PickerCallbackSz(IntPtr callback_data, int confirmed, IntPtr filename_ptr, int filename_length);

	/// <summary>This is the callback signature for SK.Run's step function. It
	/// receives context data that was passed to SK.Run.</summary>
	/// <param name="stepData">Context data passed to SK.Run.</param>
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	public delegate void AppStep(IntPtr stepData);

	/// <summary>This is the callback signature for SK.Run's shutdown function.
	/// It receives context data that was passed to SK.Run.</summary>
	/// <param name="shutdownData">Context data passed to SK.Run.</param>
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	public delegate void AppShutdown(IntPtr shutdownData);

	/// <summary>A callback for when an asset finishes loading.</summary>
	/// <param name="asset">The asset that finished loading.</param>
	/// <param name="context">User-provided context data.</param>
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	public delegate void AssetOnLoadCallback(IntPtr asset, IntPtr context);

	/// <summary>A callback for generating audio samples procedurally, one
	/// sample at a time. Convenient, but it crosses the interop boundary for
	/// every sample, so for long generations, prefer the buffer overload of
	/// `Sound.Generate`.</summary>
	/// <param name="sampleTime">The time of the sample being generated, in
	/// seconds from the start of the sound.</param>
	/// <returns>The audio sample value, typically in the range of -1 to 1.</returns>
	public delegate float AudioGenerator(float sampleTime);

	/// <summary>A callback for generating a whole buffer of audio samples
	/// at once! Fill the provided buffer completely with values in the -1
	/// to +1 range. frameStart / 48,000 is the time of the buffer's first
	/// frame. For multi-channel sounds the buffer holds frames times
	/// channels interleaved samples, and for mono, frames and samples are
	/// the same thing.</summary>
	/// <param name="samples">Fill this entire buffer with your audio
	/// samples, interleaved when multi-channel.</param>
	/// <param name="frameStart">Index of the buffer's first frame within
	/// the overall sound, at 48,000 frames per second.</param>
	public delegate void AudioBufferGenerator(float[] samples, ulong frameStart);

	/// <summary>The raw native callback shape backing both public generator
	/// delegates, where samples land directly in StereoKit's own buffer.
	/// This is a low-level interop type, so prefer `AudioBufferGenerator`
	/// or `AudioGenerator` with `Sound.Generate`.</summary>
	/// <param name="outSamples">Native pointer to the buffer to fill with
	/// interleaved float samples, frames x channels floats.</param>
	/// <param name="frameStart">Index of the buffer's first frame, at 48,000
	/// frames per second.</param>
	/// <param name="frameCount">Number of frames to fill.</param>
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	public delegate void AudioGeneratorBatch(IntPtr outSamples, ulong frameStart, ulong frameCount);

	/// <summary>Extra parameters for playing a sound with sound_play. This
	/// is the raw native layout, and the public API is SoundPlay.</summary>
	[StructLayout(LayoutKind.Sequential)]
	internal struct sound_play_t
	{
		public float      volume;
		public float      pitch;
		public float      spread;
		public float      delay;
		public float      cutoff;
		public SoundBus   bus;
		public SoundFlags flags;
		public IntPtr     shape_points;
		public int        shape_point_count;
		public float      shape_radius;
	}

	/// <summary>Optional settings for Sound.Play! The default struct plays
	/// a plain point source: full volume trim, normal pitch, no delay, on
	/// the Sfx bus.</summary>
	public struct SoundPlay
	{
		/// <summary>A 0-1 volume trim on top of the Sound's Decibels
		/// loudness. 0 is treated as the default full trim of 1, so use a
		/// tiny value for real silence. Values above 1 amplify, negatives
		/// clamp to 0.</summary>
		public float volume;
		/// <summary>Playback rate multiplier, clamped to 0.25-4. 1 is
		/// normal speed, 2 is twice as fast and an octave up. 0 or less is
		/// treated as 1.</summary>
		public float pitch;
		/// <summary>Apparent size of the source, 0-1. 0 is a point in
		/// space, 1 fills the whole sound field evenly. Great for wind,
		/// rivers and rumble, but keep transients like impacts at 0, since
		/// width smears their attack.</summary>
		public float spread;
		/// <summary>Seconds before the sound actually starts playing,
		/// sample accurate. SoundFlags.PropagationDelay adds
		/// distance/343m/s on top of this.</summary>
		public float delay;
		/// <summary>Low-pass filter cutoff override in Hz for this voice.
		/// 0 uses the automatic distance and direction model.</summary>
		public float cutoff;
		/// <summary>The volume category this sound belongs to,
		/// SoundBus.Sfx when zeroed.</summary>
		public SoundBus bus;
		/// <summary>See SoundFlags!</summary>
		public SoundFlags flags;
		/// <summary>Optional emitter shape, where 1 point is a sphere, and 2
		/// or more is a rounded polyline. The emitter follows the listener
		/// along the shape, so its position becomes the closest point, and
		/// its apparent size grows as the shape fills more of the view,
		/// going fully diffuse inside it. Points are copied at play, max 32.
		/// Null means a point source at the play position.</summary>
		public Vec3[] shape;
		/// <summary>Radius of the shape's sphere or polyline tube, in
		/// meters.</summary>
		public float shapeRadius;
	}

	/// <summary>A callback for when input events occur.</summary>
	/// <param name="source">The source of the input event.</param>
	/// <param name="inputEvent">The state of the input event.</param>
	/// <param name="pointer">Information about the pointer that triggered the event.</param>
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	public delegate void InputEventCallback(InputSource source, BtnState inputEvent, in Pointer pointer);

	/// <summary>Id of a simulated hand pose, for use with
	/// `Input.HandSimPoseRemove`</summary>
	public struct HandSimId
	{
		private int id;
		/// <summary>An id for testing emptiness.</summary>
		public static HandSimId None { get { return new HandSimId { id = 0 }; } }
		
		/// <summary>Compares the equality of two HandSimIds, nothing fancy
		/// here.</summary>
		/// <param name="a">First hand id.</param>
		/// <param name="b">Second hand id.</param>
		/// <returns>a == b</returns>
		public static bool operator == (HandSimId a, HandSimId b) { return a.id == b.id; }
		/// <summary>Compares the equality of two HandSimIds, nothing fancy
		/// here.</summary>
		/// <param name="a">First hand id.</param>
		/// <param name="b">Second hand id.</param>
		/// <returns>a != b</returns>
		public static bool operator != (HandSimId a, HandSimId b) { return a.id != b.id; }
		/// <summary>Same as ==</summary>
		/// <param name="obj">Must be a HandSimId</param>
		/// <returns>Equality.</returns>
		public override bool Equals(object obj)
			=> id.Equals(((HandSimId)obj).id);
		/// <summary>Hash code of the id.</summary>
		/// <returns>Hash code of the id.</returns>
		public override int GetHashCode()
			=> id.GetHashCode();
	}

	/// <summary>This represents an identifier for some item, calculated by
	/// hashing some or all of that item's data! StereoKit frequently uses id
	/// hashes to represent UI elements, and for Material parameter names. See
	/// `UI.StackHash` for creating a UI identifier, or `Hash` for hashing
	/// your own data.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct IdHash : IEquatable<IdHash>
	{
		ulong hash;

		/// <summary>For back compatibility, allows conversion from an IdHash
		/// into a ulong, which may still be used in some parts of the older
		/// API.</summary>
		/// <param name="h">Source id.</param>
		/// <returns>An older style ulong hash.</returns>
		[Obsolete]
		public static implicit operator ulong(IdHash h) => h.hash;
		/// <summary>For back compatibility, allows old ulong hashes to auto
		/// convert to the newer opaque IdHash representation.</summary>
		/// <param name="h">Source id.</param>
		/// <returns>A new style IdHash hash.</returns>
		[Obsolete]
		public static implicit operator IdHash(ulong h) => new IdHash{ hash = h };

		/// <summary>An empty IdHash that represents the unassigned state.</summary>
		public static IdHash None => new IdHash { hash = 0 };

		/// <summary>An equality test.</summary>
		/// <param name="b">Another hash.</param>
		/// <returns>True if equal, false otherwise.</returns>
		public override bool Equals(object b) => (b is IdHash h) ? hash == h.hash : false;
		/// <summary>An equality test.</summary>
		/// <param name="b">Another hash.</param>
		/// <returns>True if equal, false otherwise.</returns>
		public bool Equals(IdHash b) => hash == b.hash;
		/// <summary>Same as ulong.GetHashCode</summary>
		/// <returns>Same as ulong.GetHashCode</returns>
		public override int GetHashCode() => hash.GetHashCode();
		/// <summary>An equality test.</summary>
		/// <param name="a">A hashed id.</param>
		/// <param name="b">A hashed id.</param>
		/// <returns>True if equal, false otherwise.</returns>
		public static bool operator ==(IdHash a, IdHash b) => a.hash == b.hash;
		/// <summary>An inequality test.</summary>
		/// <param name="a">A hashed id.</param>
		/// <param name="b">A hashed id.</param>
		/// <returns>True if unequal, false otherwise.</returns>
		public static bool operator !=(IdHash a, IdHash b) => a.hash != b.hash;
	}

	/// <summary>A bit-flag enum for describing alignment or positioning.
	/// Items can be combined using the '|' operator, like so:
	/// `Align alignment = Align.YTop | Align.XLeft;`
	/// Avoid combining multiple items of the same axis. There are also a
	/// complete list of valid bit flag combinations! These are the values
	/// without an axis listed in their names, 'TopLeft', 'BottomCenter',
	/// etc.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct TextAlign
	{
		private int value;
		private TextAlign(int v) => value = v;
		private TextAlign(TextAlign v) => value = v.value;

		/// <summary>On the x axis, this item should start on the left.</summary>
		public static TextAlign XLeft = new TextAlign(1 << 0);
		/// <summary>On the y axis, this item should start at the top.</summary>
		public static TextAlign YTop = new TextAlign(1 << 1);
		/// <summary>On the x axis, the item should be centered.</summary>
		public static TextAlign XCenter = new TextAlign(1 << 2);
		/// <summary>On the y axis, the item should be centered.</summary>
		public static TextAlign YCenter = new TextAlign(1 << 3);
		/// <summary>On the x axis, this item should start on the right.</summary>
		public static TextAlign XRight = new TextAlign(1 << 4);
		/// <summary>On the y axis, this item should start on the bottom.</summary>
		public static TextAlign YBottom = new TextAlign(1 << 5);
		/// <summary>Center on both X and Y axes. This is a combination of 
		/// XCenter and YCenter.</summary>
		public static TextAlign Center = new TextAlign(XCenter | YCenter);
		/// <summary>Start on the left of the X axis, center on the Y axis. 
		/// This is a combination of XLeft and YCenter.</summary>
		public static TextAlign CenterLeft = new TextAlign(XLeft | YCenter);
		/// <summary>Start on the right of the X axis, center on the Y axis. 
		/// This is a combination of XRight and YCenter.</summary>
		public static TextAlign CenterRight = new TextAlign(XRight | YCenter);
		/// <summary>Center on the X axis, and top on the Y axis. This is a
		/// combination of XCenter and YTop.</summary>
		public static TextAlign TopCenter = new TextAlign(XCenter | YTop);
		/// <summary>Start on the left of the X axis, and top on the Y axis.
		/// This is a combination of XLeft and YTop.</summary>
		public static TextAlign TopLeft = new TextAlign(XLeft | YTop);
		/// <summary>Start on the right of the X axis, and top on the Y axis.
		/// This is a combination of XRight and YTop.</summary>
		public static TextAlign TopRight = new TextAlign(XRight | YTop);
		/// <summary>Center on the X axis, and bottom on the Y axis. This is
		/// a combination of XCenter and YBottom.</summary>
		public static TextAlign BottomCenter = new TextAlign(XCenter | YBottom);
		/// <summary>Start on the left of the X axis, and bottom on the Y
		/// axis. This is a combination of XLeft and YBottom.</summary>
		public static TextAlign BottomLeft = new TextAlign(XLeft | YBottom);
		/// <summary>Start on the right of the X axis, and bottom on the Y
		/// axis.This is a combination of XRight and YBottom.</summary>
		public static TextAlign BottomRight = new TextAlign(XRight | YBottom);

		/// <summary>Allow Flag-like enum behavior.</summary>
		/// <param name="a">First TextAlign</param>
		/// <param name="b">Second TextAlign</param>
		/// <returns>Bitwise operation of a and b.</returns>
		public static TextAlign operator |(TextAlign a, TextAlign b) => new TextAlign(a.value | b.value);
		/// <summary>Allow Flag-like enum behavior.</summary>
		/// <param name="a">First TextAlign</param>
		/// <param name="b">Second TextAlign</param>
		/// <returns>Bitwise operation of a and b.</returns>
		public static TextAlign operator &(TextAlign a, TextAlign b) => new TextAlign(a.value & b.value);
		/// <summary>Allow Flag-like enum behavior.</summary>
		/// <param name="a">First TextAlign</param>
		/// <param name="b">Second TextAlign</param>
		/// <returns>Bitwise operation of a and b.</returns>
		public static TextAlign operator ^(TextAlign a, TextAlign b) => new TextAlign(a.value ^ b.value);
		/// <summary>Allow Flag-like enum behavior.</summary>
		/// <param name="a">First TextAlign</param>
		/// <returns>Bitwise operation of a.</returns>
		public static TextAlign operator ~(TextAlign a) => new TextAlign(~a.value);

		/// <summary>For back compatibility, allows conversion from a TextAlign
		/// into an Align while providing a good obsolescence message for it.
		/// </summary>
		/// <param name="a">Source TextAlign.</param>
		/// <returns>An equivalent Align.</returns>
		[Obsolete("Use Align instead")]
		public static implicit operator Align(TextAlign a) => (Align)a.value;
		/// <summary>For back compatibility, allows conversion from a TextAlign
		/// into a Pivot while providing a good obsolescence message for it.
		/// </summary>
		/// <param name="a">Source TextAlign.</param>
		/// <returns>An equivalent Pivot.</returns>
		[Obsolete("Use Pivot instead")]
		public static implicit operator Pivot(TextAlign a) => (Pivot)a.value;
	}

	/// <summary>A single component of a custom vertex layout, such as a
	/// position or a UV coordinate. A vertex format is described by an array
	/// of these, in the same order the components appear in the vertex data.
	/// Data is always tightly packed, aligned to nothing, so the format
	/// fully describes the vertex layout.
	///
	/// This maps to a compact 4 byte native representation, the properties
	/// here disguise that byte packing.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct VertComponent
	{
		private byte _format;
		private byte _count;
		private byte _semantic;
		private byte _semanticSlot;

		/// <summary>The data format of a single element of this component.
		/// </summary>
		public VertFmt      Format       { get => (VertFmt)_format;        set => _format       = (byte)value; }
		/// <summary>How many format elements this component has, 1-4. A
		/// float3 position would be 3.</summary>
		public int          Count        { get => _count;                  set => _count        = (byte)value; }
		/// <summary>What this component means, this is matched with the
		/// shader's vertex input semantics.</summary>
		public VertSemantic Semantic     { get => (VertSemantic)_semantic; set => _semantic     = (byte)value; }
		/// <summary>Distinguishes multiple components with the same semantic,
		/// like TEXCOORD0 vs TEXCOORD1. Usually 0.</summary>
		public int          SemanticSlot { get => _semanticSlot;           set => _semanticSlot = (byte)value; }

		/// <summary>Describes a single vertex component.</summary>
		/// <param name="semantic">What this component means, this is matched
		/// with the shader's vertex input semantics.</param>
		/// <param name="format">The data format of a single element of this
		/// component.</param>
		/// <param name="count">How many format elements this component has,
		/// 1-4. A float3 position would be 3.</param>
		/// <param name="semanticSlot">Distinguishes multiple components with
		/// the same semantic, like TEXCOORD0 vs TEXCOORD1.</param>
		public VertComponent(VertSemantic semantic, VertFmt format, int count, int semanticSlot = 0)
		{
			_format       = (byte)format;
			_count        = (byte)count;
			_semantic     = (byte)semantic;
			_semanticSlot = (byte)semanticSlot;
		}
	}

	/// <summary>A single keyboard input event, either a key press, a key
	/// release, or one codepoint of insertable text. Events preserve the exact
	/// order they were produced in, including how text and keys interleave.
	/// </summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct KeyboardEvent
	{
		/// <summary>What kind of event this is, and which of the fields below
		/// apply.</summary>
		public KeyboardEventType type;
		/// <summary>The key for press and release events, and none for text
		/// events. Mouse buttons arrive here too, as the mouse key values.
		/// </summary>
		public Key key;
		/// <summary>The modifier keys held when this event was produced. A
		/// modifier's own press event includes itself, its release event does
		/// not.</summary>
		public KeyMod modifiers;
		// The raw UTF-32 codepoint stays private so readers go through Text,
		// where a (char) cast can't truncate codepoints past the BMP.
		private uint character;

		/// <summary>This event's text, as a string. Emoji and other codepoints
		/// outside the Basic Multilingual Plane don't fit in a single C# char,
		/// so this is the safe way to read one. Empty for key events.</summary>
		public string Text => type == KeyboardEventType.Text
			? char.ConvertFromUtf32((int)character)
			: "";
	}

	/// <summary>Native sk_uuid_t: 16 bytes in RFC 4122 order. Guid stores
	/// its bytes differently, so this always converts big-endian.</summary>
	[StructLayout(LayoutKind.Sequential)]
	internal struct NativeUuid
	{
		ulong _bytes0;
		ulong _bytes1;

		internal static NativeUuid FromGuid(Guid guid)
		{
			NativeUuid result = default;
			guid.TryWriteBytes(MemoryMarshal.AsBytes(MemoryMarshal.CreateSpan(ref result, 1)), bigEndian: true, out _);
			return result;
		}

		internal Guid ToGuid()
		{
			NativeUuid copy = this;
			return new Guid(MemoryMarshal.AsBytes(MemoryMarshal.CreateReadOnlySpan(ref copy, 1)), bigEndian: true);
		}
	}

}
