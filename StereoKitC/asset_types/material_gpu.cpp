#include "material.h"
#include "shader.h"
#include "texture.h"
#include "compute_buffer.h"
#include "../libraries/stref.h"
#include "../libraries/array.h"
#include "../libraries/atomic_util.h"
#include "../sk_memory.h"
#include "../systems/defaults.h"

#include <stddef.h>
#include <string.h>

// Materials resolve to GPU materials by content, so any that would draw the
// same way share one, and batch together.

namespace sk {

///////////////////////////////////////////

// A key is this, then a slot per shader buffer and resource, then the packed
// parameters. It's compared as raw memory, so it starts zeroed.
struct material_key_t {
	alignas(uint64_t) shader_t shader; // aligned for the slots that follow
	uint32_t                   spec[SKR_MAX_SPEC_CONSTANTS];
	material_state_t           state;
};
static_assert(sizeof(material_state_t) == 8, "Material state should stay small");

// Everything before the queue offset needs a different pipeline to change
const size_t material_key_pipeline_size = offsetof(material_key_t, state) + offsetof(material_state_t, queue_offset);

struct material_slot_t {
	uint64_t ptr; // skr_tex_t* or skr_buffer_t*, 0 for the default
	uint64_t uid; // textures only, since the pointer can be reused
};

struct material_gpu_t {
	skr_material_t  gpu;
	bool32_t        valid;
	int32_t         refs; // at 0 it's idle, and holds no shader ref
	uint64_t        hash;
	uint8_t        *key;
	size_t          key_size;
	material_gpu_t *next; // in the same bucket
};

// Idle entries keep pipelines warm for Materials that come and go
const int32_t material_cache_max_idle = 32;

struct material_cache_t {
	material_gpu_t         **buckets;
	int32_t                  bucket_count; // power of 2
	int32_t                  count;        // includes idle
	array_t<material_gpu_t*> idle;         // oldest first
	array_t<uint8_t>         scratch;
};
static material_cache_t local = {};

///////////////////////////////////////////
// Keys                                  //
///////////////////////////////////////////

static uint64_t hash_mix(uint64_t hash, uint64_t value) {
	hash = (hash ^ value) * 0x9E3779B97F4A7C15ull;
	return hash ^ (hash >> 32);
}

///////////////////////////////////////////

static uint64_t hash_key(const uint8_t *key, size_t size) {
	uint64_t result = size;
	for (size_t i = 0; i < size; i += sizeof(uint64_t)) {
		uint64_t word = 0;
		memcpy(&word, key + i, size - i < sizeof(word) ? size - i : sizeof(word));
		result = hash_mix(result, word);
	}
	return result;
}

///////////////////////////////////////////

static int32_t shader_slot_count(const sksc_shader_meta_t *meta) {
	return (int32_t)(meta->buffer_count + meta->resource_count);
}

///////////////////////////////////////////

static uint32_t shader_param_size(const sksc_shader_meta_t *meta) {
	return meta->global_buffer_id < 0 ? 0 : meta->buffers[meta->global_buffer_id].size;
}

///////////////////////////////////////////

static size_t shader_key_size(const sksc_shader_meta_t *meta) {
	return sizeof(material_key_t) + sizeof(material_slot_t) * shader_slot_count(meta) + shader_param_size(meta);
}

///////////////////////////////////////////

static tex_t tex_physical(tex_t tex) {
	return tex->fallback != nullptr ? tex->fallback : tex;
}

///////////////////////////////////////////

// Textures swap out from under their Materials as they load or resize
static uint64_t material_tex_state(const material_t material, uint64_t hash) {
	for (const material_prop_t *prop = material_first_prop(material); prop != nullptr; prop = material_next_prop(prop)) {
		if (prop->kind != material_prop_tex) continue;
		tex_t tex      = (tex_t)atomic_load_ptr(&prop->asset);
		tex_t physical = tex_physical(tex);
		hash = hash_mix(hash, tex->meta_hash);
		hash = hash_mix(hash, (uint64_t)(uintptr_t)physical);
		hash = hash_mix(hash, physical->gpu_tex.bind_uid);
	}
	return hash;
}

///////////////////////////////////////////

// The variant's property wins, then the base's
static const material_prop_t* material_find_input(const material_t material, const material_t opt_base, material_prop_ kind, id_hash_t name) {
	const material_prop_t *result = material_find_prop(material, kind, name);
	return result == nullptr && opt_base != nullptr
		? material_find_prop(opt_base, kind, name)
		: result;
}

///////////////////////////////////////////

static bool prop_fits(const material_prop_t *prop, const sksc_shader_var_t *var) {
	return prop != nullptr && prop->type == var->type && prop->size == var->size;
}

///////////////////////////////////////////

// Null for zeros
static const uint8_t* material_find_value(const material_t material, const material_t opt_base, const sksc_shader_var_t *var) {
	const material_prop_t *prop = material_find_prop(material, material_prop_value, var->name_hash);
	if (prop_fits(prop, var)) return material_prop_data(prop);

	if (opt_base != nullptr) {
		prop = material_find_prop(opt_base, material_prop_value, var->name_hash);
		if (prop_fits(prop, var)) return material_prop_data(prop);
	}
	return shader_value_default(material->shader, var);
}

///////////////////////////////////////////

static uint32_t material_find_spec(const material_t material, const material_t opt_base, const sksc_shader_spec_constant_t *sc) {
	const material_prop_t *prop = material_find_input(material, opt_base, material_prop_spec, sc->name_hash);
	return prop != nullptr ? spec_constant_bits(sc, prop->spec) : sc->default_value;
}

///////////////////////////////////////////

// Only covers what the material's own shader declares, so anything else on
// the base or variant can't affect the key.
static void material_pack_key(const material_t material, const material_t opt_base, uint8_t *out_key, size_t key_size) {
	const sksc_shader_meta_t *meta   = &material->shader->gpu_shader.meta;
	material_key_t           *header = (material_key_t *)out_key;
	material_slot_t          *slots  = (material_slot_t*)(header + 1);
	uint8_t                  *params = (uint8_t*)(slots + shader_slot_count(meta));

	memset(out_key, 0, key_size);
	header->shader = material->shader;
	header->state  = material->state;
	for (uint32_t i = 0; i < meta->spec_constant_count && i < SKR_MAX_SPEC_CONSTANTS; i++)
		header->spec[i] = material_find_spec(material, opt_base, &meta->spec_constants[i]);

	for (int32_t i = 0; i < sksc_shader_meta_get_var_count(meta); i++) {
		const sksc_shader_var_t *var   = sksc_shader_meta_get_var_info(meta, i);
		const uint8_t           *value = material_find_value(material, opt_base, var);
		if (value != nullptr) memcpy(params + var->offset, value, var->size);
	}

	for (uint32_t i = 0; i < meta->buffer_count; i++) {
		if ((int32_t)i == meta->global_buffer_id) continue;
		const material_prop_t *prop = material_find_input(material, opt_base, material_prop_constant, meta->buffers[i].name_hash);
		if (prop == nullptr) continue;
		material_buffer_t buffer = (material_buffer_t)atomic_load_ptr(&prop->asset);
		if (material_buffer_gpu_size(buffer->size) >= (int32_t)meta->buffers[i].size)
			slots[i].ptr = (uint64_t)(uintptr_t)&buffer->buffer;
	}

	for (uint32_t i = 0; i < meta->resource_count; i++) {
		const sksc_shader_resource_t *resource = &meta->resources[i];
		material_slot_t              *slot     = &slots[meta->buffer_count + i];
		if (shader_register_is_buffer(resource->bind.register_type)) {
			const material_prop_t *prop = material_find_input(material, opt_base, material_prop_storage, resource->name_hash);
			if (prop != nullptr) slot->ptr = (uint64_t)(uintptr_t)&((compute_buffer_t)atomic_load_ptr(&prop->asset))->gpu_buffer;
			continue;
		}

		const material_prop_t *prop = material_find_input(material, opt_base, material_prop_tex, resource->name_hash);
		if (prop == nullptr) {
			// Defaults are left to sk_renderer, so named globals can fill them.
			// It has no cubemap default though, so StereoKit binds its own.
			if (string_eq(resource->value, "cubemap"))
				*slot = { (uint64_t)(uintptr_t)&sk_default_cubemap->gpu_tex, sk_default_cubemap->gpu_tex.bind_uid };
			continue;
		}
		tex_t tex = tex_physical((tex_t)atomic_load_ptr(&prop->asset));
		slot->ptr = (uint64_t)(uintptr_t)&tex->gpu_tex;
		slot->uid = tex->gpu_tex.bind_uid;

		// Shaders can ask for a texture's info as texname_i. Mips come from the
		// GPU texture, since partial mip chains don't match the dimensions.
		int32_t info_idx = shader_find_decl(material->shader, material_prop_value, hash_string_with("_i", resource->name_hash));
		if (info_idx < 0) continue;
		const sksc_shader_var_t *info_var = sksc_shader_meta_get_var_info(meta, info_idx);
		vec4                     info     = { (float)tex->width, (float)tex->height, tex->gpu_tex.mip_levels > 0 ? (float)(tex->gpu_tex.mip_levels - 1) : 0, 0 };
		memcpy(params + info_var->offset, &info, info_var->size < sizeof(info) ? info_var->size : sizeof(info));
	}
}

///////////////////////////////////////////
// GPU materials                         //
///////////////////////////////////////////

// Applies a key's slots and parameters, skipping slots that match the old key
static void gpu_material_apply(skr_material_t *gpu, const uint8_t *key, const uint8_t *opt_old_key) {
	const material_key_t     *header    = (const material_key_t*)key;
	const sksc_shader_meta_t *meta      = &header->shader->gpu_shader.meta;
	const material_slot_t    *slots     = (const material_slot_t*)(header + 1);
	const material_slot_t    *old_slots = opt_old_key ? (const material_slot_t*)(opt_old_key + sizeof(material_key_t)) : nullptr;
	const int32_t             count     = shader_slot_count(meta);

	for (int32_t i = 0; i < count; i++) {
		material_slot_t old = old_slots ? old_slots[i] : material_slot_t{};
		if (old.ptr == slots[i].ptr && old.uid == slots[i].uid) continue;

		void   *ptr = (void*)(uintptr_t)slots[i].ptr;
		int32_t res = i - (int32_t)meta->buffer_count;
		if      (res < 0)
			skr_material_set_buffer(gpu, meta->buffers  [i  ].name, (skr_buffer_t*)ptr);
		else if (shader_register_is_buffer(meta->resources[res].bind.register_type))
			skr_material_set_buffer(gpu, meta->resources[res].name, (skr_buffer_t*)ptr);
		else
			skr_material_set_tex   (gpu, meta->resources[res].name, (skr_tex_t   *)ptr);
	}

	uint32_t param_size = shader_param_size(meta);
	if (param_size > 0) skr_material_set_params(gpu, slots + count, param_size);
	gpu->queue_offset = (int8_t)header->state.queue_offset;
}

///////////////////////////////////////////

static bool32_t gpu_material_create(const uint8_t *key, skr_material_t *out_gpu) {
	const material_key_t     *header = (const material_key_t*)key;
	const material_state_t   *state  = &header->state;
	const sksc_shader_meta_t *meta   = &header->shader->gpu_shader.meta;

	skr_material_info_t info = {};
	info.shader            = &header->shader->gpu_shader;
	info.cull              = (skr_cull_)state->cull;
	info.depth_test        = (skr_compare_)state->depth_test;
	info.write_mask        = state->depth_write ? skr_write_default : (skr_write_)(skr_write_default & ~skr_write_depth);
	info.depth_clamp       = state->depth_clamp != 0;
	info.wireframe         = state->wireframe   != 0;
	info.alpha_to_coverage = state->transparency == transparency_msaa;
	info.queue_offset      = (int8_t)state->queue_offset;
	switch (state->transparency) {
	case transparency_blend: info.blend_state = skr_blend_alpha;    break;
	case transparency_add:   info.blend_state = skr_blend_additive; break;
	default:                 info.blend_state = skr_blend_off;      break;
	}

	skr_spec_constant_t specs[SKR_MAX_SPEC_CONSTANTS];
	info.spec_constants = specs;
	for (uint32_t i = 0; i < meta->spec_constant_count && i < SKR_MAX_SPEC_CONSTANTS; i++) {
		specs[i].name  = meta->spec_constants[i].name;
		specs[i].value = spec_constant_value(&meta->spec_constants[i], header->spec[i]);
		info.spec_constant_count += 1;
	}

	if (skr_material_create(info, out_gpu) != skr_err_success) {
		log_err("Failed to create GPU material");
		return false;
	}
	gpu_material_apply(out_gpu, key, nullptr);
	return true;
}

///////////////////////////////////////////

bool32_t material_create_private(material_t material, skr_material_t *out_gpu) {
	size_t   size = shader_key_size(&material->shader->gpu_shader.meta);
	uint8_t *key  = (uint8_t*)sk_malloc(size);
	material_pack_key(material, nullptr, key, size);
	bool32_t result = gpu_material_create(key, out_gpu);
	sk_free(key);
	return result;
}

///////////////////////////////////////////
// Cache                                 //
///////////////////////////////////////////

static material_gpu_t** cache_bucket(uint64_t hash) {
	return &local.buckets[hash & (uint64_t)(local.bucket_count - 1)];
}

///////////////////////////////////////////

static void cache_link(material_gpu_t *entry) {
	material_gpu_t **bucket = cache_bucket(entry->hash);
	entry->next = *bucket;
	*bucket     = entry;
}

///////////////////////////////////////////

static void cache_unlink(material_gpu_t *entry) {
	material_gpu_t **at = cache_bucket(entry->hash);
	while (*at != entry) at = &(*at)->next;
	*at = entry->next;
}

///////////////////////////////////////////

static void cache_grow() {
	material_gpu_t **old_buckets = local.buckets;
	int32_t          old_count   = local.bucket_count;

	local.bucket_count = old_count == 0 ? 64 : old_count * 2;
	local.buckets      = sk_malloc_t(material_gpu_t*, local.bucket_count);
	memset(local.buckets, 0, sizeof(material_gpu_t*) * local.bucket_count);

	for (int32_t i = 0; i < old_count; i++) {
		material_gpu_t *entry = old_buckets[i];
		while (entry != nullptr) {
			material_gpu_t *next = entry->next;
			cache_link(entry);
			entry = next;
		}
	}
	sk_free(old_buckets);
}

///////////////////////////////////////////

static material_gpu_t* cache_find(uint64_t hash, const uint8_t *key, size_t key_size) {
	if (local.bucket_count == 0) return nullptr;
	for (material_gpu_t *entry = *cache_bucket(hash); entry != nullptr; entry = entry->next)
		if (entry->hash == hash && entry->key_size == key_size && memcmp(entry->key, key, key_size) == 0) return entry;
	return nullptr;
}

///////////////////////////////////////////

static material_gpu_t* cache_add(uint64_t hash, const uint8_t *key, size_t key_size) {
	if (local.count >= local.bucket_count) cache_grow();

	material_gpu_t *result = sk_malloc_t(material_gpu_t, 1);
	*result = {};
	result->refs     = 1;
	result->hash     = hash;
	result->key_size = key_size;
	result->key      = (uint8_t*)sk_malloc(key_size);
	memcpy(result->key, key, key_size);
	result->valid    = gpu_material_create(key, &result->gpu);
	shader_addref(((const material_key_t*)key)->shader);

	cache_link(result);
	local.count += 1;
	return result;
}

///////////////////////////////////////////

static void cache_free(material_gpu_t *entry) {
	if (entry->valid) skr_material_destroy(&entry->gpu);
	sk_free(entry->key);
	sk_free(entry);
}

///////////////////////////////////////////

static void cache_remove_idle(int32_t idle_idx) {
	material_gpu_t *entry = local.idle[idle_idx];
	local.idle.remove(idle_idx);
	local.count -= 1;
	cache_unlink(entry);
	cache_free  (entry);
}

///////////////////////////////////////////

static void cache_addref(material_gpu_t *entry) {
	entry->refs += 1;
	if (entry->refs > 1) return;
	local.idle.remove(local.idle.index_of(entry));
	shader_addref(((material_key_t*)entry->key)->shader);
}

///////////////////////////////////////////

static void cache_release(material_gpu_t *entry) {
	// Shutdown frees the cache before the Materials that point into it
	if (local.count == 0) return;

	entry->refs -= 1;
	if (entry->refs > 0) return;

	shader_release(((material_key_t*)entry->key)->shader);
	local.idle.add(entry);
	if (local.idle.count > material_cache_max_idle) cache_remove_idle(0);
}

///////////////////////////////////////////

static void cache_update(material_gpu_t *entry, uint64_t hash, const uint8_t *key) {
	cache_unlink(entry);
	gpu_material_apply(&entry->gpu, key, entry->key);
	memcpy(entry->key, key, entry->key_size);
	entry->hash = hash;
	cache_link(entry);
}

///////////////////////////////////////////

static bool cache_same_pipeline(const material_gpu_t *entry, const uint8_t *key) {
	return entry->valid && memcmp(entry->key, key, material_key_pipeline_size) == 0;
}

///////////////////////////////////////////

// Swaps opt_current's reference for one to an entry matching the key
static material_gpu_t* cache_swap(material_gpu_t *opt_current, const uint8_t *key, size_t key_size) {
	uint64_t        hash   = hash_key  (key, key_size);
	material_gpu_t *result = cache_find(hash, key, key_size);
	if (result != nullptr && result == opt_current) return result;

	// The only user can change it in place, like for an animated color
	if (result == nullptr && opt_current != nullptr && opt_current->refs == 1 && cache_same_pipeline(opt_current, key)) {
		cache_update(opt_current, hash, key);
		return opt_current;
	}

	for (int32_t i = 0; result == nullptr && i < local.idle.count; i++) {
		if (!cache_same_pipeline(local.idle[i], key)) continue;
		result = local.idle[i];
		cache_update(result, hash, key);
	}

	if (result != nullptr) cache_addref(result);
	else                   result = cache_add(hash, key, key_size);
	if (opt_current != nullptr) cache_release(opt_current);
	return result;
}

///////////////////////////////////////////

void material_result_release(material_result_t *result) {
	if (result->gpu != nullptr) cache_release(result->gpu);
	*result = {};
}

///////////////////////////////////////////

// Entries in use hold a shader ref, so only idle ones can have a dying shader
void material_cache_drop_shader(shader_t shader) {
	for (int32_t i = local.idle.count - 1; i >= 0; i--)
		if (((material_key_t*)local.idle[i]->key)->shader == shader) cache_remove_idle(i);
}

///////////////////////////////////////////

void material_cache_shutdown() {
	for (int32_t i = 0; i < local.bucket_count; i++) {
		material_gpu_t *entry = local.buckets[i];
		while (entry != nullptr) {
			material_gpu_t *next = entry->next;
			cache_free(entry);
			entry = next;
		}
	}
	sk_free(local.buckets);
	local.idle   .free();
	local.scratch.free();
	local = {};
}

///////////////////////////////////////////

int32_t material_cache_count() {
	return local.count - local.idle.count;
}

///////////////////////////////////////////
// Resolving                             //
///////////////////////////////////////////

// Finds the result and Material to draw for a variant, false if there's none
static bool material_pick_variant(material_t material, int32_t variant, material_t *out_material, material_result_t **out_result) {
	if (variant == 0) {
		*out_material = material;
		*out_result   = &material->result;
		return true;
	}
	if (variant < 0 || variant > MATERIAL_VARIANT_MAX) return false;

	material_variant_t *slot = &material->variants[variant - 1];
	*out_material =  slot->material;
	*out_result   = &slot->result;
	return slot->material != nullptr;
}

///////////////////////////////////////////

skr_material_t* material_resolve(material_t material, int32_t variant) {
	material_t         draw;
	material_result_t *result;
	if (!material_pick_variant(material, variant, &draw, &result)) return nullptr;

	// Read before the state they cover, so a change during this gets caught by
	// the next one. Versions only go up, so a sum can't hide a change.
	int32_t  tex_count = atomic_load_i32_acq(&tex_change_count);
	uint32_t version   = (uint32_t)atomic_load_i32_acq(&material->version) + (uint32_t)atomic_load_i32_acq(&draw->version);
	bool     current   = result->gpu != nullptr && result->version == version;
	if (current && result->tex_count == tex_count)
		return result->gpu->valid ? &result->gpu->gpu : nullptr;

	uint64_t tex_state = material_tex_state(material, 0);
	if (draw != material) tex_state = material_tex_state(draw, tex_state);

	if (!current || result->tex_state != tex_state) {
		size_t size = shader_key_size(&draw->shader->gpu_shader.meta);
		if (local.scratch.capacity < (int32_t)size) local.scratch.resize((int32_t)size);
		material_pack_key(draw, draw == material ? nullptr : material, local.scratch.data, size);

		result->gpu       = cache_swap(result->gpu, local.scratch.data, size);
		result->version   = version;
		result->tex_state = tex_state;
	}
	result->tex_count = tex_count;
	return result->gpu->valid ? &result->gpu->gpu : nullptr;
}

///////////////////////////////////////////

skr_material_t* material_resolved(material_t material, int32_t variant) {
	material_t         draw;
	material_result_t *result;
	if (!material_pick_variant(material, variant, &draw, &result)) return nullptr;
	return result->gpu != nullptr && result->gpu->valid ? &result->gpu->gpu : nullptr;
}

} // namespace sk
