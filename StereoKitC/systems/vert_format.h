// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith
// Copyright (c) 2026 Qualcomm Technologies, Inc.

#pragma once

#include "../stereokit.h"
#include <sk_renderer.h>

namespace sk {

// Registry of deduplicated, refcounted vertex formats. An id's
// skr_vert_type_t address is stable, gpu meshes point directly at it.
// These built-in formats are always present, custom formats come after.
#define VERT_FORMAT_PACKED        0 // vert_packed_t, the default for a mesh
#define VERT_FORMAT_PACKED_F16    1 // vert_packed_t, but with half float uvs
#define VERT_FORMAT_VERT          2 // vert_t
#define VERT_FORMAT_BUILTIN_COUNT 3

// What a new mesh stores its vertices as. With automatic set, a vert_t upload
// with uvs outside 0-1 moves a packed mesh to half float uvs for good.
struct vert_storage_t {
	int32_t  format;
	bool32_t automatic;
};

// Packs a normal the way vert_packed_t stores one. This doesn't normalize,
// so the normal must be unit length already, bytes can't hold more than 1!
inline void vert_pack_normal(vec3 unit_normal, int8_t* out_norm_x4) {
	out_norm_x4[0] = vert_pack_snorm8(unit_normal.x);
	out_norm_x4[1] = vert_pack_snorm8(unit_normal.y);
	out_norm_x4[2] = vert_pack_snorm8(unit_normal.z);
	out_norm_x4[3] = 0;
}

// Whether uvs in this range fit the 16 bit packed format. The slack keeps
// float error at the edges from costing a mesh its precision.
inline bool vert_format_uv_range_fits(vec2 uv_min, vec2 uv_max) {
	const float slack = 0.00001f;
	return uv_min.x >= -slack && uv_min.y >= -slack && uv_max.x <= 1 + slack && uv_max.y <= 1 + slack;
}

bool vert_format_sys_init    ();
void vert_format_sys_shutdown();

// The app's current default storage, this adds a reference to the format.
vert_storage_t vert_format_default_ref();

// Converts vertices between any two formats. Components the source lacks
// get vert_create style defaults, and ones the destination lacks are dropped.
void vert_format_convert(int32_t src_id, const void* src, int32_t dst_id, void* dst, int32_t count);
// Normals get normalized here, and this returns false if any uv was outside
// 0-1 and got clamped. That never happens for uv_f16.
bool vert_format_pack   (const vert_t*        src, vert_packed_t* dst, int32_t count, bool uv_f16);
// vert_format_pack, but each component comes from its own strided array.
// Anything but pos can be null, and reads as the default vert_create uses.
struct vert_streams_t {
	const void* pos;  uint32_t pos_stride;  // 3 floats
	const void* norm; uint32_t norm_stride; // 3 floats
	const void* uv;   uint32_t uv_stride;   // 2 floats
	const void* col;  uint32_t col_stride;  // color32
};
bool vert_format_pack_streams (vert_streams_t src, vert_packed_t* dst, int32_t count, bool uv_f16);
// Tells which packed format a set of float uvs needs, before packing them.
bool vert_format_uvs_fit_unorm(const void* uvs, uint32_t stride, int32_t count);
void vert_format_unpack (const vert_packed_t* src, vert_t*        dst, int32_t count, bool uv_f16);

// Finds or creates a format matching these components, and adds a
// reference to it. Returns -1 for an invalid component list.
int32_t vert_format_ref    (const vert_component_t* components, int32_t count);
// Refcounts are atomic, but only addref ids that are currently alive.
void    vert_format_addref (int32_t id);
void    vert_format_release(int32_t id);

const skr_vert_type_t*  vert_format_get_skr       (int32_t id);
const vert_component_t* vert_format_get_components(int32_t id, int32_t* out_count);
uint32_t                vert_format_get_stride    (int32_t id);
// Byte offset of a semantic's component within a vertex, or -1 if the
// format has no such component.
int32_t                 vert_format_semantic_offset(int32_t id, vert_semantic_ semantic, int32_t semantic_slot, vert_fmt_* opt_out_fmt, int32_t* opt_out_count);

// Decode or encode a single vertex's semantic as floats. Decode writes only
// the elements the component has, encode reads only those. Both return
// false when the format has no such component.
bool vert_format_decode(int32_t id, const void* vertex, vert_semantic_ semantic, int32_t semantic_slot, vec4* ref_value);
bool vert_format_encode(int32_t id,       void* vertex, vert_semantic_ semantic, int32_t semantic_slot, vec4 value);

int32_t vert_fmt_size(vert_fmt_ format);

} // namespace sk
