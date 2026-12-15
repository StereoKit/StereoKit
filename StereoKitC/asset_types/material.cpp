#include "material.h"
#include "shader.h"
#include "texture.h"
#include "compute_buffer.h"
#include "../libraries/stref.h"
#include "../libraries/array.h"
#include "../libraries/atomic_util.h"
#include "../sk_memory.h"
#include "../systems/defaults.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

namespace sk {


///////////////////////////////////////////

skr_material_info_t material_build_info(material_t material) {
	skr_material_info_t info = {};
	info.shader = &material->shader->gpu_shader;

	// Read pipeline state directly from gpu_mat.key (single source of truth)
	info.cull        = material->gpu_mat.key.cull;
	info.depth_test  = material->gpu_mat.key.depth_test;
	info.write_mask  = material->gpu_mat.key.write_mask;
	info.depth_clamp = material->gpu_mat.key.depth_clamp;
	info.wireframe   = material->gpu_mat.key.wireframe;

	// alpha_mode is cached since it's a higher-level abstraction
	switch (material->alpha_mode) {
	case transparency_none:  info.blend_state = skr_blend_off;      break;
	case transparency_blend: info.blend_state = skr_blend_alpha;    break;
	case transparency_add:   info.blend_state = skr_blend_additive; break;
	default:                 info.blend_state = skr_blend_off;      break;
	}

	info.alpha_to_coverage = material->alpha_mode == transparency_msaa;
	info.queue_offset      = material->gpu_mat.queue_offset;

	// Spec constant overrides survive every pipeline rebuild by being re-fed
	// here; sk_renderer resolves them into gpu_mat.key.spec_constant_values.
	info.spec_constants      = material->spec_overrides;
	info.spec_constant_count = material->spec_override_count;
	return info;
}

///////////////////////////////////////////

void material_recreate_gpu(material_t material) {
	skr_material_info_t info = material_build_info(material);
	skr_material_set_pipeline(&material->gpu_mat, info);
}

///////////////////////////////////////////
// Spec constant routing. A scalar setter whose name matches a shader's
// [[vk::constant_id]] constant persists a name-keyed override and rebuilds the
// pipeline, instead of writing a cbuffer uniform.

// Convert a value to the constant's declared 32-bit bit pattern, mirroring
// sk_renderer's _skr_shader_resolve_spec_constants (bools resolve as int).
static uint32_t spec_constant_to_bits(const sksc_shader_spec_constant_t *sc, double value) {
	uint32_t bits = 0;
	switch (sc->type) {
	case sksc_shader_var_uint:  { uint32_t v = (uint32_t)value; memcpy(&bits, &v, sizeof(v)); } break;
	case sksc_shader_var_float: { float    v = (float   )value; memcpy(&bits, &v, sizeof(v)); } break;
	default:                    { int32_t  v = (int32_t )value; memcpy(&bits, &v, sizeof(v)); } break;
	}
	return bits;
}

// Reinterpret a resolved bit pattern as a double, per the constant's type.
static double spec_constant_from_bits(const sksc_shader_spec_constant_t *sc, uint32_t bits) {
	switch (sc->type) {
	case sksc_shader_var_uint:  { uint32_t v; memcpy(&v, &bits, sizeof(v)); return (double)v; }
	case sksc_shader_var_float: { float    v; memcpy(&v, &bits, sizeof(v)); return (double)v; }
	default:                    { int32_t  v; memcpy(&v, &bits, sizeof(v)); return (double)v; }
	}
}

// Meta index of a spec constant matching `name`, or -1. Capped to the
// resolvable range, which bounds gpu_mat.key.spec_constant_values.
static int32_t material_find_spec_constant(material_t material, const char *name) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	if (meta->spec_constant_count == 0) return -1;
	uint32_t count = meta->spec_constant_count < SKR_MAX_SPEC_CONSTANTS ? meta->spec_constant_count : SKR_MAX_SPEC_CONSTANTS;
	uint64_t hash  = skr_hash(name);
	for (uint32_t i = 0; i < count; i++)
		if (meta->spec_constants[i].name_hash == hash) return (int32_t)i;
	return -1;
}

// Persist a name-keyed override (append or update). The stored name points into
// the shader meta, which outlives the override store.
static void material_store_spec_override(material_t material, int32_t meta_idx, double value) {
	const sksc_shader_spec_constant_t *sc = &material->shader->gpu_shader.meta.spec_constants[meta_idx];
	for (int32_t i = 0; i < material->spec_override_count; i++) {
		if (material->spec_overrides[i].name == sc->name) {
			material->spec_overrides[i].value = value;
			return;
		}
	}
	material->spec_overrides[material->spec_override_count].name  = sc->name;
	material->spec_overrides[material->spec_override_count].value = value;
	material->spec_override_count++;
}

// Rebuild the pipeline only when the resolved value actually changes, so
// steady-state re-sets are free.
static void material_set_spec_constant(material_t material, int32_t meta_idx, double value) {
	const sksc_shader_spec_constant_t *sc = &material->shader->gpu_shader.meta.spec_constants[meta_idx];
	if (material->gpu_mat.key.spec_constant_values[meta_idx] == spec_constant_to_bits(sc, value))
		return;
	material_store_spec_override(material, meta_idx, value);
	material_recreate_gpu       (material);
}

// Effective (override or default) value of a spec constant, as a double.
static double material_get_spec_constant(material_t material, int32_t meta_idx) {
	const sksc_shader_spec_constant_t *sc = &material->shader->gpu_shader.meta.spec_constants[meta_idx];
	return spec_constant_from_bits(sc, material->gpu_mat.key.spec_constant_values[meta_idx]);
}

///////////////////////////////////////////

material_t material_find(const char *id) {
	material_t result = (material_t)assets_find(id, asset_type_material);
	if (result != nullptr) {
		material_addref(result);
		return result;
	}
	return result;
}

///////////////////////////////////////////

void material_set_id(material_t material, const char *id) {
	assets_set_id(&material->header, id);
}

///////////////////////////////////////////

const char* material_get_id(const material_t material) {
	return material->header.id_text;
}

///////////////////////////////////////////

inline size_t material_param_size(material_param_ type) {
	switch (type) {
	case material_param_float:    return sizeof(float);
	case material_param_color128: return sizeof(color128);
	case material_param_vector4:  return sizeof(vec4);
	case material_param_vector3:  return sizeof(vec3);
	case material_param_vector2:  return sizeof(vec2);
	case material_param_matrix:   return sizeof(matrix);
	case material_param_texture:  return sizeof(tex_t);
	default: log_err("Bad material param type"); return 0;
	}
}

///////////////////////////////////////////

void material_alloc_resources(material_t material) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	int32_t count = (int32_t)meta->resource_count;
	material->resource_count = count;

	if (count > 0) {
		size_t size = count * (sizeof(*material->textures) + sizeof(*material->texture_meta_hashes) + sizeof(*material->buffers));
		material->textures            = (tex_t*)           sk_malloc(size);
		material->texture_meta_hashes = (uint64_t*)        (material->textures + count);
		material->buffers             = (compute_buffer_t*)(material->texture_meta_hashes + count);
		memset(material->textures, 0, size);
	} else {
		material->textures            = nullptr;
		material->texture_meta_hashes = nullptr;
		material->buffers             = nullptr;
	}
}

///////////////////////////////////////////

// Returns a default texture for a shader resource value string. Does NOT
// add a reference - caller must addref if storing.
static tex_t _material_default_tex_for(const char *value) {
	if      (string_eq(value, "white"  )) return sk_default_tex;
	else if (string_eq(value, "black"  )) return sk_default_tex_black;
	else if (string_eq(value, "gray"   )) return sk_default_tex_gray;
	else if (string_eq(value, "flat"   )) return sk_default_tex_flat;
	else if (string_eq(value, "rough"  )) return sk_default_tex_rough;
	else if (string_eq(value, "cubemap")) return sk_default_cubemap;
	else                                  return sk_default_tex;
}

///////////////////////////////////////////

tex_t material_get_default_tex(material_t material, const char *name) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	id_hash_t id = hash_string(name);

	for (uint32_t i = 0; i < meta->resource_count; i++) {
		if (meta->resources[i].name_hash == id) {
			tex_t result = _material_default_tex_for(meta->resources[i].value);
			if (result) tex_addref(result);
			return result;
		}
	}
	return nullptr;
}

///////////////////////////////////////////

// Slots at their default are left to sk_renderer, so named globals can fill
// them. It has no cubemap default though, so StereoKit binds its own there.
static skr_tex_t* _material_default_gpu_tex(const sksc_shader_resource_t *resource) {
	return string_eq(resource->value, "cubemap") ? &sk_default_cubemap->gpu_tex : nullptr;
}

///////////////////////////////////////////

static void material_bind_tex(material_t material, int32_t idx) {
	const sksc_shader_resource_t *resource = &material->shader->gpu_shader.meta.resources[idx];
	tex_t      tex = material->textures[idx];
	skr_tex_t* gpu = tex == nullptr ? _material_default_gpu_tex(resource)
		: tex->fallback != nullptr  ? &tex->fallback->gpu_tex
		:                             &tex->gpu_tex;
	skr_material_set_tex(&material->gpu_mat, resource->name, gpu);
}

///////////////////////////////////////////

// For a freshly created gpu_mat, which starts at sk_renderer's defaults
static void material_bind_defaults(material_t material) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	for (uint32_t i = 0; i < meta->resource_count; i++) {
		skr_tex_t* gpu = _material_default_gpu_tex(&meta->resources[i]);
		if (gpu != nullptr) skr_material_set_tex(&material->gpu_mat, meta->resources[i].name, gpu);
	}
}

///////////////////////////////////////////

// nullptr for slots at their default, since a global may be what draws there
static tex_t material_get_tex_at(material_t material, int32_t idx) {
	tex_t result = material->textures[idx];
	if (result) tex_addref(result);
	return result;
}

///////////////////////////////////////////

material_t material_create(shader_t shader) {
	shader_t material_shader = shader;
	if (material_shader == nullptr) {
		log_warn("material_create was provided a null shader, defaulting to an unlit shader.");
		material_shader = shader_find(default_id_shader_unlit);
	}
	material_t result = (material_t)assets_allocate(asset_type_material);
	shader_addref(material_shader);
	result->alpha_mode = transparency_none;
	result->shader     = material_shader;

	// Post-process shaders run on depth-less fullscreen subpasses, so default
	// them to no depth test or depth write.
	const sksc_pass_inputs_t& pass_in   = material_shader->gpu_shader.pass_inputs;
	bool                      is_postfx = material_shader->gpu_shader.meta.vertex_input_count == 0 &&
	                                      (pass_in.input_color || pass_in.tile_color);

	// Create the sk_renderer material with defaults
	skr_material_info_t info = {};
	info.shader      = &material_shader->gpu_shader;
	info.cull        = skr_cull_back;
	info.depth_test  = is_postfx ? skr_compare_always : skr_compare_less;
	info.write_mask  = is_postfx ? skr_write_rgba     : skr_write_default;
	info.depth_clamp = false;             // Default: clip, don't clamp
	if (skr_material_create(info, &result->gpu_mat) != skr_err_success) {
		log_err("Failed to create GPU material");
	}

	material_alloc_resources(result);
	material_bind_defaults  (result);

	if (shader == nullptr) {
		shader_release(material_shader);
	}

	return result;
}

///////////////////////////////////////////

material_t material_copy(material_t material) {
	if (material == nullptr) return nullptr;

	// Get the material info from source first
	skr_material_info_t info = material_build_info(material);

	// Allocate new material and create the gpu_mat from source state
	material_t result = (material_t)assets_allocate(asset_type_material);
	if (skr_material_create(info, &result->gpu_mat) != skr_err_success) {
		log_err("Failed to create GPU material during copy");
	}

	// Copy cached state (cull/depth_test/depth_write/depth_clamp are in gpu_mat.key now)
	result->alpha_mode = material->alpha_mode;
	result->chain      = material->chain;
	memcpy(result->variants, material->variants, sizeof(result->variants));

	// Add references to shared assets
	shader_addref(material->shader);
	result->shader = material->shader;

	// Carry spec overrides so future pipeline rebuilds keep them; names point
	// into the shared shader meta and stay valid.
	memcpy(result->spec_overrides, material->spec_overrides, sizeof(result->spec_overrides));
	result->spec_override_count = material->spec_override_count;

	if (result->chain != nullptr) material_addref(result->chain);
	for (int32_t i = 0; i < (int32_t)_countof(result->variants); i++) {
		if (result->variants[i] != nullptr)
			material_addref(result->variants[i]);
	}

	// Allocate texture array for result
	material_alloc_resources(result);
	material_bind_defaults  (result);

	// Copy parameter values from source material
	const sksc_shader_meta_t   *meta      = &material->shader->gpu_shader.meta;
	const sksc_shader_buffer_t *buff_info = meta->global_buffer_id != -1
		? &meta->buffers[meta->global_buffer_id]
		: nullptr;
	if (buff_info && buff_info->size > 0) {
		// Get param values from source and set on dest
		for (uint32_t i = 0; i < buff_info->var_count; i++) {
			const sksc_shader_var_t *var = &buff_info->vars[i];
			void *tmp = sk_malloc(var->size);
			skr_material_get_param(&material->gpu_mat, var->name, (sksc_shader_var_)var->type, (uint32_t)var->type_count, tmp);
			skr_material_set_param(&result  ->gpu_mat, var->name, (sksc_shader_var_)var->type, (uint32_t)var->type_count, tmp);
			sk_free(tmp);
		}
	}

	// Copy texture bindings from source material
	for (int32_t i = 0; i < material->resource_count; i++) {
		if (material->textures[i] == nullptr) continue;
		tex_addref(material->textures[i]);
		result->textures[i] = material->textures[i];
		material_bind_tex(result, i);
	}

	return result;
}

///////////////////////////////////////////

material_t material_copy_id(const char *id) {
	material_t src    = material_find(id);
	material_t result = material_copy(src);
	material_release(src);
	return result;
}

///////////////////////////////////////////

void material_addref(material_t material) {
	assets_addref(&material->header);
}

///////////////////////////////////////////

void material_release(material_t material) {
	if (material == nullptr)
		return;
	assets_releaseref(&material->header);
}

///////////////////////////////////////////

void material_destroy(material_t material) {
	for (size_t i = 0; i < _countof(material->variants); i++) {
		if (material->variants[i])
			material_release(material->variants[i]);
	}
	if (material->chain) material_release(material->chain);

	// Release all resource references
	for (int32_t i = 0; i < material->resource_count; i++) {
		if (material->textures[i] != nullptr) tex_release           (material->textures[i]);
		if (material->buffers [i] != nullptr) compute_buffer_release(material->buffers [i]);
	}
	sk_free(material->textures);

	skr_material_destroy(&material->gpu_mat);

	// SKR refs the shader meta, so we want to make sure the shader is
	// released _after_ skr's material is completely finished with it.
	shader_release(material->shader);
	*material = {};
}

///////////////////////////////////////////

void material_set_shader(material_t material, shader_t shader) {
	// We can't really go without a shader, so unlit is our default fallback.
	if (shader == nullptr)
		shader = sk_default_shader_unlit;

	if (shader == material->shader)
		return;

	// Update references
	shader_addref(shader);
	shader_t old_shader = material->shader;

	// Copy param values from old shader to temp storage
	const sksc_shader_meta_t*   old_meta = old_shader                                   ? &old_shader->gpu_shader.meta                   : nullptr;
	const sksc_shader_buffer_t* old_buff = old_meta && old_meta->global_buffer_id != -1 ? &old_meta->buffers[old_meta->global_buffer_id] : nullptr;

	// Store old param values temporarily
	struct param_copy_t { char name[64]; void *data; uint32_t size; sksc_shader_var_ type; uint32_t count; };
	param_copy_t *old_params      = nullptr;
	int32_t       old_param_count = 0;
	if (old_buff && old_buff->var_count > 0) {
		old_params      = sk_malloc_t(param_copy_t, old_buff->var_count);
		old_param_count = old_buff->var_count;

		for (uint32_t i = 0; i < old_buff->var_count; i++) {
			const sksc_shader_var_t *var = &old_buff->vars[i];
			strncpy(old_params[i].name, var->name, sizeof(old_params[i].name) - 1);
			old_params[i].name[sizeof(old_params[i].name) - 1] = '\0';
			old_params[i].size  = var->size;
			old_params[i].type  = (sksc_shader_var_)var->type;
			old_params[i].count = var->type_count;
			old_params[i].data  = sk_malloc(var->size);
			skr_material_get_param(&material->gpu_mat, var->name, (sksc_shader_var_)var->type, var->type_count, old_params[i].data);
		}
	}

	// Store old textures with their name hashes (keep refs for now)
	struct tex_copy_t { id_hash_t name_hash; tex_t tex; };
	tex_copy_t *old_textures  = nullptr;
	int32_t     old_tex_count = material->resource_count;
	if (old_meta && old_tex_count > 0) {
		old_textures = sk_malloc_t(tex_copy_t, old_tex_count);
		for (int32_t i = 0; i < old_tex_count; i++) {
			old_textures[i].name_hash = old_meta->resources[i].name_hash;
			old_textures[i].tex       = material->textures[i]; // Transfer ref ownership
		}
	}

	// Release buffer refs (texture refs transferred to old_textures above)
	for (int32_t i = 0; i < material->resource_count; i++) {
		if (material->buffers[i] != nullptr)
			compute_buffer_release(material->buffers[i]);
	}
	sk_free(material->textures);
	material->textures            = nullptr;
	material->texture_meta_hashes = nullptr;
	material->buffers             = nullptr;
	material->resource_count      = 0;

	// Update shader and fully recreate the gpu material — unlike
	// material_recreate_gpu (pipeline-only), changing shaders requires
	// reallocating the param buffer and bind pool.
	material->shader = shader;

	// Prune spec overrides to constants present in the new shader, re-pointing
	// their names into the new meta (the old meta is about to be released).
	{
		const sksc_shader_meta_t *new_meta   = &shader->gpu_shader.meta;
		uint32_t                  new_count  = new_meta->spec_constant_count < SKR_MAX_SPEC_CONSTANTS ? new_meta->spec_constant_count : SKR_MAX_SPEC_CONSTANTS;
		skr_spec_constant_t       kept[SKR_MAX_SPEC_CONSTANTS];
		int32_t                   kept_count = 0;
		for (int32_t i = 0; i < material->spec_override_count; i++) {
			uint64_t hash = skr_hash(material->spec_overrides[i].name);
			for (uint32_t j = 0; j < new_count; j++) {
				if (new_meta->spec_constants[j].name_hash == hash) {
					kept[kept_count].name  = new_meta->spec_constants[j].name;
					kept[kept_count].value = material->spec_overrides[i].value;
					kept_count++;
					break;
				}
			}
		}
		memcpy(material->spec_overrides, kept, sizeof(kept));
		material->spec_override_count = kept_count;
	}

	skr_material_destroy(&material->gpu_mat);
	skr_material_info_t info = material_build_info(material);
	skr_material_create(info, &material->gpu_mat);

	// Allocate new texture array and set defaults
	material_alloc_resources(material);
	material_bind_defaults  (material);

	// Re-bind matching textures from old shader
	if (old_textures) {
		for (int32_t i = 0; i < old_tex_count; i++) {
			if (old_textures[i].tex != nullptr) {
				// Try to find matching texture slot in new shader by name hash
				material_set_texture_id(material, old_textures[i].name_hash, old_textures[i].tex);
				tex_release(old_textures[i].tex);
			}
		}
		sk_free(old_textures);
	}

	// Copy matching params to new shader
	if (old_params) {
		for (int32_t i = 0; i < old_param_count; i++) {
			// Only set the param if it exists in the new shader
			if (sksc_shader_meta_get_var_index(&material->shader->gpu_shader.meta, old_params[i].name) != -1) {
				skr_material_set_param(&material->gpu_mat, old_params[i].name, old_params[i].type, old_params[i].count, old_params[i].data);
			}
			sk_free(old_params[i].data);
		}
		sk_free(old_params);
	}

	// Release old shader
	if (old_shader != nullptr)
		shader_release(old_shader);
}

///////////////////////////////////////////

shader_t material_get_shader(material_t material) {
	shader_addref(material->shader);
	return material->shader;
}

///////////////////////////////////////////

void material_set_transparency(material_t material, transparency_ mode) {
	if (material->alpha_mode == mode) return;
	material->alpha_mode = mode;
	material_recreate_gpu(material);
}

///////////////////////////////////////////

void material_set_cull(material_t material, cull_ mode) {
	skr_cull_ skr_mode;
	switch (mode) {
	case cull_back:  skr_mode = skr_cull_back;  break;
	case cull_front: skr_mode = skr_cull_front; break;
	case cull_none:  skr_mode = skr_cull_none;  break;
	default:         skr_mode = skr_cull_back;  break;
	}
	if (material->gpu_mat.key.cull == skr_mode) return;
	material->gpu_mat.key.cull = skr_mode;
	material_recreate_gpu(material);
}

///////////////////////////////////////////

void material_set_wireframe(material_t material, bool32_t wireframe) {
	if (material->gpu_mat.key.wireframe == (bool)wireframe) return;
	material->gpu_mat.key.wireframe = wireframe;
	material_recreate_gpu(material);
}

///////////////////////////////////////////

void material_set_depth_test(material_t material, depth_test_ depth_test_mode) {
	skr_compare_ skr_mode;
	switch (depth_test_mode) {
	case depth_test_less:          skr_mode = skr_compare_less;          break;
	case depth_test_less_or_eq:    skr_mode = skr_compare_less_or_eq;    break;
	case depth_test_greater:       skr_mode = skr_compare_greater;       break;
	case depth_test_greater_or_eq: skr_mode = skr_compare_greater_or_eq; break;
	case depth_test_equal:         skr_mode = skr_compare_equal;         break;
	case depth_test_not_equal:     skr_mode = skr_compare_not_equal;     break;
	case depth_test_always:        skr_mode = skr_compare_always;        break;
	case depth_test_never:         skr_mode = skr_compare_never;         break;
	default:                       skr_mode = skr_compare_less;          break;
	}
	if (material->gpu_mat.key.depth_test == skr_mode) return;
	material->gpu_mat.key.depth_test = skr_mode;
	material_recreate_gpu(material);
}

///////////////////////////////////////////

void material_set_depth_write(material_t material, bool32_t write_enabled) {
	bool current = (material->gpu_mat.key.write_mask & skr_write_depth) != 0;
	if (current == (bool)write_enabled) return;
	if (write_enabled) {
		material->gpu_mat.key.write_mask = (skr_write_)(material->gpu_mat.key.write_mask | skr_write_depth);
	} else {
		material->gpu_mat.key.write_mask = (skr_write_)(material->gpu_mat.key.write_mask & ~skr_write_depth);
	}
	material_recreate_gpu(material);
}

///////////////////////////////////////////

void material_set_depth_clamp(material_t material, bool32_t clamp_enabled) {
	if (material->gpu_mat.key.depth_clamp == (bool)clamp_enabled) return;
	material->gpu_mat.key.depth_clamp = clamp_enabled;
	material_recreate_gpu(material);
}

///////////////////////////////////////////

void material_set_queue_offset(material_t material, int32_t offset) {
	// sk_renderer stores this as an int8_t, clamp so big values don't wrap
	material->gpu_mat.queue_offset = (int8_t)(offset < -128 ? -128 : (offset > 127 ? 127 : offset));
}

///////////////////////////////////////////

void material_set_chain(material_t material, material_t chain_material) {
	if (material == chain_material) {
		log_warn("Chain material can't be recursive!");
		return;
	}

	if (chain_material ) material_addref (chain_material);
	if (material->chain) material_release(material->chain);
	material->chain = chain_material;
}

///////////////////////////////////////////

void material_set_variant(material_t material, int32_t variant_idx, material_t variant_material) {
	if (variant_idx < 1) {
		log_err("Variant index must be 1 or greater!");
		return;
	} else if (variant_idx > _countof(material->variants)) {
		log_errf("Variant index must be less than %d!", _countof(material->variants)+1);
		return;
	}

	int idx = variant_idx - 1;
	if (variant_material       ) material_addref (variant_material);
	if (material->variants[idx]) material_release(material->variants[idx]);
	material->variants[idx] = variant_material;
}

///////////////////////////////////////////

transparency_ material_get_transparency(material_t material) { 
	return material->alpha_mode;
}

///////////////////////////////////////////

cull_ material_get_cull(material_t material) {
	switch (material->gpu_mat.key.cull) {
	case skr_cull_back:  return cull_back;
	case skr_cull_front: return cull_front;
	case skr_cull_none:  return cull_none;
	default:             return cull_back;
	}
}

///////////////////////////////////////////

bool32_t material_get_wireframe(material_t material) {
	return material->gpu_mat.key.wireframe;
}

///////////////////////////////////////////

depth_test_ material_get_depth_test(material_t material) {
	switch (material->gpu_mat.key.depth_test) {
	case skr_compare_less:          return depth_test_less;
	case skr_compare_less_or_eq:    return depth_test_less_or_eq;
	case skr_compare_greater:       return depth_test_greater;
	case skr_compare_greater_or_eq: return depth_test_greater_or_eq;
	case skr_compare_equal:         return depth_test_equal;
	case skr_compare_not_equal:     return depth_test_not_equal;
	case skr_compare_always:        return depth_test_always;
	case skr_compare_never:         return depth_test_never;
	default:                        return depth_test_less;
	}
}

///////////////////////////////////////////

bool32_t material_get_depth_write(material_t material) {
	return (material->gpu_mat.key.write_mask & skr_write_depth) != 0;
}

///////////////////////////////////////////

bool32_t material_get_depth_clamp(material_t material) {
	return material->gpu_mat.key.depth_clamp;
}

///////////////////////////////////////////

int32_t material_get_queue_offset(material_t material) {
	return material->gpu_mat.queue_offset;
}

///////////////////////////////////////////

material_t material_get_chain(material_t material) {
	if (material->chain) material_addref(material->chain);
	return material->chain;
}

///////////////////////////////////////////

material_t material_get_variant(material_t material, int32_t variant_idx) {
	if (variant_idx < 1) {
		log_err("Variant index must be 1 or greater!");
		return nullptr;
	} else if (variant_idx > _countof(material->variants)) {
		log_errf("Variant index must be less than %d!", _countof(material->variants)+1);
		return nullptr;
	}
	int idx = variant_idx - 1;
	if (material->variants[idx]) material_addref(material->variants[idx]);
	return material->variants[idx];
}

///////////////////////////////////////////

void material_set_float(material_t material, const char *name, float value) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) { material_set_spec_constant(material, spec_idx, (double)value); return; }
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 1, &value);
}

///////////////////////////////////////////

void material_set_color32(material_t material, const char *name, color32 value) {
	color128 linear = color_to_linear(color32_to_128(value));
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 4, &linear);
}

///////////////////////////////////////////

void material_set_color(material_t material, const char *name, color128 value) {
	color128 linear = color_to_linear(value);
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 4, &linear);
}

///////////////////////////////////////////

void material_set_vector4(material_t material, const char *name, vec4 value) {
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 4, &value);
}

///////////////////////////////////////////

void material_set_vector3(material_t material, const char *name, vec3 value) {
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 3, &value);
}

///////////////////////////////////////////

void material_set_vector2(material_t material, const char *name, vec2 value) {
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 2, &value);
}

///////////////////////////////////////////

void material_set_int(material_t material, const char *name, int32_t value) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) { material_set_spec_constant(material, spec_idx, (double)value); return; }
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_int, 1, &value);
}

///////////////////////////////////////////

void material_set_int2(material_t material, const char *name, int32_t value1, int32_t value2) {
	int32_t values[2] = { value1, value2 };
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_int, 2, values);
}

///////////////////////////////////////////

void material_set_int3(material_t material, const char *name, int32_t value1, int32_t value2, int32_t value3) {
	int32_t values[3] = { value1, value2, value3 };
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_int, 3, values);
}

///////////////////////////////////////////

void material_set_int4(material_t material, const char *name, int32_t value1, int32_t value2, int32_t value3, int32_t value4) {
	int32_t values[4] = { value1, value2, value3, value4 };
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_int, 4, values);
}

///////////////////////////////////////////

void material_set_bool(material_t material, const char *name, bool32_t value) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) { material_set_spec_constant(material, spec_idx, value > 0 ? 1.0 : 0.0); return; }
	uint32_t v = value > 0 ? 1 : 0;
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_uint, 1, &v);
}

///////////////////////////////////////////

void material_set_uint(material_t material, const char *name, uint32_t value) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) { material_set_spec_constant(material, spec_idx, (double)value); return; }
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_uint, 1, &value);
}

///////////////////////////////////////////

void material_set_uint2(material_t material, const char *name, uint32_t value1, uint32_t value2) {
	uint32_t values[2] = { value1, value2 };
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_uint, 2, values);
}

///////////////////////////////////////////

void material_set_uint3(material_t material, const char *name, uint32_t value1, uint32_t value2, uint32_t value3) {
	uint32_t values[3] = { value1, value2, value3 };
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_uint, 3, values);
}

///////////////////////////////////////////

void material_set_uint4(material_t material, const char *name, uint32_t value1, uint32_t value2, uint32_t value3, uint32_t value4) {
	uint32_t values[4] = { value1, value2, value3, value4 };
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_uint, 4, values);
}

///////////////////////////////////////////

void material_set_matrix(material_t material, const char *name, matrix value) {
	skr_material_set_param(&material->gpu_mat, name, sksc_shader_var_float, 16, &value);
}

///////////////////////////////////////////

bool32_t material_set_texture_id(material_t material, id_hash_t id, tex_t value) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;

	for (uint32_t i = 0; i < meta->resource_count; i++) {
		if (meta->resources[i].name_hash != id) continue;

		if (material->textures[i] != value) {
			if (value != nullptr) tex_addref(value);
			tex_release(material->textures[i]);
			material->textures[i] = value;
		}
		material_bind_tex(material, i);
		return true;
	}
	return false;
}

///////////////////////////////////////////

bool32_t material_set_texture(material_t material, const char *name, tex_t value) {
	return material_set_texture_id(material, hash_string(name), value);
}

///////////////////////////////////////////

bool32_t material_set_storage(material_t material, const char *name, compute_buffer_t buffer) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	id_hash_t hash = hash_string(name);

	for (uint32_t i = 0; i < meta->resource_count; i++) {
		if (meta->resources[i].name_hash != hash) continue;

		skr_register_ reg = (skr_register_)meta->resources[i].bind.register_type;
		if (reg != skr_register_read_buffer && reg != skr_register_readwrite) {
			log_warnf("'%s' is not a storage buffer.", name);
			return false;
		}

		if (material->buffers[i] != buffer) {
			if (buffer != nullptr) compute_buffer_addref (buffer);
			if (material->buffers[i] != nullptr) compute_buffer_release(material->buffers[i]);
			material->buffers[i] = buffer;
		}
		skr_material_set_buffer(&material->gpu_mat, name, buffer ? &buffer->gpu_buffer : nullptr);
		return true;
	}
	return false;
}

///////////////////////////////////////////

bool32_t material_set_constant(material_t material, const char *name, material_buffer_t buffer) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	id_hash_t hash = hash_string(name);

	for (uint32_t i = 0; i < meta->buffer_count; i++) {
		if (meta->buffers[i].name_hash != hash) continue;

		skr_register_ reg = (skr_register_)meta->buffers[i].bind.register_type;
		if (reg != skr_register_constant) {
			log_warnf("'%s' is not a constant buffer.", name);
			return false;
		}

		skr_material_set_buffer(&material->gpu_mat, name, buffer ? &buffer->buffer : nullptr);
		return true;
	}
	return false;
}

///////////////////////////////////////////

float material_get_float(material_t material, const char* name) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) return (float)material_get_spec_constant(material, spec_idx);
	float result = 0.0f;
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_float, 1, &result);
	return result;
}

///////////////////////////////////////////

vec2 material_get_vector2(material_t material, const char* name) {
	vec2 result = {};
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_float, 2, &result);
	return result;
}

///////////////////////////////////////////

vec3 material_get_vector3(material_t material, const char* name) {
	vec3 result = {};
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_float, 3, &result);
	return result;
}

///////////////////////////////////////////

color128 material_get_color(material_t material, const char* name) {
	color128 result = {1,1,1,1};
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_float, 4, &result);
	return result;
}

///////////////////////////////////////////

vec4 material_get_vector4(material_t material, const char* name) {
	vec4 result = {};
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_float, 4, &result);
	return result;
}

///////////////////////////////////////////

int32_t material_get_int(material_t material, const char* name) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) return (int32_t)material_get_spec_constant(material, spec_idx);
	int32_t result = 0;
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_int, 1, &result);
	return result;
}

///////////////////////////////////////////

bool32_t material_get_bool(material_t material, const char* name) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) return material_get_spec_constant(material, spec_idx) != 0;
	uint32_t result = 0;
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_uint, 1, &result);
	return result != 0;
}

///////////////////////////////////////////

uint32_t material_get_uint(material_t material, const char* name) {
	int32_t spec_idx = material_find_spec_constant(material, name);
	if (spec_idx >= 0) return (uint32_t)material_get_spec_constant(material, spec_idx);
	uint32_t result = 0;
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_uint, 1, &result);
	return result;
}

///////////////////////////////////////////

matrix material_get_matrix(material_t material, const char* name) {
	matrix result = matrix_identity;
	skr_material_get_param(&material->gpu_mat, name, sksc_shader_var_float, 16, &result);
	return result;
}

///////////////////////////////////////////

tex_t material_get_texture(material_t material, const char* name) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
	id_hash_t id = hash_string(name);

	for (uint32_t i = 0; i < meta->resource_count; i++) {
		if (meta->resources[i].name_hash == id)
			return material_get_tex_at(material, i);
	}
	return nullptr;
}

///////////////////////////////////////////

bool32_t material_has_param(material_t material, const char *name, material_param_ type) {
	id_hash_t id = hash_string(name);

	if (type == material_param_texture) {
		for (uint32_t i = 0; i < material->shader->gpu_shader.meta.resource_count; i++) {
			if (material->shader->gpu_shader.meta.resources[i].name_hash == id)
				return true;
		}
	} else {
		if (sksc_shader_meta_get_var_index(&material->shader->gpu_shader.meta, name) != -1)
			return true;
	}
	return false;
}

///////////////////////////////////////////

void material_set_param(material_t material, const char *name, material_param_ type, const void *value) {
	material_set_param_id(material, hash_string(name), type, value);
}

///////////////////////////////////////////

void material_set_param_id(material_t material, id_hash_t id, material_param_ type, const void *value) {
	if (type == material_param_texture) {
		material_set_texture_id(material, id, (tex_t)value);
	} else {
		int32_t i = sksc_shader_meta_get_var_index_h(&material->shader->gpu_shader.meta, id);
		if (i != -1) {
			const sksc_shader_var_t *info = sksc_shader_meta_get_var_info(&material->shader->gpu_shader.meta, i);
			skr_material_set_param(&material->gpu_mat, info->name, (sksc_shader_var_)info->type, info->type_count, value);
		}
	}
}

///////////////////////////////////////////

bool32_t material_get_param(material_t material, const char *name, material_param_ type, void *out_value) {
	return material_get_param_id(material, hash_string(name), type, out_value);
}

///////////////////////////////////////////

bool32_t material_get_param_id(material_t material, id_hash_t id, material_param_ type, void *out_value) {
	if (type == material_param_texture) {
		const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;
		for (uint32_t i = 0; i < meta->resource_count; i++) {
			if (meta->resources[i].name_hash == id) {
				*(tex_t*)out_value = material_get_tex_at(material, i);
				return true;
			}
		}
		*(tex_t*)out_value = nullptr;
		return false;
	} else {
		int32_t i = sksc_shader_meta_get_var_index_h(&material->shader->gpu_shader.meta, id);
		if (i != -1) {
			const sksc_shader_var_t *info = sksc_shader_meta_get_var_info(&material->shader->gpu_shader.meta, i);
			skr_material_get_param(&material->gpu_mat, info->name, (sksc_shader_var_)info->type, info->type_count, out_value);
			return true;
		}
	}
	return false;
}

///////////////////////////////////////////

void material_get_param_info(material_t material, int32_t index, char **out_name, material_param_ *out_type) {
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;

	int32_t buffer_id = meta->global_buffer_id;
	int32_t buffer_ct = buffer_id >= 0
		? meta->buffers[buffer_id].var_count
		: 0;

	if (index < buffer_ct) {
		sksc_shader_var_t *info = &meta->buffers[buffer_id].vars[index];
		if (out_type != nullptr) {
			*out_type = material_param_unknown;
			if (info->type == sksc_shader_var_float) {
				if      (info->type_count == 16) *out_type = material_param_matrix;
				else if (info->type_count == 1 ) *out_type = material_param_float;
				else if (info->type_count == 2 ) *out_type = material_param_vector2;
				else if (info->type_count == 3 ) *out_type = material_param_vector3;
				else if (info->type_count == 4 ) {
					if (string_eq_nocase(info->extra, "color"))
						*out_type = material_param_color128;
					else
						*out_type = material_param_vector4;
				}
			} else if (info->type == sksc_shader_var_int) {
				if      (info->type_count == 1 ) *out_type = material_param_int;
				else if (info->type_count == 2 ) *out_type = material_param_int2;
				else if (info->type_count == 3 ) *out_type = material_param_int3;
				else if (info->type_count == 4 ) *out_type = material_param_int4;
			} else if (info->type == sksc_shader_var_uint) {
				if      (info->type_count == 1 ) *out_type = material_param_uint;
				else if (info->type_count == 2 ) *out_type = material_param_uint2;
				else if (info->type_count == 3 ) *out_type = material_param_uint3;
				else if (info->type_count == 4 ) *out_type = material_param_uint4;
			}
		}
		if (out_name != nullptr) *out_name = info->name;
	} else {
		if (out_type != nullptr) *out_type = material_param_texture;
		if (out_name != nullptr) *out_name = meta->resources[index-buffer_ct].name;
	}
}

///////////////////////////////////////////

int material_get_param_count(material_t material) {
	int32_t buffer_id = material->shader->gpu_shader.meta.global_buffer_id;
	if (buffer_id == -1)
		return material->shader->gpu_shader.meta.resource_count;

	return
		material->shader->gpu_shader.meta.buffers[buffer_id].var_count +
		material->shader->gpu_shader.meta.resource_count;
}

///////////////////////////////////////////

material_buffer_t material_buffer_create(int32_t size) {
	skr_buffer_t buffer = {};
	void*        data   = sk_calloc(size);
	skr_err_     err    = skr_buffer_create(data, (uint32_t)size, 1, skr_buffer_type_constant, skr_use_dynamic, &buffer);
	sk_free(data);
	if (err != skr_err_success) {
		log_err("Failed to create material buffer");
		return nullptr;
	}

	material_buffer_t result = (material_buffer_t)assets_allocate(asset_type_material_buffer);
	result->size   = size;
	result->buffer = buffer;
	return result;
}

///////////////////////////////////////////

void material_buffer_addref(material_buffer_t buffer) {
	assets_addref(&buffer->header);
}

///////////////////////////////////////////

void material_buffer_destroy(material_buffer_t buffer) {
	skr_buffer_destroy(&buffer->buffer);
	*buffer = {};
}

///////////////////////////////////////////

void material_buffer_release(material_buffer_t buffer) {
	if (buffer == nullptr) return;
	assets_releaseref(&buffer->header);
}

///////////////////////////////////////////

void material_buffer_set_data(material_buffer_t buffer, const void *data) {
	skr_buffer_set(&buffer->buffer, data, (uint32_t)buffer->size);
}

///////////////////////////////////////////

void material_check_dirty(material_t material) {
	// Textures that progressively load or swap from fallbacks will change
	// their dimensions. SK provides dimensions via the texname_i variable, so
	// we're making sure that stays in sync here.
	const sksc_shader_meta_t *meta = &material->shader->gpu_shader.meta;

	for (int32_t i = 0; i < material->resource_count; i++) {
		tex_t tex = material->textures[i];
		if (tex == nullptr) continue;

		// Compare cached hash against current texture's hash
		if (material->texture_meta_hashes[i] != tex->meta_hash) {
			material->texture_meta_hashes[i] = tex->meta_hash;
			material_bind_tex(material, i);

			tex_t physical_tex = tex->fallback != nullptr
				? tex->fallback
				: tex;

			// Update the _i info param with texture dimensions. The third
			// component is the highest mip index — read it from the actual
			// GPU texture, not log2(width), so partial mip chains don't lie
			// to the shader.
			id_hash_t tex_info_hash = hash_string_with("_i", meta->resources[i].name_hash);
			vec4      info          = { (float)physical_tex->width, (float)physical_tex->height, physical_tex->gpu_tex.mip_levels > 0 ? (float)(physical_tex->gpu_tex.mip_levels - 1) : 0, 0 };
			material_set_param_id(material, tex_info_hash, material_param_vector4, &info);
		}
	}
}

} // namespace sk