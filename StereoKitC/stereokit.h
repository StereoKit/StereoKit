/* SPDX-License-Identifier: MIT */
/* The authors below grant copyright rights under the MIT license:
 * Copyright (c) 2019-2026 Nick Klingensmith
 * Copyright (c) 2023-2026 Qualcomm Technologies, Inc.
 */

#pragma once

#define SK_VERSION_MAJOR 0
#define SK_VERSION_MINOR 4
#define SK_VERSION_PATCH 0
#define SK_VERSION_PRERELEASE 0

#if defined(__GNUC__) || defined(__clang__)
	#define SK_DEPRECATED __attribute__((deprecated))
	#if defined(_WIN32) && defined(SK_BUILD_SHARED)
		// PE/COFF ignores ELF-style visibility attributes: MinGW/GCC shared
		// builds need real dllexport markers to export the SK_API surface. 
		// SK_BUILD_SHARED is passed PRIVATE to StereoKitC by its CMakeLists.
		#define SK_EXIMPORT __declspec(dllexport)
	#else
		#define SK_EXIMPORT __attribute__((visibility("default")))
	#endif
	#define SK_CONST static const
#elif defined(_MSC_VER)
	#define SK_DEPRECATED __declspec(deprecated)
	#if defined(SK_BUILD_SHARED)
		#define SK_EXIMPORT __declspec(dllexport)
	#else
		#define SK_EXIMPORT
	#endif
	#define SK_CONST extern const __declspec(selectany)
#endif

#ifdef __cplusplus
#define SK_EXTERN extern "C"
#define sk_default(...) = __VA_ARGS__
#define sk_ref(x) x&
#define SK_MakeFlag(enumType) \
inline enumType  operator| (enumType  a, enumType b)        { return static_cast<enumType>(static_cast<int>(a) | static_cast<int>(b)); } \
inline enumType &operator|=(enumType& a, const enumType& b) { a = a | b; return a; } \
inline enumType  operator& (enumType  a, enumType b)        { return static_cast<enumType>(static_cast<int>(a) & static_cast<int>(b)); } \
inline enumType &operator&=(enumType& a, const enumType& b) { a = a & b; return a; } \
inline enumType  operator~ (const enumType& a)              { return static_cast<enumType>(~static_cast<int>(a)); }
#else
#define SK_EXTERN
#define sk_default(...)
#define sk_ref(x) x*
#define SK_MakeFlag(enumType)
#endif

#define SK_API SK_EXTERN SK_EXIMPORT
#define SK_API_S SK_EXTERN SK_EXIMPORT
#define SK_DeclarePrivateType(name) struct _ ## name; typedef struct _ ## name *name;

#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <uchar.h>

#ifdef __cplusplus
namespace sk {
#endif

typedef int32_t  bool32_t;
typedef uint64_t id_hash_t;

/*A 128 bit universally unique identifier, with bytes in the standard
  RFC 4122 order, so they read the same as the usual
  xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx text form. All zeros is the nil
  UUID, which never identifies anything. Windows spatial graph node ids
  use the mixed-endian Windows GUID layout instead, so those aren't
  sk_uuid_t values.*/
typedef struct sk_uuid_t {
	uint8_t bytes[16];
} sk_uuid_t;

/*A 2 component vector composed of floating point values.*/
typedef struct vec2 {
	float x;
	float y;
} vec2;
/*A 3 component vector composed of floating point values. StereoKit's
  coordinate system is right-handed, with +X right, +Y up, and -Z forward,
  and spatial values are in meters.*/
typedef struct vec3 {
	float x;
	float y;
	float z;
} vec3;
/*A 4 component vector composed of floating point values.*/
typedef struct vec4 {
	float x;
	float y;
	float z;
	float w;
} vec4;
/*A rotation quaternion, with x, y and z as the vector part and w as the
  scalar part. The identity rotation is {0,0,0,1}, so a zeroed quat is
  _not_ a valid rotation. Start from `quat_identity` instead.*/
typedef struct quat {
	float x;
	float y;
	float z;
	float w;
} quat;
/*A 4x4 row-major transform matrix. StereoKit uses row vectors, so points
  transform as `point * matrix`, translation lives in `row[3]`, and
  `matrix_mul(a, b)` gives a transform that applies `a` first, then `b`.*/
typedef union matrix {
	/*The matrix as 4 rows of 4 floats.*/
	vec4 row[4];
	/*The same 16 floats, in row-major order.*/
	float m[16];
} matrix;
/*A 2D rectangle, defined by position and dimensions.*/
typedef struct rect_t {
	/*The X position of the rectangle.*/
	float x;
	/*The Y position of the rectangle.*/
	float y;
	/*The width of the rectangle.*/
	float w;
	/*The height of the rectangle.*/
	float h;
} rect_t;
/*A position and a direction indicating a ray through space! This is a
  great tool for intersection testing with geometrical shapes.*/
typedef struct ray_t {
	/*The position or origin point of the ray.*/
	vec3 pos;
	/*The direction the ray is facing. This doesn't need to be normalized,
	  but distances along the ray are then in multiples of its length.*/
	vec3 dir;
} ray_t;
/*An axis aligned bounding box, defined by its center and its full size.*/
typedef struct bounds_t {
	/*The exact center of the box.*/
	vec3 center;
	/*The total size of the box from one side to the other, so the width,
	  height, and depth. This is the full size, not a half extent.*/
	vec3 dimensions;
} bounds_t;
/*A plane stored as the ax + by + cz + d = 0 formula, where the normal is
  a,b,c.*/
typedef struct plane_t {
	/*The direction the plane is facing. `plane_from_points` doesn't
	  normalize this, so don't assume it's unit length.*/
	vec3  normal;
	/*The d in ax + by + cz + d = 0, which is -dot(normal, point) for any
	  point on the plane. With a unit normal, this is the negative of the
	  plane's distance from the origin along its normal.*/
	float d;
} plane_t;
/*A sphere, defined by a center position and a radius.*/
typedef struct sphere_t {
	/*Center of the sphere.*/
	vec3  center;
	/*Distance from the center to the surface of the sphere, in meters. This
	  is the radius, not the diameter.*/
	float radius;
} sphere_t;
/*A convex volume bounded by six planes, like the region a camera can
  see. Each plane's normal is unit length and points inward, so a point is
  inside when dot(normal, point) + d is zero or more for every plane. A
  zeroed frustum contains everything.*/
typedef struct frustum_t {
	/*The bounding planes, in the order left, right, top, bottom, near,
	  far.*/
	plane_t planes[6];
} frustum_t;
/*A position and an orientation, without scale. A zeroed pose has a
  zeroed quat, which isn't a valid rotation, so start from `pose_identity`
  instead.*/
typedef struct pose_t {
	/*Location of the pose, in meters.*/
	vec3 position;
	/*Orientation of the pose, as a rotation from forward (-Z).*/
	quat orientation;
} pose_t;

///////////////////////////////////////////

/*Specifies a type of display mode StereoKit uses, like
  Mixed Reality headset display vs. a PC display, or even just
  rendering to an offscreen surface, or not rendering at all!*/
typedef enum display_mode_ {
	/*Creates an OpenXR instance, and drives display/input
	  through that.*/
	display_mode_mixedreality     = 0,
	/*Creates a flat, Win32 window, and simulates some MR
	  functionality. Great for debugging.*/
	display_mode_flatscreen       = 1,
	/*Not tested yet, but this is meant to run StereoKit
	  without rendering to any display at all. This would allow for
	  rendering to textures, running a server that can do MR related
	  tasks, etc.*/
	display_mode_none             = 2,
} display_mode_;

/*Specifies a type of display mode StereoKit uses, like
  Mixed Reality headset display vs. a PC display, or even just
  rendering to an offscreen surface, or not rendering at all!*/
typedef enum app_mode_ {
	/*No mode has been specified, default behavior will be used. StereoKit will
	  pick XR in this case.*/
	app_mode_none = 0,
	/*Creates an OpenXR or WebXR instance, and drives display/input through
	  that.*/
	app_mode_xr,
	/*Creates a flat window, and simulates some XR functionality. Great for
	  development and debugging.*/
	app_mode_simulator,
	/*Creates a flat window and displays to that, but doesn't simulate XR at
	  all. You will need to control your own camera here. This can be useful
	  if using StereoKit for non-XR 3D applications.*/
	app_mode_window,
	/*No display at all! StereoKit won't even render to a texture unless
	  requested to. This may be good for running tests on a server, or doing
	  graphics related tool or CLI work.*/
	app_mode_offscreen,
} app_mode_;

/*This is used to determine what kind of depth buffer
  StereoKit uses!*/
typedef enum depth_mode_ {
	/*Default mode, uses the OpenXR runtime's preferred depth format. This is
	  typically 16 bit on standalone/battery powered devices like Quest, and
	  32 bit on higher powered platforms like PC. If you need a
	  far view distance even on mobile devices, prefer D32 or Stencil instead.*/
	depth_mode_default = 0,
	/*16 bit depth buffer, this is fast and a good fit for standalone
	  headsets. This is especially important for fast depth based
	  reprojection. Far view distances will suffer here
	  though, so keep your clipping far plane as close as possible.*/
	depth_mode_d16,
	/*32 bit depth buffer, should look great at any distance! 
	  If you must have the best, then this is the best. If you're
	  interested in this one, Stencil may also be plenty for you, as 24
	  bit depth is also pretty peachy.*/
	depth_mode_d32,
	/*24 bit depth buffer with 8 bits of stencil data. 24 bits
	  is generally plenty for a depth buffer, so using the rest for 
	  stencil can open up some nice options! StereoKit has no API for
	  stencil operations yet though.*/
	depth_mode_stencil,
} depth_mode_;

/*What type of color information will the texture contain? A good
  default here is Rgba32, which gives 8-bit sRGB color with alpha!

  Most format names end in a short suffix telling you how the GPU
  interprets the bits when sampled in a shader:

  - no suffix or "un": unsigned normalized. Raw unsigned integers
    get normalized into the [0,1] floating point range on read.
    The default flavor for most color and data formats.
  - "sn": signed normalized. Raw signed integers get normalized
    into the [-1,1] floating point range on read.
  - "ui": unsigned integer. Raw unsigned integers, no
    normalization! Great for IDs, counters, and exact-integer data.
  - "si": signed integer. Raw signed integers, no normalization.
  - "f":  signed float, typically an IEEE half or single precision
    float.
  - "uf": unsigned float, used by some HDR-leaning compact formats
    that can only represent non-negative values.
  - "_srgb": stored in sRGB color space! The GPU auto-converts to
    linear when sampled and back to sRGB when written. Use this
    for images viewed by humans, like photos and UI artwork.
  - "_linear": stored in linear color space, no color-space
    conversion at sample time. Use this for data textures, like
    normals, masks, roughness, and metallic. Any format that is
    _not_ "_srgb" is generally linear.

  Block-compressed formats (BC, ETC, ASTC, PVRTC, ATC) trade a
  little quality for a big drop in memory and bandwidth. Each
  format packs an NxN block of pixels into a fixed payload, so
  cost is measured in bits-per-pixel rather than bits-per-channel.
  Hardware support varies, so prefer BC on desktop/console and ASTC
  on modern mobile. They're sample-only, so you can't render to them.*/
typedef enum tex_format_ {
	/*Default zero value for TexFormat, which isn't a real format. Where a
	  format is optional, this means "none" or "use the default".*/
	tex_format_none = 0,

	/*8-bit sRGB R/G/B/A. The default for human-viewed color
	  images, and a clean match for the Color32 struct! For data
	  textures (normals, masks, rough/metal) use Rgba32Linear
	  instead.*/
	tex_format_rgba32_srgb,
	/*Same as Rgba32Srgb, under its shorter name.*/
	tex_format_rgba32 = tex_format_rgba32_srgb,
	/*8-bit linear R/G/B/A. Use this for data textures (normals,
	  masks, rough/metal) where you don't want the GPU's automatic
	  sRGB conversion getting in the way.*/
	tex_format_rgba32_linear,
	/*8-bit sRGB B/G/R/A. Same as Rgba32Srgb but with R and B
	  swapped to match the byte order some GPUs and Windows
	  swapchains prefer. Most code can stick with Rgba32Srgb!*/
	tex_format_bgra32_srgb,
	/*Same as Bgra32Srgb, under its shorter name.*/
	tex_format_bgra32 = tex_format_bgra32_srgb,
	/*8-bit linear B/G/R/A. Same as Rgba32Linear but with R and B
	  swapped, mostly for compatibility with BGRA-preferring APIs
	  like Windows swapchains.*/
	tex_format_bgra32_linear,

	/*16-bit unsigned-normalized R/G/B/A (64 bpp). Doubling the
	  bit depth over Rgba32 gives much smoother gradients!*/
	tex_format_rgba64un,
	/*Same as Rgba64un, under its shorter name.*/
	tex_format_rgba64    = tex_format_rgba64un,
	/*16-bit signed-normalized R/G/B/A (64 bpp).*/
	tex_format_rgba64sn,
	/*16-bit unsigned-integer R/G/B/A (64 bpp). Great for ID
	  textures, counters, or any discrete-integer data. For [0,1]
	  sampling, use Rgba64un instead.*/
	tex_format_rgba64ui,
	/*16-bit signed-integer R/G/B/A (64 bpp). For [-1,1] sampling,
	  use Rgba64sn instead.*/
	tex_format_rgba64si,
	/*16-bit half-float R/G/B/A (64 bpp). A common HDR render
	  target format, with float RGBA at half the memory of Rgba128.
	  Almost always supported as a render target, so it's a reliable
	  fallback for formats like Rg11b10.*/
	tex_format_rgba64f,

	/*32-bit float R/G/B/A, so 4 single-precision floats per pixel,
	  which is bonkers expensive at 128 bpp! Don't reach for this
	  unless you know _exactly_ what you're doing. Useful for
	  scientific data or compute buffers where you really need full
	  32-bit float precision per channel.*/
	tex_format_rgba128,
	/*Same as Rgba128, with the "f" suffix spelled out.*/
	tex_format_rgba128f  = tex_format_rgba128,

	/*Packed HDR R/G/B as unsigned floats, with 11 bits for R and G,
	  10 for B, and no alpha. A great compact HDR format that holds
	  values way beyond the [0,1] range Rgba32 maxes out at, while
	  still fitting in 32 bpp! Great for HDR render targets and
	  intermediate compute buffers. Not universally supported as a
	  render target, so watch for that!*/
	tex_format_rg11b10,
	/*Same as Rg11b10, with the "uf" suffix spelled out.*/
	tex_format_rg11b10uf = tex_format_rg11b10,
	/*Packed unsigned-normalized R/G/B/A with 10 bits per color
	  channel and 2 bits for alpha. A great presentation format
	  for high bit-depth displays that still fits in 32 bpp, and
	  you get a bit of transparency too! Alpha is effectively
	  on/off/halfway though, so skip this if you need smooth alpha.
	  Not universally supported as a render target!*/
	tex_format_rgb10a2,
	/*Shared-exponent HDR R/G/B with 9-bit mantissa per channel
	  and a 5-bit shared exponent. A compact HDR format that packs
	  values way beyond the [0,1] range into just 32 bpp! No alpha
	  though, and sharing the exponent means all three channels
	  need similar magnitudes, which suits environment maps well.
	  Usually sample-only, since GPUs typically can't render to it.*/
	tex_format_rgb9e5,
	/*Same as Rgb9e5, with the "uf" suffix spelled out.*/
	tex_format_rgb9e5uf  = tex_format_rgb9e5,

	/*8-bit unsigned-normalized single channel. Great when you
	  only need one channel and want to keep memory down.*/
	tex_format_r8,
	/*8-bit signed-normalized single channel. Useful for a single
	  signed value like an elevation difference or signed mask.*/
	tex_format_r8sn,
	/*8-bit unsigned-integer single channel. Good for small IDs,
	  indices, or stencil-like data accessed as exact integers.*/
	tex_format_r8ui,
	/*8-bit signed-integer single channel.*/
	tex_format_r8si,
	/*8-bit sRGB single channel. Useful for single-channel sRGB
	  data like a luminance map that should be linearized before
	  lighting math.*/
	tex_format_r8_srgb,

	/*Two 8-bit unsigned-normalized channels (R, G). Useful for
	  two-component data like compressed normals where the third
	  axis is reconstructed in the shader, or two grayscale
	  signals stored side by side.*/
	tex_format_r8g8,

	/*16-bit unsigned-normalized single channel. A good format for
	  height maps, since it stores a fair bit of information!*/
	tex_format_r16un,
	/*Same as R16un, under its shorter name.*/
	tex_format_r16  = tex_format_r16un,
	/*Same as R16un, under another name.*/
	tex_format_r16u = tex_format_r16un,
	/*16-bit signed-normalized single channel. Good for signed
	  height data or signed distance fields.*/
	tex_format_r16sn,
	/*Same as R16sn, under another name.*/
	tex_format_r16s = tex_format_r16sn,
	/*16-bit unsigned-integer single channel. A great format for
	  index or ID data, since values are accessed as raw
	  integers.*/
	tex_format_r16ui,
	/*16-bit signed-integer single channel. Good for signed
	  integer or ID data.*/
	tex_format_r16si,
	/*16-bit half-float single channel. Good for HDR height/depth
	  data that needs a range beyond what normalized formats give
	  you.*/
	tex_format_r16f,

	/*32-bit unsigned-integer single channel. Useful for counters,
	  IDs, and atomic compute operations.*/
	tex_format_r32ui,
	/*32-bit signed-integer single channel.*/
	tex_format_r32si,
	/*32-bit single-precision float single channel. Treats each
	  pixel as a generic float, so you can do all sorts of strange
	  and interesting things with this! Great for scientific data,
	  signed distance fields, or detailed height fields where 16
	  bits of precision aren't enough.*/
	tex_format_r32f,
	/*Same as R32f, under its shorter name.*/
	tex_format_r32 = tex_format_r32f,

	/*16-bit depth. Not a lot, but it can be enough if your far
	  clipping plane is pretty close. If you're seeing z-fighting,
	  either bring your far clip in or switch to 24/32-bit depth.*/
	tex_format_depth16,
	/*16-bit depth + 8-bit stencil. A compact depth-with-stencil
	  option for when precision needs are modest and memory is
	  tight. If you see z-fighting, step up to Depth24s8 or
	  Depth32s8.*/
	tex_format_depth16s8,
	/*24-bit depth + 8-bit stencil. Depth tracks how close to the
	  camera each pixel is so near objects correctly occlude far
	  ones. Stencil data can be used for clipping effects,
	  deferred rendering, or shadow effects. A sensible default
	  for most scenes!*/
	tex_format_depth24s8,
	/*Same as Depth24s8, under a more general name.*/
	tex_format_depthstencil = tex_format_depth24s8,
	/*32-bit depth. Pretty detailed, and excellent for experiences
	  with very far view distances. No stencil bits though, so if
	  you need stencil too, use Depth32s8 instead.*/
	tex_format_depth32,
	/*32-bit depth + 8-bit stencil (40 bpp). More depth precision
	  than Depth24s8 but heavier on memory. Use this when you need
	  both 32-bit depth precision and a stencil channel for
	  masking effects.*/
	tex_format_depth32s8,

	/*BC1/DXT1 sRGB RGB, no alpha, 4 bpp. Each 4x4 block of pixels
	  gets squished into 8 bytes, so a texture only takes a
	  quarter of Rgba32's memory. Quality is good for opaque
	  diffuse textures, though artifacts can show up in smooth
	  gradients. Widely supported on desktop and console GPUs, but
	  not so much on mobile.*/
	tex_format_bc1_rgb_srgb,
	/*BC1/DXT1 linear RGB, no alpha, 4 bpp. Great for compressed
	  data textures (normals, masks) on desktop and console GPUs.
	  For color images for humans, use Bc1RgbSrgb.*/
	tex_format_bc1_rgb,
	/*BC1/DXT1 sRGB with 1-bit alpha, 4 bpp. Alpha is either fully
	  on or fully off per pixel, which is great for cutout effects
	  like foliage or chain-link fences. Smooth fade-outs will band
	  hard though, so reach for Bc3 or Bc7 for smooth alpha.*/
	tex_format_bc1_rgba_srgb,
	/*BC1/DXT1 linear with 1-bit alpha, 4 bpp. Good for opaque
	  data textures with a sharp cutout mask on desktop and
	  console GPUs. For smooth alpha, reach for Bc3 or Bc7
	  instead.*/
	tex_format_bc1_rgba,
	/*BC2/DXT3 sRGB with explicit 4-bit alpha, 8 bpp. Alpha gets
	  16 discrete levels, which is fine for blocky or dithered alpha
	  but bands hard on smooth gradients. Bc3 is usually a better
	  choice for smooth alpha, and Bc2 is mostly historical.*/
	tex_format_bc2_rgba_srgb,
	/*BC2/DXT3 linear with explicit 4-bit alpha, 8 bpp. Bc3 is
	  usually preferred for smooth alpha gradients, and Bc2 is mostly
	  historical.*/
	tex_format_bc2_rgba,
	/*BC3/DXT5 sRGB color with smooth alpha, 8 bpp. Alpha is
	  BC4-compressed, giving much better gradients than Bc1 or
	  Bc2. A solid default for color-with-alpha textures on
	  desktop and console GPUs!*/
	tex_format_bc3_rgba_srgb,
	/*BC3/DXT5 linear color with smooth alpha, 8 bpp. Great for
	  compressed data textures with alpha (RGBA masks) on desktop
	  and console GPUs.*/
	tex_format_bc3_rgba,
	/*BC4 unsigned-normalized single channel [0,1], 4 bpp. Ideal
	  for compressed grayscale textures like heightmaps, ambient
	  occlusion, or single-channel masks. Quality is excellent for
	  smooth single-channel data.*/
	tex_format_bc4_r,
	/*BC4 signed-normalized single channel [-1,1], 4 bpp. Useful
	  when your data is naturally signed, like signed distance
	  fields or elevation difference maps.*/
	tex_format_bc4_rsn,
	/*BC5 unsigned-normalized two channels, 8 bpp. Effectively two
	  BC4 textures packed together. The standard format for
	  compressed two-channel data on desktop/console, and most
	  commonly used for tangent-space normal maps where the Z
	  component is reconstructed in the shader!*/
	tex_format_bc5_rg,
	/*BC5 signed-normalized two channels ([-1,1] per channel), 8
	  bpp. Useful for signed two-channel data, like normal maps
	  stored as [-1,1] directly rather than the typical [0,1]
	  packed form.*/
	tex_format_bc5_rgsn,
	/*BC6H HDR RGB, unsigned float (positive values only), 8 bpp.
	  16-bit half-float per channel, no alpha. The go-to format
	  for compressing HDR cubemaps and environment maps, since it
	  stores high-dynamic-range data at a fraction of the cost of
	  Rgba64f.*/
	tex_format_bc6h_rgbuf,
	/*BC6H HDR RGB, signed float (can store negative values), 8
	  bpp. 16-bit half-float per channel, no alpha. Use this when
	  your HDR data can contain negatives, like signed spherical
	  harmonics coefficients.*/
	tex_format_bc6h_rgbf,
	/*BC7 sRGB color with full alpha, 8 bpp. The highest-quality
	  BC format, and noticeably better than Bc3 at the same
	  compression ratio. Compression takes longer than Bc3 though,
	  so reach for this when quality matters more than encoding
	  speed.*/
	tex_format_bc7_rgba_srgb,
	/*BC7 linear color with full alpha, 8 bpp. The highest-quality
	  BC format, excellent for compressed RGBA data textures when
	  Bc3 quality isn't enough.*/
	tex_format_bc7_rgba,

	/*ETC1 RGB, no alpha, 4 bpp. Widely supported on older Android
	  devices and OpenGL ES 2.0+ GPUs. Quality is acceptable for
	  diffuse color but it's been superseded, so prefer Etc2 or
	  Astc on newer hardware!*/
	tex_format_etc1_rgb,
	/*ETC1 sRGB RGB, no alpha, 4 bpp. The sRGB counterpart to
	  Etc1Rgb. The GPU converts to linear on sample, so this is
	  the correct choice for color textures.*/
	tex_format_etc1_rgb_srgb,
	/*ETC2 sRGB color with full alpha, 8 bpp. The standard
	  compressed RGBA format on OpenGL ES 3.0+ mobile devices, and
	  mandatory in the spec, so it's widely available. A great
	  default for sRGB color textures on mobile!*/
	tex_format_etc2_rgba_srgb,
	/*ETC2 linear color with full alpha, 8 bpp. Standard
	  compressed format for data textures with alpha on OpenGL ES
	  3.0+ mobile devices.*/
	tex_format_etc2_rgba,
	/*ETC2/EAC single 11-bit unsigned-normalized channel, 4 bpp.
	  The ETC equivalent of Bc4, great for compressed grayscale
	  or heightmap data on mobile GPUs!*/
	tex_format_etc2_r11,
	/*ETC2/EAC two 11-bit unsigned-normalized channels, 8 bpp. The
	  ETC equivalent of Bc5, great for compressed two-channel
	  data like tangent-space normal maps on mobile GPUs!*/
	tex_format_etc2_rg11,
	/*PVRTC1 sRGB RGB, 2 bpp. Used on iOS and other PowerVR GPUs.
	  The 2bpp bitrate is super compact but quality is lower than
	  ETC/BC, so it's best for low-detail or background textures.
	  Requires power-of-two square textures!*/
	tex_format_pvrtc1_rgb_srgb,
	/*PVRTC1 linear RGB, 2 bpp. PowerVR GPUs only, requires
	  power-of-two square textures.*/
	tex_format_pvrtc1_rgb,
	/*PVRTC1 sRGB with full alpha, 4 bpp. The 4bpp variant is
	  higher quality than the 2bpp variants. PowerVR GPUs only,
	  requires power-of-two square textures.*/
	tex_format_pvrtc1_rgba_srgb,
	/*PVRTC1 linear with full alpha, 4 bpp. PowerVR GPUs only,
	  requires power-of-two square textures.*/
	tex_format_pvrtc1_rgba,
	/*PVRTC2 sRGB with full alpha, 4 bpp. An update to PVRTC1 with
	  better quality and fewer restrictions, since it works with
	  non-power-of-two and non-square textures. Still
	  PowerVR-specific though.*/
	tex_format_pvrtc2_rgba_srgb,
	/*PVRTC2 linear with full alpha, 4 bpp. Better quality and
	  more flexible texture sizes than PVRTC1. PowerVR GPUs only.*/
	tex_format_pvrtc2_rgba,
	/*ASTC 4x4 sRGB color with full alpha, 8 bpp. ASTC is the
	  modern mobile-standard compressed format, with excellent
	  quality and broad support. The 4x4 block size is the
	  highest-quality (and largest-size) ASTC variant.*/
	tex_format_astc4x4_rgba_srgb,
	/*ASTC 4x4 linear color with full alpha, 8 bpp. High-quality
	  compressed format for data textures on modern mobile GPUs.*/
	tex_format_astc4x4_rgba,
	/*ASTC 6x6 sRGB color with full alpha, ~3.56 bpp. Larger blocks
	  than Astc4x4 for less than half the memory, at some cost to
	  quality. A good trade for large or low-frequency textures.*/
	tex_format_astc6x6_rgba_srgb,
	/*ASTC 6x6 linear color with full alpha, ~3.56 bpp. The linear
	  counterpart to Astc6x6RgbaSrgb, for data textures.*/
	tex_format_astc6x6_rgba,
	/*ASTC 8x8 HDR color with full alpha, 2 bpp. Compressed HDR on
	  mobile GPUs, and much cheaper than an uncompressed float
	  format. Requires the ASTC HDR extension, which is separate
	  from baseline ASTC support!*/
	tex_format_astc8x8_rgba_hdr,
	/*ATC RGB on Qualcomm Adreno GPUs, 4 bpp. Historical
	  Qualcomm-specific format, so prefer Astc or Etc2 on newer
	  Adreno hardware.*/
	tex_format_atc_rgb,
	/*ATC with alpha on Qualcomm Adreno GPUs, 8 bpp. Historical
	  Qualcomm-specific format, so prefer Astc or Etc2 on newer
	  Adreno hardware.*/
	tex_format_atc_rgba,

	/*NV12 video format, a 2-plane 4:2:0 YUV layout! Plane 1 is a
	  full-resolution Y (luminance) plane at 8 bpp, plane 2 is a
	  half-resolution UV (chrominance) plane with U and V
	  interleaved at 8 bits each. The most common output format
	  from hardware video decoders!*/
	tex_format_nv12,
	/*P010 video format, like NV12 but with 10-bit channels
	  stored in 16-bit fields. Full-resolution 10-bit Y plane plus
	  a half-resolution interleaved 10-bit UV plane. Used for
	  10-bit HDR video!*/
	tex_format_p010,
	/*A 3-plane 4:2:0 YUV layout, where the Y, U, and V planes are
	  each 8 bpp, and U and V are at half resolution. Common in
	  software video decoders but less common from hardware
	  decoders (which usually output NV12).*/
	tex_format_yuv420p,
} tex_format_;

/*This describes the way the display's content blends with
  whatever is behind it. VR headsets are normally Opaque, but some VR
  headsets provide passthrough video, and can support Opaque as well as
  Blend, like the Quest. Optical see-through AR displays like the Magic
  Leap 2 would be Additive.*/
typedef enum display_blend_ {
	/*Default value, when using this as a search type, it will
	  fall back to default behavior which defers to platform
	  preference.*/
	display_blend_none            = 0,
	/*This display is opaque, with no view into the real world!
	  This is equivalent to a VR headset, or a PC screen.*/
	display_blend_opaque          = 1 << 0,
	/*This display is transparent, and adds light on top of
	  the real world. This is equivalent to an optical see-through AR
	  headset, like the Magic Leap 2.*/
	display_blend_additive        = 1 << 1,
	/*This is a physically opaque display, but with a camera
	  passthrough displaying the world behind it anyhow. This would be
	  like a Quest with passthrough, or phone-camera based AR.*/
	display_blend_blend           = 1 << 2,
	/*This matches either transparent display type! Additive
	  or Blend. For use when you just want to see the world behind your
	  application.*/
	display_blend_any_transparent = display_blend_additive | display_blend_blend,
} display_blend_;
SK_MakeFlag(display_blend_);

/*This describes where the origin of the application should be. While these
  origins map closely to OpenXR features, not all runtimes support each
  feature. StereoKit will provide reasonable fallback behavior in the event the
  origin mode isn't directly supported.*/
typedef enum origin_mode_ {
	/*The origin will be at the location of the user's head when the
	  application starts, facing the same direction as the user. This mode
	  is available on all runtimes, and will never fall back to another mode!
	  However, due to variances in underlying behavior, StereoKit may introduce
	  an origin offset to ensure consistent behavior.*/
	origin_mode_local,
	/*The origin will be at the floor beneath where the user starts, facing the
	  direction of the user. If this mode is not natively supported, StereoKit
	  will use the stage mode with an offset. If stage mode is unavailable, it
	  will fall back to local mode with a -1.5 Y axis offset.*/
	origin_mode_floor,
	/*The origin will be at the center of a safe play area or stage that the
	  user or OS has defined, and will face one of the edges of the play
	  area. If this mode is not natively supported, StereoKit will use the 
	  floor origin mode. If floor mode is unavailable, it will fall back to
	  local mode with a -1.5 Y axis offset.*/
	origin_mode_stage,
} origin_mode_;

/*Severity of a log item.*/
typedef enum log_ {
	/*A default log level that indicates it has not yet been
	  set.*/
	log_none = 0,
	/*This is for diagnostic information, where you need to know
	  details about what -exactly- is going on in the system. This
	  info doesn't surface by default.*/
	log_diagnostic,
	/*This is non-critical information, just to let you know
	  what's going on.*/
	log_inform,
	/*Something bad has happened, but it's still within the
	  realm of what's expected.*/
	log_warning,
	/*Danger Will Robinson! Something really bad just happened
	  and needs fixing!*/
	log_error
} log_;

/*When rendering content, you can filter what you're rendering
  by the RenderLayer that they're on. This allows you to draw items that
  are visible in one render, but not another. For example, you may wish
  to draw a player's avatar in a 'mirror' rendertarget, but not in
  the primary display. See `Renderer.LayerFilter` for configuring what
  the primary display renders.
  
  Render layers can also be mixed and matched like bit-flags!

  Note that while this enum is 32 bits wide, render layers are stored
  internally in 16 bits when items are queued for drawing. Only the low
  16 bits are usable as layers, so any custom flags above bit 15 will be
  silently truncated.*/
typedef enum render_layer_ {
	/*The default render layer. All Draw use this layer unless
	  otherwise specified.*/
	render_layer_0                = 1 << 0,
	/*Render layer 1.*/
	render_layer_1                = 1 << 1,
	/*Render layer 2.*/
	render_layer_2                = 1 << 2,
	/*Render layer 3.*/
	render_layer_3                = 1 << 3,
	/*Render layer 4.*/
	render_layer_4                = 1 << 4,
	/*Render layer 5.*/
	render_layer_5                = 1 << 5,
	/*Render layer 6.*/
	render_layer_6                = 1 << 6,
	/*Render layer 7.*/
	render_layer_7                = 1 << 7,
	/*Render layer 8.*/
	render_layer_8                = 1 << 8,
	/*Render layer 9.*/
	render_layer_9                = 1 << 9,
	/*The default VFX layer. StereoKit draws lines, text, and the skybox
	  on this layer, so a filter without it loses the skybox too.*/
	render_layer_vfx              = 1 << 10,
	/*For items that should only be drawn from the first person
	  perspective. By default, this is enabled for renders that
	  are from a 1st person viewpoint.*/
	render_layer_first_person     = 1 << 11,
	/*For items that should only be drawn from the third person
	  perspective. Nothing includes this layer by default, so add it
	  to the capture filter or a render-to filter for 3rd person
	  views.*/
	render_layer_third_person     = 1 << 12,
	/*The default layer for StereoKit's UI. Mesh and model content
	  drawn by the UI system uses this layer, see `UI.RenderLayer`
	  to change it.*/
	render_layer_ui               = 1 << 13,
	/*This is a flag that specifies all possible layers. If you
	  want to render all layers, then this is the layer filter
	  you would use. Note that the primary display defaults to
	  AllFirstPerson instead.*/
	render_layer_all              = 0xFFFF,
	/*Layers 0 through 9, the ones that are free for your app to
	  use. This leaves out Vfx, FirstPerson, ThirdPerson and UI.*/
	render_layer_all_regular      = render_layer_0 | render_layer_1 | render_layer_2 | render_layer_3 | render_layer_4 | render_layer_5 | render_layer_6 | render_layer_7 | render_layer_8 | render_layer_9,
	/*All layers except for the third person layer.*/
	render_layer_all_first_person = render_layer_all & ~render_layer_third_person,
	/*All layers except for the first person layer.*/
	render_layer_all_third_person = render_layer_all & ~render_layer_first_person,
} render_layer_;
SK_MakeFlag(render_layer_);

/*This tells about the app's current focus state, whether it's
  active and receiving input, or if it's backgrounded or hidden. This can
  be important since apps may still run and render when unfocused, as the
  app may still be visible behind the app that _does_ have focus.*/
typedef enum app_focus_ {
	/*This StereoKit app is active, focused, and receiving input
	from the user. Application should behave as normal.*/
	app_focus_active,
	/*This StereoKit app has been unfocused, something may be
	  compositing on top of the app such as an OS dashboard. The app is
	  still visible, but some other thing has focus and is receiving
	  input. You may wish to pause, disable input tracking, or other such
	  things.*/
	app_focus_background,
	/*This app is not rendering currently.*/
	app_focus_hidden,
} app_focus_;

/*StereoKit uses an asynchronous loading system to prevent assets from
  blocking execution! This means that asset loading systems will return
  an asset to you right away, even though it is still being processed
  in the background.
  
  This enum will tell you about what state the asset is currently in,
  so you know what sort of behavior to expect from it.*/
typedef enum asset_state_ {
	/*This asset encountered an issue when parsing the source data. Either
	  the format is unrecognized by StereoKit, or the data may be corrupt.
	  Check the logs for additional details.*/
	asset_state_error_unsupported = -3,
	/*The asset data was not found! This is most likely an issue with a
	  bad file path, or file permissions. Check the logs for additional
	  details.*/
	asset_state_error_not_found   = -2,
	/*An unknown error occurred when trying to load the asset! Check the
	  logs for additional details.*/
	asset_state_error             = -1,
	/*This asset is in its default state. It has not been told to load
	  anything, nor does it have any data!*/
	asset_state_none              =  0,
	/*This asset is currently queued for loading, but hasn't received any
	  data yet. Attempting to access metadata or asset data will result in
	  blocking the app's execution until that data is loaded!*/
	asset_state_loading,
	/*This asset is still loading, but some of the higher level data is
	  already available for inspection without blocking the app.
	  Attempting to access the core asset data will result in blocking the
	  app's execution until that data is loaded!*/
	asset_state_loaded_meta,
	/*This asset is completely loaded without issues, and is ready for
	  use!*/
	asset_state_loaded,
} asset_state_;

/*For performance sensitive areas, or places dealing with large chunks of
  memory, it can be faster to get a reference to that memory rather than
  copying it! However, if this isn't explicitly stated, it isn't necessarily
  clear what's happening. So this enum allows us to visibly specify what type
  of memory reference is occurring.*/
typedef enum memory_ {
	/*The chunk of memory involved here is a reference that is still managed or
	  used by StereoKit! You should _not_ free it, and be extremely cautious
	  about modifying it.*/
	memory_reference,
	/*This memory is now _yours_ and you must free it yourself! Memory has been
	  allocated, and the data has been copied over to it. Pricey! But safe.*/
	memory_copy,
} memory_;

/*When the device StereoKit is running on goes into standby mode, how should
  StereoKit react? Standby here means the OpenXR session is idle, which
  usually happens when the headset is asleep or taken off, not when your app
  is merely hidden or unfocused. Typically the app should pause, stop playing
  sound, and consume as little power as possible, but some scenarios such as
  multiplayer games may need the app to continue running.

  Any mode other than None also sleeps 100ms each frame while a flatscreen
  window (Simulator or Window mode) is unfocused. After a Pause, the first
  frame's `Time.Step` covers the whole pause, so clamp it if you integrate
  physics or animation with it.*/
typedef enum standby_mode_ {
	/*This will let StereoKit pick a mode based on its own preferences, which
	  is currently Pause.*/
	standby_mode_default = 0,
	/*The entire main thread will pause, and wait until the device has come out
	  of standby. Only OpenXR events are processed while paused, so no window
	  events or main thread work run, and audio pauses after half a second.
	  This is the most power efficient mode, and is recommended for the vast
	  majority of apps.*/
	standby_mode_pause = 1,
	/*The main thread will continue to execute, but with roughly 110ms sleeps
	  each frame. This allows the app to continue polling and processing, but
	  reduces power consumption by throttling a bit. This will not disable
	  sound.*/
	standby_mode_slow = 2,
	/*The main thread will continue to execute, with a 33ms sleep each frame.
	  This allows the app to continue polling and processing, but without
	  flooding the CPU with polling work while vsync is no longer the
	  throttle. This will not disable sound, and it also turns off the
	  unfocused flatscreen window sleep.*/
	standby_mode_none = 3
} standby_mode_;

/*StereoKit initialization settings for `sk_init`! A zeroed struct is a
  good start, since StereoKit replaces zero fields with its defaults. The
  string fields are copied by `sk_init`, so yours can be freed right after.
  Strings from `sk_get_settings` belong to StereoKit and are freed by
  `sk_shutdown`.*/
typedef struct sk_settings_t {
	/*Name of the application, and also its identity, so pick something
	  stable and filesystem-safe! It names the folder for saved data like
	  the window position, the Wayland app_id and X11 window class, and the
	  Windows registry key, so renaming it later loses that data. It's also
	  the desktop window's title and the log name, and it's submitted to
	  OpenXR, which caps it at 128 characters. Defaults to "StereoKit
	  App".*/
	const char    *app_name;
	/*Where to look for assets when loading files! Final path will look
	  like '[assets_folder]/[file]', so a trailing '/' is unnecessary.
	  Defaults to "Assets".*/
	const char    *assets_folder;
	/*A CSS-style comma separated list of font families for StereoKit's
	  default font, like "Segoe UI, Arial, sans-serif". The first family
	  that resolves on the system is used, and the rest act as fallbacks
	  for missing glyphs. If this is null, empty, or doesn't resolve,
	  StereoKit uses its own per-platform default.*/
	const char    *default_font_family;
	/*Which operation mode should this app use? Defaults to XR, which falls
	  back to the Simulator if XR fails or is unavailable.*/
	app_mode_      mode;
	/*The display blend you'd prefer, like Opaque for VR, or AnyTransparent
	  to see the world behind your content. This is only a preference, so
	  if the device can't do it, the runtime's preference is used instead.
	  Defaults to None, which uses the runtime's preference, except overlay
	  apps get Blend.*/
	display_blend_ blend_preference;
	/*If the requested mode fails, StereoKit normally falls back to the
	  Simulator. Set this to true to make `sk_init` return false instead.
	  Defaults to false.*/
	bool32_t       no_flatscreen_fallback;
	/*What kind of depth buffer should StereoKit use? The default lets the
	  XR runtime choose, which is typically 16 bit on battery powered
	  devices, and 32 bit on PCs. If the requested mode isn't available,
	  StereoKit falls back to the runtime's preference.*/
	depth_mode_    depth_mode;
	/*The color format of the primary display surface. The default (None)
	  lets the XR runtime choose from a list StereoKit likes, and uses
	  Bgra32 in the Simulator and Window modes. If XR can't provide the
	  requested format, StereoKit falls back to the runtime's preference.*/
	tex_format_    color_format;
	/*The log filter level to start with, so you can filter the logs that
	  happen during initialization. You can change this at runtime too.
	  Defaults to Diagnostic.*/
	log_           log_filter;
	/*If the runtime supports it, should this app run as an overlay on top
	  of other apps? If `blend_preference` is None, an overlay app uses
	  Blend. Check `system_info_t.overlay_app` after init to see whether
	  it worked.*/
	bool32_t       overlay_app;
	/*For overlay apps, the order they're composited in. 0 is first, at the
	  bottom of the stack, and UINT32_MAX is last, on top.*/
	uint32_t       overlay_priority;
	/*Pixel position of the desktop window in the Simulator and Window
	  modes. Setting any of the four flatscreen fields uses them instead of
	  the window location StereoKit saved from the last run.*/
	int32_t        flatscreen_pos_x;
	/*Pixel position of the desktop window in the Simulator and Window
	  modes. Setting any of the four flatscreen fields uses them instead of
	  the window location StereoKit saved from the last run.*/
	int32_t        flatscreen_pos_y;
	/*Pixel width of the desktop window in the Simulator and Window modes.
	  Defaults to 1280. Setting any of the four flatscreen fields uses them
	  instead of the window location StereoKit saved from the last run.*/
	int32_t        flatscreen_width;
	/*Pixel height of the desktop window in the Simulator and Window modes.
	  Defaults to 720. Setting any of the four flatscreen fields uses them
	  instead of the window location StereoKit saved from the last run.*/
	int32_t        flatscreen_height;
	/*In the Simulator and Window modes, ask for the desktop window to
	  start out fullscreen! This is only a request, since window managers
	  can refuse it and browsers wait for a user gesture, so check
	  `window_get_fullscreen` for the real state. Defaults to false.*/
	bool32_t       fullscreen;
	/*Obsolete, this has no effect. StereoKit no longer opens a desktop input
	  window.*/
	bool32_t       disable_desktop_input_window;
	/*Obsolete and ignored, set `standby_mode` to None instead.*/
	bool32_t       disable_unfocused_sleep;
	/*Sets `render_set_scaling` before initialization, so StereoKit doesn't
	  create and then discard a swapchain at the wrong size. Defaults to 1.*/
	float          render_scaling;
	/*Sets `render_set_multisample` before initialization, so StereoKit
	  doesn't create and then discard a swapchain. Defaults to 4.*/
	int32_t        render_multisample;
	/*Where StereoKit's world origin starts out. Defaults to Local, which
	  every runtime supports. Other modes may fall back to a different mode
	  plus an offset, which you can check with `world_get_origin_mode` and
	  `world_get_origin_offset`.*/
	origin_mode_   origin;
	/*If there's nothing in the primary render list for a frame, skip
	  submitting a projection layer to OpenXR for it. Defaults to false.*/
	bool32_t       omit_empty_frames;
	/*How StereoKit behaves while the XR device is in standby, and while a
	  flatscreen window is unfocused. See `standby_mode_` for what each mode
	  does. Defaults to Pause.*/
	standby_mode_  standby_mode;

	/*Android only, and optional even there. A pointer to the JNI's JavaVM.*/
	void          *android_java_vm;  // JavaVM*
	/*Android only. A JNI reference to an android.content.Context for the
	  application, read once during `sk_init`. Apps that load StereoKit as a
	  library, like C# apps, must set this or `sk_init` fails. Pass an
	  Activity (Xamarin and Maui apps use MainActivity.Handle), since other
	  Contexts lose the soft keyboard, window, file picker and permission
	  features.*/
	void          *android_activity; // jobject
} sk_settings_t;

// TODO: v0.4, see if this can be removed
/*Information about a system's capabilities and properties!*/
typedef struct system_info_t {
	/*Width of the display surface, in pixels! For a stereo display, this will
	be the width of a single eye.*/
	int32_t        display_width;
	/*Height of the display surface, in pixels! For a stereo display, this will
	be the height of a single eye.*/
	int32_t        display_height;
	/*Does the device we're currently on have the spatial graph bridge
	extension? The extension is provided through the function
	`World.FromSpatialNode`. This allows OpenXR to talk with certain windows
	APIs, such as the QR code API that provides Graph Node GUIDs for the pose.*/
	bool32_t       spatial_bridge_present;
	/*Always false, StereoKit no longer works with externally provided
	spatial anchors like UWP's `Windows.Perception.Spatial.SpatialAnchor`.
	Obsolete: Always false, perception anchors are no longer supported.*/
	bool32_t       perception_bridge_present;
	/*Does the device we're on have eye tracking support present for input
	purposes? This is _not_ an indicator that the user has given the
	application permission to access this information. See `Input.Gaze` for how
	to use this data.*/
	bool32_t       eye_tracking_present;
	/*Did the app start as an overlay application? False when overlay wasn't
	requested in the settings, or the runtime doesn't support it.*/
	bool32_t       overlay_app;
	/*Does this device support mesh based world occlusion of digital objects?
	Only the XR_MSFT_scene_understanding extension provides this. Check
	`World.OcclusionCapabilities` instead, which covers depth based occlusion
	too.*/
	bool32_t       world_occlusion_present;
	/*Can this device get ray intersections from the environment? If this is
	true, then World.RaycastEnabled can be set to true, and World.Raycast can
	be used. Only the XR_MSFT_scene_understanding extension provides this.*/
	bool32_t       world_raycast_present;
} system_info_t;

/* Provides a reason on why StereoKit has quit.*/
typedef enum quit_reason_ {
	/*Default state when SK has not quit.*/
	quit_reason_none,
	/*The user (or possibly the OS) has explicitly asked to exit the
	  application under normal circumstances.*/
	quit_reason_user,
	/*Some runtime error occurred, causing the application to quit
	  gracefully.*/
	quit_reason_error,
	/*If initialization failed, StereoKit won't run to begin with!*/
	quit_reason_initialization_failed,
	/*The runtime under StereoKit has encountered an issue and has been lost.*/
	quit_reason_session_lost,
} quit_reason_;

SK_API bool32_t      sk_init               (sk_settings_t settings);
SK_API void          sk_set_window         (void *window);
SK_API void          sk_set_window_xam     (void *window);
SK_API void          sk_shutdown           (void);
SK_API void          sk_shutdown_unsafe    (void);
SK_API void          sk_quit               (quit_reason_ quitReason sk_default(quit_reason_user));
SK_API bool32_t      sk_step               (void (*app_step)(void));
SK_API void          sk_run                (void (*app_step)(void), void (*app_shutdown)(void) sk_default(nullptr));
SK_API void          sk_run_data           (void (*app_step)(void *step_data), void *step_data, void (*app_shutdown)(void *shutdown_data), void *shutdown_data);
SK_API bool32_t      sk_is_stepping        (void);
SK_API display_mode_ sk_active_display_mode(void);
SK_API sk_settings_t sk_get_settings       (void);
SK_API system_info_t sk_system_info        (void);
SK_API const char   *sk_version_name       (void);
SK_API uint64_t      sk_version_id         (void);
SK_API app_focus_    sk_app_focus          (void);
SK_API quit_reason_  sk_get_quit_reason    (void);

///////////////////////////////////////////

SK_DeclarePrivateType(window_t);

SK_API window_t      window_get_main          (void);
SK_API bool32_t      window_get_fullscreen    (const window_t window);
SK_API void          window_request_fullscreen(window_t window, bool32_t fullscreen);
SK_API void          window_get_size          (const window_t window, int32_t* out_width_px, int32_t* out_height_px);

///////////////////////////////////////////

/*What type of user motion is the device capable of tracking? For the normal
  fully capable XR headset, this should be 6dof (rotation and translation), but
  more limited headsets may be restricted to 3dof (rotation) and flatscreen
  computers with the simulator off would be none. */
typedef enum device_tracking_ {
	/*No tracking is available! This is likely a flatscreen application, not an
	  XR applicaion.*/
	device_tracking_none = 0,
	/*This tracks rotation only, this may be a limited device without tracking
	  cameras, or could be a more capable headset in a 3dof mode. DoF stands
	  for Degrees of Freedom.*/
	device_tracking_3dof,
	/*This is capable of tracking both the position and rotation of the device,
	  most fully featured XR headsets (such as a Quest) will have this.
	  DoF stands for Degrees of Freedom.*/
	device_tracking_6dof,
} device_tracking_;

/*This describes a type of display hardware!*/
typedef enum display_type_ {
	/*Not a display at all, or the variable hasn't been initialized properly
	  yet.*/
	display_type_none,
	/*This is a stereo display! It has 2 screens, or two sections that display
	  content in stereo, one for each eye. This could be a VR headset, or like
	  a 3D tv.*/
	display_type_stereo,
	/*This is a single flat screen, with no stereo depth. This could be
	  something like either a computer monitor, or a phone with passthrough AR.
	  */
	display_type_flatscreen,
} display_type_;

/*This describes the field of view of a display, in degrees. Each edge is
  an angle away from the forward direction, measured along that edge's own
  axis, so left and bottom are usually negative.*/
typedef struct fov_info_t {
	/*The left edge of the field of view, in degrees.*/
	float left;
	/*The right edge of the field of view, in degrees.*/
	float right;
	/*The top edge of the field of view, in degrees.*/
	float top;
	/*The bottom edge of the field of view, in degrees.*/
	float bottom;
} fov_info_t;

/*A single perspective viewpoint, such as one eye of a display or a depth
  sensor camera.*/
typedef struct view_info_t {
	/*Where this viewpoint is, in world space.*/
	pose_t     pose;
	/*The field of view of this viewpoint, relative to its pose.*/
	fov_info_t fov;
} view_info_t;

SK_API display_type_    device_display_get_type   (void);
SK_API display_blend_   device_display_get_blend  (void);
SK_API bool32_t         device_display_set_blend  (display_blend_ blend);
SK_API bool32_t         device_display_valid_blend(display_blend_ blend);
SK_API float            device_display_get_refresh_rate(void);
SK_API int32_t          device_display_get_width  (void);
SK_API int32_t          device_display_get_height (void);
SK_API fov_info_t       device_display_get_fov            (void);
SK_API fov_info_t       device_display_get_fov_overlap    (void);
SK_API int32_t          device_display_view_count         (void);
SK_API view_info_t      device_display_get_view           (int32_t index);
SK_API frustum_t        device_display_get_frustum        (void);
SK_API frustum_t        device_display_get_frustum_overlap(void);
SK_API device_tracking_ device_get_tracking       (void);
SK_API const char*      device_get_name           (void);
SK_API const char*      device_get_runtime        (void);
SK_API uint64_t         device_get_runtime_version(void);
SK_API const char*      device_get_gpu            (void);
SK_API bool32_t         device_has_eye_gaze       (void);
SK_API bool32_t         device_has_hand_tracking  (void);

///////////////////////////////////////////

/*A list of permissions that StereoKit knows about, each named for the
  feature it unlocks. On some platforms (like Android), these permissions may
  need to be explicitly requested before using certain features. Runtimes
  group features into system permissions differently, so several of these may
  resolve to the same underlying system permission.*/
typedef enum permission_type_ {
	/*For access to microphone data, this is typically an interactive
	  permission that the user will need to explicitly approve.

	  This maps to android.permission.RECORD_AUDIO on Android.*/
	permission_type_microphone,
	/*For access to camera data, this is typically an interactive permission
	  that the user will need to explicitly approve. SK doesn't use this
	  permission internally yet, but is often a useful permission for XR apps.
	  
	  This maps to android.permission.CAMERA on Android.*/
	permission_type_camera,
	/*For access to input quality eye tracking data, this is typically an
	  interactive permission that the user will need to explicitly approve.
	  
	  This maps to android.permission.EYE_TRACKING_FINE on Android XR, but
	  varies per-runtime.*/
	permission_type_eye_input,
	/*For access to per-joint hand tracking data. Some runtimes may have this
	  permission interactive, but many do not.
	  
	  This maps to android.permission.HAND_TRACKING on Android XR, but
	  varies per-runtime.*/
	permission_type_hand_tracking,
	/*For access to facial expression data, this is typically an
	  interactive permission that the user will need to explicitly approve.
	  
	  This maps to android.permission.FACE_TRACKING on Android XR, but
	  varies per-runtime.*/
	permission_type_face_tracking,
	/*For estimating ambient lighting from the user's surroundings, this is
	  what the world lighting source feeds into Lighting.Ambient. This is
	  typically an interactive permission that the user will need to
	  explicitly approve.

	  This maps to android.permission.SCENE_UNDERSTANDING_COARSE on Android
	  XR, but varies per-runtime.*/
	permission_type_ambient_estimation,
	/*For estimating an environment cubemap from the user's surroundings,
	  this is what the world lighting source feeds into Lighting.Reflection.
	  The estimate shows imagery of the user's space, so runtimes may treat
	  it more strictly than ambient estimation. This is typically an
	  interactive permission that the user will need to explicitly approve.

	  This maps to android.permission.SCENE_UNDERSTANDING_FINE on Android XR,
	  but varies per-runtime.*/
	permission_type_reflection_estimation,
	/*For reading depth data about the user's surroundings via Sensor.Depth,
	  useful for things like occlusion. This is typically an interactive
	  permission that the user will need to explicitly approve.

	  This maps to android.permission.SCENE_UNDERSTANDING_FINE on Android XR,
	  but varies per-runtime.*/
	permission_type_depth_sensing,
	/*For creating and persisting spatial anchors in the user's space, via
	  StereoKit's Anchor API. Some runtimes grant this automatically from the
	  manifest entry, while others treat it as an interactive permission.

	  This maps to android.permission.SCENE_UNDERSTANDING_COARSE on Android
	  XR and com.oculus.permission.USE_ANCHOR_API on Meta, but varies
	  per-runtime.*/
	permission_type_anchors,
	/*For detecting walls, floors, tables and other surfaces in the user's
	  space, via `SpatialCapability.PlaneTracking`. This is typically an
	  interactive permission that the user will need to explicitly approve.

	  This maps to android.permission.SCENE_UNDERSTANDING_COARSE on Android
	  XR, but varies per-runtime.*/
	permission_type_plane_tracking,
	/*For detecting QR codes, ArUco markers and AprilTags in the user's
	  space, via the spatial marker capabilities. This is typically an
	  interactive permission that the user will need to explicitly approve.

	  This maps to android.permission.SCENE_UNDERSTANDING_COARSE on Android
	  XR, but varies per-runtime.*/
	permission_type_marker_tracking,
	/*This enum is for tracking the number of value in this enum.*/
	permission_type_max,
} permission_type_;

/*Permissions can be in a variety of states, depending on how users interact
  with them. Sometimes they're automatically granted, user denied, or just
  unknown for the current runtime! A positive value means you're clear to use
  the feature, and a negative value means you're not. Zero is Unknown, where
  StereoKit can't tell, so try the feature and see.*/
typedef enum permission_state_ {
	/*StereoKit knows this permission, but nothing you do at runtime can get
	  it granted. Usually the permission string is missing from the
	  AndroidManifest.xml or equivalent, so check there first. Some runtimes
	  also report this when an administrator or parental control has locked
	  the feature off, which no amount of asking will change. Fix your app's
	  manifest, or work without the feature.*/
	permission_state_unavailable = -5,
	/*The permission was refused, and the system will not prompt for it
	  again. Requesting it is legal, but nothing will happen. Only the user
	  can undo this, from the system's settings. Work without the feature,
	  and if it matters, tell the user where to turn it back on.*/
	permission_state_blocked     = -4,
	/*The permission was refused, but the system is still willing to prompt
	  for it. Not every platform has this state; where the first refusal is
	  final, you'll get blocked instead. You can request it again, ideally at
	  a moment where the user understands why you need it.*/
	permission_state_denied      = -3,
	/*A permission request is in flight, so a dialog may be up, or StereoKit
	  is waiting to see if the system will answer one. This settles on its own
	  once the system answers, or the user dismisses the dialog. Wait, and
	  check back later.*/
	permission_state_requesting  = -2,
	/*This app can use the permission, but hasn't been granted it yet. Ask
	  for it with Permission.Request.*/
	permission_state_capable     = -1,

	/*StereoKit doesn't know about the permission on the current runtime. This
	  happens when the runtime has a unique permission string (or not) and
	  StereoKit doesn't know what it is to look up its current status. There's
	  no reliable action here, try the feature and see if it works.*/
	permission_state_unknown     =  0,
	/*This permission is entirely approved and you can go ahead and use the
	  associated features!*/
	permission_state_granted     =  1,
} permission_state_;

SK_API permission_state_ permission_state         (permission_type_ permission);
SK_API bool32_t          permission_is_interactive(permission_type_ permission);
SK_API void              permission_request       (const permission_type_* in_arr_permissions, int32_t permission_count);

///////////////////////////////////////////

/*A snapshot of how frames have been reaching the display recently, for
  checking performance at runtime. Only the flatscreen app modes present
  through a surface StereoKit can time; in XR and Offscreen this is all
  zeros.*/
typedef struct present_stats_t {
	/*Microseconds from the most recent present call to its first pixel on
	  screen, or 0 when the platform gave no display time for it.*/
	uint64_t        latency_us;
	/*Presents among the last 128 with a known display time.*/
	uint32_t        sample_count;
	/*Of those, how many stayed on screen for two or more refreshes. A
	  repeated frame is a visible hitch.*/
	uint32_t        repeat_count;
} present_stats_t;

SK_API double          time_total_raw        (void);
SK_API float           time_totalf_unscaled  (void);
SK_API double          time_total_unscaled   (void);
SK_API float           time_totalf           (void);
SK_API double          time_total            (void);
SK_API float           time_stepf_unscaled   (void);
SK_API double          time_step_unscaled    (void);
SK_API float           time_stepf            (void);
SK_API double          time_step             (void);
SK_API void            time_scale            (double scale);
SK_API void            time_set_time         (double total_seconds, double frame_elapsed_seconds sk_default(0));
SK_API uint64_t        time_frame            (void);
SK_API uint64_t        time_perf_cpu_us      (void);
SK_API uint64_t        time_perf_gpu_us      (void);
SK_API present_stats_t time_perf_present     (void);

///////////////////////////////////////////

SK_API id_hash_t     hash_string           (const char* str_utf8);
SK_API id_hash_t     hash_string_with      (const char* str_utf8, id_hash_t root);
SK_API id_hash_t     hash_int              (int32_t value);
SK_API id_hash_t     hash_int_with         (int32_t value,        id_hash_t root);

///////////////////////////////////////////

SK_API vec3     vec3_cross                (vec3 a, vec3 b);

SK_API quat     quat_difference           (quat a, quat b);
SK_API quat     quat_lookat               (vec3 from, vec3 at);
SK_API quat     quat_lookat_up            (vec3 from, vec3 at, vec3 up);
SK_API quat     quat_from_angles          (float pitch_x_deg, float yaw_y_deg, float roll_z_deg);
SK_API quat     quat_slerp                (quat a, quat b, float t);
SK_API quat     quat_normalize            (quat a);
SK_API quat     quat_inverse              (quat a);
SK_API quat     quat_mul                  (quat a, quat b);
SK_API vec3     quat_mul_vec              (quat a, vec3 b);
SK_API void     quat_to_axis_angle        (quat a, vec3 *out_axis, float *out_rotation_deg);

SK_API matrix   pose_matrix               (const sk_ref(pose_t) pose, vec3 scale sk_default({1,1,1}));
SK_API matrix   pose_matrix_inv           (pose_t pose, vec3 scale sk_default({1,1,1}));
SK_API void     pose_matrix_out           (const sk_ref(pose_t) pose, matrix* out_result, vec3 scale sk_default({1,1,1}));

SK_API void     matrix_inverse            (const sk_ref(matrix) a, matrix* out_matrix);
SK_API matrix   matrix_invert             (const sk_ref(matrix) a);
SK_API void     matrix_mul                (const sk_ref(matrix) a, const sk_ref(matrix) b, matrix* out_matrix);
SK_API vec3     matrix_transform_pt       (matrix transform, vec3 point);
SK_API vec4     matrix_transform_pt4      (matrix transform, vec4 point);
SK_API vec3     matrix_transform_dir      (matrix transform, vec3 direction);
SK_API ray_t    matrix_transform_ray      (matrix transform, ray_t ray);
SK_API quat     matrix_transform_quat     (matrix transform, quat rotation);
SK_API pose_t   matrix_transform_pose     (matrix transform, pose_t pose);
SK_API matrix   matrix_transpose          (matrix transform);
SK_API vec3     matrix_to_angles          (const sk_ref(matrix) transform);
SK_API matrix   matrix_trs                (vec3 position, quat orientation sk_default({0,0,0,1}), vec3 scale sk_default({1,1,1}));
SK_API matrix   matrix_t                  (vec3 position);
SK_API matrix   matrix_r                  (quat orientation);
SK_API matrix   matrix_s                  (vec3 scale);
SK_API matrix   matrix_ts                 (vec3 position, vec3 scale);
SK_API void     matrix_trs_out            (matrix* out_result, vec3 position, quat orientation sk_default({0,0,0,1}), vec3 scale sk_default({1,1,1}));
SK_API matrix   matrix_perspective        (float fov_degrees, float aspect_ratio, float near_clip, float far_clip);
SK_API matrix   matrix_orthographic       (float width, float height, float near_clip, float far_clip);
SK_API bool32_t matrix_decompose          (const sk_ref(matrix) transform, vec3* out_position, vec3* out_scale, quat* out_orientation);
SK_API vec3     matrix_extract_translation(const sk_ref(matrix) transform);
SK_API vec3     matrix_extract_scale      (const sk_ref(matrix) transform);
SK_API quat     matrix_extract_rotation   (const sk_ref(matrix) transform);
SK_API pose_t   matrix_extract_pose       (const sk_ref(matrix) transform);

SK_API bool32_t ray_intersect_plane       (ray_t ray, vec3 plane_pt, vec3 plane_normal, float* out_t);
SK_API bool32_t ray_from_mouse            (vec2 screen_pixel_pos, ray_t* out_ray);

SK_API plane_t  plane_from_points         (vec3 p1, vec3 p2, vec3 p3);
SK_API plane_t  plane_from_ray            (ray_t ray);

#ifdef __cplusplus
static inline vec2   operator* (vec2 a, float b) { return { a.x * b, a.y * b }; }
static inline vec2   operator* (float b, vec2 a) { return { a.x * b, a.y * b }; }
static inline vec2   operator/ (vec2 a, float b) { return { a.x / b, a.y / b }; }
static inline vec2   operator+ (vec2 a, vec2  b) { return { a.x + b.x, a.y + b.y }; }
static inline vec2   operator- (vec2 a, vec2  b) { return { a.x - b.x, a.y - b.y }; }
static inline vec2   operator+ (vec2 a, float b) { return { a.x + b,   a.y + b }; }
static inline vec2   operator- (vec2 a, float b) { return { a.x - b,   a.y - b }; }
static inline vec2   operator* (vec2 a, vec2  b) { return { a.x * b.x, a.y * b.y }; }
static inline vec2   operator/ (vec2 a, vec2  b) { return { a.x / b.x, a.y / b.y }; }
static inline vec2  &operator+=(vec2 &a, vec2  b) { a.x += b.x; a.y += b.y; return a; }
static inline vec2  &operator-=(vec2 &a, vec2  b) { a.x -= b.x; a.y -= b.y; return a; }
static inline vec2  &operator*=(vec2 &a, float b) { a.x *= b; a.y *= b; return a; }
static inline vec2  &operator/=(vec2 &a, float b) { a.x /= b; a.y /= b; return a; }

static inline vec3   operator* (vec3 a, float b) { return { a.x * b, a.y * b, a.z * b }; }
static inline vec3   operator* (float b, vec3 a) { return { a.x * b, a.y * b, a.z * b }; }
static inline vec3   operator/ (vec3 a, float b) { return { a.x / b, a.y / b, a.z / b }; }
static inline vec3   operator+ (vec3 a, vec3  b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline vec3   operator+ (vec3 a, float b) { return { a.x + b, a.y + b, a.z + b }; }
static inline vec3   operator- (vec3 a, vec3  b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline vec3   operator- (vec3 a, float b) { return { a.x - b, a.y - b, a.z - b }; }
static inline vec3   operator- (vec3 a)          { return { -a.x, -a.y, -a.z }; }
static inline vec3   operator* (vec3 a, vec3  b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static inline vec3   operator/ (vec3 a, vec3  b) { return { a.x / b.x, a.y / b.y, a.z / b.z }; }
static inline vec3  &operator+=(vec3 &a, vec3  b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
static inline vec3  &operator-=(vec3 &a, vec3  b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }
static inline vec3  &operator*=(vec3 &a, float b) { a.x *= b; a.y *= b; a.z *= b; return a; }
static inline vec3  &operator/=(vec3 &a, float b) { a.x /= b; a.y /= b; a.z /= b; return a; }

static inline vec4   operator* (vec4 a, float b) { return { a.x * b, a.y * b, a.z * b, a.w * b }; }
static inline vec4   operator* (float b, vec4 a) { return { a.x * b, a.y * b, a.z * b, a.w * b }; }
static inline vec4   operator+ (vec4 a, vec4  b) { return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }

static inline vec3   operator* (quat a, vec3 b) { return quat_mul_vec(a, b); }
static inline quat   operator* (quat a, quat b) { return quat_mul(a, b); }
static inline matrix operator* (matrix a, matrix b) { matrix result; matrix_mul(a, b, &result); return result; }
static inline vec3   operator* (matrix a, vec3 b) { return matrix_transform_pt(a, b); }
static inline vec4   operator* (matrix a, vec4 b) { return matrix_transform_pt4(a, b); }
#endif

static inline float    vec4_magnitude   (vec4 a) { return sqrtf(a.x*a.x + a.y*a.y + a.z*a.z + a.w*a.w); }
static inline float    vec3_magnitude   (vec3 a) { return sqrtf(a.x*a.x + a.y*a.y + a.z*a.z); }
static inline float    vec2_magnitude   (vec2 a) { return sqrtf(a.x*a.x + a.y*a.y); }
static inline float    vec3_magnitude_sq(vec3 a) { return a.x*a.x + a.y*a.y + a.z*a.z; }
static inline float    vec2_magnitude_sq(vec2 a) { return a.x*a.x + a.y*a.y; }
static inline float    vec3_dot         (vec3 a, vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline float    vec2_dot         (vec2 a, vec2 b) { return a.x*b.x + a.y*b.y; }
static inline float    vec3_distance_sq (vec3 a, vec3 b) { vec3 v = {a.x-b.x, a.y-b.y, a.z-b.z}; return vec3_magnitude_sq(v); }
static inline float    vec2_distance_sq (vec2 a, vec2 b) { vec2 v = {a.x-b.x, a.y-b.y}; return vec2_magnitude_sq(v); }
static inline float    vec3_distance    (vec3 a, vec3 b) { vec3 v = {a.x-b.x, a.y-b.y, a.z-b.z}; return vec3_magnitude(v); }
static inline float    vec2_distance    (vec2 a, vec2 b) { vec2 v = {a.x-b.x, a.y-b.y}; return vec2_magnitude(v); }
static inline vec3     vec3_project     (vec3 a, vec3 onto_b) { float t = vec3_dot(a,onto_b)/vec3_magnitude_sq(onto_b); vec3 v = {onto_b.x*t, onto_b.y*t, onto_b.z*t}; return v; }
static inline vec4     vec4_normalize   (vec4 a) { float imag = 1.0f/vec4_magnitude(a); vec4 v = {a.x*imag, a.y*imag, a.z*imag, a.w*imag}; return v; }
static inline vec3     vec3_normalize   (vec3 a) { float imag = 1.0f/vec3_magnitude(a); vec3 v = {a.x*imag, a.y*imag, a.z*imag}; return v; }
static inline vec2     vec2_normalize   (vec2 a) { float imag = 1.0f/vec2_magnitude(a); vec2 v = {a.x*imag, a.y*imag}; return v; }
static inline vec3     vec3_abs         (vec3 a) { vec3 v = { fabsf(a.x), fabsf(a.y), fabsf(a.z) }; return v; }
static inline vec2     vec2_abs         (vec2 a) { vec2 v = { fabsf(a.x), fabsf(a.y) }; return v; }
static inline vec3     vec3_min         (vec3 a, vec3 b)          { vec3 v = { fminf(a.x, b.x), fminf(a.y, b.y), fminf(a.z, b.z) }; return v; }
static inline vec2     vec2_min         (vec2 a, vec2 b)          { vec2 v = { fminf(a.x, b.x), fminf(a.y, b.y) }; return v; }
static inline vec3     vec3_max         (vec3 a, vec3 b)          { vec3 v = { fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z) }; return v; }
static inline vec2     vec2_max         (vec2 a, vec2 b)          { vec2 v = { fmaxf(a.x, b.x), fmaxf(a.y, b.y) }; return v; }
static inline vec3     vec3_lerp        (vec3 a, vec3 b, float t) { vec3 v = { a.x + (b.x - a.x)*t, a.y + (b.y - a.y)*t, a.z + (b.z - a.z)*t }; return v; }
static inline vec2     vec2_lerp        (vec2 a, vec2 b, float t) { vec2 v = { a.x + (b.x - a.x)*t, a.y + (b.y - a.y)*t }; return v; }
static inline bool32_t vec3_in_radius   (vec3 pt, vec3 center, float radius) { return vec3_distance_sq(center, pt) < radius*radius; }
static inline bool32_t vec2_in_radius   (vec2 pt, vec2 center, float radius) { return vec2_distance_sq(center, pt) < radius*radius; }

SK_CONST float  deg2rad         = 0.01745329252f;
SK_CONST float  rad2deg         = 57.295779513f;
SK_CONST float  cm2m            = 0.01f;
SK_CONST float  mm2m            = 0.001f;
SK_CONST float  m2cm            = 100.f;
SK_CONST float  m2mm            = 1000.f;

SK_CONST vec2   vec2_zero       = { 0,0 };
SK_CONST vec2   vec2_one        = { 1,1 };
SK_CONST vec3   vec3_one        = { 1,1, 1 };
SK_CONST vec3   vec3_zero       = { 0,0, 0 };
SK_CONST vec3   vec3_up         = { 0,1, 0 };
SK_CONST vec3   vec3_forward    = { 0,0,-1 };
SK_CONST vec3   vec3_right      = { 1,0, 0 };
SK_CONST vec3   vec3_unit_x     = { 1,0, 0 };
SK_CONST vec3   vec3_unit_y     = { 0,1, 0 };
SK_CONST vec3   vec3_unit_z     = { 0,0, 1 };
SK_CONST quat   quat_identity   = { 0,0, 0,1 };
SK_CONST matrix matrix_identity = { { {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1} } };
SK_CONST pose_t pose_identity   = { {0,0,0}, {0,0,0,1} };

#define unit_cm(cm) ((cm)*0.01f)
#define unit_mm(mm) ((mm)*0.001f)
#define unit_dmm(dmm, distance) ((dmm)*(distance))

///////////////////////////////////////////

SK_API bool32_t plane_ray_intersect    (plane_t plane, ray_t ray, vec3 *out_pt);
SK_API bool32_t plane_line_intersect   (plane_t plane, vec3 p1, vec3 p2, vec3 *out_pt);
SK_API vec3     plane_point_closest    (plane_t plane, vec3 pt);
SK_API bool32_t sphere_ray_intersect   (sphere_t sphere, ray_t ray, vec3 *out_pt);
SK_API bool32_t sphere_point_contains  (sphere_t sphere, vec3 pt);
SK_API bool32_t bounds_ray_intersect   (bounds_t bounds, ray_t ray, vec3 *out_pt);
SK_API bool32_t bounds_point_contains  (bounds_t bounds, vec3 pt);
SK_API bool32_t bounds_line_contains   (bounds_t bounds, vec3 pt1, vec3 pt2);
SK_API bool32_t bounds_capsule_contains(bounds_t bounds, vec3 pt1, vec3 pt2, float radius);
SK_API bounds_t bounds_grow_to_fit_pt  (bounds_t bounds, vec3 pt);
SK_API bounds_t bounds_grow_to_fit_box (bounds_t bounds, bounds_t box, const matrix *opt_box_transform sk_default(nullptr));
SK_API bounds_t bounds_transform       (bounds_t bounds, matrix transform);
SK_API vec3     ray_point_closest      (ray_t ray, vec3 pt);

SK_API frustum_t frustum_from_view             (view_info_t view, float near_plane, float far_plane);
SK_API frustum_t frustum_from_matrix           (const sk_ref(matrix) view_projection);
SK_API frustum_t frustum_transform             (const sk_ref(frustum_t) frustum, const sk_ref(matrix) transform);
SK_API frustum_t frustum_transform_pose        (const sk_ref(frustum_t) frustum, const sk_ref(pose_t) pose);
SK_API bool32_t  frustum_point_contains        (const sk_ref(frustum_t) frustum, vec3 pt);
SK_API bool32_t  frustum_bounds_contains       (const sk_ref(frustum_t) frustum, bounds_t bounds);
SK_API bool32_t  frustum_bounds_matrix_contains(const sk_ref(frustum_t) frustum, bounds_t bounds, const sk_ref(matrix) transform);
SK_API bool32_t  frustum_sphere_contains       (const sk_ref(frustum_t) frustum, sphere_t sphere);

///////////////////////////////////////////

/*A 32 bit color, with 8 bit r, g, b and a channels in the 0-255 range.
  This is a compact end format for color data in textures and meshes, so
  avoid doing color math with it.*/
typedef struct color32 {
	uint8_t r;
	uint8_t g;
	uint8_t b;
	uint8_t a;
} color32;
/*A color with 4 float channels, r, g, b and a, usually in the 0-1 range.
  This isn't inherently gamma or linear space, but most StereoKit
  functions take gamma space colors, and functions that want linear say
  so.*/
typedef struct color128 {
	float r;
	float g;
	float b;
	float a;
} color128;

SK_API        color128 color_hsv      (float hue, float saturation, float value, float transparency);
SK_API        vec3     color_to_hsv   (color128 color);
SK_API        color128 color_lab      (float l, float a, float b, float transparency);
SK_API        vec3     color_to_lab   (color128 color);
SK_API        color128 color_to_linear(color128 srgb_gamma_correct);
SK_API        color128 color_to_gamma (color128 srgb_linear);

static inline color128 color_lerp     (color128 a, color128 b, float t) { color128 result = {a.r + (b.r - a.r)*t, a.g + (b.g - a.g)*t, a.b + (b.b - a.b)*t, a.a + (b.a - a.a)*t}; return result; }
static inline color32  color_to_32    (color128 a)                      { color32  result = {(uint8_t)(a.r * 255.f), (uint8_t)(a.g * 255.f), (uint8_t)(a.b * 255.f), (uint8_t)(a.a * 255.f)}; return result; }
static inline color32  color_to_32_sat(color128 a)                      { color32  result = {(uint8_t)((a.r<0?0:a.r>1?1:a.r) * 255.f), (uint8_t)((a.g<0?0:a.g>1?1:a.g) * 255.f), (uint8_t)((a.b<0?0:a.b>1?1:a.b) * 255.f), (uint8_t)((a.a<0?0:a.a>1?1:a.a) * 255.f)}; return result; }

static inline color128 color32_to_128 (color32 color) { color128 result = { color.r/255.0f, color.g/255.0f, color.b/255.0f, color.a/255.0f }; return result; }
static inline color32  color32_hex    (uint32_t hex)  { color32  result = {(uint8_t)(hex>>24), (uint8_t)((hex>>16)&0x000000FF), (uint8_t)((hex>>8)&0x000000FF), (uint8_t)(hex&0x000000FF)}; return result; };
static inline color128 color_hex      (uint32_t hex)  { return color32_to_128(color32_hex(hex)); };

#ifdef __cplusplus
static inline color128  operator*(color128 a, float    b) { return { a.r*b,   a.g*b,   a.b*b,   a.a*b   }; }
static inline color128  operator*(color128 a, color128 b) { return { a.r*b.r, a.g*b.g, a.b*b.b, a.a*b.a }; }
#endif

///////////////////////////////////////////

SK_DeclarePrivateType(gradient_t);
SK_DeclarePrivateType(mesh_t);
SK_DeclarePrivateType(tex_t);
SK_DeclarePrivateType(font_t);
SK_DeclarePrivateType(shader_t);
SK_DeclarePrivateType(material_t);
SK_DeclarePrivateType(material_buffer_t);
SK_DeclarePrivateType(model_t);
SK_DeclarePrivateType(sprite_t);
SK_DeclarePrivateType(sound_t);
SK_DeclarePrivateType(anchor_t);
SK_DeclarePrivateType(render_list_t);
SK_DeclarePrivateType(compute_t);
SK_DeclarePrivateType(compute_buffer_t);

///////////////////////////////////////////

typedef struct gradient_key_t {
	color128 color;
	float    position;
} gradient_key_t;

SK_API gradient_t gradient_create     (void);
SK_API gradient_t gradient_create_keys(const gradient_key_t *in_arr_keys, int32_t count);
SK_API void       gradient_add        (gradient_t gradient, color128 color_linear, float position);
SK_API void       gradient_set        (gradient_t gradient, int32_t index, color128 color_linear, float position);
SK_API void       gradient_remove     (gradient_t gradient, int32_t index);
SK_API int32_t    gradient_count      (gradient_t gradient);
SK_API color128   gradient_get        (gradient_t gradient, float at);
SK_API color32    gradient_get32      (gradient_t gradient, float at);
SK_API void       gradient_destroy    (gradient_t gradient);

///////////////////////////////////////////

/*RGB spherical harmonic coefficients up through the 2nd band, a compact
  approximation of environment lighting.

  Coefficient convention: band 0 [0]=constant; band 1 [1]=y, [2]=z, [3]=x;
  band 2 [4]=xy, [5]=yz, [6]=3z^2-1, [7]=xz, [8]=x^2-y^2. All basis signs
  are positive (no Condon-Shortley phase), so a light from above lands as
  a _positive_ [1], and the linear band ([3], [1], [2]) points _toward_
  the brightest region.

  Values are radiance in the orthonormal real SH basis. Basis constants
  are applied at evaluation rather than baked into the coefficients, and
  no cosine lobe is applied. Convolution to irradiance happens when this
  bakes down into StereoKit's shader constants.

  Watch out when importing coefficients from elsewhere, since SH sign
  conventions vary (Condon-Shortley phase), and many libraries (ARCore,
  DirectXMath) flip the odd terms [1],[3],[5],[7] relative to this. If
  imported lighting shows up rotated 180 degrees (up reads as down),
  negate those four coefficients.*/
typedef struct spherical_harmonics_t {
	vec3     coefficients[9];
} spherical_harmonics_t;

/*A directional light source for building spherical_harmonics_t data, see
  sh_create.*/
typedef struct sh_light_t {
	/*Direction _toward_ the light source.*/
	vec3     dir_to;
	/*Color of the light in linear space! Values here can exceed 1.*/
	color128 color;
} sh_light_t;

SK_API spherical_harmonics_t sh_create         (const sh_light_t* in_arr_lights, int32_t light_count);
SK_API void                  sh_brightness     (      spherical_harmonics_t* ref_harmonics, float scale);
SK_API void                  sh_add            (      spherical_harmonics_t* ref_harmonics, vec3 light_dir, vec3 light_color);
SK_API color128              sh_lookup         (const sk_ref(spherical_harmonics_t) harmonics, vec3 normal);
SK_API vec3                  sh_dominant_dir_to(const sk_ref(spherical_harmonics_t) harmonics);
SK_API sh_light_t            sh_dominant_light (const sk_ref(spherical_harmonics_t) harmonics);
SK_API sh_light_t            sh_subtract_light (      spherical_harmonics_t* ref_harmonics, sh_light_t light);

///////////////////////////////////////////

/*This represents a single vertex in a Mesh, and is the easiest way to
describe one! StereoKit converts these into a smaller 24 byte layout
when storing them, see VertexPacked for the details and for a way to
skip the conversion.

The normal is normalized during that conversion, and UVs are stored at
16 bit precision. If you're using the normal to carry some other kind
of data to your shader, the generic `Mesh.SetVerts` stores Vertex
exactly as given, and `Assets.SetVertType` can do that for every new
Mesh.

It's good to fill out all values of a Vertex explicitly, as default
values for the normal (0,0,0) and color (0,0,0,0) will cause your
mesh to appear completely black, or even transparent in most shaders!*/
typedef struct vert_t {
	/*Position of the vertex, in model space coordinates.*/
	vec3    pos;
	/*The normal of this vertex, or the direction the vertex is
	facing. Converting to the packed format, or any other integer normal,
	normalizes this. Float formats store it as given.*/
	vec3    norm;
	/*The texture coordinates at this vertex.*/
	vec2    uv;
	/*The color of the vertex. If you aren't using it, set it to
	white.*/
	color32 col;
} vert_t;

static inline vert_t vert_create(vec3 position, vec3 normal sk_default({ 0,1,0 }), vec2 texture_coordinates sk_default({ 0,0 }), color32 vertex_color sk_default({ 255,255,255,255 })) { vert_t v = { position, normal, texture_coordinates, vertex_color }; return v;  }

/*A 24 byte vertex, and the layout StereoKit stores most Meshes in!
Filling these out yourself and sending them through `Mesh.SetVerts`
skips the conversion that Vertex goes through, which is nice for a Mesh
that changes every frame.

Texture coordinates here only cover the 0-1 range. A Mesh that tiles
or mirrors its texture needs a vertex type with float or half float
texture coordinates instead.*/
typedef struct vert_packed_t {
	/*Position of the vertex, in model space coordinates.*/
	vec3     pos;
	/*The normal of this vertex as signed normalized bytes, where -127
	is -1 and 127 is 1. The 4th value is unused padding.*/
	int8_t   norm[4];
	/*The texture coordinates at this vertex as unsigned normalized
	values, where 0 is 0 and 65535 is 1.*/
	uint16_t uv[2];
	/*The color of the vertex. If you aren't using it, set it to
	white.*/
	color32  col;
} vert_packed_t;

static inline int8_t   vert_pack_snorm8 (float value) { value = value < -1 ? -1 : (value > 1 ? 1 : value); return (int8_t  )(value * 127.0f   + (value < 0 ? -0.5f : 0.5f)); }
static inline uint16_t vert_pack_unorm16(float value) { value = value <  0 ?  0 : (value > 1 ? 1 : value); return (uint16_t)(value * 65535.0f + 0.5f); }
static inline vert_packed_t vert_packed_create(vec3 position, vec3 normal sk_default({ 0,1,0 }), vec2 texture_coordinates sk_default({ 0,0 }), color32 vertex_color sk_default({ 255,255,255,255 })) { vert_packed_t v = { position, { vert_pack_snorm8(normal.x), vert_pack_snorm8(normal.y), vert_pack_snorm8(normal.z), 0 }, { vert_pack_unorm16(texture_coordinates.x), vert_pack_unorm16(texture_coordinates.y) }, vertex_color }; return v; }

/*The data format of a single element of a vertex component. Normalized
  formats map their integer range onto [0,1] (unsigned) or [-1,1] (signed)
  when read by the GPU, other integer formats arrive as integers.*/
typedef enum vert_fmt_ {
	/*Invalid format, this is not a valid value for a component.*/
	vert_fmt_none = 0,
	/*32 bit float.*/
	vert_fmt_f32,
	/*16 bit half float.*/
	vert_fmt_f16,
	/*32 bit signed integer.*/
	vert_fmt_i32,
	/*16 bit signed integer.*/
	vert_fmt_i16,
	/*8 bit signed integer.*/
	vert_fmt_i8,
	/*16 bit signed integer, normalized to [-1,1] on the GPU.*/
	vert_fmt_i16_normalized,
	/*8 bit signed integer, normalized to [-1,1] on the GPU.*/
	vert_fmt_i8_normalized,
	/*32 bit unsigned integer.*/
	vert_fmt_u32,
	/*16 bit unsigned integer.*/
	vert_fmt_u16,
	/*8 bit unsigned integer.*/
	vert_fmt_u8,
	/*16 bit unsigned integer, normalized to [0,1] on the GPU.*/
	vert_fmt_u16_normalized,
	/*8 bit unsigned integer, normalized to [0,1] on the GPU. A color32 is
	  4 of these.*/
	vert_fmt_u8_normalized,
} vert_fmt_;

/*What a vertex component means! This is matched against the semantics
  the shader's vertex inputs declare, so component order in a format
  doesn't need to match the shader's input order.*/
typedef enum vert_semantic_ {
	/*Invalid semantic, this is not a valid value for a component.*/
	vert_semantic_none = 0,
	/*Vertex position, in model space coordinates.*/
	vert_semantic_position,
	/*Direction the vertex is facing.*/
	vert_semantic_normal,
	/*Texture coordinates.*/
	vert_semantic_texcoord,
	/*Vertex color.*/
	vert_semantic_color,
	/*Tangent direction for normal mapping.*/
	vert_semantic_tangent,
	/*Binormal/bitangent direction for normal mapping.*/
	vert_semantic_binormal,
	/*Bone weights for skinning.*/
	vert_semantic_blendweight,
	/*Bone indices for skinning.*/
	vert_semantic_blendindices,
	/*Point size for point rendering.*/
	vert_semantic_psize,
} vert_semantic_;

/*A single component of a custom vertex layout, such as a position or a
  UV coordinate. A vertex format is described by an array of these, in
  the same order the fields appear in the vertex struct. Data is always
  tightly packed, aligned to nothing, so the format fully describes the
  vertex layout.*/
typedef struct vert_component_t {
	/*The data format of a single element, of type vert_fmt_.*/
	uint8_t format;
	/*How many format elements this component has, 1-4. A float3
	  position would be 3.*/
	uint8_t count;
	/*What this component means, of type vert_semantic_. This is matched
	  with the shader's vertex input semantics.*/
	uint8_t semantic;
	/*Distinguishes multiple components with the same semantic, like
	  TEXCOORD0 vs TEXCOORD1. Usually 0.*/
	uint8_t semantic_slot;
} vert_component_t;

static inline vert_component_t vert_component(vert_semantic_ semantic, vert_fmt_ format, int32_t count, int32_t semantic_slot sk_default(0)) { vert_component_t c = { (uint8_t)format, (uint8_t)count, (uint8_t)semantic, (uint8_t)semantic_slot }; return c; }

typedef uint32_t vind_t;

/*Culling is discarding an object from the render pipeline!
  This enum describes how mesh faces get discarded on the graphics
  card. With culling set to none, you can double the number of pixels
  the GPU ends up drawing, which can have a big impact on performance.
  None can be appropriate in cases where the mesh is designed to be
  'double sided'. Front can also be helpful when you want to flip a
  mesh 'inside-out'!*/
typedef enum cull_ {
	/*Discard if the back of the triangle face is pointing
	  towards the camera. This is the default behavior.*/
	cull_back = 0,
	/*Discard if the front of the triangle face is pointing
	  towards the camera. This is opposite the default behavior.*/
	cull_front,
	/*No culling at all! Draw the triangle regardless of which
	  way it's pointing.*/
	cull_none,
} cull_;

/*Bit-flags for controlling mesh data upload behavior.*/
typedef enum mesh_data_ {
	/*No special behavior. Mesh data will be uploaded synchronously with
	  no bounds calculation.*/
	mesh_data_none        = 0,
	/*Calculate mesh bounds from the provided vertices.*/
	mesh_data_calc_bounds = 1 << 0,
	/*Upload mesh data asynchronously on a background thread. Your data is
	  copied first, so you can free it right away, and the mesh is skipped
	  during rendering until the upload completes.*/
	mesh_data_async       = 1 << 1,
} mesh_data_;
SK_MakeFlag(mesh_data_);

SK_API mesh_t       mesh_find            (const char *name);
SK_API mesh_t       mesh_create          (void);
SK_API mesh_t       mesh_copy            (mesh_t mesh);
SK_API void         mesh_set_id          (mesh_t mesh, const char *id);
SK_API const char*  mesh_get_id          (const mesh_t mesh);
SK_API void         mesh_addref          (mesh_t mesh);
SK_API void         mesh_release         (mesh_t mesh);
SK_API asset_state_ mesh_asset_state     (const mesh_t mesh);
SK_API void         mesh_on_load         (mesh_t mesh, void (*asset_on_load_callback)(mesh_t mesh, void *context), void *context);
SK_API void         mesh_on_load_remove  (mesh_t mesh, void (*asset_on_load_callback)(mesh_t mesh, void *context));
SK_API void         mesh_draw            (mesh_t mesh, material_t material, matrix transform, color128 color_linear sk_default({1,1,1,1}), render_layer_ layer sk_default(render_layer_0));
SK_API void         mesh_set_keep_data   (mesh_t mesh, bool32_t keep_data);
SK_API bool32_t     mesh_get_keep_data   (mesh_t mesh);
SK_API void         mesh_set_data        (mesh_t mesh, const vert_t *in_arr_vertices, int32_t vertex_count, const vind_t *in_arr_indices, int32_t index_count, mesh_data_ flags sk_default(mesh_data_calc_bounds), int32_t priority sk_default(0));
SK_API void         mesh_set_data_as     (mesh_t mesh, const vert_component_t *in_arr_type, int32_t component_count, const void *vertex_data, int32_t vertex_count, vert_fmt_ index_type, const void *index_data, int32_t index_count, mesh_data_ flags sk_default(mesh_data_calc_bounds), int32_t priority sk_default(0));
SK_API void         mesh_set_verts       (mesh_t mesh, const vert_t *in_arr_vertices, int32_t vertex_count, bool32_t calculate_bounds sk_default(true));
SK_API bool32_t     mesh_get_verts       (mesh_t mesh, vert_t *out_arr_vertices, int32_t vertex_capacity);
SK_API void         mesh_set_verts_as    (mesh_t mesh, const vert_component_t *in_arr_type, int32_t component_count, const void *vertex_data, int32_t vertex_count, bool32_t calculate_bounds sk_default(true));
SK_API bool32_t     mesh_get_verts_as    (mesh_t mesh, const vert_component_t *in_arr_type, int32_t component_count, void *out_vertex_data, int32_t vertex_capacity);
SK_API void         mesh_get_verts_raw   (mesh_t mesh, vert_component_t **out_arr_type, int32_t *out_component_count, void **out_vertex_data, int32_t *out_vertex_count, memory_ reference_mode);
SK_API int32_t      mesh_get_vert_type   (mesh_t mesh, vert_component_t *out_arr_type, int32_t component_capacity);
SK_API vert_fmt_    mesh_get_ind_type    (mesh_t mesh);
SK_API int32_t      vert_type_stride     (const vert_component_t *in_arr_type, int32_t component_count);
SK_API int32_t      mesh_get_vert_count  (mesh_t mesh);
SK_API void         mesh_set_inds        (mesh_t mesh, const vind_t *in_arr_indices, int32_t index_count);
SK_API bool32_t     mesh_get_inds        (mesh_t mesh, vind_t *out_arr_indices, int32_t index_capacity);
SK_API void         mesh_set_inds_as     (mesh_t mesh, vert_fmt_ index_type, const void *index_data, int32_t index_count);
SK_API bool32_t     mesh_get_inds_as     (mesh_t mesh, vert_fmt_ index_type, void *out_index_data, int32_t index_capacity);
SK_API void         mesh_get_inds_raw    (mesh_t mesh, vert_fmt_ *out_index_type, void **out_index_data, int32_t *out_index_count, memory_ reference_mode);
SK_API int32_t      mesh_get_ind_count   (mesh_t mesh);
SK_API void         mesh_set_draw_inds   (mesh_t mesh, int32_t index_count);
SK_API void         mesh_set_bounds      (mesh_t mesh, const sk_ref(bounds_t) bounds);
SK_API bounds_t     mesh_get_bounds      (mesh_t mesh);
SK_API bool32_t     mesh_has_skin        (mesh_t mesh);
SK_API void         mesh_set_skin        (mesh_t mesh, const uint16_t *in_arr_bone_ids_4, int32_t bone_id_4_count, const vec4 *in_arr_bone_weights, int32_t bone_weight_count, const matrix *in_arr_bone_resting_transforms, int32_t bone_count);
SK_API void         mesh_update_skin     (mesh_t mesh, const matrix *in_arr_bone_transforms, int32_t bone_count);
SK_API bool32_t     mesh_ray_intersect    (mesh_t mesh, ray_t model_space_ray, cull_ cull_mode, ray_t* out_pt, uint32_t* opt_out_start_inds sk_default(nullptr));
SK_API bool32_t     mesh_ray_intersect_bvh(mesh_t mesh, ray_t model_space_ray, cull_ cull_mode, ray_t* out_pt, uint32_t* out_start_inds sk_default(nullptr));
SK_API bool32_t     mesh_get_triangle     (mesh_t mesh, uint32_t triangle_index, vert_t* out_a, vert_t* out_b, vert_t* out_c);

SK_API mesh_t       mesh_gen_plane       (vec2 dimensions, vec3 plane_normal, vec3 plane_top_direction, int32_t subdivisions sk_default(0), bool32_t double_sided sk_default(false));
SK_API mesh_t       mesh_gen_circle      (float diameter,  vec3 plane_normal, vec3 plane_top_direction, int32_t spokes sk_default(16), bool32_t double_sided sk_default(false));
SK_API mesh_t       mesh_gen_cube        (vec3 dimensions, int32_t subdivisions sk_default(0));
SK_API mesh_t       mesh_gen_sphere      (float diameter,  int32_t subdivisions sk_default(4));
SK_API mesh_t       mesh_gen_rounded_cube(vec3 dimensions, float edge_radius, int32_t subdivisions);
SK_API mesh_t       mesh_gen_cylinder    (float diameter,  float depth, vec3 direction, int32_t subdivisions sk_default(16));
SK_API mesh_t       mesh_gen_cone        (float diameter,  float depth, vec3 direction, int32_t subdivisions sk_default(16));
SK_API mesh_t       mesh_create_file     (const char *filename_utf8, int32_t priority sk_default(10));
SK_API mesh_t       mesh_create_mem      (const char *filename_utf8, const void *data, size_t data_size, int32_t priority sk_default(10));

///////////////////////////////////////////

/*Textures come in various types and flavors! These are bit-flags
  that tell StereoKit what type of texture we want, and how the application
  might use it!*/
typedef enum tex_type_ {
	/*A standard color image, without any generated mip-maps.*/
	tex_type_image_nomips  = 1 << 0,
	/*A six sided texture that's used for things like skyboxes,
	  environment maps, and reflection probes. It behaves like a texture
	  array with 6 textures.*/
	tex_type_cubemap       = 1 << 1,
	/*This texture can be rendered to! This is great for textures
	  that might be passed in as a target to Renderer.Blit, or other
	  such situations.*/
	tex_type_rendertarget  = 1 << 2,
	/*This texture contains depth data, not color data! It is writeable, but
	  not readable. This makes it great for zbuffers, but not shadowmaps or
	  other textures that need to be read from later on.*/
	tex_type_depth         = 1 << 3,
	/*Same as Depth, under another name.*/
	tex_type_zbuffer       = 1 << 3,
	/*This texture will generate mip-maps any time the contents
	  change. Mip-maps are a list of textures that are each half the
	  size of the one before them! This is used to prevent textures from
	  'sparkling' or aliasing in the distance.*/
	tex_type_mips          = 1 << 4,
	/*This texture's data will be updated frequently from the
	  CPU (not renders)! This ensures the graphics card stores it
	  someplace where writes are easy to do quickly. Dynamic textures
	  are never compressed, since compression would have to run again
	  on every update.*/
	tex_type_dynamic       = 1 << 5,
	/*This texture contains depth data, not color data! It is writeable and
	  readable. This makes it great for shadowmaps or other textures that need to
	  be read from later on.*/
	tex_type_depthtarget   = 1 << 6,
	/*This texture can be used as a RWTexture in compute shaders.
	  Create it with a format that supports storage images, such as
	  `TexFormat.Rgba128`.*/
	tex_type_compute       = 1 << 7,
	/*A volumetric (3D) texture, sized with width, height, and depth.
	  Volume textures are mutually exclusive with Cubemap and array
	  textures, and don't pair with a zbuffer.*/
	tex_type_volume        = 1 << 8,
	/*A standard color image that also generates mip-maps
	  automatically.*/
	tex_type_image         = tex_type_image_nomips | tex_type_mips,
} tex_type_;
SK_MakeFlag(tex_type_);

/*Flags for texture data: what it holds, how StereoKit should store it on
  the GPU, and how the call that receives it behaves. Each flag means the
  same thing in every function that takes one. With no flags, work happens
  asynchronously on the asset system, using the app wide default
  compression, which starts as quality.*/
typedef enum tex_data_ {
	/*Linear data, like roughness, metalness, or a mask. Compression follows
	  the default, and the call is asynchronous.*/
	tex_data_none              = 0,
	/*Color data stored in sRGB, which is what most color images are. This
	  only applies where the data's format isn't already known, like when
	  decoding an image file. This has the same value `true` had for the
	  older sRGB bool parameter.*/
	tex_data_srgb              = 1 << 0,
	/*A tangent space normal map. This is reserved for dedicated normal map
	  compression, and is treated like linear data for now.*/
	tex_data_normal            = 1 << 1,
	/*The alpha channel is unused, so StereoKit may pick a format without
	  one. HDR data with an alpha channel, like floating point colors, only
	  compresses with this, since compressed HDR formats have no alpha.*/
	tex_data_opaque            = 1 << 2,
	/*Alpha is only a cutout mask, so 1 bit of alpha is enough.*/
	tex_data_cutout            = 1 << 3,
	/*Never compress this texture. Use this for textures you read back on
	  the CPU, or small images that need to stay pixel exact.*/
	tex_data_compress_none     = 1 << 8,
	/*Compress this texture, preferring quality over size. This wins over
	  compress_small, and compress_none wins over this.*/
	tex_data_compress_quality  = 1 << 9,
	/*Compress this texture, preferring a small size over quality.*/
	tex_data_compress_small    = 1 << 10,
	/*Finish the work before the call returns, so the texture is loaded (or
	  failed) right away. Without this, the work happens on the asset system,
	  and the texture keeps its previous content until the new content is
	  ready. Asynchronous calls copy your data first, so blocking avoids that
	  copy, which can be worthwhile for large uploads from a thread that can
	  afford to wait. On the main thread, blocking can cause a hitch.*/
	tex_data_blocking          = 1 << 16,
} tex_data_;
SK_MakeFlag(tex_data_);

/*How does the shader grab pixels from the texture? Or more
  specifically, how does the shader grab colors between the provided
  pixels? If you'd like an in-depth explanation of these topics, check
  out [this exploration of texture filtering](https://bgolus.medium.com/sharper-mipmapping-using-shader-based-supersampling-ed7aadb47bec)
  by graphics wizard Ben Golus.*/
typedef enum tex_sample_ {
	/*Use a linear blend between adjacent pixels, this creates
	  a smooth, blurry look when texture resolution is too low.*/
	tex_sample_linear = 0,
	/*Choose the nearest pixel's color! This makes your texture
	  look like pixel art if you're too close.*/
	tex_sample_point,
	/*This helps reduce texture blurriness when a surface is
	  viewed at an extreme angle!*/
	tex_sample_anisotropic
} tex_sample_;

/*When sampling from a texture with comparison enabled, the sampler
  compares the sampled texel value against a reference value and returns
  a 0 or 1 based on the result. This is primarily useful for shadow
  mapping techniques, where a depth texture is sampled to determine if a
  surface is in shadow.*/
typedef enum tex_sample_comp_ {
	/*No comparison is performed, the texture is sampled normally.
	  This is the default behavior for most textures.*/
	tex_sample_comp_none = 0,
	/*Returns 1 if the reference value is less than the sampled
	  texel value.*/
	tex_sample_comp_less,
	/*Returns 1 if the reference value is less than or equal to
	  the sampled texel value.*/
	tex_sample_comp_less_or_eq,
	/*Returns 1 if the reference value is greater than the sampled
	  texel value.*/
	tex_sample_comp_greater,
	/*Returns 1 if the reference value is greater than or equal to
	  the sampled texel value.*/
	tex_sample_comp_greater_or_eq,
	/*Returns 1 if the reference value is equal to the sampled
	  texel value.*/
	tex_sample_comp_equal,
	/*Returns 1 if the reference value is not equal to the sampled
	  texel value.*/
	tex_sample_comp_not_equal,
	/*Always returns 1, regardless of values.*/
	tex_sample_comp_always,
	/*Always returns 0, regardless of values.*/
	tex_sample_comp_never,
} tex_sample_comp_;

/*What happens when the shader asks for a texture coordinate
  that's outside the texture?? Believe it or not, this happens plenty
  often!*/
typedef enum tex_address_ {
	/*Wrap the UV coordinate around to the other side of the
	  texture! This is basically like a looping texture, and is an
	  excellent default. If you can see weird bits of color at the edges
	  of your texture, this may be due to Wrap blending the color with
	  the other side of the texture, Clamp may be better in such cases.*/
	tex_address_wrap = 0,
	/*Clamp the UV coordinates to the edge of the texture!
	  This'll create color streaks that continue to forever. This is
	  actually really great for non-looping textures that you know will
	  always be accessed on the 0-1 range.*/
	tex_address_clamp,
	/*Like Wrap, but it reflects the image each time! Who needs
	  this? I'm not sure!! But the graphics card can do it, so now you
	  can too!*/
	tex_address_mirror,
} tex_address_;

SK_API tex_t        tex_find                (const char *id);
SK_API tex_t        tex_create              (tex_type_ type sk_default(tex_type_image), tex_format_ format sk_default(tex_format_rgba32));
SK_API tex_t        tex_create_rendertarget (int32_t width, int32_t height, int32_t msaa sk_default(1), tex_format_ color_format sk_default(tex_format_rgba32), tex_format_ depth_format sk_default(tex_format_depth16));
SK_API tex_t        tex_create_color32      (const color32  *in_arr_data, int32_t width, int32_t height, tex_data_ flags sk_default(tex_data_srgb));
SK_API tex_t        tex_create_color128     (const color128 *in_arr_data, int32_t width, int32_t height, tex_data_ flags sk_default(tex_data_srgb));
SK_API tex_t        tex_create_mem          (const void *data, size_t data_size,                  tex_data_ flags sk_default(tex_data_srgb), int32_t priority sk_default(10));
SK_API tex_t        tex_create_file         (const char *file_utf8,                         tex_data_ flags sk_default(tex_data_srgb), int32_t priority sk_default(10));
SK_API tex_t        tex_create_file_arr     (const char **in_arr_files, int32_t file_count, tex_data_ flags sk_default(tex_data_srgb), int32_t priority sk_default(10));
SK_API tex_t        tex_create_cubemap_file (const char *cubemap_file_utf8,                 tex_data_ flags sk_default(tex_data_srgb), int32_t priority sk_default(10));
SK_API tex_t        tex_create_cubemap_files(const char **in_arr_cube_face_file_xxyyzz,     tex_data_ flags sk_default(tex_data_srgb), int32_t priority sk_default(10));
SK_API tex_t        tex_copy                (const tex_t texture, tex_type_ type sk_default(tex_type_image), tex_format_ format sk_default(tex_format_none), tex_data_ flags sk_default(tex_data_srgb), tex_t into sk_default(nullptr));
SK_API bool32_t     tex_gen_mips            (tex_t texture);
SK_API void         tex_set_id              (tex_t texture, const char *id);
SK_API const char*  tex_get_id              (const tex_t texture);
SK_API void         tex_set_fallback        (tex_t texture, tex_t fallback);
SK_API void         tex_set_surface         (tex_t texture, void *native_surface, tex_type_ type, int64_t native_fmt, int32_t width, int32_t height, int32_t surface_count, int32_t multisample sk_default(1));
SK_API void*        tex_get_surface         (tex_t texture);
SK_API tex_t        tex_create_from_hardware_buffer(void *hardware_buffer, bool32_t owns_buffer sk_default(false));
SK_API void*        tex_get_hardware_buffer (tex_t texture);
SK_API void         tex_addref              (tex_t texture);
SK_API void         tex_release             (tex_t texture);
SK_API asset_state_ tex_asset_state         (const tex_t texture);
SK_API void         tex_on_load             (tex_t texture, void (*asset_on_load_callback)(tex_t texture, void *context), void *context);
SK_API void         tex_on_load_remove      (tex_t texture, void (*asset_on_load_callback)(tex_t texture, void *context));
SK_API void         tex_set_colors          (tex_t texture, int32_t width, int32_t height, const void *data,                                                                   tex_data_ flags sk_default(tex_data_srgb), tex_format_ data_format sk_default(tex_format_none), int32_t priority sk_default(10));
SK_API void         tex_set_color_arr       (tex_t texture, int32_t width, int32_t height, const void* const* array_data, int32_t array_count,                    int32_t multisample sk_default(1), tex_data_ flags sk_default(tex_data_srgb), tex_format_ data_format sk_default(tex_format_none), int32_t priority sk_default(10));
SK_API void         tex_set_color_arr_mips  (tex_t texture, int32_t width, int32_t height, const void* const* array_data, int32_t array_count, int32_t mip_count, int32_t multisample sk_default(1), tex_data_ flags sk_default(tex_data_srgb), tex_format_ data_format sk_default(tex_format_none), int32_t priority sk_default(10));
SK_API void         tex_set_size            (tex_t texture, int32_t width, int32_t height, int32_t depth sk_default(1), int32_t array_count sk_default(1), int32_t multisample sk_default(1));
SK_API void         tex_set_colors_3d       (tex_t texture, int32_t width, int32_t height, int32_t depth, const void *data,                                                    tex_data_ flags sk_default(tex_data_srgb), tex_format_ data_format sk_default(tex_format_none), int32_t priority sk_default(10));
SK_API void         tex_set_mem             (tex_t texture, const void* data, size_t data_size, tex_data_ flags sk_default(tex_data_srgb), int32_t priority sk_default(10));
SK_API void         tex_add_zbuffer         (tex_t texture, tex_format_ format sk_default(tex_format_depthstencil));
SK_API void         tex_set_zbuffer         (tex_t texture, tex_t depth_texture);
SK_API tex_t        tex_get_zbuffer         (tex_t texture);
SK_API void         tex_get_data            (tex_t texture, void *out_data, size_t data_size, int32_t mip_level sk_default(0));
SK_API tex_t        tex_gen_color           (color128 color, int32_t width, int32_t height, tex_type_ type sk_default(tex_type_image), tex_format_ format sk_default(tex_format_rgba32));
SK_API tex_t        tex_gen_particle        (int32_t width, int32_t height, float roundness sk_default(1), gradient_t gradient_linear sk_default(nullptr));
SK_API tex_t        tex_gen_cubemap         (const gradient_t gradient, vec3 gradient_dir, int32_t resolution);
SK_API tex_t        tex_gen_cubemap_sh      (const sk_ref(spherical_harmonics_t) lookup, int32_t face_size, float light_spot_size_pct sk_default(0), float light_spot_intensity sk_default(6));
SK_API tex_t        tex_gen_cubemap_reflection(tex_t source_cubemap, tex_t into sk_default(nullptr), int32_t max_resolution sk_default(64), tex_data_ flags sk_default(tex_data_none));
SK_API tex_format_  tex_get_format          (tex_t texture);
SK_API tex_format_  tex_get_input_format    (tex_t texture);
SK_API int32_t      tex_get_width           (tex_t texture);
SK_API int32_t      tex_get_height          (tex_t texture);
SK_API int32_t      tex_get_depth           (tex_t texture);
SK_API int32_t      tex_get_array_count     (tex_t texture);
SK_API tex_type_    tex_get_type            (tex_t texture);
SK_API void         tex_set_sample          (tex_t texture, tex_sample_ sample sk_default(tex_sample_linear));
SK_API tex_sample_  tex_get_sample          (tex_t texture);
SK_API void             tex_set_sample_comp (tex_t texture, tex_sample_comp_ compare sk_default(tex_sample_comp_none));
SK_API tex_sample_comp_ tex_get_sample_comp (tex_t texture);
SK_API void         tex_set_address         (tex_t texture, tex_address_ address_mode sk_default(tex_address_wrap));
SK_API tex_address_ tex_get_address         (tex_t texture);
SK_API void         tex_set_anisotropy      (tex_t texture, int32_t anisotropy_level sk_default(4));
SK_API int32_t      tex_get_anisotropy      (tex_t texture);
SK_API int32_t      tex_get_mips            (tex_t texture);
SK_API void         tex_set_loading_fallback(tex_t loading_texture);
SK_API void         tex_set_error_fallback  (tex_t error_texture);
SK_API void         tex_set_compression_default(tex_data_ compression);
SK_API tex_data_    tex_get_compression_default(void);
SK_API size_t       tex_format_size         (tex_format_ format, int32_t width, int32_t height);
SK_API spherical_harmonics_t tex_get_cubemap_lighting(tex_t cubemap_texture);
SK_API void                  tex_set_cubemap_lighting(tex_t cubemap_texture, const sk_ref(spherical_harmonics_t) lighting_info);

///////////////////////////////////////////

SK_API font_t       font_find               (const char *id);
SK_API font_t       font_create             (const char *file_utf8);
SK_API font_t       font_create_files       (const char **in_arr_files, int32_t file_count);
SK_API void         font_set_id             (font_t font, const char* id);
SK_API const char*  font_get_id             (const font_t font);
SK_API void         font_addref             (font_t font);
SK_API void         font_release            (font_t font);
SK_API tex_t        font_get_tex            (font_t font);
SK_API font_t       font_create_family      (const char *font_family);


///////////////////////////////////////////

SK_API shader_t     shader_find             (const char *id);
SK_API shader_t     shader_create_file      (const char *filename_utf8);
SK_API shader_t     shader_create_mem       (const void *data, size_t data_size);
SK_API void         shader_set_id           (shader_t shader, const char *id);
SK_API const char*  shader_get_id           (const shader_t shader);
SK_API const char*  shader_get_name         (shader_t shader);
SK_API void         shader_addref           (shader_t shader);
SK_API void         shader_release          (shader_t shader);

///////////////////////////////////////////

/*Describes the access mode of a ComputeBuffer for use in compute
  shaders.*/
typedef enum compute_buffer_type_ {
	/*Read-only from compute shaders. Maps to StructuredBuffer<T>
	  in HLSL.*/
	compute_buffer_type_read      = 1,
	/*Read-write from compute shaders. Maps to
	  RWStructuredBuffer<T> in HLSL.*/
	compute_buffer_type_readwrite = 2,
} compute_buffer_type_;

///////////////////////////////////////////

/*Also known as 'alpha' for those in the know. But there's
  actually more than one type of transparency in rendering! The
  horrors. We're keepin' it fairly simple for now, so you get four
  options!*/
typedef enum transparency_ {
	/*Not actually transparent! This is opaque! Solid! It's
	  the default option, and it's the fastest option! Opaque objects
	  write to the z-buffer, they occlude pixels behind them, and they
	  can be used as input to important Mixed Reality features like
	  Late Stage Reprojection that'll make your view more stable!*/
	transparency_none = 1,
	/*Also known as Alpha To Coverage, this mode uses MSAA samples to
	  create transparency. This works with a z-buffer and therefore
	  functionally behaves more like an opaque material, but has a
	  quantized number of "transparent values" it supports rather than
	  a full range of  0-255 or 0-1. For 4x MSAA, this will give only
	  4 different transparent values, 8x MSAA only 8, etc.
	  From a performance perspective, MSAA usually is only costly
	  around triangle edges, but using this mode, MSAA is used for the
	  whole triangle.*/
	transparency_msaa = 2,
	/*This will blend with the pixels behind it. This is 
	  transparent! You may not want to write to the z-buffer, and it's
	  slower than opaque materials.*/
	transparency_blend = 3,
	/*This will straight up add the pixel color to the color
	  buffer! This usually looks -really- glowy, so it makes for good
	  particles or lighting effects.*/
	transparency_add = 4,
} transparency_;

/*Depth test describes how this material looks at and responds
  to depth information in the zbuffer! The default is Less, which means
  if the material pixel's depth is Less than the existing depth data,
  (basically, is this in front of some other object) it will draw that
  pixel. Similarly, Greater would only draw the material if it's
  'behind' the depth buffer. Always would just draw all the time, and
  not read from the depth buffer at all.*/
typedef enum depth_test_ {
	/*Default behavior, pixels behind the depth buffer will be
	  discarded, and pixels in front of it will be drawn.*/
	depth_test_less = 0,
	/*Pixels behind the depth buffer will be discarded, and
	  pixels in front of, or at the depth buffer's value it will be
	  drawn. This could be great for things that might be sitting
	  exactly on a floor or wall.*/
	depth_test_less_or_eq,
	/*Pixels in front of the zbuffer will be discarded! This
	  is opposite of how things normally work. Great for drawing
	  indicators that something is occluded by a wall or other
	  geometry.*/
	depth_test_greater,
	/*Pixels in front of (or exactly at) the zbuffer will be
	  discarded! This is opposite of how things normally work. Great
	  for drawing indicators that something is occluded by a wall or
	  other geometry.*/
	depth_test_greater_or_eq,
	/*Only draw pixels if they're at exactly the same depth as
	  the zbuffer!*/
	depth_test_equal,
	/*Draw any pixel that's not exactly at the value in the
	  zbuffer.*/
	depth_test_not_equal,
	/*Don't look at the zbuffer at all, just draw everything,
	  always, all the time! At this point, the order at which the mesh
	  gets drawn will be  super important, so don't forget about
	  `Material.QueueOffset`!*/
	depth_test_always,
	/*Never draw a pixel, regardless of what's in the zbuffer.
	  I can think of better ways to do this, but uhh, this is here for
	  completeness! Maybe you can find a use for it.*/
	depth_test_never,
} depth_test_;

// TODO: v0.4 This may need significant revision?
/*What type of data does this material parameter need? This is
  used to tell the shader how large the data is, and where to attach it
  to on the shader.*/
typedef enum material_param_ {
	/*This data type is not currently recognized. Please
	  report your case on GitHub Issues!*/
	material_param_unknown = 0,
	/*A single 32 bit float value.*/
	material_param_float = 1,
	/*A color value described by 4 floating point values. Memory-wise this is
	  the same as a Vector4, but in the shader this variable has a ':color'
	  tag applied to it using StereoKits's shader info syntax, indicating it's
	  a color value. Color values for shaders should be in linear space, not
	  gamma.*/
	material_param_color128 = 2,
	/*A 2 component vector composed of floating point values.*/
	material_param_vector2 = 3,
	/*A 3 component vector composed of floating point values.*/
	material_param_vector3 = 4,
	/*A 4 component vector composed of floating point values.*/
	material_param_vector4 = 5,
	/*A 4x4 matrix of floats.*/
	material_param_matrix = 6,
	/*Texture information!*/
	material_param_texture = 7,
	/*A 1 component vector composed of signed integers.*/
	material_param_int = 8,
	/*A 2 component vector composed of signed integers.*/
	material_param_int2 = 9,
	/*A 3 component vector composed of signed integers.*/
	material_param_int3 = 10,
	/*A 4 component vector composed of signed integers.*/
	material_param_int4 = 11,
	/*A 1 component vector composed of unsigned integers. This may also be a
	  boolean.*/
	material_param_uint = 12,
	/*A 2 component vector composed of unsigned integers.*/
	material_param_uint2 = 13,
	/*A 3 component vector composed of unsigned integers.*/
	material_param_uint3 = 14,
	/*A 4 component vector composed of unsigned integers.*/
	material_param_uint4 = 15,
	/*A structured buffer resource, such as StructuredBuffer<T> or
	  RWStructuredBuffer<T> in HLSL.*/
	material_param_buffer = 16,
} material_param_;

SK_API material_t        material_find            (const char *id);
SK_API material_t        material_create          (shader_t shader);
SK_API material_t        material_copy            (material_t material);
SK_API material_t        material_copy_id         (const char *id);
SK_API void              material_set_id          (material_t material, const char *id);
SK_API const char*       material_get_id          (const material_t material);
SK_API void              material_addref          (material_t material);
SK_API void              material_release         (material_t material);
SK_API void              material_set_transparency(material_t material, transparency_ mode);
SK_API void              material_set_cull        (material_t material, cull_ mode);
SK_API void              material_set_wireframe   (material_t material, bool32_t wireframe);
SK_API void              material_set_depth_test  (material_t material, depth_test_ depth_test_mode);
SK_API void              material_set_depth_write (material_t material, bool32_t write_enabled);
SK_API void              material_set_depth_clamp (material_t material, bool32_t clamp_enabled);
SK_API void              material_set_queue_offset(material_t material, int32_t offset);
SK_API void              material_set_chain       (material_t material, material_t chain_material);
SK_API void              material_set_variant     (material_t material, int32_t variant_idx, material_t variant_material);
SK_API transparency_     material_get_transparency(material_t material);
SK_API cull_             material_get_cull        (material_t material);
SK_API bool32_t          material_get_wireframe   (material_t material);
SK_API depth_test_       material_get_depth_test  (material_t material);
SK_API bool32_t          material_get_depth_write (material_t material);
SK_API bool32_t          material_get_depth_clamp (material_t material);
SK_API int32_t           material_get_queue_offset(material_t material);
SK_API material_t        material_get_chain       (material_t material);
SK_API material_t        material_get_variant     (material_t material, int32_t variant_idx);
SK_API void              material_set_float       (material_t material, const char *name, float    value);
SK_API void              material_set_vector2     (material_t material, const char *name, vec2     value);
SK_API void              material_set_vector3     (material_t material, const char *name, vec3     value);
SK_API void              material_set_color       (material_t material, const char *name, color128 color_gamma);
SK_API void              material_set_vector4     (material_t material, const char *name, vec4     value);
SK_API void              material_set_int         (material_t material, const char *name, int32_t  value);
SK_API void              material_set_int2        (material_t material, const char *name, int32_t  value1, int32_t value2);
SK_API void              material_set_int3        (material_t material, const char *name, int32_t  value1, int32_t value2, int32_t value3);
SK_API void              material_set_int4        (material_t material, const char *name, int32_t  value1, int32_t value2, int32_t value3, int32_t value4);
SK_API void              material_set_bool        (material_t material, const char *name, bool32_t value);
SK_API void              material_set_uint        (material_t material, const char *name, uint32_t value);
SK_API void              material_set_uint2       (material_t material, const char *name, uint32_t value1, uint32_t value2);
SK_API void              material_set_uint3       (material_t material, const char *name, uint32_t value1, uint32_t value2, uint32_t value3);
SK_API void              material_set_uint4       (material_t material, const char *name, uint32_t value1, uint32_t value2, uint32_t value3, uint32_t value4);
SK_API void              material_set_matrix      (material_t material, const char *name, matrix   value);
SK_API bool32_t          material_set_texture     (material_t material, const char *name, tex_t    value);
SK_API bool32_t          material_set_texture_id  (material_t material, id_hash_t   id,   tex_t    value);
SK_API bool32_t          material_set_storage     (material_t material, const char *name, compute_buffer_t  buffer);
SK_API bool32_t          material_set_constant    (material_t material, const char *name, material_buffer_t buffer);
SK_API float             material_get_float       (material_t material, const char *name);
SK_API vec2              material_get_vector2     (material_t material, const char *name);
SK_API vec3              material_get_vector3     (material_t material, const char *name);
SK_API color128          material_get_color       (material_t material, const char *name);
SK_API vec4              material_get_vector4     (material_t material, const char *name);
SK_API int32_t           material_get_int         (material_t material, const char *name);
SK_API bool32_t          material_get_bool        (material_t material, const char *name);
SK_API uint32_t          material_get_uint        (material_t material, const char *name);
SK_API matrix            material_get_matrix      (material_t material, const char *name);
SK_API tex_t             material_get_texture     (material_t material, const char *name);
SK_API bool32_t          material_has_param       (material_t material, const char *name, material_param_ type);
SK_API void              material_set_param       (material_t material, const char *name, material_param_ type, const void *value);
SK_API void              material_set_param_id    (material_t material, id_hash_t   id,   material_param_ type, const void *value);
SK_API bool32_t          material_get_param       (material_t material, const char *name, material_param_ type, void *out_value);
SK_API bool32_t          material_get_param_id    (material_t material, id_hash_t   id,   material_param_ type, void *out_value);
SK_API void              material_get_param_info  (material_t material, int32_t index, char **out_name, material_param_ *out_type);
SK_API int32_t           material_get_param_count (material_t material);
SK_API void              material_set_shader      (material_t material, shader_t shader);
SK_API shader_t          material_get_shader      (material_t material);

SK_API material_buffer_t material_buffer_create   (int32_t size);
SK_API void              material_buffer_addref   (material_buffer_t buffer);
SK_API void              material_buffer_release  (material_buffer_t buffer);
SK_API void              material_buffer_set_data (material_buffer_t buffer, const void *buffer_data);

///////////////////////////////////////////

SK_API compute_buffer_t compute_buffer_create    (compute_buffer_type_ type, int32_t element_count, int32_t element_size, const void *opt_initial_data);
SK_API void             compute_buffer_set_id    (compute_buffer_t buffer, const char *id);
SK_API const char*      compute_buffer_get_id    (const compute_buffer_t buffer);
SK_API void             compute_buffer_set_data  (compute_buffer_t buffer, const void *data, int32_t element_count);
SK_API void             compute_buffer_get_data  (compute_buffer_t buffer, void *out_data, int32_t element_count);
SK_API int32_t          compute_buffer_get_count (const compute_buffer_t buffer);
SK_API int32_t          compute_buffer_get_stride(const compute_buffer_t buffer);
SK_API void             compute_buffer_addref    (compute_buffer_t buffer);
SK_API void             compute_buffer_release   (compute_buffer_t buffer);

///////////////////////////////////////////

SK_API compute_t        compute_create           (shader_t shader);
SK_API compute_t        compute_find             (const char *id);
SK_API void             compute_set_id           (compute_t compute, const char *id);
SK_API const char*      compute_get_id           (const compute_t compute);
SK_API shader_t         compute_get_shader       (const compute_t compute);
SK_API void             compute_set_float        (compute_t compute, const char *name, float value);
SK_API void             compute_set_int          (compute_t compute, const char *name, int32_t value);
SK_API void             compute_set_uint         (compute_t compute, const char *name, uint32_t value);
SK_API void             compute_set_vector2      (compute_t compute, const char *name, vec2 value);
SK_API void             compute_set_vector3      (compute_t compute, const char *name, vec3 value);
SK_API void             compute_set_vector4      (compute_t compute, const char *name, vec4 value);
SK_API void             compute_set_color        (compute_t compute, const char *name, color128 color_gamma);
SK_API void             compute_set_bool         (compute_t compute, const char *name, bool32_t value);
SK_API void             compute_set_matrix       (compute_t compute, const char *name, matrix value);
SK_API float            compute_get_float        (compute_t compute, const char *name);
SK_API int32_t          compute_get_int          (compute_t compute, const char *name);
SK_API uint32_t         compute_get_uint         (compute_t compute, const char *name);
SK_API vec2             compute_get_vector2      (compute_t compute, const char *name);
SK_API vec3             compute_get_vector3      (compute_t compute, const char *name);
SK_API vec4             compute_get_vector4      (compute_t compute, const char *name);
SK_API bool32_t         compute_get_bool         (compute_t compute, const char *name);
SK_API color128         compute_get_color        (compute_t compute, const char *name);
SK_API matrix           compute_get_matrix       (compute_t compute, const char *name);
SK_API bool32_t         compute_set_texture      (compute_t compute, const char *name, tex_t texture);
SK_API bool32_t         compute_set_storage      (compute_t compute, const char *name, compute_buffer_t  buffer);
SK_API bool32_t         compute_set_constant     (compute_t compute, const char *name, material_buffer_t buffer);
SK_API void             compute_dispatch         (compute_t compute, uint32_t group_count_x, uint32_t group_count_y, uint32_t group_count_z);
SK_API void             compute_dispatch_now     (compute_t compute, uint32_t group_count_x, uint32_t group_count_y, uint32_t group_count_z);
SK_API int32_t          compute_get_param_count  (compute_t compute);
SK_API void             compute_get_param_info   (compute_t compute, int32_t index, char **out_name, material_param_ *out_type);
SK_API void             compute_addref           (compute_t compute);
SK_API void             compute_release          (compute_t compute);

///////////////////////////////////////////

/*This enum describes how text layout behaves within the space
  it is given.*/
typedef enum text_fit_ {
	/*No particularly special behavior.*/
	text_fit_none           = 0,
	/*The text will wrap around to the next line down when it
	  reaches the end of the space on the X axis.*/
	text_fit_wrap           = 1 << 0,
	/*When the text reaches the end, it is simply truncated
	  and no longer visible.*/
	text_fit_clip           = 1 << 1,
	/*If the text is too large to fit in the space provided,
	  it will be scaled down to fit inside. This will not scale up.*/
	text_fit_squeeze        = 1 << 2,
	/*If the text is larger, or smaller than the space 
	  provided, it will scale down or up to fill the space.*/
	text_fit_exact          = 1 << 3,
	/*The text will ignore the containing space, and just keep
	  on going.*/
	text_fit_overflow       = 1 << 4
} text_fit_;
SK_MakeFlag(text_fit_)

/*Use align_ or pivot_ instead*/
SK_DEPRECATED typedef enum text_align_ {
	text_align_x_left       = 1 << 0,
	text_align_y_top        = 1 << 1,
	text_align_x_center     = 1 << 2,
	text_align_y_center     = 1 << 3,
	text_align_x_right      = 1 << 4,
	text_align_y_bottom     = 1 << 5,
	text_align_center       = text_align_x_center | text_align_y_center,
	text_align_center_left  = text_align_x_left   | text_align_y_center,
	text_align_center_right = text_align_x_right  | text_align_y_center,
	text_align_top_center   = text_align_x_center | text_align_y_top,
	text_align_top_left     = text_align_x_left   | text_align_y_top,
	text_align_top_right    = text_align_x_right  | text_align_y_top,
	text_align_bottom_center= text_align_x_center | text_align_y_bottom,
	text_align_bottom_left  = text_align_x_left   | text_align_y_bottom,
	text_align_bottom_right = text_align_x_right  | text_align_y_bottom,
} text_align_;

/*A bit-flag enum for describing alignment or positioning.
  Items can be combined using the '|' operator, like so:
  `Align alignment = Align.YTop | Align.XLeft;`
  Avoid combining multiple items of the same axis. There are also a
  complete list of valid bit flag combinations! These are the values
  without an axis listed in their names, 'TopLeft', 'BottomCenter',
  etc.*/
typedef enum align_ {
	/*No alignment specified. For elements that have a natural default
	  alignment (such as image buttons), this falls back to that default.*/
	align_none = 0,
	/*On the x axis, this item should start on the left.*/
	align_x_left = 1 << 0,
	/*On the y axis, this item should start at the top.*/
	align_y_top = 1 << 1,
	/*On the x axis, the item should be centered.*/
	align_x_center = 1 << 2,
	/*On the y axis, the item should be centered.*/
	align_y_center = 1 << 3,
	/*On the x axis, this item should start on the right.*/
	align_x_right = 1 << 4,
	/*On the y axis, this item should start on the bottom.*/
	align_y_bottom = 1 << 5,
	/*Center on both X and Y axes. This is a combination of
	  XCenter and YCenter.*/
	align_center = align_x_center | align_y_center,
	/*Start on the left of the X axis, center on the Y axis.
	  This is a combination of XLeft and YCenter.*/
	align_center_left = align_x_left | align_y_center,
	/*Start on the right of the X axis, center on the Y axis.
	  This is a combination of XRight and YCenter.*/
	align_center_right = align_x_right | align_y_center,
	/*Center on the X axis, and top on the Y axis. This is a
	  combination of XCenter and YTop.*/
	align_top_center = align_x_center | align_y_top,
	/*Start on the left of the X axis, and top on the Y axis.
	  This is a combination of XLeft and YTop.*/
	align_top_left = align_x_left | align_y_top,
	/*Start on the right of the X axis, and top on the Y axis.
	  This is a combination of XRight and YTop.*/
	align_top_right = align_x_right | align_y_top,
	/*Center on the X axis, and bottom on the Y axis. This is
	  a combination of XCenter and YBottom.*/
	align_bottom_center = align_x_center | align_y_bottom,
	/*Start on the left of the X axis, and bottom on the Y
	  axis. This is a combination of XLeft and YBottom.*/
	align_bottom_left = align_x_left | align_y_bottom,
	/*Start on the right of the X axis, and bottom on the Y
	  axis.This is a combination of XRight and YBottom.*/
	align_bottom_right = align_x_right | align_y_bottom,
} align_;
SK_MakeFlag(align_);

/*A bit-flag enum for describing alignment or positioning.
  Items can be combined using the '|' operator, like so:
  `Align alignment = Align.YTop | Align.XLeft;`
  Avoid combining multiple items of the same axis. There are also a
  complete list of valid bit flag combinations! These are the values
  without an axis listed in their names, 'TopLeft', 'BottomCenter',
  etc.*/
typedef enum pivot_ {
	/*On the x axis, this item should start on the left.*/
	pivot_x_left = 1 << 0,
	/*On the y axis, this item should start at the top.*/
	pivot_y_top = 1 << 1,
	/*On the x axis, the item should be centered.*/
	pivot_x_center = 1 << 2,
	/*On the y axis, the item should be centered.*/
	pivot_y_center = 1 << 3,
	/*On the x axis, this item should start on the right.*/
	pivot_x_right = 1 << 4,
	/*On the y axis, this item should start on the bottom.*/
	pivot_y_bottom = 1 << 5,
	/*Center on both X and Y axes. This is a combination of
	  XCenter and YCenter.*/
	pivot_center = pivot_x_center | pivot_y_center,
	/*Start on the left of the X axis, center on the Y axis.
	  This is a combination of XLeft and YCenter.*/
	pivot_center_left = pivot_x_left | pivot_y_center,
	/*Start on the right of the X axis, center on the Y axis.
	  This is a combination of XRight and YCenter.*/
	pivot_center_right = pivot_x_right | pivot_y_center,
	/*Center on the X axis, and top on the Y axis. This is a
	  combination of XCenter and YTop.*/
	pivot_top_center = pivot_x_center | pivot_y_top,
	/*Start on the left of the X axis, and top on the Y axis.
	  This is a combination of XLeft and YTop.*/
	pivot_top_left = pivot_x_left | pivot_y_top,
	/*Start on the right of the X axis, and top on the Y axis.
	  This is a combination of XRight and YTop.*/
	pivot_top_right = pivot_x_right | pivot_y_top,
	/*Center on the X axis, and bottom on the Y axis. This is
	  a combination of XCenter and YBottom.*/
	pivot_bottom_center = pivot_x_center | pivot_y_bottom,
	/*Start on the left of the X axis, and bottom on the Y
	  axis. This is a combination of XLeft and YBottom.*/
	pivot_bottom_left = pivot_x_left | pivot_y_bottom,
	/*Start on the right of the X axis, and bottom on the Y
	  axis.This is a combination of XRight and YBottom.*/
	pivot_bottom_right = pivot_x_right | pivot_y_bottom,
} pivot_;
SK_MakeFlag(pivot_);

typedef uint32_t text_style_t;

SK_API text_style_t  text_make_style                (font_t font, float layout_height,                      color128 color_gamma);
SK_API text_style_t  text_make_style_shader         (font_t font, float layout_height, shader_t   shader,   color128 color_gamma);
SK_API text_style_t  text_make_style_mat            (font_t font, float layout_height, material_t material, color128 color_gamma);
SK_API void          text_add_at                    (const char*     text_utf8,  const sk_ref(matrix)  transform, text_style_t style sk_default(0), pivot_ position sk_default(pivot_center), align_ align sk_default(align_center), float off_x sk_default(0), float off_y sk_default(0), float off_z sk_default(0), color128 vertex_tint_linear sk_default({1,1,1,1}));
SK_API void          text_add_at_16                 (const char16_t* text_utf16, const sk_ref(matrix)  transform, text_style_t style sk_default(0), pivot_ position sk_default(pivot_center), align_ align sk_default(align_center), float off_x sk_default(0), float off_y sk_default(0), float off_z sk_default(0), color128 vertex_tint_linear sk_default({1,1,1,1}));
SK_API float         text_add_in                    (const char*     text_utf8,  const sk_ref(matrix)  transform, vec2 size, text_fit_ fit, text_style_t style sk_default(0), pivot_ position sk_default(pivot_center), align_ align sk_default(align_center), float off_x sk_default(0), float off_y sk_default(0), float off_z sk_default(0), color128 vertex_tint_linear sk_default({1,1,1,1}));
SK_API float         text_add_in_16                 (const char16_t* text_utf16, const sk_ref(matrix)  transform, vec2 size, text_fit_ fit, text_style_t style sk_default(0), pivot_ position sk_default(pivot_center), align_ align sk_default(align_center), float off_x sk_default(0), float off_y sk_default(0), float off_z sk_default(0), color128 vertex_tint_linear sk_default({1,1,1,1}));
SK_API vec2          text_size_layout               (const char*     text_utf8,  text_style_t style sk_default(0));
SK_API vec2          text_size_layout_16            (const char16_t* text_utf16, text_style_t style sk_default(0));
SK_API vec2          text_size_layout_constrained   (const char*     text_utf8,  text_style_t style, float max_width);
SK_API vec2          text_size_layout_constrained_16(const char16_t* text_utf16, text_style_t style, float max_width);
SK_API vec2          text_size_render               (vec2 layout_size,           text_style_t style, float* out_y_offset);
SK_API vec2          text_char_at                   (const char*     text_utf8,  text_style_t style, int32_t char_index, const vec2 *opt_size, text_fit_ fit, pivot_ position, align_ align);
SK_API vec2          text_char_at_16                (const char16_t* text_utf16, text_style_t style, int32_t char_index, const vec2 *opt_size, text_fit_ fit, pivot_ position, align_ align);

SK_API float         text_style_get_line_height_pct (text_style_t style);
SK_API void          text_style_set_line_height_pct (text_style_t style, float height_percentage);
SK_API float         text_style_get_layout_height   (text_style_t style);
SK_API void          text_style_set_layout_height   (text_style_t style, float height_meters);
SK_API float         text_style_get_total_height    (text_style_t style);
SK_API void          text_style_set_total_height    (text_style_t style, float height_meters);
SK_API material_t    text_style_get_material        (text_style_t style);
SK_API render_layer_ text_style_get_render_layer    (text_style_t style);
SK_API void          text_style_set_render_layer    (text_style_t style, render_layer_ layer);
SK_API float         text_style_get_ascender        (text_style_t style);
SK_API float         text_style_get_descender       (text_style_t style);
SK_API float         text_style_get_cap_height      (text_style_t style);
SK_API float         text_style_get_baseline        (text_style_t style);

///////////////////////////////////////////

typedef int32_t model_node_id;

/*Describes how an animation is played back, and what to do when
  the animation hits the end.*/
typedef enum anim_mode_ {
	/*If the animation reaches the end, it will always loop
	  back around to the start again.*/
	anim_mode_loop,
	/*When the animation reaches the end, it will freeze
	  in-place.*/
	anim_mode_once,
	/*The animation will not progress on its own, and instead
	  must be driven by providing information to the model's AnimTime
	  or AnimCompletion properties.*/
	anim_mode_manual,
} anim_mode_;

SK_API model_t       model_find                    (const char *id);
SK_API model_t       model_copy                    (model_t model);
SK_API model_t       model_create                  (void);
SK_API model_t       model_create_mesh             (mesh_t mesh, material_t material);
SK_API model_t       model_create_mem              (const char *unique_id_utf8, const void *data, size_t data_size, shader_t shader sk_default(nullptr), int32_t priority sk_default(10), tex_data_ tex_flags sk_default(tex_data_none));
SK_API model_t       model_create_file             (const char *filename_utf8, shader_t shader sk_default(nullptr), int32_t priority sk_default(10), tex_data_ tex_flags sk_default(tex_data_none));
SK_API void          model_set_id                  (model_t model, const char *id);
SK_API const char*   model_get_id                  (const model_t model);
SK_API void          model_addref                  (model_t model);
SK_API void          model_release                 (model_t model);
SK_API asset_state_  model_asset_state             (const model_t model);
SK_API void          model_on_load                 (model_t model, void (*asset_on_load_callback)(model_t model, void *context), void *context);
SK_API void          model_on_load_remove          (model_t model, void (*asset_on_load_callback)(model_t model, void *context));
SK_API void          model_draw                    (model_t model,                               matrix transform, color128 color_linear sk_default({1,1,1,1}), render_layer_ layer sk_default(render_layer_0));
SK_API void          model_draw_mat                (model_t model, material_t material_override, matrix transform, color128 color_linear sk_default({1,1,1,1}), render_layer_ layer sk_default(render_layer_0));
SK_API void          model_recalculate_bounds      (model_t model);
SK_API void          model_recalculate_bounds_exact(model_t model);
SK_API void          model_set_bounds              (model_t model, const sk_ref(bounds_t) bounds);
SK_API bounds_t      model_get_bounds              (model_t model);
SK_API bool32_t      model_ray_intersect             (model_t model, ray_t model_space_ray, cull_ cull_mode, ray_t* out_pt);
SK_API bool32_t      model_ray_intersect_bvh         (model_t model, ray_t model_space_ray, cull_ cull_mode, ray_t* out_pt);
SK_API bool32_t      model_ray_intersect_bvh_detailed(model_t model, ray_t model_space_ray, cull_ cull_mode, ray_t* out_pt, mesh_t *opt_out_mesh sk_default(nullptr), matrix *opt_out_matrix sk_default(nullptr), uint32_t* opt_out_start_inds sk_default(nullptr));

SK_API void          model_step_anim               (model_t model);
SK_API bool32_t      model_play_anim               (model_t model, const char *animation_name, anim_mode_ mode);
SK_API void          model_play_anim_idx           (model_t model, int32_t index,              anim_mode_ mode);
SK_API void          model_set_anim_time           (model_t model, float time);
SK_API void          model_set_anim_completion     (model_t model, float percent);
SK_API int32_t       model_anim_find               (model_t model, const char *animation_name);
SK_API int32_t       model_anim_count              (model_t model);
SK_API int32_t       model_anim_active             (model_t model);
SK_API anim_mode_    model_anim_active_mode        (model_t model);
SK_API float         model_anim_active_time        (model_t model);
SK_API float         model_anim_active_completion  (model_t model);
SK_API const char*   model_anim_get_name           (model_t model, int32_t index);
SK_API float         model_anim_get_duration       (model_t model, int32_t index);

SK_API model_node_id model_node_add                (model_t model,                       const char *name, matrix model_transform, mesh_t mesh sk_default(nullptr), material_t material sk_default(nullptr), bool32_t solid sk_default(true));
SK_API model_node_id model_node_add_child          (model_t model, model_node_id parent, const char *name, matrix local_transform, mesh_t mesh sk_default(nullptr), material_t material sk_default(nullptr), bool32_t solid sk_default(true));
SK_API model_node_id model_node_find               (model_t model, const char *name);
SK_API model_node_id model_node_sibling            (model_t model, model_node_id node);
SK_API model_node_id model_node_parent             (model_t model, model_node_id node);
SK_API model_node_id model_node_child              (model_t model, model_node_id node);
SK_API int32_t       model_node_count              (model_t model);
SK_API model_node_id model_node_index              (model_t model, int32_t index);
SK_API int32_t       model_node_visual_count       (model_t model);
SK_API model_node_id model_node_visual_index       (model_t model, int32_t index);
SK_API model_node_id model_node_iterate            (model_t model, model_node_id node);
SK_API model_node_id model_node_get_root           (model_t model);
SK_API const char*   model_node_get_name           (model_t model, model_node_id node);
SK_API bool32_t      model_node_get_solid          (model_t model, model_node_id node);
SK_API bool32_t      model_node_get_visible        (model_t model, model_node_id node);
SK_API material_t    model_node_get_material       (model_t model, model_node_id node);
SK_API mesh_t        model_node_get_mesh           (model_t model, model_node_id node);
SK_API matrix        model_node_get_transform_model(model_t model, model_node_id node);
SK_API matrix        model_node_get_transform_local(model_t model, model_node_id node);
SK_API void          model_node_set_name           (model_t model, model_node_id node, const char* name);
SK_API void          model_node_set_solid          (model_t model, model_node_id node, bool32_t    solid);
SK_API void          model_node_set_visible        (model_t model, model_node_id node, bool32_t    visible);
SK_API void          model_node_set_material       (model_t model, model_node_id node, material_t  material);
SK_API void          model_node_set_mesh           (model_t model, model_node_id node, mesh_t      mesh);
SK_API void          model_node_set_transform_model(model_t model, model_node_id node, matrix      transform_model_space);
SK_API void          model_node_set_transform_local(model_t model, model_node_id node, matrix      transform_local_space);
SK_API const char*   model_node_info_get           (model_t model, model_node_id node, const char* info_key_utf8);
SK_API void          model_node_info_set           (model_t model, model_node_id node, const char* info_key_utf8, const char* info_value_utf8);
SK_API bool32_t      model_node_info_remove        (model_t model, model_node_id node, const char* info_key_utf8);
SK_API void          model_node_info_clear         (model_t model, model_node_id node);
SK_API int32_t       model_node_info_count         (model_t model, model_node_id node);
SK_API bool32_t      model_node_info_iterate       (model_t model, model_node_id node, int32_t *ref_iterator, const char **out_key_utf8, const char **out_value_utf8);

///////////////////////////////////////////

/*The way the Sprite is stored on the backend! Does it get
  batched and atlased for draw efficiency, or is it a single image?*/
typedef enum sprite_type_ {
	/*The sprite will be batched onto an atlas texture so all
	  sprites can be drawn in a single pass. This is excellent for
	  performance! The only thing to watch out for here, adding a sprite
	  to an atlas will rebuild the atlas texture! This can be a bit
	  expensive, so it's recommended to add all sprites to an atlas at
	  start, rather than during runtime. Also, if an image is too large,
	  it may take up too much space on the atlas, and may be better as a
	  Single sprite type.*/
	sprite_type_atlased = 0,
	/*This sprite is on its own texture. This is best for large
	  images, items that get loaded and unloaded during runtime, or for
	  sprites that may have edge artifacts or severe 'bleed' from
	  adjacent atlased images.*/
	sprite_type_single
} sprite_type_;

SK_API sprite_t    sprite_find       (const char* id);
SK_API sprite_t    sprite_create     (tex_t    sprite,           sprite_type_ type sk_default(sprite_type_atlased), const char *atlas_id sk_default("default"));
SK_API sprite_t    sprite_create_file(const char *filename_utf8, sprite_type_ type sk_default(sprite_type_atlased), const char *atlas_id sk_default("default"));
SK_API void        sprite_set_id     (sprite_t sprite, const char *id);
SK_API const char* sprite_get_id     (const sprite_t sprite);
SK_API void        sprite_addref     (sprite_t sprite);
SK_API void        sprite_release    (sprite_t sprite);
SK_API float       sprite_get_aspect (sprite_t sprite);
SK_API int32_t     sprite_get_width  (sprite_t sprite);
SK_API int32_t     sprite_get_height (sprite_t sprite);
SK_API vec2        sprite_get_dimensions_normalized(sprite_t sprite);
SK_API void        sprite_draw       (sprite_t sprite, matrix transform, pivot_ pivot_position, color32 color sk_default({255,255,255,255}), render_layer_ layer sk_default(render_layer_0));

///////////////////////////////////////////

/*Used to represent lines for the line drawing functions! This is
just a snapshot of information about each individual point on a line.*/
typedef struct line_point_t {
	/*Location of the line point.*/
	vec3    pt;
	/*Total thickness of the line, in meters.*/
	float   thickness;
	/*The vertex color for the line at this position.*/
	color32 color;
} line_point_t;

SK_API void line_add      (vec3 start, vec3 end, color32 color_start, color32 color_end, float thickness);
SK_API void line_addv     (line_point_t start, line_point_t end);
SK_API void line_add_axis (pose_t pose, float size);
SK_API void line_add_list (const vec3 *points, int32_t count, color32 color, float thickness);
SK_API void line_add_listv(const line_point_t *in_arr_points, int32_t count);

///////////////////////////////////////////

/*When rendering to a rendertarget, this tells if and what of the
  rendertarget gets cleared before rendering. For example, if you
  are assembling a sheet of images, you may want to clear
  everything on the first image draw, but not clear on subsequent
  draws.*/
typedef enum render_clear_ {
	/*Clear the rendertarget's color data.*/
	render_clear_color = 1 << 0,
	/*Clear the rendertarget's depth data, if present.*/
	render_clear_depth = 1 << 1,
	/*Don't clear anything, draw on top of what's already there.*/
	render_clear_keep  = 1 << 3,
	/*Deprecated, use Keep instead.*/
	render_clear_none  = render_clear_keep,
	/*Clear both color and depth data. This is the default, so a zero value
	  means this too.*/
	render_clear_all   = render_clear_color | render_clear_depth,
} render_clear_;
SK_MakeFlag(render_clear_)

/*Optional settings for rendering a camera viewpoint to a rendertarget,
  used by `render_to` and `render_list_draw_now`. Zero means "default" for
  every field, so a zero-initialized struct draws all layers with the
  default material variant, clears everything to transparent black, uses
  the full target as the viewport, and skips post-processing.*/
typedef struct render_settings_t {
	/*Layer filter for what to draw, 0 defaults to render_layer_all.*/
	render_layer_          layer_filter;
	/*Material variant index, 0 is the default variant.*/
	int32_t                material_variant;
	/*What to clear before drawing, 0 defaults to render_clear_all. Use
	  render_clear_keep to draw on top of the target's existing content.*/
	render_clear_          clear;
	/*Color to clear the target with, in linear space. Defaults to
	  transparent black.*/
	color128               clear_color;
	/*Percentage-based viewport rect, a zero-sized rect defaults to the
	  full target.*/
	rect_t                 viewport;
	/*Optional array of post-process materials for this pass, applied in
	  array order. These are tile-friendly subpass effects, see
	  render_set_post_process for the shader requirements.*/
	const material_t*      post_process;
	/*Number of materials in post_process.*/
	int32_t                post_process_count;
} render_settings_t;

/*The projection mode used by StereoKit for the main camera! You
  can use this with Renderer.Projection. These options are only
  available in flatscreen mode, as MR headsets provide very
  specific projection matrices.*/
typedef enum projection_ {
	/*This is the default projection mode, and the one you're most likely
	  to be familiar with! This is where parallel lines will converge as
	  they go into the distance.*/
	projection_perspective = 0,
	/*Orthographic projection mode is often used for tools, 2D rendering,
	  thumbnails of 3D objects, or other similar cases. In this mode,
	  parallel lines remain parallel regardless of how far they travel.*/
	projection_ortho = 1
} projection_;

/*GPU memory held by StereoKit's renderer. This covers what StereoKit
  allocates itself, not swapchain images, which belong to the XR runtime or
  the OS. On devices that share memory between the CPU and GPU, like
  standalone headsets, this is still the right number to watch, as it comes
  out of the same RAM other apps need.*/
typedef struct gpu_memory_t {
	/*Bytes the renderer holds from the driver. Allocations are packed into
	  larger blocks, so this is a little above the used bytes.*/
	uint64_t reserved_bytes;
	/*Bytes bound to live resources, the total of the categories below.*/
	uint64_t used_bytes;
	/*The highest the used bytes have been since startup.*/
	uint64_t peak_bytes;
	/*Used bytes in textures that hold image data, like loaded images and
	  cubemaps.*/
	uint64_t texture_bytes;
	/*Used bytes in render targets, depth buffers and compute textures.*/
	uint64_t target_bytes;
	/*Used bytes in mesh vertex and index data.*/
	uint64_t mesh_bytes;
	/*Used bytes in material and compute buffers.*/
	uint64_t buffer_bytes;
	/*Used bytes in short-lived memory, like per-frame scratch space and
	  copies of data still uploading. This spikes while assets load.*/
	uint64_t transient_bytes;
	/*How much GPU memory the driver suggests this app stays under, or 0 if
	  the driver can't say. Many standalone headsets can't.*/
	uint64_t budget_bytes;
	/*GPU memory this app is using according to the driver, counting
	  allocations outside StereoKit too, or 0 if the driver can't say.*/
	uint64_t device_usage_bytes;
} gpu_memory_t;

/*A handle to work that finishes later, like GPU commands that are still
  running. Any thread can check on it with future_check, or block until
  it's done with future_wait. Futures never need releasing, and a
  zero-initialized future is invalid and counts as done.*/
typedef struct future_t {
	void*    _slot;
	uint64_t _generation;
} future_t;

/*Where a future's work is at. Negative values are failures, so
  `state < 0` catches any of them.*/
typedef enum future_state_ {
	/*The work couldn't complete, like work still pending when StereoKit
	  shut down. The operation itself may say more about why.*/
	future_state_failed  = -1,
	/*Not a valid future, like a zero-initialized one. This counts as done.*/
	future_state_none    = 0,
	/*The work is still in progress.*/
	future_state_pending = 1,
	/*The work has finished.*/
	future_state_ready   = 2,
} future_state_;

SK_API future_state_         future_check          (future_t future);
SK_API future_state_         future_wait           (future_t future);

//TODO: for v0.4, rename render_set_clip and render_set_fov to indicate they are only for perspective
SK_API void                  render_set_clip       (float near_plane sk_default(0.08f), float far_plane sk_default(50));
SK_API void                  render_get_clip       (float* out_near_plane, float* out_far_plane);
SK_API void                  render_set_fov        (float vertical_field_of_view_degrees sk_default(90.0f));
SK_API float                 render_get_fov        (void);
SK_API void                  render_set_ortho_clip (float near_plane sk_default(0.0f), float far_plane sk_default(50));
SK_API void                  render_set_ortho_size (float viewport_height_meters);
SK_API float                 render_get_ortho_size (void);
SK_API void                  render_set_projection (projection_ proj);
SK_API projection_           render_get_projection (void);
SK_API matrix                render_get_cam_root   (void);
SK_API void                  render_set_cam_root   (const sk_ref(matrix) cam_root);
SK_API void                  render_set_skybox_tex     (tex_t skybox_texture);
SK_API tex_t                 render_get_skybox_tex     (void);
SK_API void                  render_set_skybox_visible (bool32_t visible);
SK_API bool32_t              render_get_skybox_visible (void);
SK_API void                  render_set_skybox_material(material_t skybox_material);
SK_API material_t            render_get_skybox_material(void);
SK_API void                  render_set_filter     (render_layer_ layer_filter);
SK_API render_layer_         render_get_filter     (void);
SK_API void                  render_set_scaling    (float display_tex_scale);
SK_API float                 render_get_scaling    (void);
SK_API void                  render_set_viewport_scaling(float viewport_rect_scale);
SK_API float                 render_get_viewport_scaling(void);
SK_API void                  render_set_multisample(int32_t display_tex_multisample);
SK_API int32_t               render_get_multisample(void);
SK_API void                  render_override_capture_filter(bool32_t use_override_filter, render_layer_ layer_filter sk_default(render_layer_all));
SK_API gpu_memory_t          render_get_gpu_memory (void);
SK_API future_t              render_gpu_future     (void);
SK_API render_layer_         render_get_capture_filter     (void);
SK_API bool32_t              render_has_capture_filter     (void);
SK_API void                  render_set_clear_color(color128 color_gamma);
SK_API color128              render_get_clear_color(void);
SK_API void                  render_set_global_tex     (const char* name, tex_t texture);
SK_API tex_t                 render_get_global_tex     (const char* name);
SK_API void                  render_set_global_buffer  (const char* name, material_buffer_t buffer);
SK_API SK_DEPRECATED void    render_global_texture     (int32_t register_slot, tex_t texture);
SK_API SK_DEPRECATED tex_t   render_get_global_texture (int32_t register_slot);
SK_API SK_DEPRECATED void    render_global_buffer      (int32_t register_slot, material_buffer_t buffer);
SK_API void                  render_add_mesh       (mesh_t  mesh,  material_t material,          const sk_ref(matrix) transform, color128 color_linear sk_default({1,1,1,1}), render_layer_ layer sk_default(render_layer_0));
SK_API void                  render_add_model      (model_t model,                               const sk_ref(matrix) transform, color128 color_linear sk_default({1,1,1,1}), render_layer_ layer sk_default(render_layer_0));
SK_API void                  render_add_model_mat  (model_t model, material_t material_override, const sk_ref(matrix) transform, color128 color_linear sk_default({1,1,1,1}), render_layer_ layer sk_default(render_layer_0));
SK_API void                  render_blit           (tex_t to_rendertarget, material_t material);
SK_API void                  render_set_post_process(const material_t* in_arr_materials, int32_t material_count);
SK_API void                  render_screenshot     (const char *file_utf8, int32_t file_quality_100, pose_t viewpoint, int32_t width, int32_t height, float field_of_view_degrees);
//TODO: for v0.4, reorder parameters, context in particular should be next to callback
SK_API void                  render_screenshot_capture  (void (*render_on_screenshot_callback)(void* data, tex_format_ format, int32_t width, int32_t height, void* context), pose_t viewpoint, int32_t width, int32_t height, float field_of_view_degrees, tex_format_ tex_format sk_default(tex_format_rgba32), void *context sk_default(nullptr));
SK_API void                  render_screenshot_viewpoint(void (*render_on_screenshot_callback)(void* data, tex_format_ format, int32_t width, int32_t height, void* context), matrix camera, matrix projection, int32_t width, int32_t height, render_layer_ layer_filter sk_default(render_layer_all), render_clear_ clear sk_default(render_clear_all), rect_t viewport sk_default(rect_t{}), tex_format_ tex_format sk_default(tex_format_rgba32), void* context sk_default(nullptr));
SK_API void                  render_to             (tex_t to_rendertarget, int32_t to_target_index, const matrix* in_arr_cameras, const matrix* in_arr_projections, int32_t view_count, const render_settings_t* opt_settings sk_default(nullptr));
SK_API render_list_t         render_get_primary_list(void);

///////////////////////////////////////////


/* Controls whether a RenderList holds asset references for the items it
   contains. Tracked lists are safe to keep around across frames at the cost
   of an addref/release pair per item. */
typedef enum render_list_refs_ {
	/* The list calls addref on each item's mesh/material when added, and
	   release when cleared. This keeps assets alive for as long as the
	   list holds them, and is the safe default. */
	render_list_refs_tracked = 0,
	/* The list does not addref or releaseref its items. The caller is
	   responsible for ensuring referenced assets remain valid until the
	   list is cleared. Useful for per-frame lists that are filled and
	   drained inside a single frame. */
	render_list_refs_none    = 1,
} render_list_refs_;

SK_API render_list_t         render_list_find         (const char* id);
SK_API render_list_t         render_list_create       (render_list_refs_ refs sk_default(render_list_refs_tracked));
SK_API void                  render_list_set_id       (      render_list_t list, const char* id);
SK_API const char*           render_list_get_id       (const render_list_t list);
SK_API void                  render_list_addref       (      render_list_t list);
SK_API void                  render_list_release      (      render_list_t list);
SK_API void                  render_list_clear        (      render_list_t list);
SK_API int32_t               render_list_item_count   (const render_list_t list);
SK_API int32_t               render_list_prev_count   (const render_list_t list);
SK_API void                  render_list_add_mesh     (      render_list_t list, mesh_t  mesh,  material_t material,          matrix world_transform, color128 color_linear, render_layer_ layer);
SK_API void                  render_list_add_model    (      render_list_t list, model_t model,                               matrix world_transform, color128 color_linear, render_layer_ layer);
SK_API void                  render_list_add_model_mat(      render_list_t list, model_t model, material_t material_override, matrix world_transform, color128 color_linear, render_layer_ layer);
SK_API void                  render_list_draw_now     (      render_list_t list, tex_t to_rendertarget, const matrix* in_arr_cameras, const matrix* in_arr_projections, int32_t view_count, const render_settings_t* opt_settings sk_default(nullptr));

SK_API void                  render_list_push         (      render_list_t list);
SK_API void                  render_list_pop          (void);

///////////////////////////////////////////

/*This determines where lighting data comes from! The default is `Manual`,
  where the application provides all lighting via the `Lighting` functions.
  Devices that can estimate lighting from the user's surroundings also have
  the `World` option.*/
typedef enum lighting_source_ {
	/*Lighting values are set manually by the application. Use the
	  `Lighting` functions to configure the scene lighting.*/
	lighting_source_manual,
	/*Lighting data is pulled from the world via the device's light estimation
	  capabilities. StereoKit will overwrite any data in `Lighting.Ambient`,
	  `MainLight`, and `Reflection` when using this source. You can check
	  `Lighting.SourceAvailable` to see if this is supported before requesting
	  it.*/
	lighting_source_world,
} lighting_source_;

/*This determines what form scene lighting takes. All of it can fold into
  the ambient probe, or the dominant directional light can be separated
  out from it. This shapes lighting derived from an environment, which
  covers both the world source's estimates and what
  `Lighting.SetEnvironment` derives from its cubemap. Changing the mode
  re-delivers the scene's most recent full lighting in the new shape,
  replacing Ambient and MainLight.*/
typedef enum lighting_mode_ {
	/*All light folds into the Ambient probe. This is the default.
	  MainLight still reports the dominant directional light, but only as
	  information, since its energy remains inside Ambient. That suits
	  things like shadow direction, not additional shading.*/
	lighting_mode_ambient,
	/*The dominant directional light is separated out into MainLight, and
	  Ambient carries only the remainder. This is for applications that
	  render that light themselves, such as for shadow casting, since
	  otherwise its energy is counted twice.*/
	lighting_mode_main_light,
} lighting_mode_;

SK_API bool32_t              lighting_source_available (lighting_source_ source);
SK_API void                  lighting_request_source   (lighting_source_ source);
SK_API lighting_source_      lighting_get_source       (void);
SK_API bool32_t              lighting_source_pending   (void);
SK_API void                  lighting_set_mode         (lighting_mode_ mode);
SK_API lighting_mode_        lighting_get_mode         (void);
SK_API void                  lighting_set_main_light   (const sk_ref(sh_light_t) light);
SK_API sh_light_t            lighting_get_main_light   (void);
SK_API void                  lighting_set_environment  (tex_t sky_cubemap, tex_t* out_reflection sk_default(nullptr));
SK_API void                  lighting_set_ambient      (const sk_ref(spherical_harmonics_t) ambient_lighting);
SK_API spherical_harmonics_t lighting_get_ambient      (void);
SK_API void                  lighting_set_reflection   (tex_t ibl_cubemap);
SK_API tex_t                 lighting_get_reflection   (void);

///////////////////////////////////////////

/*When used with a hierarchy modifying function that will push/pop items onto a
  stack, this can be used to change the behavior of how parent hierarchy items
  will affect the item being added to the top of the stack.*/
typedef enum hierarchy_parent_ {
	/*Inheriting is generally the default behavior of a hierarchy stack, the
	  current item will inherit the properties of the parent stack item in some
	  form or another.*/
	hierarchy_parent_inherit,
	/*Ignoring the parent hierarchy stack item will let you skip inheriting
	  anything from the parent item. The new item remains exactly as provided.*/
	hierarchy_parent_ignore,
} hierarchy_parent_;

SK_API void          hierarchy_push              (const sk_ref(matrix) transform, hierarchy_parent_ parent_behavior sk_default(hierarchy_parent_inherit));
SK_API void          hierarchy_push_pose         (pose_t transform, hierarchy_parent_ parent_behavior sk_default(hierarchy_parent_inherit));
SK_API void          hierarchy_pop               (void);
SK_API void          hierarchy_set_enabled       (bool32_t enabled);
SK_API bool32_t      hierarchy_is_enabled        (void);
SK_API const matrix* hierarchy_to_world          (void);
SK_API const matrix* hierarchy_to_local          (void);
SK_API vec3          hierarchy_to_local_point    (vec3 world_pt);
SK_API vec3          hierarchy_to_local_direction(vec3 world_dir);
SK_API quat          hierarchy_to_local_rotation (quat world_orientation);
SK_API pose_t        hierarchy_to_local_pose     (const sk_ref(pose_t) world_pose);
SK_API ray_t         hierarchy_to_local_ray      (ray_t world_ray);
SK_API vec3          hierarchy_to_world_point    (vec3 local_pt);
SK_API vec3          hierarchy_to_world_direction(vec3 local_dir);
SK_API quat          hierarchy_to_world_rotation (quat local_orientation);
SK_API pose_t        hierarchy_to_world_pose     (const sk_ref(pose_t) local_pose);
SK_API ray_t         hierarchy_to_world_ray      (ray_t local_ray);

///////////////////////////////////////////

typedef struct sound_inst_t {
	uint16_t _id;
	int16_t  _slot;
} sound_inst_t;

/*Option flags for playing a sound, see sound_play_t.*/
typedef enum sound_flags_ {
	/*No special behavior, the default.*/
	sound_flags_none              = 0,
	/*The sound restarts from the beginning when it reaches the end of its
	  data, and plays until stopped. Live streams ignore this, they already
	  wait for data forever.*/
	sound_flags_loop              = 1 << 0,
	/*Skip spatialization entirely, so there's no distance attenuation,
	  panning, or filtering. The sound follows the head, good for music, UI,
	  or pre-rendered binaural content.*/
	sound_flags_head_locked       = 1 << 1,
	/*Delay the sound's onset by its distance from the listener divided by
	  the speed of sound (343m/s), computed once when playback starts. Great
	  for thunder, explosions, and other far away events.*/
	sound_flags_propagation_delay = 1 << 2,
} sound_flags_;
SK_MakeFlag(sound_flags_);

/*A category a playing sound belongs to. Each bus is just a volume control
  that affects every sound tagged with it, handy for separate sfx/music/ui
  volume sliders, or ducking categories wholesale.*/
typedef enum sound_bus_ {
	/*General sound effects, the default bus.*/
	sound_bus_sfx = 0,
	/*Background music and ambience.*/
	sound_bus_music,
	/*Interface feedback sounds. StereoKit's own UI sounds use this bus.*/
	sound_bus_ui,
	/*Dialogue, voice-over, and voice comms.*/
	sound_bus_voice,
} sound_bus_;

/*The channel format of a Sound's data. Only mono sounds spatialize, so
  playing a non-mono sound ignores its position entirely.*/
typedef enum sound_channels_ {
	/*One channel. Spatializes as a point or shaped source, the default
	  and by far the most common format for game audio.*/
	sound_channels_mono = 0,
	/*Two interleaved channels, played back head-locked and untouched.
	  Music, and pre-rendered binaural content.*/
	sound_channels_stereo,
	/*Four interleaved first order (1) ambisonic channels in the ambiX
	  convention (ACN order W,Y,Z,X with SN3D normalization). The sound
	  field stays world-fixed, counter-rotating against the head, like a
	  head-tracked version of a binaural render. Great for recorded or
	  simulated environmental beds.*/
	sound_channels_ambisonic1,
} sound_channels_;

/*Optional settings for sound_play. A zero initialized struct is a valid
  default state, since fields where zero would be odd treat it as their
  default. So volume 0 plays at full trim, and pitch 0 plays at normal
  speed.*/
typedef struct sound_play_t {
	/*A 0-1 volume trim on top of the sound's decibel loudness. 0 is treated
	  as the default full trim of 1. For real silence, use a tiny value.
	  Values above 1 amplify, negatives clamp to 0.*/
	float        volume;
	/*Playback rate multiplier, clamped to 0.25-4. 1 is normal speed, 2 is
	  twice as fast and an octave up. 0 or less is treated as 1.*/
	float        pitch;
	/*Apparent size of the source, 0-1. 0 is a point in space, 1 fills the
	  whole sound field evenly. Great for wind, rivers, and rumble, but
	  keep transients like impacts at 0, since width smears their attack.*/
	float        spread;
	/*Seconds before the sound actually starts playing, sample accurate.
	  sound_flags_propagation_delay adds distance/343m/s on top of this.*/
	float        delay;
	/*Low-pass filter cutoff override in Hz for this voice. 0 uses the
	  automatic distance/direction model.*/
	float        cutoff;
	/*The volume category this sound belongs to, sound_bus_sfx when zeroed.*/
	sound_bus_   bus;
	/*See sound_flags_.*/
	sound_flags_ flags;
	/*Optional emitter shape, where 1 point is a sphere, and 2 or more is a
	  rounded polyline. The emitter follows the listener along the shape, so
	  its position becomes the closest point, and its apparent size grows as
	  the shape fills more of the view, going fully diffuse inside it. Points
	  are copied at play, max 32. Null means a point source at the play
	  position.*/
	const vec3*  shape_points;
	/*Number of points in shape_points. Anything past 32 is dropped with an
	  error.*/
	int32_t      shape_point_count;
	/*Radius of the shape's sphere or polyline tube, in meters.*/
	float        shape_radius;
} sound_play_t;

/*Common audio sample rates, in Hz, for sound streams and microphone capture.
  The enum value _is_ the rate in Hz, so you can cast any integer rate to this
  type, and these are just the well-supported ones, tagged with where each is
  typically used. StereoKit mixes everything at 48kHz and resamples to and from
  other rates as needed, so any positive rate works, but a rate a device
  captures or plays natively avoids an extra resample.*/
typedef enum sound_sample_rate_ {
	/*Use StereoKit's native mix rate, 48kHz. No resampling in the mixer, and
	  the best default unless you have a specific reason otherwise.*/
	sound_sample_rate_default   = 0,
	/*8kHz narrowband telephony, classic Bluetooth headset (HFP/SCO) quality.
	  Tiny data rate, intelligible speech only.*/
	sound_sample_rate_telephony = 8000,
	/*16kHz wideband speech, the rate that speech-to-text, wake-word, and
	  VoIP pipelines typically expect. A good low-bandwidth choice for voice.*/
	sound_sample_rate_speech    = 16000,
	/*32kHz, seen in some broadcast audio and Bluetooth wideband (mSBC).*/
	sound_sample_rate_broadcast = 32000,
	/*44.1kHz, the CD-audio standard and a common consumer device default.*/
	sound_sample_rate_cd        = 44100,
	/*48kHz, the AV/pro standard and StereoKit's native mix rate. The modern
	  default for most capture hardware.*/
	sound_sample_rate_standard  = 48000,
	/*96kHz high-resolution pro audio. Rare for a microphone, and resampled
	  down to 48kHz for mixing anyway.*/
	sound_sample_rate_studio    = 96000,
	/*192kHz, the extreme end of pro audio interfaces. Almost never a real
	  microphone rate, and heavily oversampled for StereoKit's purposes.*/
	sound_sample_rate_ultra     = 192000,
} sound_sample_rate_;

SK_API sound_t      sound_find           (const char *id);
SK_API void         sound_set_id         (sound_t sound, const char *id);
SK_API const char*  sound_get_id         (const sound_t sound);
SK_API sound_t      sound_create         (const char *filename_utf8);
SK_API sound_t      sound_create_mem     (const char *id, const void *in_arr_data, size_t data_size);
SK_API sound_t      sound_create_stream  (float buffer_duration, sound_channels_ channels sk_default(sound_channels_mono), sound_sample_rate_ sample_rate sk_default(sound_sample_rate_default));
SK_API sound_t      sound_create_samples (const float *in_arr_samples_at_48000s, uint64_t sample_count, sound_channels_ channels sk_default(sound_channels_mono));
SK_API sound_channels_ sound_get_channels(sound_t sound);
SK_API asset_state_ sound_asset_state    (const sound_t sound);
SK_API sound_t      sound_generate       (void (*audio_generator)(float *out_arr_samples, uint64_t frame_start, uint64_t frame_count), float duration, sound_channels_ channels sk_default(sound_channels_mono));
SK_API void         sound_write_samples  (sound_t sound, const float *in_arr_samples,  uint64_t sample_count);
SK_API uint64_t     sound_read_samples   (sound_t sound, float       *out_arr_samples, uint64_t sample_count);
SK_API uint64_t     sound_unread_samples (sound_t sound);
SK_API uint64_t     sound_total_samples  (sound_t sound);
SK_API uint64_t     sound_cursor_samples (sound_t sound);
SK_API float        sound_get_decibels   (sound_t sound);
SK_API void         sound_set_decibels   (sound_t sound, float decibels);
SK_API sound_inst_t sound_play           (sound_t sound, vec3 at, const sound_play_t *opt_settings sk_default(nullptr));
SK_API float        sound_duration       (sound_t sound);
SK_API void         sound_addref         (sound_t sound);
SK_API void         sound_release        (sound_t sound);

SK_API void         sound_inst_stop         (sound_inst_t sound_inst);
SK_API bool32_t     sound_inst_is_playing   (sound_inst_t sound_inst);
SK_API void         sound_inst_set_pos      (sound_inst_t sound_inst, vec3 pos);
SK_API vec3         sound_inst_get_pos      (sound_inst_t sound_inst);
SK_API void         sound_inst_set_volume   (sound_inst_t sound_inst, float volume_pct);
SK_API float        sound_inst_get_volume   (sound_inst_t sound_inst);
SK_API void         sound_inst_set_pitch    (sound_inst_t sound_inst, float pitch_mult);
SK_API float        sound_inst_get_pitch    (sound_inst_t sound_inst);
SK_API void         sound_inst_set_spread   (sound_inst_t sound_inst, float spread_pct);
SK_API float        sound_inst_get_spread   (sound_inst_t sound_inst);
SK_API void         sound_inst_set_cutoff   (sound_inst_t sound_inst, float cutoff_hz);
SK_API void         sound_inst_set_paused   (sound_inst_t sound_inst, bool32_t paused);
SK_API bool32_t     sound_inst_get_paused   (sound_inst_t sound_inst);
SK_API void         sound_inst_seek         (sound_inst_t sound_inst, uint64_t sample);
SK_API uint64_t     sound_inst_get_cursor   (sound_inst_t sound_inst);
SK_API void         sound_inst_set_shape    (sound_inst_t sound_inst, const vec3 *in_arr_points, int32_t point_count, float radius);
SK_API float        sound_inst_get_intensity(sound_inst_t sound_inst);

/*A perceptual description of the acoustic space sounds play in. It's an
  environment rather than a literal room, so it covers everything from
  halls to forests. Spatial sounds feed a shared reverb whose level stays
  constant with distance, so the direct-to-reverb balance naturally carries
  how far away a sound is. A wet of 0 disables the system entirely at zero cost,
  and a zeroed struct is the off state. Language bindings provide preset
  values for common spaces as starting points.*/
typedef struct audio_env_t {
	/*Reverb level, 0-1. 0 turns environmental acoustics off completely,
	  and is the default.*/
	float wet;
	/*Decay time in seconds, which is how long the tail takes to fall 60dB
	  at mid frequencies. Rooms are ~0.4s, cathedrals a few seconds. Clamped
	  to 0.05-10.*/
	float decay;
	/*0-1, extra high frequency decay. Soft or leafy spaces are high,
	  tiled rooms are low.*/
	float damp;
	/*Size of the space in meters, clamped to 2-40. Drives the spacing of
	  the echoes that build the tail. Changing this restarts the tail,
	  where the other fields all glide smoothly.*/
	float size;
	/*0-1, how quickly discrete echoes blur into a dense wash. Scattered
	  spaces like forests are high, bare rooms lower.*/
	float scatter;
	/*0-1, level of the distinct early reflections off the space's
	  surfaces, which are the first bounces that glue a sound to the room.
	  The ground bounce keeps a minimum presence, but walls and ceiling
	  scale fully with this, so outdoor spaces sit near 0.*/
	float reflect;
} audio_env_t;

SK_API void         audio_set_volume        (float volume);
SK_API float        audio_get_volume        (void);
SK_API void         audio_set_bus_volume    (sound_bus_ bus, float volume);
SK_API float        audio_get_bus_volume    (sound_bus_ bus);
SK_API void         audio_set_listener      (const pose_t *opt_pose);
SK_API float        audio_get_output_decibels(void);
SK_API void         audio_set_env           (audio_env_t environment);
SK_API audio_env_t  audio_get_env           (void);

///////////////////////////////////////////

SK_API int32_t      mic_device_count     (void);
SK_API const char*  mic_device_name      (int32_t index);
SK_API bool32_t     mic_start            (const char *device_name sk_default(nullptr), sound_sample_rate_ sample_rate sk_default(sound_sample_rate_default), sound_t *opt_out_stream sk_default(nullptr));
SK_API void         mic_stop             (void);
SK_API SK_DEPRECATED sound_t mic_get_stream(void);
SK_API bool32_t     mic_is_recording     (void);

///////////////////////////////////////////

typedef struct file_filter_t {
	char ext[32];
} file_filter_t;

/*When opening the Platform.FilePicker, this enum describes
  how the picker should look and behave.*/
typedef enum picker_mode_ {
	/*Allow opening a single file.*/
	picker_mode_open,
	/*Allow the user to enter or select the name of the
	  destination file.*/
	picker_mode_save,
} picker_mode_;

/*Soft keyboard layouts are often specific to the type of text that they're
  editing! This enum is a collection of common text contexts that SK can pass
  along to the OS's soft keyboard for a more optimal layout.*/
typedef enum text_context_ {
	/*General text editing, this is the most common type of text, and would
	  result in a 'standard' keyboard layout.*/
	text_context_text = 0,
	/*Numbers and numerical values.*/
	text_context_number = 1,
	/*This text specifically represents some kind of URL/URI address.*/
	text_context_uri = 2,
	/*This is a password, and should not be visible when typed!*/
	text_context_password = 3,

} text_context_;
SK_MakeFlag(text_context_);

SK_API void     platform_file_picker        (picker_mode_ mode, void *callback_data, void (*picker_callback   )(void *callback_data, bool32_t confirmed, const char *filename), const file_filter_t *filters, int32_t filter_count);
SK_API void     platform_file_picker_sz     (picker_mode_ mode, void *callback_data, void (*picker_callback_sz)(void *callback_data, bool32_t confirmed, const char *filename_ptr, int32_t filename_length), const file_filter_t *in_arr_filters, int32_t filter_count);
SK_API void     platform_file_picker_close  (void);
SK_API bool32_t platform_file_picker_visible(void);
SK_API bool32_t platform_read_file          (const char *filename_utf8,  void **out_data, size_t *out_size);
SK_API bool32_t platform_write_file         (const char *filename_utf8,  const void *data, size_t size);
SK_API bool32_t platform_write_file_text    (const char *filename_utf8,  const char* text_utf8);

SK_API bool32_t platform_keyboard_get_force_fallback(void);
SK_API void     platform_keyboard_set_force_fallback(bool32_t force_fallback);
SK_API void     platform_keyboard_show              (bool32_t visible, text_context_ type);
SK_API bool32_t platform_keyboard_visible           (void);
SK_API bool32_t platform_keyboard_set_layout        (text_context_ type, const char** keyboard_layout, int layouts_num);

///////////////////////////////////////////

/*Should this interactor behave like a single point in space interacting with
  elements? Or should it behave more like an intangible line? Hit detection is
  still capsule shaped, but behavior may change a little to reflect the primary
  position of the point interactor. This can also be thought of as direct
  interaction vs indirect interaction. */
typedef enum interactor_type_ {
	/*The interactor represents a physical point in space, such as a fingertip
	  or the point of a pencil. Points do not use directionality for their
	  interactions, nor do they take into account the distance of an element
	  along the 'ray' of the capsule. */
	interactor_type_point,
	/*The interactor represents a less tangible line or ray of interaction,
	  such as a laser pointer or eye gaze. Lines will occasionally consider the
	  directionality of the interactor to discard backpressing certain
	  elements,and use distance along the line for occluding elements that are
	  behind other elements.*/
	interactor_type_line,
} interactor_type_;

/*A bit-flag mask for interaction event types. This allows or informs what type
  of events an interactor can perform, or an element can respond to.*/
typedef enum interactor_event_ {
	/*Poke events represent direct physical interaction with elements via a
	  single point. This might be like a fingertip pressing a button, or a
	  pencil tip on a page of a paper.*/
	interactor_event_poke  = 1 << 1,
	/*Grip events represent the gripping gesture of the hand. This can also map
	  to something like the grip button on a controller. This is generally for
	  larger objects where humans have a tendency to make full fisted grasping
	  motions, like with door handles or sword hilts.*/
	interactor_event_grip  = 1 << 2,
	/*Pinch events represent the pinching gesture of the hand, where the index
	  finger tip and thumb tip come together. This can also map to something
	  like the trigger button of a controller. This is generally for smaller
	  objects where humans tend to grasp more delicately with just their
	  fingertips, like with a pencil or switches.*/
	interactor_event_pinch = 1 << 3,
} interactor_event_;
SK_MakeFlag(interactor_event_);

/*This describes how an interactor commits an interaction with an element.
  Does it activate from the physical position of the interactor (like a finger
  poking through a button), or from its activation/button state (like a pinch
  or a trigger click)? This is independent of `InteractorType`, which describes
  the interactor's shape rather than what triggers it.*/
typedef enum interactor_activation_ {
	/*This interactor uses its `active` state to determine element
	  activation.*/
	interactor_activation_state,
	/*This interactor uses its motion position to determine the element
	  activation.*/
	interactor_activation_position,
} interactor_activation_;

/*A bit-flag describing the physical source an interactor's input comes from,
  such as a specific hand, controller, or the mouse. Interactors that share a
  source are mutually exclusive, so while one is actively interacting, the
  others won't begin a new interaction. This is how the poke, pinch, and aim
  interactors of a single hand avoid fighting over the same element. The bits
  at and above `InteractorSource.Max` are free for your own custom sources.*/
typedef enum interactor_source_ {
	/*A unique, independent source. Interactors with this source never group
	  with any other interactor, and are invisible to source queries like
	  `Interactor.IsInteracting`. This is the default 'shares nothing' source.*/
	interactor_source_unique           = 0,
	/*The left hand.*/
	interactor_source_hand_left        = 1 << 0,
	/*The right hand.*/
	interactor_source_hand_right       = 1 << 1,
	/*The left motion controller.*/
	interactor_source_controller_left  = 1 << 2,
	/*The right motion controller.*/
	interactor_source_controller_right = 1 << 3,
	/*Gaze or eye tracking based input.*/
	interactor_source_gaze             = 1 << 4,
	/*A mouse pointer.*/
	interactor_source_mouse            = 1 << 5,
	/*Matches with all sources!*/
	interactor_source_any              = 0x7FFFFFFF,
	/*The first bit available for your own custom interactor sources. Bits at
	  and above this are unused by StereoKit, so you can define your own
	  relative to it, for example `(InteractorSource)((int)InteractorSource.Max << 1)`.*/
	interactor_source_max              = 1 << 6,
} interactor_source_;
SK_MakeFlag(interactor_source_);

/*A bit-flag for the current state of a button input.*/
typedef enum button_state_ {
	/*Is the button currently up, unpressed?*/
	button_state_inactive      = 0,
	/*Is the button currently down, pressed?*/
	button_state_active        = 1 << 0,
	/*Has the button just been released? Only true for a single frame.*/
	button_state_just_inactive = 1 << 1,
	/*Has the button just been pressed? Only true for a single frame.*/
	button_state_just_active   = 1 << 2,
	/*Was a button activation just canceled this frame? A pinch or ray that's
	  pulled too far from a pressed UI button cancels it, so it ends without
	  firing. Only true for a single frame.*/
	button_state_just_canceled = 1 << 3,
	/*Has the button just changed state this frame? Includes presses,
	  releases, and canceled activations.*/
	button_state_changed       = button_state_just_inactive | button_state_just_active | button_state_just_canceled,
	/*Matches with all states!*/
	button_state_any           = 0x7FFFFFFF,
} button_state_;
SK_MakeFlag(button_state_);

/*Options for what type of interactors StereoKit provides by default.*/
typedef enum default_interactors_ {
	/*Use the XR backend's default interactor mode. This is 'all' for XR,
	'mouse' for simulator and window, and 'none' for offscreen.*/
	default_interactors_default,
	/*Don't provide any interactors at all. This means you either don't want
	interaction, or are providing your own custom interactors.*/
	default_interactors_none,
	/*Auto-switch between hands and controllers based on the current input
	source. This provides aim, pinch, and poke interactors for hands, and
	aim rays for controllers.*/
	default_interactors_all,
	/*Always use the default hand interactors, using simulated hands when
	articulated hand tracking is not available.*/
	default_interactors_hands,
	/*Always use the default controller interactors.*/
	default_interactors_controllers,
	/*Always use the default mouse interactor.*/
	default_interactors_mouse,
} default_interactors_;

/*A handle to an interactor, from `interactor_create` or `interactor_get`.
  Handles go stale once their interactor is destroyed. 0 means no
  interactor, so a zeroed handle is "none".*/
typedef int32_t interactor_t;

SK_API interactor_t          interactor_create                  (interactor_type_ shape_type, interactor_event_ events, interactor_activation_ activation_type, interactor_source_ source, float capsule_radius, int32_t secondary_motion_dimensions);
SK_API void                  interactor_destroy                 (      interactor_t interactor);
SK_API void                  interactor_update                  (      interactor_t interactor, vec3 capsule_start, vec3 capsule_end, pose_t motion, vec3 motion_anchor, vec3 secondary_motion, button_state_ active, button_state_ tracked);
SK_API void                  interactor_set_min_distance        (      interactor_t interactor, float min_distance);
SK_API float                 interactor_get_min_distance        (const interactor_t interactor);
SK_API vec3                  interactor_get_capsule_start       (const interactor_t interactor);
SK_API vec3                  interactor_get_capsule_end         (const interactor_t interactor);
SK_API void                  interactor_set_radius              (      interactor_t interactor, float radius);
SK_API float                 interactor_get_radius              (const interactor_t interactor);
SK_API button_state_         interactor_get_tracked             (const interactor_t interactor);
SK_API id_hash_t             interactor_get_focused             (const interactor_t interactor);
SK_API id_hash_t             interactor_get_active              (const interactor_t interactor);
SK_API bool32_t              interactor_get_focus_bounds        (const interactor_t interactor, pose_t* out_pose_world, bounds_t* out_bounds_local, vec3* out_at_local);
SK_API pose_t                interactor_get_motion              (const interactor_t interactor);
SK_API interactor_type_      interactor_get_type                (const interactor_t interactor);
SK_API interactor_event_     interactor_get_events              (const interactor_t interactor);
SK_API interactor_activation_ interactor_get_activation         (const interactor_t interactor);
SK_API interactor_source_    interactor_get_source              (const interactor_t interactor);
SK_API int32_t               interactor_get_secondary_dims      (const interactor_t interactor);

SK_API int32_t               interactor_count                   (void);
SK_API interactor_t          interactor_get                     (int32_t index);

SK_API bool32_t              interactor_is_interacting          (interactor_source_ source);

SK_API void                  interaction_set_default_interactors(default_interactors_ default_interactors);
SK_API default_interactors_  interaction_get_default_interactors();
SK_API void                  interaction_set_default_draw       (bool32_t draw_interactors);
SK_API bool32_t              interaction_get_default_draw       (void);

///////////////////////////////////////////

/*What type of device is the source of the pointer? This is a
  bit-flag that can contain some input source family information.*/
typedef enum input_source_ {
	/*Matches with all input sources!*/
	input_source_any           = 0x7FFFFFFF,
	/*Matches with any hand input source.*/
	input_source_hand          = 1 << 0,
	/*Matches with left hand input sources.*/
	input_source_hand_left     = 1 << 1,
	/*Matches with right hand input sources.*/
	input_source_hand_right    = 1 << 2,
	/*Matches with Gaze category input sources.
	Obsolete: Use Input.Eyes*/
	input_source_gaze          = 1 << 4,
	/*Matches with the head gaze input source.
	Obsolete: Use Input.Eyes*/
	input_source_gaze_head     = 1 << 5,
	/*Matches with the eye gaze input source.
	Obsolete: Use Input.Eyes*/
	input_source_gaze_eyes     = 1 << 6,
	/*Matches with mouse cursor simulated gaze as an input source.
	Obsolete: Use Input.Eyes*/
	input_source_gaze_cursor   = 1 << 7,
	/*Matches with any input source that has an activation button!
	Obsolete*/
	input_source_can_press     = 1 << 8,
} input_source_;
SK_MakeFlag(input_source_);

/*An enum for indicating which hand to use!*/
typedef enum handed_ {
	/*Left hand.*/
	handed_left                = 0,
	/*Right hand.*/
	handed_right               = 1,
	/*The number of hands one generally has, this is much nicer
	  than doing a for loop with '2' as the condition! It's much clearer
	  when you can loop Hand.Max times instead.*/
	handed_max                 = 2,
} handed_;

/*This is the tracking state of a sensory input in the world,
  like a controller's position sensor, or a QR code identified by a
  tracking system.*/
typedef enum track_state_ {
	/*The system has no current knowledge about the state of
	  this input. It may be out of visibility, or possibly just
	  disconnected.*/
	track_state_lost           = 0,
	/*The system doesn't know for sure where this is, but it
	  has an educated guess that may be inferred from previous data at
	  a lower quality. For example, a controller may still have
	  accelerometer data after going out of view, which can still be
	  accurate for a short time after losing optical tracking.*/
	track_state_inferred       = 1,
	/*The system actively knows where this input is. Within
	  the constraints of the relevant hardware's capabilities, this is
	  as accurate as it gets!*/
	track_state_known          = 2,
} track_state_;

/*This enum provides information about StereoKit's hand tracking data source.
  It allows you to distinguish between true hand data such as that provided by
  a Leap Motion Controller, and simulated data that StereoKit provides when
  true hand data is not present.*/
typedef enum hand_source_ {
	/*There is currently no source of hand data! This means there are no
	  tracked controllers, or active hand tracking systems. This may happen if
	  the user has hand tracking disabled, and no active controllers.*/
	hand_source_none = 0,
	/*The current hand data is a simulation of hand data rather than true hand
	  data. It is backed by either a controller, or a mouse, and may have a
	  more limited range of motion. */
	hand_source_simulated,
	/*This is true hand data which exhibits the full range of motion of a
	  normal hand. It is backed by something like a Leap Motion Controller, or
	  some other optical (or maybe glove?) hand tracking system.*/
	hand_source_articulated,
	/*This hand data is provided by your use of SK's override functionality.
	  What properties it exhibits depends on what override data you're sending
	  to StereoKit!*/
	hand_source_overridden,
} hand_source_;

/*Pointer is an abstraction of a number of different input sources,
and a way to surface input events!*/
typedef struct pointer_t {
	/*What input source did this pointer come from? This is a bit-flag
	that contains input family and capability information.*/
	input_source_ source;
	/*Is the pointer source being tracked right now?*/
	button_state_ tracked;
	/*What is the state of the input source's 'button', if it has one?*/
	button_state_ state;
	/*A ray in the direction of the pointer.*/
	ray_t         ray;
	/*Orientation of the pointer! Since a Ray has no concept of 'up',
	this can be used to retrieve more orientation information.*/
	quat          orientation;
} pointer_t;

/*Index values for each finger! From 0-4, from thumb to little finger.*/
typedef enum finger_id_ {
	/*Finger 0.*/
	finger_id_thumb  = 0,
	/*The primary index/pointer finger! Finger 1.*/
	finger_id_index  = 1,
	/*Finger 2, next to the index finger.*/
	finger_id_middle = 2,
	/*Finger 3! What does one do with this finger? I guess... wear rings on it?*/
	finger_id_ring   = 3,
	/*Finger 4, the smallest little finger! AKA, The Pinky.*/
	finger_id_little = 4
} finger_id_;

/*Here's where hands get crazy! Technical terms, and watch out for the thumbs!*/
typedef enum joint_id_ {
	/*Joint 0. This is at the base of the hand, right above the wrist. For the
	thumb, Root and KnuckleMajor have the same value.*/
	joint_id_root          = 0,
	/*Joint 1. These are the knuckles at the top of the palm! For the thumb,
	Root and KnuckleMajor have the same value.*/
	joint_id_knuckle_major = 1,
	/*Joint 2. These are the knuckles in the middle of the finger! First joints
	on the fingers themselves.*/
	joint_id_knuckle_mid   = 2,
	/*Joint 3. The joints right below the fingertip!*/
	joint_id_knuckle_minor = 3,
	/*Joint 4. The end/tip of each finger!*/
	joint_id_tip           = 4
} joint_id_;

/*A single joint on the hand.*/
typedef struct hand_joint_t {
	/*The center of the joint, in world space meters.*/
	vec3          position;
	/*The joint's world space orientation, where forward points to the next
	  joint down the finger, and up points towards the back of the hand. On
	  the left hand, right points towards the thumb, and on the right hand,
	  right points away from the thumb.*/
	quat          orientation;
	/*The distance from this joint to the surface of the hand, in meters.*/
	float         radius;
} hand_joint_t;

/*Information about a hand! All poses and positions are in world space
  meters.*/
typedef struct hand_t {
	/*The hand's joints, indexed as `fingers[finger_id_][joint_id_]`. Each
	  finger has 5 joints from root to tip, so the thumb's root and
	  knuckle_major are the same joint.*/
	hand_joint_t  fingers[5][5];
	/*Pose of the wrist. This is at the base of the hand, with a rigid
	  orientation that points forward towards the fingers, unrelated to the
	  forearm. Handy for making a hand relative coordinate space!*/
	pose_t        wrist;
	/*The position and orientation of the palm! Forward is the direction the
	  flat of the palm is facing, "Iron Man" style. +X is to the outside of
	  the right hand, and to the inside of the left hand. Tracked hands put
	  the position at the middle of the middle finger's root (metacarpal)
	  bone, while simulated hands put it on the palm's surface.*/
	pose_t        palm;
	/*Where the hand is pointing to, provided by the OpenXR runtime or by a
	  StereoKit fallback. This typically starts at the index finger's primary
	  knuckle, and points along a line from the shoulder to that knuckle.*/
	pose_t        aim;
	/*An approximation of where the center of a pinch gesture happens, and
	  the most stable pinch location StereoKit can give you. StereoKit's UI
	  uses this.*/
	vec3          pinch_pt;
	/*Is this a right hand, or a left hand?*/
	handed_       handedness;
	/*Is the hand being tracked by the sensors right now?*/
	button_state_ tracked_state;
	/*Is the hand making a pinch gesture right now? Finger and thumb
	  together.*/
	button_state_ pinch_state;
	/*Is the hand making a grip gesture right now? Fingers next to the palm.*/
	button_state_ grip_state;
	/*A filter state for when the hand is ready to interact with something at
	  a distance. This factors in things like palm direction, distance from
	  the body, and the pinch and tracked states.*/
	button_state_ aim_ready;
	/*The size of the hand in meters, measured along the middle finger from
	  root to tip. This is recalculated fairly often, and can vary by as much
	  as a centimeter.*/
	float         size;
	/*How far into the pinch gesture is the hand, from 0 for an outstretched
	  resting hand, to 1 for fingers touching?*/
	float         pinch_activation;
	/*How far into the grip gesture is the hand, from 0 for an outstretched
	  resting hand, to 1 for the ring finger touching the base of the palm?*/
	float         grip_activation;
} hand_t;

/*A physical controller input device, with its tracking information,
  buttons, analog stick and triggers! The menu button is tracked separately
  with `input_controller_menu`. All poses are in world space meters.*/
typedef struct controller_t {
	/*The grip pose of the controller, roughly the center of where the hand
	  holds it. Check `tracked_pos` and `tracked_rot` for how current this
	  is.*/
	pose_t        pose;
	/*The pose of the hand's palm on the controller, used for placing the
	  hand mesh. Forward is towards the fingers, and up is towards the thumb.
	  On the right hand, +X goes into the palm, and on the left hand, +X goes
	  out of the palm.*/
	pose_t        palm;
	/*Where the controller points from and to. Great for pointer rays and far
	  interactions.*/
	pose_t        aim;
	/*The overall tracking state. This reports tracked if either position or
	  rotation is tracked, so it's a good way to check if the controller is
	  connected at all.*/
	button_state_ tracked;
	/*Tracking state of the controller's position. This is usually the first
	  part of tracking to go, like when the controller leaves the cameras'
	  view.*/
	track_state_  tracked_pos;
	/*Tracking state of the controller's rotation.*/
	track_state_  tracked_rot;
	/*The click state of the analog stick or directional pad.*/
	button_state_ stick_click;
	/*The first general purpose button. On a Quest Touch controller, this is
	  'X' on the left controller and 'A' on the right.*/
	button_state_ x1;
	/*The second general purpose button. On a Quest Touch controller, this is
	  'Y' on the left controller and 'B' on the right.*/
	button_state_ x2;
	/*The index finger trigger, from 0 for untouched to 1 for fully pressed.
	  A binary trigger jumps straight from 0 to 1.*/
	float         trigger;
	/*The grip button under the middle finger, from 0 for untouched to 1 for
	  fully pressed. A binary grip jumps straight from 0 to 1.*/
	float         grip;
	/*The analog stick position, usually -1 to +1 on each axis. This is raw
	  input, so there's no dead-zone unless the OpenXR runtime adds one.*/
	vec2          stick;
} controller_t;

/*This stores information about the mouse! What's its state, where's it
pointed, do we even have one?*/
typedef struct mouse_t {
	/*Is the mouse available to use? Most MR systems likely won't have a mouse!*/
	bool32_t      available;
	/*Position of the mouse relative to the window it's in! This is the number
	of render pixels from the top left corner of the window.*/
	vec2          pos;
	/*How much has the mouse moved during this frame? This is normally just the
	change in `pos`, measured in pixels. In relative mouse mode `pos` is frozen
	and this becomes the only source of motion, in the mouse's raw device units
	rather than pixels.*/
	vec2          pos_change;
	/*What's the current scroll value for the mouse's scroll wheel? This
	accumulates 120 units per wheel notch, and touchpads can produce
	fractional amounts.*/
	float         scroll;
	/*How much has the scroll wheel value changed during this frame? One
	wheel notch is 120 units.*/
	float         scroll_change;
} mouse_t;

/*How should the mouse cursor behave? This is only relevant on backends with a
  real cursor to control, the Simulator and Window backends. Elsewhere, the
  mode is remembered, but has nothing to act on.*/
typedef enum mouse_mode_ {
	/*The cursor is visible, and free to move anywhere, including outside the
	  window. This is the default.*/
	mouse_mode_normal = 0,
	/*The cursor is invisible, but behaves exactly as it does in normal mode.
	  The mouse's position is still valid, and it can still leave the window.*/
	mouse_mode_hidden,
	/*The cursor is invisible and locked in place, which is what you want for
	  mouse-look style camera control. The mouse's position stops moving, and
	  its position change becomes the only source of motion. That change is
	  in the mouse's raw device units, free of pointer acceleration, and never
	  runs out of room at the edge of the screen.*/
	mouse_mode_relative,
} mouse_mode_;

/*A collection of system key codes, representing keyboard
  characters and mouse buttons. Based on VK codes.*/
typedef enum key_ {
	/*Doesn't represent a key, generally means this item has not been set to
	  any particular value!*/
	key_none      = 0x00,
	/*Left mouse button.*/
	key_mouse_left = 0x01,
	/*Right mouse button.*/
	key_mouse_right = 0x02,
	/*Center mouse button.*/
	key_mouse_center = 0x04,
	/*Mouse forward button.*/
	key_mouse_forward = 0x05,
	/*Mouse back button.*/
	key_mouse_back = 0x06,

	/*Backspace*/
	key_backspace = 0x08,
	/*Tab*/
	key_tab       = 0x09,
	/*Return, or Enter.*/
	key_return    = 0x0D,
	/*Left or right Shift.*/
	key_shift     = 0x10,
	/*Left or right Control key.*/
	key_ctrl      = 0x11,
	/*Left or right Alt key.*/
	key_alt       = 0x12,
	/*Caps lock. This is the key's pressed state, not whether caps lock
	  is toggled on.*/
	key_caps_lock = 0x14,
	/*Escape*/
	key_esc       = 0x1B,
	/*Space*/
	key_space     = 0x20,
	/*End*/
	key_end       = 0x23,
	/*Home*/
	key_home      = 0x24,
	/*Left arrow key.*/
	key_left      = 0x25,
	/*Right arrow key.*/
	key_right     = 0x27,
	/*Up arrow key.*/
	key_up        = 0x26,
	/*Down arrow key.*/
	key_down      = 0x28,
	/*Page up*/
	key_page_up   = 0x21,
	/*Page down*/
	key_page_down = 0x22,
	/*Printscreen*/
	key_printscreen=0x2A,
	/*Any Insert key.*/
	key_insert    = 0x2D,
	/*Any Delete key.*/
	key_del       = 0x2E,

	/*Keyboard top row 0, with shift is ')'.*/
	key_0 = 0x30,
	/*Keyboard top row 1, with shift is '!'.*/
	key_1 = 0x31,
	/*Keyboard top row 2, with shift is '@'.*/
	key_2 = 0x32,
	/*Keyboard top row 3, with shift is '#'.*/
	key_3 = 0x33,
	/*Keyboard top row 4, with shift is '$'.*/
	key_4 = 0x34,
	/*Keyboard top row 5, with shift is '%'.*/
	key_5 = 0x35,
	/*Keyboard top row 6, with shift is '^'.*/
	key_6 = 0x36,
	/*Keyboard top row 7, with shift is '&'.*/
	key_7 = 0x37,
	/*Keyboard top row 8, with shift is '*'.*/
	key_8 = 0x38,
	/*Keyboard top row 9, with shift is '('.*/
	key_9 = 0x39,

	/*a/A*/
	key_a = 0x41,
	/*b/B*/
	key_b = 0x42,
	/*c/C*/
	key_c = 0x43,
	/*d/D*/
	key_d = 0x44,
	/*e/E*/
	key_e = 0x45,
	/*f/F*/
	key_f = 0x46,
	/*g/G*/
	key_g = 0x47,
	/*h/H*/
	key_h = 0x48,
	/*i/I*/
	key_i = 0x49,
	/*j/J*/
	key_j = 0x4A,
	/*k/K*/
	key_k = 0x4B,
	/*l/L*/
	key_l = 0x4C,
	/*m/M*/
	key_m = 0x4D,
	/*n/N*/
	key_n = 0x4E,
	/*o/O*/
	key_o = 0x4F,
	/*p/P*/
	key_p = 0x50,
	/*q/Q*/
	key_q = 0x51,
	/*r/R*/
	key_r = 0x52,
	/*s/S*/
	key_s = 0x53,
	/*t/T*/
	key_t = 0x54,
	/*u/U*/
	key_u = 0x55,
	/*v/V*/
	key_v = 0x56,
	/*w/W*/
	key_w = 0x57,
	/*x/X*/
	key_x = 0x58,
	/*y/Y*/
	key_y = 0x59,
	/*z/Z*/
	key_z = 0x5A,

	/*0 on the numpad, when numlock is on.*/
	key_num0 = 0x60,
	/*1 on the numpad, when numlock is on.*/
	key_num1 = 0x61,
	/*2 on the numpad, when numlock is on.*/
	key_num2 = 0x62,
	/*3 on the numpad, when numlock is on.*/
	key_num3 = 0x63,
	/*4 on the numpad, when numlock is on.*/
	key_num4 = 0x64,
	/*5 on the numpad, when numlock is on.*/
	key_num5 = 0x65,
	/*6 on the numpad, when numlock is on.*/
	key_num6 = 0x66,
	/*7 on the numpad, when numlock is on.*/
	key_num7 = 0x67,
	/*8 on the numpad, when numlock is on.*/
	key_num8 = 0x68,
	/*9 on the numpad, when numlock is on.*/
	key_num9 = 0x69,

	/*Function key F1.*/
	key_f1  = 0x70,
	/*Function key F2.*/
	key_f2  = 0x71,
	/*Function key F3.*/
	key_f3  = 0x72,
	/*Function key F4.*/
	key_f4  = 0x73,
	/*Function key F5.*/
	key_f5  = 0x74,
	/*Function key F6.*/
	key_f6  = 0x75,
	/*Function key F7.*/
	key_f7  = 0x76,
	/*Function key F8.*/
	key_f8  = 0x77,
	/*Function key F9.*/
	key_f9  = 0x78,
	/*Function key F10.*/
	key_f10 = 0x79,
	/*Function key F11.*/
	key_f11 = 0x7A,
	/*Function key F12.*/
	key_f12 = 0x7B,

	/*,/&lt;*/
	key_comma = 0xBC,
	/*./&gt;*/
	key_period = 0xBE,
	/*/*/
	key_slash_fwd = 0xBF,
	/*\*/
	key_slash_back = 0xDC,
	/*;/:*/
	key_semicolon = 0xBA,
	/*'/"*/
	key_apostrophe = 0xDE,
	/*[/{*/
	key_bracket_open = 0xDB,
	/*]/}*/
	key_bracket_close = 0xDD,
	/*-/_*/
	key_minus = 0xBD,
	/*=/+*/
	key_equals = 0xBB,
	/*`/~*/
	key_backtick = 0xc0,
	/*The Windows/Mac Command button on the left side of the keyboard.*/
	key_lcmd = 0x5B,
	/*The Windows/Mac Command button on the right side of the keyboard.*/
	key_rcmd = 0x5C,
	/*Numpad '*', NOT the same as number row '*'.*/
	key_multiply = 0x6A,
	/*Numpad '+', NOT the same as number row '+'.*/
	key_add = 0x6B,
	/*Numpad '-', NOT the same as number row '-'.*/
	key_subtract = 0x6D,
	/*Numpad '.', NOT the same as character '.'.*/
	key_decimal = 0x6E,
	/*Numpad '/', NOT the same as character '/'.*/
	key_divide = 0x6F,
	/*Maximum value for key codes.*/
	key_MAX = 0xFF,
} key_;

/*Describes what kind of keyboard input event this is.*/
typedef enum keyboard_event_type_ {
	/*Not an event. Consuming returns this once no events remain in this
	  frame's queue, and reading by index returns it for an index outside the
	  queue.*/
	keyboard_event_type_none = 0,
	/*A key was pressed. Auto-repeats arrive as additional press events with no
	  release between them, one per repeat.*/
	keyboard_event_type_key_press,
	/*A key was released.*/
	keyboard_event_type_key_release,
	/*A single codepoint of insertable text.*/
	keyboard_event_type_text,
} keyboard_event_type_;

/*A bit flag describing which of the keyboard's modifier keys are held.*/
typedef enum key_mod_ {
	/*No modifier keys are held.*/
	key_mod_none = 0,
	/*Either shift key.*/
	key_mod_shift = 1 << 0,
	/*Either ctrl key.*/
	key_mod_ctrl = 1 << 1,
	/*Either alt key.*/
	key_mod_alt = 1 << 2,
	/*Either Windows/Mac Command key.*/
	key_mod_cmd = 1 << 3,
} key_mod_;
SK_MakeFlag(key_mod_);

/*A single keyboard input event, either a key press, a key release, or one
  codepoint of insertable text. Events preserve the exact order they were
  produced in, including how text and keys interleave.*/
typedef struct keyboard_event_t {
	/*What kind of event this is, and which of the fields below apply.*/
	keyboard_event_type_ type;
	/*The key for press and release events, and none for text events. Mouse
	  buttons arrive here too, as the mouse key values.*/
	key_                 key;
	/*The modifier keys held when this event was produced. A modifier's own
	  press event includes itself, its release event does not.*/
	key_mod_             modifiers;
	/*The UTF-32 codepoint for text events, 0 for key events.*/
	char32_t             character;
} keyboard_event_t;

/*Represents an input from an XR headset's controller!*/
typedef enum controller_key_ {
	/*Doesn't represent a key, generally means this item has not been set to
	  any particular value!*/
	controller_key_none = 0,
	/*The trigger button on the controller, where the user's index finger
	  typically sits.*/
	controller_key_trigger,
	/*The grip button on the controller, usually where the fingers that are not
	  the index finger sit.*/
	controller_key_grip,
	/*This is the lower of the two primary thumb buttons, sometimes labelled X,
	  and sometimes A. */
	controller_key_x1,
	/*This is the upper of the two primary thumb buttons, sometimes labelled Y,
	  and sometimes B. */
	controller_key_x2,
	/*This is when the thumbstick on the controller is actually pressed. This
	  has nothing to do with the horizontal or vertical movement of the stick.*/
	controller_key_stick,
	/*This is the menu, or settings button of the controller.*/
	controller_key_menu,
} controller_key_;

/*Index values for input poses. These represent tracked spatial poses
  from the XR system, such as hand or controller positions and
  orientations.*/
typedef enum input_pose_ {
	/*The user's eye gaze, where they're looking in the world. Requires
	  eye tracking hardware and permissions to provide meaningful data.*/
	input_pose_eyes,
	/*The left hand/controller grip pose, centered in the hand where you'd
	  hold something like a sword hilt or a tool handle.*/
	input_pose_l_grip,
	/*The left hand/controller palm pose, located at the surface of the
	  palm. Forward points along the fingers and Up toward the thumb, with
	  X+ into the palm on the right hand, and out of the palm on the left.
	  This is the controller's palm orientation, which faces along the
	  fingers rather than out from the palm. Uses the palm pose OpenXR
	  extension when available, and falls back to an approximation when
	  it's not.*/
	input_pose_l_palm,
	/*The left hand/controller aim pose. This points forward from the hand
	  like a laser pointer, useful for UI interaction at a distance.*/
	input_pose_l_aim,
	/*The left poke pose, located at the tip of the index finger. This is
	  provided by hand interaction systems such as the OpenXR hand
	  interaction extension, and may be present even when full articulated
	  hand tracking is not.*/
	input_pose_l_poke,
	/*The left pinch pose, located between the tips of the thumb and index
	  finger. This is provided by hand interaction systems such as the
	  OpenXR hand interaction extension, and may be present even when full
	  articulated hand tracking is not.*/
	input_pose_l_pinch,
	/*The left pose of a "detached controller", when the user has both hands
	  and controllers active in the scene.*/
	input_pose_l_detached,
	/*The right hand/controller grip pose, centered in the hand where
	  you'd hold something like a sword hilt or a tool handle.*/
	input_pose_r_grip,
	/*The right hand/controller palm pose, located at the surface of the
	  palm. Forward points along the fingers and Up toward the thumb, with
	  X+ into the palm on the right hand, and out of the palm on the left.
	  This is the controller's palm orientation, which faces along the
	  fingers rather than out from the palm. Uses the palm pose OpenXR
	  extension when available, and falls back to an approximation when
	  it's not.*/
	input_pose_r_palm,
	/*The right hand/controller aim pose. This points forward from the
	  hand like a laser pointer, useful for UI interaction at a
	  distance.*/
	input_pose_r_aim,
	/*The right poke pose, located at the tip of the index finger. This is
	  provided by hand interaction systems such as the OpenXR hand
	  interaction extension, and may be present even when full articulated
	  hand tracking is not.*/
	input_pose_r_poke,
	/*The right pinch pose, located between the tips of the thumb and index
	  finger. This is provided by hand interaction systems such as the
	  OpenXR hand interaction extension, and may be present even when full
	  articulated hand tracking is not.*/
	input_pose_r_pinch,
	/*The right pose of a "detached controller", when the user has both hands
	  and controllers active in the scene.*/
	input_pose_r_detached,

	/*Total number of input pose types.*/
	input_pose_max
} input_pose_;

/*Index values for analog float inputs from controllers. These are
  inputs that range from 0-1 based on how far the user has pressed
  them.*/
typedef enum input_float_ {
	/*The trigger on the left controller, where the user's index finger
	  typically rests. With the hand interaction extension, this carries
	  the hand's pinch value instead.*/
	input_float_l_trigger,
	/*The grip button on the left controller, usually where the remaining
	  fingers sit. With the hand interaction extension, this carries the
	  hand's grasp value instead.*/
	input_float_l_grip,
	/*The trigger on the right controller, where the user's index finger
	  typically rests. With the hand interaction extension, this carries
	  the hand's pinch value instead.*/
	input_float_r_trigger,
	/*The grip button on the right controller, usually where the remaining
	  fingers sit. With the hand interaction extension, this carries the
	  hand's grasp value instead.*/
	input_float_r_grip,

	/*Total number of input float types.*/
	input_float_max
} input_float_;

/*Index values for binary button inputs from controllers. These are
  on/off inputs that provide button_state_ information.*/
typedef enum input_button_ {
	/*Is the left hand ready to interact at a distance? This maps to the
	  pinch_ext/ready_ext binding from the hand interaction extension, and
	  factors in facing direction and pinch readiness.*/
	input_button_l_aim_ready,
	/*The left controller's thumbstick button, pressed by clicking the
	  stick inward. This has nothing to do with the stick's XY position.*/
	input_button_l_stick,
	/*The lower of the two left thumb buttons, sometimes labelled X, and
	  sometimes A.*/
	input_button_l_x1,
	/*The upper of the two left thumb buttons, sometimes labelled Y, and
	  sometimes B.*/
	input_button_l_x2,
	/*The menu or settings button on the left controller.*/
	input_button_l_menu,
	/*Is the right hand ready to interact at a distance? This maps to the
	  pinch_ext/ready_ext binding from the hand interaction extension, and
	  factors in facing direction and pinch readiness.*/
	input_button_r_aim_ready,
	/*The right controller's thumbstick button, pressed by clicking the
	  stick inward. This has nothing to do with the stick's XY position.*/
	input_button_r_stick,
	/*The lower of the two right thumb buttons, sometimes labelled X, and
	  sometimes A.*/
	input_button_r_x1,
	/*The upper of the two right thumb buttons, sometimes labelled Y, and
	  sometimes B.*/
	input_button_r_x2,
	/*The menu or settings button on the right controller.*/
	input_button_r_menu,

	/*Total number of input button types.*/
	input_button_max
} input_button_;

/*Index values for 2D axis inputs from controllers, like thumbsticks.
  These provide a vec2 with X and Y ranging from -1 to 1.*/
typedef enum input_xy_ {
	/*The thumbstick on the left controller. X is left/right, Y is
	  forward/back.*/
	input_xy_l_stick,
	/*The thumbstick on the right controller. X is left/right, Y is
	  forward/back.*/
	input_xy_r_stick,

	/*Total number of input XY types.*/
	input_xy_max
} input_xy_;

/*Index values for haptic outputs on controllers. These represent a
  destination for vibration playback, requested via Input.HapticPulse,
  Input.HapticWaveform, or Input.HapticCurve.*/
typedef enum input_haptic_ {
	/*The left controller's primary haptic actuator.*/
	input_haptic_l_controller,
	/*The right controller's primary haptic actuator.*/
	input_haptic_r_controller,

	/*Total number of haptic outputs.*/
	input_haptic_max
} input_haptic_;

/*Bit flags describing what playback modes a haptic output currently
  supports. Queryable via Input.HapticCaps. The set of supported modes
  may change at runtime whenever the active OpenXR interaction profile
  changes, which typically happens as the user picks up, sets down, or
  swaps a controller.*/
typedef enum input_haptic_caps_ {
	/*No haptic output is available right now (e.g. no controller is
	  bound, or the haptic action isn't active).*/
	input_haptic_caps_none     = 0,
	/*Simple frequency / amplitude / duration vibration via
	  Input.HapticPulse. Supported by every controller that has any
	  haptic actuator.*/
	input_haptic_caps_pulse    = 1 << 0,
	/*Sample-by-sample PCM playback via Input.HapticWaveform. Requires
	  the XR_FB_haptic_pcm OpenXR extension.*/
	input_haptic_caps_waveform = 1 << 1,
	/*Amplitude envelope playback via Input.HapticCurve. Requires the
	  XR_FB_haptic_amplitude_envelope OpenXR extension.*/
	input_haptic_caps_curve    = 1 << 2,
} input_haptic_caps_;

/*A bit-flag describing the tracking state of a pose, with separate
  bits for position and orientation. The PosAny, RotAny, and Any
  combinations are handy when you only care if there's tracking at
  all, and not whether it's directly measured or just an educated
  guess.*/
typedef enum pose_state_ {
	/*The pose has no tracking at all, neither position nor
	  orientation should be trusted.*/
	pose_state_lost         = 0,
	/*The position isn't directly tracked, but the system has an
	  educated guess for it. For example, a controller's accelerometer
	  can keep dead-reckoning the position for a short time after it
	  leaves optical view.*/
	pose_state_pos_inferred = 1 << 0,
	/*The orientation isn't directly tracked, but the system has an
	  educated guess for it, often from an IMU after the source has
	  left direct view.*/
	pose_state_rot_inferred = 1 << 1,
	/*The position is actively tracked by the underlying hardware,
	  to the best of its ability.*/
	pose_state_pos_known    = 1 << 2,
	/*The orientation is actively tracked by the underlying hardware,
	  to the best of its ability.*/
	pose_state_rot_known    = 1 << 3,

	/*Matches any positional tracking, whether the position is
	  directly known or just inferred.*/
	pose_state_pos_any = pose_state_pos_inferred | pose_state_pos_known,
	/*Matches any orientation tracking, whether the orientation is
	  directly known or just inferred.*/
	pose_state_rot_any = pose_state_rot_inferred | pose_state_rot_known,
	/*Matches any tracking at all, on position or orientation. A pose
	  with no overlap with this is fully lost.*/
	pose_state_any     = pose_state_pos_inferred | pose_state_pos_known | pose_state_rot_inferred | pose_state_rot_known,
} pose_state_;

/*An id for a simulated hand pose from `input_hand_sim_pose_add`. Valid
  ids start at 1, so 0 is never a valid pose.*/
typedef int32_t hand_sim_id_t;

SK_API const hand_t*         input_hand                      (handed_ hand);
SK_API void                  input_hand_override             (handed_ hand, const hand_joint_t *in_arr_hand_joints);
SK_API hand_source_          input_hand_source               (handed_ hand);
SK_API const controller_t*   input_controller                (handed_ hand);
SK_API button_state_         input_controller_menu           (void);
SK_API void                  input_controller_model_set      (handed_ hand, model_t model);
SK_API model_t               input_controller_model_get      (handed_ hand);
SK_API pose_t                input_controller_detached       (handed_ hand);
SK_API pose_t                input_head                      (void);
SK_API pose_t                input_eyes                      (void);
SK_API button_state_         input_eyes_tracked              (void);
SK_API const mouse_t*        input_mouse                     (void);
SK_API void                  input_mouse_mode_set            (mouse_mode_ mode);
SK_API mouse_mode_           input_mouse_mode_get            (void);
SK_API void                  input_key_inject_press          (key_ key);
SK_API void                  input_key_inject_release        (key_ key);
SK_API keyboard_event_t      input_keyboard_consume          (void);
SK_API int32_t               input_keyboard_event_count      (void);
SK_API keyboard_event_t      input_keyboard_event_at         (int32_t index);
SK_API void                  input_text_inject               (const char* text_utf8);
SK_API void                  input_hand_visible              (handed_ hand, bool32_t visible);
SK_API bool32_t              input_hand_get_visible          (handed_ hand);
SK_API void                  input_hand_material             (handed_ hand, material_t material);
SK_API bool32_t              input_get_finger_glow           (void);
SK_API void                  input_set_finger_glow           (bool32_t visible);

SK_API pose_t                input_pose                      (input_pose_   pose_type);
SK_API pose_state_           input_pose_state                (input_pose_   pose_type);
SK_API float                 input_float                     (input_float_  float_type);
SK_API button_state_         input_button                    (input_button_ button_type);
SK_API vec2                  input_xy                        (input_xy_     xy_type);
SK_API button_state_         input_key                       (key_ key);

SK_API input_haptic_caps_    input_haptic_caps               (input_haptic_ haptic_type);
SK_API float                 input_haptic_preferred_rate     (input_haptic_ haptic_type);
SK_API void                  input_haptic_pulse              (input_haptic_ haptic_type, float frequency, float amplitude, float duration_seconds);
SK_API void                  input_haptic_waveform           (input_haptic_ haptic_type, const float* in_arr_samples,    int32_t sample_count, float sample_rate_hz, bool32_t append, int32_t* out_prev_samples_consumed sk_default(nullptr));
SK_API void                  input_haptic_curve              (input_haptic_ haptic_type, const float* in_arr_amplitudes, int32_t sample_count, float sample_rate_hz);
SK_API void                  input_haptic_stop               (input_haptic_ haptic_type);

SK_API hand_sim_id_t         input_hand_sim_pose_add         (const pose_t* in_arr_palm_relative_hand_joints_25, controller_key_ button1, controller_key_ and_button2 sk_default(controller_key_none), key_ or_hotkey1 sk_default(key_none), key_ and_hotkey2 sk_default(key_none));
SK_API void                  input_hand_sim_pose_remove      (hand_sim_id_t id);
SK_API void                  input_hand_sim_pose_clear       (void);

SK_API SK_DEPRECATED char32_t input_text_consume             (void);
SK_API SK_DEPRECATED void    input_text_reset                (void);
SK_API SK_DEPRECATED void    input_text_inject_char          (char32_t character);
SK_API SK_DEPRECATED int32_t input_pointer_count             (input_source_ filter sk_default(input_source_any));
SK_API SK_DEPRECATED pointer_t input_pointer                 (int32_t index, input_source_ filter sk_default(input_source_any));
SK_API SK_DEPRECATED void    input_subscribe                 (input_source_ source, button_state_ input_event, void (*input_event_callback)(input_source_ source, button_state_ input_event, const sk_ref(pointer_t) in_pointer));
SK_API SK_DEPRECATED void    input_unsubscribe               (input_source_ source, button_state_ input_event, void (*input_event_callback)(input_source_ source, button_state_ input_event, const sk_ref(pointer_t) in_pointer));
SK_API SK_DEPRECATED void    input_fire_event                (input_source_ source, button_state_ input_event, const sk_ref(pointer_t) pointer);

///////////////////////////////////////////

/*This is a bit flag that describes what an anchoring system is capable of
  doing.*/
typedef enum anchor_caps_ {
	/*This anchor system can store/persist anchors across sessions. Anchors
	  must still be explicitly marked as persistent.*/
	anchor_caps_storable  = 1 << 0,
	/*This anchor system will provide extra accuracy in locating the Anchor, so
	  if the SLAM/6dof tracking drifts over time or distance, the anchor may
	  remain fixed in the correct physical space, instead of drifting with the
	  virtual content.*/
	anchor_caps_stability = 1 << 1,
} anchor_caps_;
SK_MakeFlag(anchor_caps_);

SK_API anchor_t              anchor_find                     (const char* asset_id_utf8);
SK_API anchor_t              anchor_create                   (pose_t pose);
SK_API void                  anchor_set_id                   (      anchor_t anchor, const char* asset_id_utf8);
SK_API const char*           anchor_get_id                   (const anchor_t anchor);
SK_API void                  anchor_addref                   (      anchor_t anchor);
SK_API void                  anchor_release                  (      anchor_t anchor);
SK_API bool32_t              anchor_try_set_persistent       (      anchor_t anchor, bool32_t persistent);
SK_API bool32_t              anchor_get_persistent           (const anchor_t anchor);
SK_API pose_t                anchor_get_pose                 (const anchor_t anchor);
SK_API bool32_t              anchor_get_changed              (const anchor_t anchor);
SK_API const char*           anchor_get_name                 (const anchor_t anchor);
SK_API button_state_         anchor_get_tracked              (const anchor_t anchor);
SK_API bool32_t              anchor_get_perception_anchor    (const anchor_t anchor, void** out_perception_spatial_anchor);

SK_API void                  anchor_delete                   (anchor_t anchor);
SK_API void                  anchor_clear_stored             (void);
SK_API anchor_caps_          anchor_get_capabilities         (void);
SK_API int32_t               anchor_get_count                (void);
SK_API anchor_t              anchor_get_index                (int32_t index);
SK_API int32_t               anchor_get_new_count            (void);
SK_API anchor_t              anchor_get_new_index            (int32_t index);

///////////////////////////////////////////

/*A lightweight identifier for a spatial entity. These are never reused
  within a session, so a stale identifier will simply stop resolving
  once its entity is gone, and 0 is never a valid entity.*/
typedef uint64_t spatial_entity_t;

/*A spatial capability is a unit of scene understanding functionality
  that a device may provide, such as plane tracking, or QR code
  tracking. Check what the device supports with `Spatial.Capabilities`,
  request what you need, and StereoKit will maintain a list of the
  spatial entities the system discovers.

  The top 4 bits of this flag are reserved for vendor and experimental
  capabilities. New capabilities are only ever added as new bits.*/
typedef enum spatial_capability_ {
	/*No spatial capabilities.*/
	spatial_capability_none           = 0,
	/*Spatial anchors, poses the system keeps as stable as it can
	  relative to the physical world. This allows creating new anchor
	  entities via `SpatialEntity.CreateAnchor`.*/
	spatial_capability_anchor         = 1 << 0,
	/*Detection and tracking of flat surfaces in the environment, like
	  floors, walls, and tables.*/
	spatial_capability_plane_tracking = 1 << 1,
	/*Detection and tracking of QR codes, including their decoded
	  data.*/
	spatial_capability_qr_code        = 1 << 2,
	/*Detection and tracking of Micro QR codes, including their decoded
	  data.*/
	spatial_capability_micro_qr       = 1 << 3,
	/*Detection and tracking of ArUco fiducial markers.*/
	spatial_capability_aruco          = 1 << 4,
	/*Detection and tracking of AprilTag fiducial markers.*/
	spatial_capability_april_tag      = 1 << 5,
} spatial_capability_;
SK_MakeFlag(spatial_capability_);

/*Spatial entities are composed of components, where each component is
  a chunk of data or behavior the entity provides. This flag describes
  a set of components, and each component has a matching accessor on
  the entity.

  The top 4 bits of this flag are reserved for vendor and experimental
  components. New components are only ever added as new bits.*/
typedef enum spatial_component_ {
	/*No components.*/
	spatial_component_none            = 0,
	/*A center pose and XY size describing a 2D rectangle, such as the
	  extents of a detected plane, or the shape of a marker. The pose
	  faces out of the surface, so Forward (-Z) is the surface normal,
	  matching how quads and text face in StereoKit.*/
	spatial_component_bounds2d        = 1 << 0,
	/*A center pose and XYZ size describing an oriented bounding
	  volume. When the entity has a front, like a screen or table top,
	  Forward (-Z) is the direction it faces.*/
	spatial_component_bounds3d        = 1 << 1,
	/*A reference to a parent spatial entity this entity is attached
	  to.*/
	spatial_component_parent          = 1 << 2,
	/*A 3D triangle mesh representing the entity's shape.*/
	spatial_component_mesh            = 1 << 3,
	/*A pose the system actively keeps stable relative to the physical
	  world.*/
	spatial_component_anchor          = 1 << 4,
	/*A durable identity that allows the entity to be recognized across
	  sessions and reboots. When `Spatial.ComponentsFor` lists this for a
	  capability, the app can persist that capability's entities.*/
	spatial_component_persistence     = 1 << 5,
	/*The general orientation category of a detected plane, see
	  `PlaneAlign`.*/
	spatial_component_plane_alignment = 1 << 6,
	/*A 2D triangle mesh of the entity's surface, on the XY plane of
	  its bounds2d pose.*/
	spatial_component_mesh2d          = 1 << 7,
	/*A 2D boundary polygon outlining the entity's surface. In C, the
	  vertex pointer from spatial_entity_get_polygon is only valid until
	  the next frame, so copy it to keep it longer.*/
	spatial_component_polygon         = 1 << 8,
	/*A semantic category for the entity, like floor or table, see
	  `SpatialLabel`.*/
	spatial_component_label           = 1 << 9,
	/*Marker information: the marker's type, numeric id, and any
	  decoded data. In C, the text and data pointers are only valid until
	  the next frame, so copy them to keep them longer.*/
	spatial_component_marker          = 1 << 10,
} spatial_component_;
SK_MakeFlag(spatial_component_);

/*Whether the things you've asked of a spatial entity have gone through,
  like creating an anchor or persisting it. Failure states are negative
  and healthy ones positive, so `status < 0` catches every failure.
  This is separate from tracking, so an entity can be tracked and usable
  while a persist is still Pending. Entities the system discovers on its
  own, like planes, are Ready unless you ask something of them. New values
  are only ever appended, and new failure states will stay negative.*/
typedef enum spatial_status_ {
	/*The entity couldn't be created, or storage doesn't have the id it
	  was looked up by. It shows up in the removed list with this status
	  for its final frame.*/
	spatial_status_failed  = -2,
	/*The entity exists, but at least one thing you asked of it failed,
	  like a persist. Check its components to see what's missing, and
	  making a new request clears this.*/
	spatial_status_partial = -1,
	/*Not a valid entity.*/
	spatial_status_none    = 0,
	/*Something you asked of this entity is still in progress, like
	  creation, loading it by persist id, or a persist that's waiting on
	  the system.*/
	spatial_status_pending = 1,
	/*Nothing you've asked of this entity is still in progress, and
	  nothing failed.*/
	spatial_status_ready   = 2,
} spatial_status_;

/*The general orientation of a detected plane. New values are only ever
  appended.*/
typedef enum plane_align_ {
	/*Alignment is not known.*/
	plane_align_none            = 0,
	/*A horizontal surface facing up, like a floor or table top.*/
	plane_align_horizontal_up   = 1,
	/*A horizontal surface facing down, like a ceiling.*/
	plane_align_horizontal_down = 2,
	/*A vertical surface, like a wall.*/
	plane_align_vertical        = 3,
	/*A surface at some other arbitrary angle, like a ramp.*/
	plane_align_arbitrary       = 4,
} plane_align_;

/*A semantic category the system has assigned to a spatial entity, such
  as a floor plane or a tracked keyboard. All label sources share this
  one list, so a category can come from plane tracking on one device
  and object tracking on another. Any given entity only uses a subset
  of these, and if the system reports a category StereoKit doesn't know
  yet, it arrives as Uncategorized. New values are only ever appended.*/
typedef enum spatial_label_ {
	/*No label information available.*/
	spatial_label_none          = 0,
	/*The system recognizes this entity, but it doesn't fit any of the
	  categories it knows.*/
	spatial_label_uncategorized = 1,
	/*A floor.*/
	spatial_label_floor         = 2,
	/*A wall.*/
	spatial_label_wall          = 3,
	/*A ceiling.*/
	spatial_label_ceiling       = 4,
	/*A table, or table-like surface.*/
	spatial_label_table         = 5,
} spatial_label_;

/*The type of a detected marker. New values are only ever appended.*/
typedef enum marker_type_ {
	/*Not a marker.*/
	marker_type_none      = 0,
	/*A QR code, data is typically a decoded string.*/
	marker_type_qr_code   = 1,
	/*A Micro QR code, data is typically a decoded string.*/
	marker_type_micro_qr  = 2,
	/*An ArUco fiducial marker, identified by its numeric id.*/
	marker_type_aruco     = 3,
	/*An AprilTag fiducial marker, identified by its numeric id.*/
	marker_type_april_tag = 4,
} marker_type_;

/*Predefined ArUco marker dictionaries. A dictionary describes the grid
  size of the markers, and how many unique marker ids it contains. The
  tracker can only detect markers from the dictionary it's configured
  for.*/
typedef enum aruco_dict_ {
	/*Let StereoKit pick, currently 4x4, 50 ids.*/
	aruco_dict_default  = 0,
	/*4x4 grid, 50 unique ids.*/
	aruco_dict_4x4_50   = 1,
	/*4x4 grid, 100 unique ids.*/
	aruco_dict_4x4_100  = 2,
	/*4x4 grid, 250 unique ids.*/
	aruco_dict_4x4_250  = 3,
	/*4x4 grid, 1000 unique ids.*/
	aruco_dict_4x4_1000 = 4,
	/*5x5 grid, 50 unique ids.*/
	aruco_dict_5x5_50   = 5,
	/*5x5 grid, 100 unique ids.*/
	aruco_dict_5x5_100  = 6,
	/*5x5 grid, 250 unique ids.*/
	aruco_dict_5x5_250  = 7,
	/*5x5 grid, 1000 unique ids.*/
	aruco_dict_5x5_1000 = 8,
	/*6x6 grid, 50 unique ids.*/
	aruco_dict_6x6_50   = 9,
	/*6x6 grid, 100 unique ids.*/
	aruco_dict_6x6_100  = 10,
	/*6x6 grid, 250 unique ids.*/
	aruco_dict_6x6_250  = 11,
	/*6x6 grid, 1000 unique ids.*/
	aruco_dict_6x6_1000 = 12,
	/*7x7 grid, 50 unique ids.*/
	aruco_dict_7x7_50   = 13,
	/*7x7 grid, 100 unique ids.*/
	aruco_dict_7x7_100  = 14,
	/*7x7 grid, 250 unique ids.*/
	aruco_dict_7x7_250  = 15,
	/*7x7 grid, 1000 unique ids.*/
	aruco_dict_7x7_1000 = 16,
} aruco_dict_;

/*Predefined AprilTag marker dictionaries. The name describes the tag
  family: grid bits, and the minimum hamming distance between ids.*/
typedef enum april_tag_dict_ {
	/*Let StereoKit pick, currently 36h11.*/
	april_tag_dict_default = 0,
	/*4x4 bits, hamming distance 5, 30 ids.*/
	april_tag_dict_16h5    = 1,
	/*5x5 bits, hamming distance 9, 35 ids.*/
	april_tag_dict_25h9    = 2,
	/*6x6 bits, hamming distance 10, 2320 ids.*/
	april_tag_dict_36h10   = 3,
	/*6x6 bits, hamming distance 11, 587 ids. The most common choice.*/
	april_tag_dict_36h11   = 4,
} april_tag_dict_;

SK_API spatial_capability_   spatial_capabilities            (void);
SK_API spatial_component_    spatial_capability_components   (spatial_capability_ capability);
SK_API void                  spatial_request                 (spatial_capability_ capabilities);
SK_API void                  spatial_disable                 (spatial_capability_ capabilities);
SK_API spatial_capability_   spatial_get_requested           (void);
SK_API spatial_capability_   spatial_get_running             (void);

SK_API void                  spatial_set_marker_size         (marker_type_ type, float size_meters);
SK_API float                 spatial_get_marker_size         (marker_type_ type);
SK_API void                  spatial_set_marker_stationary   (marker_type_ type, bool32_t stationary);
SK_API bool32_t              spatial_get_marker_stationary   (marker_type_ type);
SK_API void                  spatial_set_aruco_dictionary    (aruco_dict_ dictionary);
SK_API aruco_dict_           spatial_get_aruco_dictionary    (void);
SK_API void                  spatial_set_april_tag_dictionary(april_tag_dict_ dictionary);
SK_API april_tag_dict_       spatial_get_april_tag_dictionary(void);

SK_API int32_t               spatial_entity_get_count        (spatial_component_ with_components);
SK_API spatial_entity_t      spatial_entity_get_index        (spatial_component_ with_components, int32_t index);
SK_API int32_t               spatial_entity_get_new_count    (spatial_component_ with_components);
SK_API spatial_entity_t      spatial_entity_get_new_index    (spatial_component_ with_components, int32_t index);
SK_API int32_t               spatial_entity_get_removed_count(spatial_component_ with_components);
SK_API spatial_entity_t      spatial_entity_get_removed_index(spatial_component_ with_components, int32_t index);
SK_API spatial_entity_t      spatial_entity_find_anchor      (const char* name_utf8);
SK_API spatial_entity_t      spatial_entity_find_anchor_uuid (sk_uuid_t uuid);
SK_API bool32_t              spatial_entity_is_valid         (spatial_entity_t entity);
SK_API button_state_         spatial_entity_get_tracked      (spatial_entity_t entity);
SK_API spatial_status_       spatial_entity_get_status       (spatial_entity_t entity);
SK_API spatial_component_    spatial_entity_get_components   (spatial_entity_t entity);
SK_API spatial_component_    spatial_entity_get_changed      (spatial_entity_t entity);
SK_API spatial_entity_t      spatial_entity_get_parent       (spatial_entity_t entity);

SK_API pose_t                spatial_entity_get_pose         (spatial_entity_t entity);
SK_API bool32_t              spatial_entity_get_bounds2d     (spatial_entity_t entity, pose_t* out_center, vec2* out_size);
SK_API bool32_t              spatial_entity_get_bounds3d     (spatial_entity_t entity, pose_t* out_center, vec3* out_size);
SK_API bool32_t              spatial_entity_get_plane_align  (spatial_entity_t entity, plane_align_* out_alignment);
SK_API bool32_t              spatial_entity_get_label        (spatial_entity_t entity, spatial_label_* out_label);
SK_API bool32_t              spatial_entity_get_mesh         (spatial_entity_t entity, mesh_t mesh, pose_t* out_origin);
SK_API bool32_t              spatial_entity_get_mesh2d       (spatial_entity_t entity, mesh_t mesh, pose_t* out_origin);
SK_API bool32_t              spatial_entity_get_polygon      (spatial_entity_t entity, pose_t* out_origin, const vec2** out_verts, int32_t* out_count);
SK_API bool32_t              spatial_entity_get_marker       (spatial_entity_t entity, marker_type_* out_type, uint32_t* out_marker_id);
SK_API const char*           spatial_entity_get_marker_text  (spatial_entity_t entity);
SK_API const uint8_t*        spatial_entity_get_marker_data  (spatial_entity_t entity, int32_t* out_size);

SK_API spatial_entity_t      spatial_entity_create_anchor    (pose_t pose, const char* opt_name_utf8 sk_default(nullptr), spatial_entity_t parent sk_default(0));
SK_API bool32_t              spatial_entity_destroy          (spatial_entity_t entity);

SK_API bool32_t              spatial_entity_get_uuid         (spatial_entity_t entity, sk_uuid_t* out_uuid);
SK_API const char*           spatial_entity_get_name         (spatial_entity_t entity);
SK_API bool32_t              spatial_entity_persist          (spatial_entity_t entity);
SK_API bool32_t              spatial_entity_unpersist        (spatial_entity_t entity);
SK_API bool32_t              spatial_entity_unpersist_uuid   (sk_uuid_t uuid);

///////////////////////////////////////////

/*A settings flag that lets you describe the behavior of how
  StereoKit will refresh data about the world mesh, if applicable. This
  is used with `World.RefreshType`.*/
typedef enum world_refresh_ {
	/*Refreshing occurs when the user leaves the area that was
	  most recently scanned. This area is a sphere that is 0.5 of the
	  World.RefreshRadius.*/
	world_refresh_area,
	/*Refreshing happens at timer intervals. If an update
	  doesn't happen in time, the next update will happen as soon as
	  possible. The timer interval is configurable via
	  `World.RefreshInterval`.*/
	world_refresh_timer,
} world_refresh_;

/*Flags that describe which occlusion methods are active or
  available. These can be combined to enable multiple occlusion
  techniques simultaneously.*/
typedef enum occlusion_caps_ {
	/*No occlusion is active.*/
	occlusion_caps_none  = 0,
	/*Scene Understanding mesh-based occlusion, from the
	  XR_MSFT_scene_understanding extension.*/
	occlusion_caps_mesh  = 1 << 0,
	/*Depth texture-based occlusion (e.g. META environment depth).*/
	occlusion_caps_depth = 1 << 1,
	/*When combined with Depth, hands will also occlude virtual
	  content. Without this flag, hands are removed from the depth
	  buffer and will not occlude.*/
	occlusion_caps_hands = 1 << 2,
} occlusion_caps_;
SK_MakeFlag(occlusion_caps_);

SK_API bool32_t              world_has_bounds                (void);
SK_API vec2                  world_get_bounds_size           (void);
SK_API pose_t                world_get_bounds_pose           (void);
SK_API pose_t                world_from_spatial_graph        (uint8_t spatial_graph_node_id[16], bool32_t dynamic, int64_t qpc_time);
SK_API pose_t                world_from_perception_anchor    (void *perception_spatial_anchor);
SK_API bool32_t              world_try_from_spatial_graph    (uint8_t spatial_graph_node_id[16], bool32_t dynamic, int64_t qpc_time, pose_t *out_pose);
SK_API bool32_t              world_try_from_perception_anchor(void *perception_spatial_anchor,   pose_t *out_pose);
SK_API bool32_t              world_raycast                   (ray_t ray, ray_t *out_intersection);
SK_API void                  world_set_occlusion             (occlusion_caps_ flags);
SK_API occlusion_caps_       world_get_occlusion             (void);
SK_API occlusion_caps_       world_occlusion_capabilities    (void);
SK_API SK_DEPRECATED void    world_set_occlusion_enabled     (bool32_t enabled);
SK_API SK_DEPRECATED bool32_t world_get_occlusion_enabled    (void);
SK_API void                  world_set_raycast_enabled       (bool32_t enabled);
SK_API bool32_t              world_get_raycast_enabled       (void);
SK_API SK_DEPRECATED void    world_set_occlusion_material    (material_t material);
SK_API SK_DEPRECATED material_t world_get_occlusion_material (void);
SK_API void                  world_set_refresh_type          (world_refresh_ refresh_type);
SK_API world_refresh_        world_get_refresh_type          (void);
SK_API void                  world_set_refresh_radius        (float radius_meters);
SK_API float                 world_get_refresh_radius        (void);
SK_API void                  world_set_refresh_interval      (float every_seconds);
SK_API float                 world_get_refresh_interval      (void);
SK_API button_state_         world_get_tracked               (void);
SK_API origin_mode_          world_get_origin_mode           (void);
SK_API pose_t                world_get_origin_offset         (void);
SK_API void                  world_set_origin_offset         (pose_t offset);

///////////////////////////////////////////

/*Per-frame metadata for sensor depth. Contains timestamps, dimensions,
  near/far planes, and per-eye camera metadata.*/
typedef struct sensor_depth_frame_t {
	/*The predicted display time this frame was acquired for, in OpenXR
	  time units (nanoseconds).*/
	int64_t                  display_time;
	/*The actual capture time of the depth sensor images, in OpenXR time
	  units (nanoseconds). Zero if the runtime does not support it.*/
	int64_t                  capture_time;
	/*Width of a single eye's depth image, in pixels.*/
	uint32_t                 width;
	/*Height of a single eye's depth image, in pixels.*/
	uint32_t                 height;
	/*Near clip plane of the depth projection, in meters.*/
	float                    near_z;
	/*Far clip plane of the depth projection, in meters.*/
	float                    far_z;
	/*Per-eye depth camera metadata. Index 0 is left, index 1 is right.*/
	view_info_t              views[2];
} sensor_depth_frame_t;

/*Capabilities for configuring the sensor depth system. These control
  optional features that may or may not be supported on the current
  platform. Check the capabilities for platform support.*/
typedef enum sensor_depth_caps_ {
	/*No special capabilities.*/
	sensor_depth_caps_none          = 0,
	/*Enable hand removal filtering on depth data, removing hands from
	  the depth image.*/
	sensor_depth_caps_hand_removal  = 1 << 0,
} sensor_depth_caps_;
SK_MakeFlag(sensor_depth_caps_);

/*Is sensor depth available on the current device and backend?*/
SK_API bool32_t              sensor_depth_available            (void);
/*Is the sensor depth provider currently running and producing
  frames?*/
SK_API bool32_t              sensor_depth_running              (void);
/*Returns a bitmask of sensor_depth_caps_ indicating which optional
  features are supported on the current platform and backend.*/
SK_API sensor_depth_caps_   sensor_depth_get_capabilities     (void);
/*Starts the sensor depth provider with the given caps. Unsupported
  caps for the current platform are silently ignored.*/
SK_API bool32_t              sensor_depth_start                (sensor_depth_caps_ flags sk_default(sensor_depth_caps_none));
/*Stops the sensor depth provider and releases resources.*/
SK_API void                  sensor_depth_stop                 (void);
/*Updates the active caps while the sensor is running. Can enable or
  disable features like hand removal at runtime. Unsupported caps for
  the current platform are silently ignored. Returns false if the
  sensor is not running.*/
SK_API bool32_t              sensor_depth_set_capabilities     (sensor_depth_caps_ flags);
/*Returns the system-managed depth texture, or nullptr if no frame has
  been produced yet. Do not release this texture; it is owned by the
  system.*/
SK_API tex_t                 sensor_depth_get_texture          (void);
/*Retrieves the latest per-frame depth metadata. Returns false if no
  frame is available yet.*/
SK_API bool32_t              sensor_depth_try_get_latest_frame (sensor_depth_frame_t* out_frame);
/*Retrieves the latest CPU-accessible depth data with matching
  metadata. The readback pipeline starts automatically on the first
  call and runs asynchronously, so the first few calls may return
  false. The returned data may be 1-2 frames behind the GPU texture.
  If out_data is null, only out_data_size is written, so the caller
  can query the size before allocating.*/
SK_API bool32_t              sensor_depth_try_get_latest_data  (sensor_depth_frame_t* out_frame, void* out_data, size_t* out_data_size, int32_t view_index sk_default(-1));

///////////////////////////////////////////

/*This describes what technology is being used to power StereoKit's
  XR backend.*/
typedef enum backend_xr_type_ {
	/*StereoKit is not using an XR backend of any sort. That means
	  the application is flatscreen and has the simulator disabled.*/
	backend_xr_type_none,
	/*StereoKit is using the flatscreen XR simulator. Inputs are
	  emulated, and some advanced XR functionality may not be
	  available.*/
	backend_xr_type_simulator,
	/*StereoKit is currently powered by OpenXR! This means we're
	  running on a real XR device. Not all OpenXR runtimes provide
	  the same functionality, but we will have access to more fun
	  stuff :)*/
	backend_xr_type_openxr,
	/*StereoKit is running in a browser, and is using WebXR!*/
	backend_xr_type_webxr,
} backend_xr_type_;

/*This describes the platform that StereoKit is running on.*/
typedef enum backend_platform_ {
	/*This is running as a Windows app using the Win32 APIs.*/
	backend_platform_win32,
	/*This is running as a Windows app using the UWP APIs. (No longer supported)*/
	backend_platform_uwp,
	/*This is running as a Linux app.*/
	backend_platform_linux,
	/*This is running as an Android app.*/
	backend_platform_android,
	/*This is running in a browser.*/
	backend_platform_web,
	/*This is running as a macOS app.*/
	backend_platform_macos,
} backend_platform_;

/*This describes the graphics API that StereoKit is using for rendering.*/
typedef enum backend_graphics_ {
	/*An invalid default value.*/
	backend_graphics_none,
	/*DirectX's Direct3D11 is used for rendering! This is used by default on
	  Windows. (No longer supported)
	  Obsolete: StereoKit is now Vulkan-only; the D3D11 backend is no longer supported.*/
	backend_graphics_d3d11,
	/*OpenGL is used for rendering, using GLX (OpenGL Extension to the X Window
	  System) for loading. This is used by default on Linux. (No longer supported)
	  Obsolete: StereoKit is now Vulkan-only; the OpenGL/GLX backend is no longer supported.*/
	backend_graphics_opengl_glx,
	/*OpenGL is used for rendering, using WGL (Windows Extensions to OpenGL)
	  for loading. Native developers can configure SK to use this on Windows.
	  (No longer supported)
	  Obsolete: StereoKit is now Vulkan-only; the OpenGL/WGL backend is no longer supported.*/
	backend_graphics_opengl_wgl,
	/*OpenGL ES is used for rendering, using EGL (EGL Native Platform Graphics
	  Interface) for loading. This is used by default on Android, and native
	  developers can configure SK to use this on Linux. (No longer supported)
	  Obsolete: StereoKit is now Vulkan-only; the OpenGL ES/EGL backend is no longer supported.*/
	backend_graphics_opengles_egl,
	/*WebGL is used for rendering. This is used by default on Web.
	  (No longer supported)
	  Obsolete: StereoKit is now Vulkan-only; the WebGL backend is no longer supported.*/
	backend_graphics_webgl,
	/*Vulkan is used for rendering, this works basically on every platform, and
	  is the only backend StereoKit currently supports!*/
	backend_graphics_vulkan,
} backend_graphics_;

/*Identifies a Vulkan queue family that StereoKit's Vulkan backend interacts
  with. Use this with the queue accessors on Backend.Vulkan.*/
typedef enum backend_vulkan_queue_ {
	/*The primary graphics queue. This is the queue StereoKit submits all of
	  its rendering work to, and the only queue with a handle currently
	  available via `Backend.Vulkan.Queue`.*/
	backend_vulkan_queue_graphics,
	/*A queue family suitable for transfer operations. StereoKit does not yet
	  use a dedicated transfer queue, so no queue handle is available here yet,
	  but the family index is provided for advanced interop.*/
	backend_vulkan_queue_transfer,
	/*A queue family suitable for Vulkan video decode. Not present on all
	  devices, in which case the family index will be UINT32_MAX.*/
	backend_vulkan_queue_video_decode,
} backend_vulkan_queue_;

typedef uint64_t openxr_handle_t;

/*A single Vulkan feature struct to request as part of a
  backend_vulkan_request_t. See backend_vulkan_request for details.*/
typedef struct backend_vulkan_feature_t {
	/*A pointer to a VkPhysicalDevice*Features struct with its sType set, and
	  the feature bits you want enabled set to VK_TRUE. This must NOT be a
	  VkPhysicalDeviceFeatures2, the core features chain is handled separately.*/
	const void* vk_struct;
	/*The size of the struct vk_struct points at, in bytes.*/
	int32_t     size;
} backend_vulkan_feature_t;

/*A request for Vulkan instance/device extensions and device features.
  Register it with backend_vulkan_request before StereoKit initializes. A
  request enables atomically, so it's only enabled when all of its extensions
  are present and every requested feature bit is supported. See
  backend_vulkan_request.*/
typedef struct backend_vulkan_request_t {
	/*An optional name used as a handle for backend_vulkan_request_enabled.
	  null makes the request anonymous, it still contributes its extensions and
	  features, but can't be queried by name.*/
	const char*                     name;
	/*If true, StereoKit initialization will fail should this request go
	  unsatisfied. If false, an unmet request is simply left disabled.*/
	bool32_t                        required;
	/*An array of Vulkan instance extension names this request needs.*/
	const char**                    instance_extensions;
	int32_t                         instance_extension_count;
	/*An array of Vulkan device extension names this request needs.*/
	const char**                    device_extensions;
	int32_t                         device_extension_count;
	/*An array of Vulkan device features this request needs. Their bits are
	  queried for support before being enabled.*/
	const backend_vulkan_feature_t* features;
	int32_t                         feature_count;
} backend_vulkan_request_t;

SK_API backend_xr_type_  backend_xr_get_type                (void);
SK_API openxr_handle_t   backend_openxr_get_instance        (void);
SK_API openxr_handle_t   backend_openxr_get_session         (void);
SK_API openxr_handle_t   backend_openxr_get_system_id       (void);
SK_API openxr_handle_t   backend_openxr_get_space           (void);
SK_API openxr_handle_t   backend_openxr_get_head_space      (void);
SK_API int64_t           backend_openxr_get_time            (void);
SK_API int64_t           backend_openxr_get_eyes_sample_time(void);
SK_API void*             backend_openxr_get_function        (const char *function_name);
SK_API bool32_t          backend_openxr_ext_enabled         (const char *extension_name);
SK_API void              backend_openxr_ext_request         (const char *extension_name);
SK_API void              backend_openxr_ext_exclude         (const char *extension_name);
SK_API void              backend_openxr_use_minimum_exts    (bool32_t use_minimum_exts);
SK_API void              backend_openxr_composition_layer   (void *XrCompositionLayerBaseHeader, int32_t data_size, int32_t sort_order);
SK_API void              backend_openxr_end_frame_chain     (void *XrBaseHeader, int32_t data_size);
SK_API void              backend_openxr_set_hand_joint_scale(float joint_scale_factor);

SK_API void              backend_openxr_add_callback_pre_session_create(void (*xr_pre_session_create_callback)(void* context), void* context);
SK_API void              backend_openxr_add_callback_poll_event        (void (*xr_poll_event_callback)(void* context, void* XrEventDataBuffer), void* context);
SK_API void              backend_openxr_remove_callback_poll_event     (void (*xr_poll_event_callback)(void* context, void* XrEventDataBuffer));

SK_API backend_platform_ backend_platform_get         (void);
SK_API void*             backend_android_get_java_vm  (void);
SK_API void*             backend_android_get_activity (void);
SK_API void*             backend_android_get_jni_env  (void);

SK_API backend_graphics_ backend_graphics_get                  (void);
SK_API int32_t           backend_vulkan_get_frame_fence_fd     (void);
SK_API void             *backend_vulkan_get_instance           (void);
SK_API void             *backend_vulkan_get_physical_device    (void);
SK_API void             *backend_vulkan_get_device             (void);
SK_API void             *backend_vulkan_get_queue              (backend_vulkan_queue_ queue);
SK_API uint32_t          backend_vulkan_get_queue_family_index (backend_vulkan_queue_ queue);
SK_API void              backend_vulkan_queue_lock             (backend_vulkan_queue_ queue);
SK_API void              backend_vulkan_queue_unlock           (backend_vulkan_queue_ queue);
SK_API void              backend_vulkan_request                (const backend_vulkan_request_t *request);
SK_API bool32_t          backend_vulkan_request_enabled        (const char *name);
SK_API bool32_t          backend_vulkan_ext_enabled            (const char *extension_name);
SK_API void             *backend_vulkan_get_function           (const char *function_name);

///////////////////////////////////////////

/*The log tool will write to the console with annotations for console
  colors, which helps with readability, but isn't always supported.
  These are the options available for configuring those colors.*/
typedef enum log_colors_ {
	/*Use console coloring annotations, when the console supports them!
	  StereoKit checks the terminal for ANSI support, whether output has
	  been redirected to a file or pipe, and the NO_COLOR environment
	  variable. If any of those say no, colors are scraped out and logs
	  fall back to plain text.*/
	log_colors_ansi = 0,
	/*Scrape out any color annotations, so logs are all completely
	  plain text.*/
	log_colors_none
} log_colors_;

SK_API void log_diag       (const char* text);
SK_API void log_diagf      (const char* text, ...);
SK_API void log_info       (const char* text);
SK_API void log_infof      (const char* text, ...);
SK_API void log_warn       (const char* text);
SK_API void log_warnf      (const char* text, ...);
SK_API void log_err        (const char* text);
SK_API void log_errf       (const char* text, ...);
SK_API void log_writef     (log_ level, const char *text, ...);
SK_API void log_write      (log_ level, const char* text);
SK_API void log_set_filter (log_ level);
SK_API void log_set_colors (log_colors_ colors);
SK_API void log_subscribe  (void (*log_callback)(void* context, log_ level, const char *text), void *context sk_default(nullptr));
SK_API void log_unsubscribe(void (*log_callback)(void* context, log_ level, const char *text), void *context sk_default(nullptr));

///////////////////////////////////////////

/*A flag for what 'type' an Asset may store.*/
typedef enum asset_type_ {
	/*No type, this may come from some kind of invalid Asset id.*/
	asset_type_none = 0,
	/*A Mesh.*/
	asset_type_mesh,
	/*A Tex.*/
	asset_type_tex,
	/*A Shader.*/
	asset_type_shader,
	/*A Material.*/
	asset_type_material,
	/*A Model.*/
	asset_type_model,
	/*A Font.*/
	asset_type_font,
	/*A Sprite.*/
	asset_type_sprite,
	/*A Sound.*/
	asset_type_sound,
	/*A Solid.*/
	asset_type_solid,
	/*An Anchor.*/
	asset_type_anchor,
	/*A RenderList*/
	asset_type_render_list,
	/*A Compute dispatch object*/
	asset_type_compute,
	/*A ComputeBuffer*/
	asset_type_compute_buffer,
	/*A MaterialBuffer*/
	asset_type_material_buffer,
} asset_type_;

typedef void* asset_t;

SK_API void        assets_releaseref_threadsafe(void *asset);
SK_API int32_t     assets_current_task         (void);
SK_API int32_t     assets_total_tasks          (void);
SK_API int32_t     assets_current_task_priority(void);
SK_API void        assets_block_for_priority   (int32_t priority);
SK_API void        assets_block_until          (asset_t asset, asset_state_ state);
SK_API void        assets_set_vert_type        (const vert_component_t *in_arr_type, int32_t component_count);
SK_API int32_t     assets_count                (void);
SK_API asset_t     assets_get_index            (int32_t index);
SK_API asset_type_ assets_get_type             (int32_t index);

SK_API asset_type_ asset_get_type(asset_t asset);
SK_API void        asset_set_id  (asset_t asset, const char* id);
SK_API const char* asset_get_id  (const asset_t asset);
SK_API void        asset_addref  (asset_t asset);
SK_API void        asset_release (asset_t asset);

///////////////////////////////////////////

SK_CONST char *default_id_material             = "default/material";
SK_CONST char *default_id_material_pbr         = "default/material_pbr";
SK_CONST char *default_id_material_pbr_clip    = "default/material_pbr_clip";
SK_CONST char *default_id_material_unlit       = "default/material_unlit";
SK_CONST char *default_id_material_unlit_clip  = "default/material_unlit_clip";
SK_CONST char *default_id_material_equirect    = "default/equirect_convert";
SK_CONST char *default_id_material_cubemap_downsample = "default/cubemap_downsample";
SK_CONST char *default_id_material_font        = "default/material_font";
SK_CONST char *default_id_material_hand        = "default/material_hand";
SK_CONST char *default_id_material_ui          = "default/material_ui";
SK_CONST char *default_id_material_ui_box      = "default/material_ui_box";
SK_CONST char *default_id_material_ui_quadrant = "default/material_ui_quadrant";
SK_CONST char *default_id_material_ui_aura     = "default/material_ui_aura";
SK_CONST char *default_id_tex                  = "default/tex";
SK_CONST char *default_id_tex_black            = "default/tex_black";
SK_CONST char *default_id_tex_gray             = "default/tex_gray";
SK_CONST char *default_id_tex_flat             = "default/tex_flat";
SK_CONST char *default_id_tex_rough            = "default/tex_rough";
SK_CONST char *default_id_tex_devtex           = "default/tex_devtex";
SK_CONST char *default_id_tex_error            = "default/tex_error";
SK_CONST char *default_id_cubemap              = "default/cubemap";
SK_CONST char *default_id_tex_3d               = "default/tex_3d";
SK_CONST char *default_id_font                 = "default/font";
SK_CONST char *default_id_mesh_quad            = "default/mesh_quad";
SK_CONST char *default_id_mesh_screen_quad     = "default/mesh_screen_quad";
SK_CONST char *default_id_mesh_cube            = "default/mesh_cube";
SK_CONST char *default_id_mesh_sphere          = "default/mesh_sphere";
SK_CONST char *default_id_mesh_lefthand        = "default/mesh_lefthand";
SK_CONST char *default_id_mesh_righthand       = "default/mesh_righthand";
SK_CONST char *default_id_mesh_ui_button       = "default/mesh_ui_button";
SK_CONST char *default_id_shader               = "default/shader";
SK_CONST char *default_id_shader_blit          = "default/shader_blit";
SK_CONST char *default_id_shader_pbr           = "default/shader_pbr";
SK_CONST char *default_id_shader_pbr_clip      = "default/shader_pbr_clip";
SK_CONST char *default_id_shader_unlit         = "default/shader_unlit";
SK_CONST char* default_id_shader_unlit_clip    = "default/shader_unlit_clip";
SK_CONST char *default_id_shader_lightmap      = "default/shader_lightmap";
SK_CONST char *default_id_shader_font          = "default/shader_font";
SK_CONST char *default_id_shader_equirect      = "default/shader_equirect";
SK_CONST char *default_id_shader_ui            = "default/shader_ui";
SK_CONST char *default_id_shader_ui_box        = "default/shader_ui_box";
SK_CONST char *default_id_shader_ui_quadrant   = "default/shader_ui_quadrant";
SK_CONST char *default_id_shader_ui_aura       = "default/shader_ui_aura";
SK_CONST char *default_id_shader_sky           = "default/shader_sky";
SK_CONST char *default_id_shader_lines         = "default/shader_lines";
SK_CONST char *default_id_shader_sh_compute    = "default/shader_sh_compute";
SK_CONST char *default_id_shader_depth_prepass = "default/shader_depth_prepass";
SK_CONST char *default_id_shader_cubemap_ggx   = "default/shader_cubemap_ggx";
SK_CONST char *default_id_shader_cubemap_downsample = "default/shader_cubemap_downsample";
SK_CONST char *default_id_sound_click          = "default/sound_click";
SK_CONST char *default_id_sound_unclick        = "default/sound_unclick";
SK_CONST char *default_id_sound_grab           = "default/sound_grab";
SK_CONST char *default_id_sound_ungrab         = "default/sound_ungrab";
SK_CONST char *default_id_model_controller_l   = "default/model_controller_l";
SK_CONST char *default_id_model_controller_r   = "default/model_controller_r";

#ifdef __cplusplus
} // namespace sk
#endif

///////////////////////////////////////////
// Tools for creating the version information

#define SK_STR2(x) #x
#define SK_STR(x) SK_STR2(x)

  // This will look like 'M.i.P-rcr', or 'M.i.P' if r is 0
#if SK_VERSION_PRERELEASE != 0
#define SK_VERSION SK_STR(SK_VERSION_MAJOR) "." SK_STR(SK_VERSION_MINOR) "." SK_STR(SK_VERSION_PATCH) "-preview." SK_STR(SK_VERSION_PRERELEASE)
#else
#define SK_VERSION SK_STR(SK_VERSION_MAJOR) "." SK_STR(SK_VERSION_MINOR) "." SK_STR(SK_VERSION_PATCH)
#endif

  // A version in hex looks like: 0xMMMMiiiiPPPPrrrr
  // In order of Major.mInor.Patch.pre-Release
#define SK_VERSION_ID ( ((uint64_t)SK_VERSION_MAJOR << 48) | ((uint64_t)SK_VERSION_MINOR << 32) | ((uint64_t)SK_VERSION_PATCH << 16) | (uint64_t)(SK_VERSION_PRERELEASE) )

