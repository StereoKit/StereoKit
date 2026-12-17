// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith
// Copyright (c) 2026 Qualcomm Technologies, Inc.

#include "vert_format.h"
#include "../sk_memory.h"
#include "../platforms/platform.h"
#include "../libraries/ferr_hash.h"
#include "../libraries/ferr_thread.h"
#include "../libraries/atomic_util.h"
#include "../libraries/ferr_halffloat.h"
#include "../sk_math_dx.h"

#include <string.h>
#include <math.h>

using namespace DirectX;

namespace sk {

// Entries are individually allocated into a fixed size table, so entry
// addresses and slots stay stable, and readers never take the lock.
#define VERT_FORMAT_MAX 256

struct vert_format_entry_t {
	uint64_t          hash;
	vert_component_t* components;
	int32_t           component_count;
	uint32_t          stride;
	skr_vert_type_t   skr_type;
	int32_t           refs; // atomic
};

struct vert_format_state_t {
	vert_format_entry_t** entries; // zero-ref slots are reused, ids stay valid forever
	int32_t               count;
	ft_mutex_t            lock;    // guards entry creation/destruction, refcounts are atomic
	vert_storage_t        app_default; // fixed from sk_init on, so threads can read it freely
};
static vert_format_state_t local = {};

// The default format when it's set before sk_init, there's no registry to
// put it in until then. Null is StereoKit's own default.
static vert_component_t* early_default       = nullptr;
static int32_t           early_default_count = 0;

static bool vert_format_validate       (const vert_component_t* components, int32_t count);
static bool vert_format_default_resolve(const vert_component_t* format, int32_t component_count, vert_storage_t* out_storage);

///////////////////////////////////////////

int32_t vert_fmt_size(vert_fmt_ format) {
	switch (format) {
	case vert_fmt_f32:
	case vert_fmt_i32:
	case vert_fmt_u32:            return 4;
	case vert_fmt_f16:
	case vert_fmt_i16:
	case vert_fmt_u16:
	case vert_fmt_i16_normalized:
	case vert_fmt_u16_normalized: return 2;
	case vert_fmt_i8:
	case vert_fmt_u8:
	case vert_fmt_i8_normalized:
	case vert_fmt_u8_normalized:  return 1;
	default:                      return 0;
	}
}

///////////////////////////////////////////

static skr_vertex_fmt_ vert_fmt_to_skr(vert_fmt_ format) {
	switch (format) {
	case vert_fmt_f32:            return skr_vertex_fmt_f32;
	case vert_fmt_f16:            return skr_vertex_fmt_f16;
	case vert_fmt_i32:            return skr_vertex_fmt_i32;
	case vert_fmt_i16:            return skr_vertex_fmt_i16;
	case vert_fmt_i8:             return skr_vertex_fmt_i8;
	case vert_fmt_i16_normalized: return skr_vertex_fmt_i16_normalized;
	case vert_fmt_i8_normalized:  return skr_vertex_fmt_i8_normalized;
	case vert_fmt_u32:            return skr_vertex_fmt_ui32;
	case vert_fmt_u16:            return skr_vertex_fmt_ui16;
	case vert_fmt_u8:             return skr_vertex_fmt_ui8;
	case vert_fmt_u16_normalized: return skr_vertex_fmt_ui16_normalized;
	case vert_fmt_u8_normalized:  return skr_vertex_fmt_ui8_normalized;
	default:                      return skr_vertex_fmt_none;
	}
}

///////////////////////////////////////////

static skr_semantic_ vert_semantic_to_skr(vert_semantic_ semantic) {
	switch (semantic) {
	case vert_semantic_position:     return skr_semantic_position;
	case vert_semantic_normal:       return skr_semantic_normal;
	case vert_semantic_texcoord:     return skr_semantic_texcoord;
	case vert_semantic_color:        return skr_semantic_color;
	case vert_semantic_tangent:      return skr_semantic_tangent;
	case vert_semantic_binormal:     return skr_semantic_binormal;
	case vert_semantic_blendweight:  return skr_semantic_blendweight;
	case vert_semantic_blendindices: return skr_semantic_blendindices;
	case vert_semantic_psize:        return skr_semantic_psize;
	default:                         return skr_semantic_none;
	}
}

///////////////////////////////////////////

static bool vert_format_validate(const vert_component_t* components, int32_t count) {
	if (components == nullptr || count <= 0) {
		log_err("Vertex formats need at least one component!");
		return false;
	}
	for (int32_t i = 0; i < count; i++) {
		const vert_component_t* c = &components[i];
		if (vert_fmt_size((vert_fmt_)c->format) == 0)                                { log_errf("Vertex component %d has an invalid format!",   i); return false; }
		if (c->count < 1 || c->count > 4)                                            { log_errf("Vertex component %d count must be 1-4!",       i); return false; }
		if (vert_semantic_to_skr((vert_semantic_)c->semantic) == skr_semantic_none)  { log_errf("Vertex component %d has an invalid semantic!", i); return false; }
		for (int32_t p = 0; p < i; p++) {
			if (components[p].semantic == c->semantic && components[p].semantic_slot == c->semantic_slot) {
				log_errf("Vertex components %d and %d share a semantic, semantics may only appear once per format!", p, i);
				return false;
			}
		}
	}
	return true;
}

///////////////////////////////////////////

static vert_format_entry_t* vert_format_entry_create(const vert_component_t* components, int32_t count, uint64_t hash) {
	skr_vert_component_t skr_components[16];
	if (count > (int32_t)_countof(skr_components)) {
		log_errf("Vertex formats support at most %d components!", (int32_t)_countof(skr_components));
		return nullptr;
	}
	uint32_t stride = 0;
	for (int32_t i = 0; i < count; i++) {
		skr_components[i] = {};
		skr_components[i].format        = vert_fmt_to_skr     ((vert_fmt_     )components[i].format);
		skr_components[i].count         = components[i].count;
		skr_components[i].semantic      = vert_semantic_to_skr((vert_semantic_)components[i].semantic);
		skr_components[i].semantic_slot = components[i].semantic_slot;
		stride += vert_fmt_size((vert_fmt_)components[i].format) * components[i].count;
	}

	vert_format_entry_t* entry = sk_malloc_zero_t(vert_format_entry_t, 1);
	if (skr_vert_type_create(skr_components, count, &entry->skr_type) != skr_err_success) {
		log_err("Failed to create GPU vertex type!");
		sk_free(entry);
		return nullptr;
	}
	entry->hash            = hash;
	entry->components      = sk_malloc_t(vert_component_t, count);
	entry->component_count = count;
	entry->stride          = stride;
	entry->refs            = 0;
	memcpy(entry->components, components, sizeof(vert_component_t) * count);
	return entry;
}

///////////////////////////////////////////

// Core of vert_format_ref, the caller holds the registry lock.
static int32_t vert_format_ref_unlocked(const vert_component_t* components, int32_t count) {
	uint64_t hash = hash_fnv64_data(components, sizeof(vert_component_t) * count);

	int32_t free_slot = -1;
	for (int32_t i = 0; i < local.count; i++) {
		vert_format_entry_t* entry = local.entries[i];
		if (entry == nullptr) { if (free_slot < 0) free_slot = i; continue; }
		if (entry->hash == hash && entry->component_count == count &&
			memcmp(entry->components, components, sizeof(vert_component_t) * count) == 0) {
			atomic_increment(&entry->refs);
			return i;
		}
	}
	if (free_slot < 0 && local.count >= VERT_FORMAT_MAX) {
		log_errf("Too many unique vertex formats, the limit is %d!", VERT_FORMAT_MAX);
		return -1;
	}

	vert_format_entry_t* entry = vert_format_entry_create(components, count, hash);
	if (entry == nullptr)
		return -1;
	entry->refs = 1;

	int32_t id = free_slot;
	if (id < 0) { id = local.count; local.count += 1; }
	local.entries[id] = entry;
	return id;
}

///////////////////////////////////////////

bool vert_format_sys_init() {
	local         = {};
	local.entries = sk_malloc_zero_t(vert_format_entry_t*, VERT_FORMAT_MAX);
	local.lock    = ft_mutex_create();

	// The references taken here are the registry's own, keeping the
	// built-in formats alive for the registry's whole life.
	vert_component_t packed[] = {
		vert_component(vert_semantic_position, vert_fmt_f32,            3),
		vert_component(vert_semantic_normal,   vert_fmt_i8_normalized,  4),
		vert_component(vert_semantic_texcoord, vert_fmt_u16_normalized, 2),
		vert_component(vert_semantic_color,    vert_fmt_u8_normalized,  4),
	};
	vert_component_t packed_f16[] = {
		vert_component(vert_semantic_position, vert_fmt_f32,            3),
		vert_component(vert_semantic_normal,   vert_fmt_i8_normalized,  4),
		vert_component(vert_semantic_texcoord, vert_fmt_f16,            2),
		vert_component(vert_semantic_color,    vert_fmt_u8_normalized,  4),
	};
	vert_component_t vert[] = {
		vert_component(vert_semantic_position, vert_fmt_f32,            3),
		vert_component(vert_semantic_normal,   vert_fmt_f32,            3),
		vert_component(vert_semantic_texcoord, vert_fmt_f32,            2),
		vert_component(vert_semantic_color,    vert_fmt_u8_normalized,  4),
	};
	ft_mutex_lock  (local.lock);
	int32_t id_packed = vert_format_ref_unlocked(packed,     _countof(packed));
	int32_t id_f16    = vert_format_ref_unlocked(packed_f16, _countof(packed_f16));
	int32_t id_vert   = vert_format_ref_unlocked(vert,       _countof(vert));
	ft_mutex_unlock(local.lock);
	if (id_packed != VERT_FORMAT_PACKED || id_f16 != VERT_FORMAT_PACKED_F16 || id_vert != VERT_FORMAT_VERT)
		return false;

	// A format that was set before now gets registered for real
	if (!vert_format_default_resolve(early_default, early_default_count, &local.app_default))
		vert_format_default_resolve(nullptr, 0, &local.app_default);
	sk_free(early_default);
	early_default_count = 0;
	return true;
}

///////////////////////////////////////////

void vert_format_sys_shutdown() {
	if (local.entries == nullptr) return;
	vert_format_release(local.app_default.format);

	for (int32_t i = 0; i < local.count; i++) {
		vert_format_entry_t* entry = local.entries[i];
		if (entry == nullptr) continue;
		// The registry holds one reference to each built-in format itself.
		int32_t expected = i < VERT_FORMAT_BUILTIN_COUNT ? 1 : 0;
		if (entry->refs > expected)
			log_warnf("Vertex format %d leaked with %d references!", i, entry->refs - expected);
		skr_vert_type_destroy(&entry->skr_type);
		sk_free(entry->components);
		sk_free(entry);
	}
	sk_free(local.entries);
	ft_mutex_destroy(&local.lock);
	local = {};
}

///////////////////////////////////////////

int32_t vert_format_ref(const vert_component_t* components, int32_t count) {
	if (!vert_format_validate(components, count))
		return -1;

	ft_mutex_lock(local.lock);
	int32_t id = vert_format_ref_unlocked(components, count);
	ft_mutex_unlock(local.lock);
	return id;
}

///////////////////////////////////////////

void vert_format_addref(int32_t id) {
	// Lock-free is safe here, callers only addref formats that are alive.
	atomic_increment(&local.entries[id]->refs);
}

///////////////////////////////////////////

void vert_format_release(int32_t id) {
	if (id < 0) return;
	vert_format_entry_t* entry = local.entries[id];
	if (atomic_decrement(&entry->refs) > 0) return;

	// On zero, re-check under the lock, a concurrent vert_format_ref may
	// have resurrected this entry through deduplication.
	ft_mutex_lock(local.lock);
	if (local.entries[id] == entry && entry->refs <= 0) {
		skr_vert_type_destroy(&entry->skr_type);
		sk_free(entry->components);
		sk_free(entry);
		local.entries[id] = nullptr;
	}
	ft_mutex_unlock(local.lock);
}

///////////////////////////////////////////

const skr_vert_type_t* vert_format_get_skr(int32_t id) {
	return &local.entries[id]->skr_type;
}

///////////////////////////////////////////

const vert_component_t* vert_format_get_components(int32_t id, int32_t* out_count) {
	vert_format_entry_t* entry = local.entries[id];
	*out_count = entry->component_count;
	return entry->components;
}

///////////////////////////////////////////

uint32_t vert_format_get_stride(int32_t id) {
	return local.entries[id]->stride;
}

///////////////////////////////////////////

// Subnormal halfs are vanishingly small and flush to zero here.
static float vert_fmt_half_to_float(uint16_t h) {
	uint32_t sign = (uint32_t)(h & 0x8000) << 16;
	uint32_t exp  = (h >> 10) & 0x1F;
	uint32_t man  =  h        & 0x3FF;
	uint32_t bits =
		exp == 0  ? sign :
		exp == 31 ? sign | 0x7F800000        | (man << 13)
		          : sign | ((exp + 112) << 23) | (man << 13);
	float result;
	memcpy(&result, &bits, sizeof(result));
	return result;
}

// Round to nearest, overflow becomes infinity, underflow becomes zero,
// and NaN stays NaN.
static uint16_t vert_fmt_float_to_half(float f) {
	uint32_t bits;
	memcpy(&bits, &f, sizeof(bits));
	uint32_t sign = (bits >> 16) & 0x8000;
	int32_t  exp  = (int32_t)((bits >> 23) & 0xFF) - 127 + 15;
	uint32_t man  = bits & 0x7FFFFF;
	if (exp >= 31) return (uint16_t)(sign | 0x7C00 | (man != 0 ? 0x200 : 0));
	if (exp <= 0 ) return (uint16_t)sign;
	uint16_t result = (uint16_t)(sign | (exp << 10) | (man >> 13));
	// Round bit carries up through the exponent correctly on overflow.
	if (man & 0x1000) result += 1;
	return result;
}

///////////////////////////////////////////

// Unaligned safe reads/writes, memcpy compiles down to plain loads/stores.
static float vert_fmt_decode_element(vert_fmt_ format, const uint8_t* at) {
	switch (format) {
	case vert_fmt_f32:            { float    v; memcpy(&v, at, 4); return v; }
	case vert_fmt_f16:            { uint16_t v; memcpy(&v, at, 2); return vert_fmt_half_to_float(v); }
	case vert_fmt_i32:            { int32_t  v; memcpy(&v, at, 4); return (float)v; }
	case vert_fmt_i16:            { int16_t  v; memcpy(&v, at, 2); return (float)v; }
	case vert_fmt_i8:             { return (float)*(int8_t*)at; }
	case vert_fmt_i16_normalized: { int16_t  v; memcpy(&v, at, 2); return fmaxf(v / 32767.0f, -1); }
	case vert_fmt_i8_normalized:  { return fmaxf(*(int8_t*)at / 127.0f, -1); }
	case vert_fmt_u32:            { uint32_t v; memcpy(&v, at, 4); return (float)v; }
	case vert_fmt_u16:            { uint16_t v; memcpy(&v, at, 2); return (float)v; }
	case vert_fmt_u8:             { return (float)*at; }
	case vert_fmt_u16_normalized: { uint16_t v; memcpy(&v, at, 2); return v / 65535.0f; }
	case vert_fmt_u8_normalized:  { return *at / 255.0f; }
	default:                      { return 0; }
	}
}

// Out of range values clamp to the format's limits, casting them directly
// is undefined behavior. 32 bit limits clamp in doubles, their integer
// bounds aren't exactly representable as floats.
static void vert_fmt_encode_element(vert_fmt_ format, uint8_t* at, float value) {
	switch (format) {
	case vert_fmt_f32:            { memcpy(at, &value, 4); } break;
	case vert_fmt_f16:            { uint16_t v = vert_fmt_float_to_half(value); memcpy(at, &v, 2); } break;
	case vert_fmt_i32:            { int32_t  v = (int32_t )fmax (fmin ((double)value, 2147483647.0), -2147483648.0); memcpy(at, &v, 4); } break;
	case vert_fmt_i16:            { int16_t  v = (int16_t )fmaxf(fminf(value,  32767.0f), -32768.0f); memcpy(at, &v, 2); } break;
	case vert_fmt_i8:             { *(int8_t*)at = (int8_t )fmaxf(fminf(value,    127.0f),   -128.0f); } break;
	case vert_fmt_i16_normalized: { int16_t  v = (int16_t )roundf(fmaxf(-1, fminf(1, value)) * 32767); memcpy(at, &v, 2); } break;
	case vert_fmt_i8_normalized:  { *(int8_t*)at = (int8_t )roundf(fmaxf(-1, fminf(1, value)) * 127); } break;
	case vert_fmt_u32:            { uint32_t v = (uint32_t)fmax (fmin ((double)value, 4294967295.0), 0.0); memcpy(at, &v, 4); } break;
	case vert_fmt_u16:            { uint16_t v = (uint16_t)fmaxf(fminf(value,  65535.0f), 0.0f); memcpy(at, &v, 2); } break;
	case vert_fmt_u8:             { *at = (uint8_t)fmaxf(fminf(value, 255.0f), 0.0f); } break;
	case vert_fmt_u16_normalized: { uint16_t v = (uint16_t)roundf(fmaxf(0, fminf(1, value)) * 65535); memcpy(at, &v, 2); } break;
	case vert_fmt_u8_normalized:  { *at = (uint8_t)roundf(fmaxf(0, fminf(1, value)) * 255); } break;
	default: break;
	}
}

///////////////////////////////////////////

bool vert_format_decode(int32_t id, const void* vertex, vert_semantic_ semantic, int32_t semantic_slot, vec4* ref_value) {
	vert_fmt_ fmt    = vert_fmt_none;
	int32_t   count  = 0;
	int32_t   offset = vert_format_semantic_offset(id, semantic, semantic_slot, &fmt, &count);
	if (offset < 0) return false;

	const uint8_t* at   = (const uint8_t*)vertex + offset;
	int32_t        size = vert_fmt_size(fmt);
	float*         out  = &ref_value->x;
	for (int32_t i = 0; i < count; i++)
		out[i] = vert_fmt_decode_element(fmt, at + i*size);
	return true;
}

///////////////////////////////////////////

bool vert_format_encode(int32_t id, void* vertex, vert_semantic_ semantic, int32_t semantic_slot, vec4 value) {
	vert_fmt_ fmt    = vert_fmt_none;
	int32_t   count  = 0;
	int32_t   offset = vert_format_semantic_offset(id, semantic, semantic_slot, &fmt, &count);
	if (offset < 0) return false;

	uint8_t*     at   = (uint8_t*)vertex + offset;
	int32_t      size = vert_fmt_size(fmt);
	const float* in   = &value.x;
	for (int32_t i = 0; i < count; i++)
		vert_fmt_encode_element(fmt, at + i*size, in[i]);
	return true;
}

///////////////////////////////////////////

int32_t vert_format_semantic_offset(int32_t id, vert_semantic_ semantic, int32_t semantic_slot, vert_fmt_* opt_out_fmt, int32_t* opt_out_count) {
	vert_format_entry_t* entry  = local.entries[id];
	int32_t              offset = 0;
	for (int32_t i = 0; i < entry->component_count; i++) {
		const vert_component_t* c = &entry->components[i];
		if (c->semantic == semantic && c->semantic_slot == semantic_slot) {
			if (opt_out_fmt  ) *opt_out_fmt   = (vert_fmt_)c->format;
			if (opt_out_count) *opt_out_count = c->count;
			return offset;
		}
		offset += vert_fmt_size((vert_fmt_)c->format) * c->count;
	}
	return -1;
}

///////////////////////////////////////////

// Squared normal lengths in this range count as unit length already.
static const float normal_unit_min_sq = 0.94f;
static const float normal_unit_max_sq = 1.06f;

///////////////////////////////////////////

// Each vector holds the uvs of 2 vertices, u v u v.
static bool vert_uv_range_fits_x2(XMVECTOR uv_min, XMVECTOR uv_max) {
	XMFLOAT4 mn, mx;
	XMStoreFloat4(&mn, uv_min);
	XMStoreFloat4(&mx, uv_max);
	return vert_format_uv_range_fits(
		vec2{ fminf(mn.x, mn.z), fminf(mn.y, mn.w) },
		vec2{ fmaxf(mx.x, mx.z), fmaxf(mx.y, mx.w) });
}

///////////////////////////////////////////

// 4 floats in -1 to 1, as 4 integers in -127 to 127.
static inline void vert_pack_snorm8_x4(XMVECTOR value, uint32_t* out_x4) {
	// Rounds half away from zero, by adding a 0.5 that has the value's sign
	value = XMVectorMultiply(XMVectorClamp(value, g_XMNegativeOne, g_XMOne), XMVectorReplicate(127.0f));
	value = XMVectorAdd     (value, XMVectorOrInt(g_XMOneHalf, XMVectorAndInt(value, g_XMNegativeZero)));
	XMStoreInt4(out_x4, XMConvertVectorFloatToInt(value, 0));
}

///////////////////////////////////////////

// Packs 4 vertices at once, with each normal axis and both pairs of uvs
// going through SIMD together.
static inline void vert_format_pack_x4(vert_streams_t src, vert_packed_t* dst, bool uv_f16, XMVECTOR* ref_uv_min, XMVECTOR* ref_uv_max) {
	const uint8_t* src_pos  = (const uint8_t*)src.pos;
	const uint8_t* src_norm = (const uint8_t*)src.norm;
	const uint8_t* src_uv   = (const uint8_t*)src.uv;
	const uint8_t* src_col  = (const uint8_t*)src.col;

	// Transposing gives all 4 x values in one vector, then y, then z
	XMMATRIX norm;
	norm.r[0] = XMLoadFloat3((const XMFLOAT3*)(src_norm                    ));
	norm.r[1] = XMLoadFloat3((const XMFLOAT3*)(src_norm + src.norm_stride  ));
	norm.r[2] = XMLoadFloat3((const XMFLOAT3*)(src_norm + src.norm_stride*2));
	norm.r[3] = XMLoadFloat3((const XMFLOAT3*)(src_norm + src.norm_stride*3));
	norm = XMMatrixTranspose(norm);

	// Normals that are already close to unit length are left alone, so
	// vertices that were packed before will pack to the same bytes again.
	XMVECTOR len_sq = XMVectorMultiply   (norm.r[0], norm.r[0]);
	len_sq          = XMVectorMultiplyAdd(norm.r[1], norm.r[1], len_sq);
	len_sq          = XMVectorMultiplyAdd(norm.r[2], norm.r[2], len_sq);
	XMVECTOR off    = XMVectorOrInt(
		XMVectorLess   (len_sq, XMVectorReplicate(normal_unit_min_sq)),
		XMVectorGreater(len_sq, XMVectorReplicate(normal_unit_max_sq)));
	// Most meshes come with unit normals, and skip this entirely. The rest
	// get an estimate, which is far more precise than the 8 bits it lands in.
	if (!XMVector4EqualInt(off, g_XMZero)) {
		XMVECTOR scale = XMVectorSelect(g_XMOne, XMVectorReciprocalSqrtEst(len_sq), off);
		// That was a divide by zero for a zero length normal, which stays zero
		scale = XMVectorSelect(scale, g_XMZero, XMVectorEqual(len_sq, g_XMZero));
		norm.r[0] = XMVectorMultiply(norm.r[0], scale);
		norm.r[1] = XMVectorMultiply(norm.r[1], scale);
		norm.r[2] = XMVectorMultiply(norm.r[2], scale);
	}

	uint32_t x[4], y[4], z[4];
	vert_pack_snorm8_x4(norm.r[0], x);
	vert_pack_snorm8_x4(norm.r[1], y);
	vert_pack_snorm8_x4(norm.r[2], z);

	// Each of these is the uvs of 2 vertices, u v u v
	XMVECTOR uv_a = XMVectorPermute<0, 1, 4, 5>(XMLoadFloat2((const XMFLOAT2*)(src_uv                  )), XMLoadFloat2((const XMFLOAT2*)(src_uv + src.uv_stride  )));
	XMVECTOR uv_b = XMVectorPermute<0, 1, 4, 5>(XMLoadFloat2((const XMFLOAT2*)(src_uv + src.uv_stride*2)), XMLoadFloat2((const XMFLOAT2*)(src_uv + src.uv_stride*3)));
	uint16_t uv[8];
	if (uv_f16) {
		float uv_f[8];
		XMStoreFloat4((XMFLOAT4*)&uv_f[0], uv_a);
		XMStoreFloat4((XMFLOAT4*)&uv_f[4], uv_b);
		fhf_f32_to_f16_x8(uv_f, uv);
	} else {
		*ref_uv_min = XMVectorMin(*ref_uv_min, XMVectorMin(uv_a, uv_b));
		*ref_uv_max = XMVectorMax(*ref_uv_max, XMVectorMax(uv_a, uv_b));

		const XMVECTOR uv_scale = XMVectorReplicate(65535.0f);
		uint32_t       uv_i[8];
		XMStoreInt4(&uv_i[0], XMConvertVectorFloatToInt(XMVectorMultiplyAdd(XMVectorSaturate(uv_a), uv_scale, g_XMOneHalf), 0));
		XMStoreInt4(&uv_i[4], XMConvertVectorFloatToInt(XMVectorMultiplyAdd(XMVectorSaturate(uv_b), uv_scale, g_XMOneHalf), 0));
		for (int32_t i = 0; i < 8; i++) uv[i] = (uint16_t)uv_i[i];
	}

	for (int32_t i = 0; i < 4; i++) {
		memcpy(&dst[i].pos, src_pos + src.pos_stride * i, sizeof(vec3));
		dst[i].norm[0] = (int8_t)(int32_t)x[i];
		dst[i].norm[1] = (int8_t)(int32_t)y[i];
		dst[i].norm[2] = (int8_t)(int32_t)z[i];
		dst[i].norm[3] = 0;
		dst[i].uv  [0] = uv[i*2  ];
		dst[i].uv  [1] = uv[i*2+1];
		memcpy(&dst[i].col, src_col + src.col_stride * i, sizeof(color32));
	}
}

///////////////////////////////////////////

static inline vert_streams_t vert_streams_at(vert_streams_t src, int32_t index) {
	src.pos  = (const uint8_t*)src.pos  + (size_t)src.pos_stride  * index;
	src.norm = (const uint8_t*)src.norm + (size_t)src.norm_stride * index;
	src.uv   = (const uint8_t*)src.uv   + (size_t)src.uv_stride   * index;
	src.col  = (const uint8_t*)src.col  + (size_t)src.col_stride  * index;
	return src;
}

///////////////////////////////////////////

bool vert_format_pack_streams(vert_streams_t src, vert_packed_t* dst, int32_t count, bool uv_f16) {
	// A stride of 0 has every vertex read the same default value
	static const vec3    default_norm = { 0, 1, 0 };
	static const vec2    default_uv   = { 0, 0 };
	static const color32 default_col  = { 255, 255, 255, 255 };
	if (src.norm == nullptr) { src.norm = &default_norm; src.norm_stride = 0; }
	if (src.uv   == nullptr) { src.uv   = &default_uv;   src.uv_stride   = 0; }
	if (src.col  == nullptr) { src.col  = &default_col;  src.col_stride  = 0; }

	XMVECTOR uv_min = g_XMZero;
	XMVECTOR uv_max = g_XMZero;

	int32_t i = 0;
	for (; i + 4 <= count; i += 4)
		vert_format_pack_x4(vert_streams_at(src, i), &dst[i], uv_f16, &uv_min, &uv_max);

	// The last few go through the same code, so a vertex packs to the same
	// bytes wherever it sits in the array.
	if (i < count) {
		vert_t        tail_src[4] = {};
		vert_packed_t tail_dst[4];
		for (int32_t t = 0; t < count - i; t++) {
			vert_streams_t at = vert_streams_at(src, i + t);
			memcpy(&tail_src[t].pos,  at.pos,  sizeof(vec3));
			memcpy(&tail_src[t].norm, at.norm, sizeof(vec3));
			memcpy(&tail_src[t].uv,   at.uv,   sizeof(vec2));
			memcpy(&tail_src[t].col,  at.col,  sizeof(color32));
		}
		vert_streams_t tail = {
			&tail_src->pos,  sizeof(vert_t),
			&tail_src->norm, sizeof(vert_t),
			&tail_src->uv,   sizeof(vert_t),
			&tail_src->col,  sizeof(vert_t) };
		vert_format_pack_x4(tail, tail_dst, uv_f16, &uv_min, &uv_max);
		memcpy(&dst[i], tail_dst, sizeof(vert_packed_t) * (count - i));
	}

	return vert_uv_range_fits_x2(uv_min, uv_max);
}

///////////////////////////////////////////

bool vert_format_pack(const vert_t* src, vert_packed_t* dst, int32_t count, bool uv_f16) {
	vert_streams_t streams = {
		&src->pos,  sizeof(vert_t),
		&src->norm, sizeof(vert_t),
		&src->uv,   sizeof(vert_t),
		&src->col,  sizeof(vert_t) };
	return vert_format_pack_streams(streams, dst, count, uv_f16);
}

///////////////////////////////////////////

bool vert_format_uvs_fit_unorm(const void* uvs, uint32_t stride, int32_t count) {
	const uint8_t* at     = (const uint8_t*)uvs;
	XMVECTOR       uv_min = g_XMZero;
	XMVECTOR       uv_max = g_XMZero;
	for (int32_t i = 0; i < count; i++) {
		XMVECTOR uv = XMLoadFloat2((const XMFLOAT2*)(at + (size_t)stride * i));
		uv_min = XMVectorMin(uv_min, uv);
		uv_max = XMVectorMax(uv_max, uv);
	}
	return vert_uv_range_fits_x2(uv_min, uv_max);
}

///////////////////////////////////////////

void vert_format_unpack(const vert_packed_t* src, vert_t* dst, int32_t count, bool uv_f16) {
	for (int32_t i = 0; i < count; i++) {
		dst[i].pos  = src[i].pos;
		dst[i].norm = {
			fmaxf(src[i].norm[0] / 127.0f, -1),
			fmaxf(src[i].norm[1] / 127.0f, -1),
			fmaxf(src[i].norm[2] / 127.0f, -1) };
		dst[i].col  = src[i].col;

		if (uv_f16) {
			uint16_t uv_h[4] = { src[i].uv[0], src[i].uv[1], 0, 0 };
			float    uv_f[4];
			fhf_f16_to_f32_x4(uv_h, uv_f);
			dst[i].uv = { uv_f[0], uv_f[1] };
		} else {
			dst[i].uv = { src[i].uv[0] / 65535.0f, src[i].uv[1] / 65535.0f };
		}
	}
}

///////////////////////////////////////////

static vec4 vert_semantic_default(vert_semantic_ semantic) {
	switch (semantic) {
	case vert_semantic_position: return { 0,0,0,1 };
	case vert_semantic_normal:   return { 0,1,0,0 };
	case vert_semantic_color:    return { 1,1,1,1 };
	default:                     return { 0,0,0,0 };
	}
}

///////////////////////////////////////////

void vert_format_convert(int32_t src_id, const void* src, int32_t dst_id, void* dst, int32_t count) {
	if (count <= 0) return;

	const vert_format_entry_t* src_fmt = local.entries[src_id];
	const vert_format_entry_t* dst_fmt = local.entries[dst_id];
	if (src_id == dst_id) {
		memcpy(dst, src, (size_t)count * src_fmt->stride);
		return;
	}

	bool src_packed = src_id == VERT_FORMAT_PACKED || src_id == VERT_FORMAT_PACKED_F16;
	bool dst_packed = dst_id == VERT_FORMAT_PACKED || dst_id == VERT_FORMAT_PACKED_F16;
	if (src_id == VERT_FORMAT_VERT && dst_packed) { vert_format_pack  ((const vert_t*       )src, (vert_packed_t*)dst, count, dst_id == VERT_FORMAT_PACKED_F16); return; }
	if (dst_id == VERT_FORMAT_VERT && src_packed) { vert_format_unpack((const vert_packed_t*)src, (vert_t*       )dst, count, src_id == VERT_FORMAT_PACKED_F16); return; }

	// Everything else goes a component at a time, the lookups happen once
	// per component rather than once per vertex.
	uint32_t dst_offset = 0;
	for (int32_t d = 0; d < dst_fmt->component_count; d++) {
		const vert_component_t* dst_c     = &dst_fmt->components[d];
		uint32_t                dst_size  = vert_fmt_size((vert_fmt_)dst_c->format);

		const vert_component_t* src_c      = nullptr;
		uint32_t                src_offset = 0;
		for (int32_t s = 0; s < src_fmt->component_count; s++) {
			const vert_component_t* c = &src_fmt->components[s];
			if (c->semantic == dst_c->semantic && c->semantic_slot == dst_c->semantic_slot) { src_c = c; break; }
			src_offset += vert_fmt_size((vert_fmt_)c->format) * c->count;
		}

		const uint8_t* from = (const uint8_t*)src + src_offset;
		uint8_t*       to   = (      uint8_t*)dst + dst_offset;
		if (src_c != nullptr && src_c->format == dst_c->format && src_c->count == dst_c->count) {
			uint32_t bytes = dst_size * dst_c->count;
			for (int32_t i = 0; i < count; i++)
				memcpy(to + (size_t)i * dst_fmt->stride, from + (size_t)i * src_fmt->stride, bytes);
		} else {
			vec4         fallback  = vert_semantic_default((vert_semantic_)dst_c->semantic);
			const float* fallbacks = &fallback.x;
			vert_fmt_    src_type  = src_c != nullptr ? (vert_fmt_)src_c->format : vert_fmt_none;
			uint32_t     src_size  = vert_fmt_size(src_type);
			int32_t      src_count = src_c != nullptr ? src_c->count : 0;
			// Integer normals can't go past 1, so clamping would bend them
			bool         normalize = dst_c->semantic == vert_semantic_normal && dst_c->count >= 3 &&
				(dst_c->format == vert_fmt_i8_normalized || dst_c->format == vert_fmt_i16_normalized);
			for (int32_t i = 0; i < count; i++) {
				const uint8_t* v_from = from + (size_t)i * src_fmt->stride;
				uint8_t*       v_to   = to   + (size_t)i * dst_fmt->stride;
				float          values[4];
				for (int32_t e = 0; e < dst_c->count; e++) {
					values[e] = e < src_count
						? vert_fmt_decode_element(src_type, v_from + e * src_size)
						: fallbacks[e];
				}
				if (normalize) {
					float len_sq = values[0]*values[0] + values[1]*values[1] + values[2]*values[2];
					if (len_sq > 0 && (len_sq < normal_unit_min_sq || len_sq > normal_unit_max_sq)) {
						float scale = 1.0f / sqrtf(len_sq);
						values[0] *= scale;
						values[1] *= scale;
						values[2] *= scale;
					}
				}
				for (int32_t e = 0; e < dst_c->count; e++)
					vert_fmt_encode_element((vert_fmt_)dst_c->format, v_to + e * dst_size, values[e]);
			}
		}
		dst_offset += dst_size * dst_c->count;
	}
}

///////////////////////////////////////////

vert_storage_t vert_format_default_ref() {
	vert_format_addref(local.app_default.format);
	return local.app_default;
}

///////////////////////////////////////////

// A null format means StereoKit's own default. This adds a reference to
// the resulting format, and returns false for an invalid format.
static bool vert_format_default_resolve(const vert_component_t* format, int32_t component_count, vert_storage_t* out_storage) {
	if (format == nullptr || component_count <= 0) {
		*out_storage = { VERT_FORMAT_PACKED, true };
		vert_format_addref(VERT_FORMAT_PACKED);
		return true;
	}
	int32_t id = vert_format_ref(format, component_count);
	if (id < 0) return false;
	*out_storage = { id, false };
	return true;
}

///////////////////////////////////////////

void assets_set_vert_type(const vert_component_t* format, int32_t component_count) {
	if (local.entries != nullptr) {
		log_err("assets_set_vert_type: this must be called before StereoKit is initialized!");
		return;
	}

	// The registry doesn't exist yet, so a copy waits for sk_init
	bool use_default = format == nullptr || component_count <= 0;
	if (!use_default && !vert_format_validate(format, component_count)) return;

	sk_free(early_default);
	early_default_count = 0;
	if (!use_default) {
		early_default       = sk_malloc_t(vert_component_t, component_count);
		early_default_count = component_count;
		memcpy(early_default, format, sizeof(vert_component_t) * component_count);
	}
}

///////////////////////////////////////////

int32_t vert_type_stride(const vert_component_t* format, int32_t component_count) {
	int32_t stride = 0;
	for (int32_t i = 0; i < component_count; i++)
		stride += vert_fmt_size((vert_fmt_)format[i].format) * format[i].count;
	return stride;
}

} // namespace sk
