#include "material.h"
#include "shader.h"
#include "texture.h"
#include "compute_buffer.h"
#include "../libraries/stref.h"
#include "../libraries/atomic_util.h"
#include "../sk_memory.h"
#include "../systems/defaults.h"

#include <string.h>

namespace sk {

///////////////////////////////////////////
// Shader declarations                   //
///////////////////////////////////////////

int32_t shader_find_decl(const shader_t shader, material_prop_ kind, id_hash_t name) {
	const sksc_shader_meta_t *meta = &shader->gpu_shader.meta;
	switch (kind) {
	case material_prop_value: return sksc_shader_meta_get_var_index_h(meta, name);
	case material_prop_spec:
		// Only the first few constants are resolvable, extras keep their defaults
		for (uint32_t i = 0; i < meta->spec_constant_count && i < SKR_MAX_SPEC_CONSTANTS; i++)
			if (meta->spec_constants[i].name_hash == name) return (int32_t)i;
		return -1;
	case material_prop_tex:
	case material_prop_storage:
		for (uint32_t i = 0; i < meta->resource_count; i++)
			if (meta->resources[i].name_hash == name && shader_register_is_buffer(meta->resources[i].bind.register_type) == (kind == material_prop_storage))
				return (int32_t)i;
		return -1;
	case material_prop_constant:
		for (uint32_t i = 0; i < meta->buffer_count; i++)
			if (meta->buffers[i].name_hash == name) return (int32_t)i;
		return -1;
	default: return -1;
	}
}

///////////////////////////////////////////

const uint8_t* shader_value_default(const shader_t shader, const sksc_shader_var_t *var) {
	const sksc_shader_meta_t *meta     = &shader->gpu_shader.meta;
	const uint8_t            *defaults = (const uint8_t*)meta->buffers[meta->global_buffer_id].defaults;
	return defaults == nullptr ? nullptr : defaults + var->offset;
}

///////////////////////////////////////////

// Bit pattern of a value as the constant's type, bools are ints
uint32_t spec_constant_bits(const sksc_shader_spec_constant_t *sc, double value) {
	uint32_t bits = 0;
	switch (sc->type) {
	case sksc_shader_var_uint:  { uint32_t v = (uint32_t)value; memcpy(&bits, &v, sizeof(v)); } break;
	case sksc_shader_var_float: { float    v = (float   )value; memcpy(&bits, &v, sizeof(v)); } break;
	default:                    { int32_t  v = (int32_t )value; memcpy(&bits, &v, sizeof(v)); } break;
	}
	return bits;
}

///////////////////////////////////////////

double spec_constant_value(const sksc_shader_spec_constant_t *sc, uint32_t bits) {
	switch (sc->type) {
	case sksc_shader_var_uint:  { uint32_t v; memcpy(&v, &bits, sizeof(v)); return (double)v; }
	case sksc_shader_var_float: { float    v; memcpy(&v, &bits, sizeof(v)); return (double)v; }
	default:                    { int32_t  v; memcpy(&v, &bits, sizeof(v)); return (double)v; }
	}
}

///////////////////////////////////////////

struct material_decl_t {
	shader_t       shader; // null when nothing declares it
	material_prop_ kind;
	int32_t        idx;
};

static bool shader_find_any_decl(shader_t shader, int32_t kinds, id_hash_t name, material_decl_t *out_decl) {
	// Spec constants before values, so they win a shared name
	const material_prop_ order[] = { material_prop_spec, material_prop_value, material_prop_tex, material_prop_storage, material_prop_constant };
	for (int32_t i = 0; i < (int32_t)_countof(order); i++) {
		if ((kinds & order[i]) == 0) continue;
		int32_t idx = shader_find_decl(shader, order[i], name);
		if (idx < 0) continue;
		*out_decl = { shader, order[i], idx };
		return true;
	}
	return false;
}

///////////////////////////////////////////

// Properties are valid if the Material's shader or any variant's declares them
static material_decl_t material_find_decl(const material_t material, int32_t kinds, id_hash_t name) {
	material_decl_t result = {};
	if (shader_find_any_decl(material->shader, kinds, name, &result)) return result;
	for (int32_t i = 0; i < MATERIAL_VARIANT_MAX; i++) {
		const material_t variant = material->variants[i].material;
		if (variant != nullptr && shader_find_any_decl(variant->shader, kinds, name, &result)) return result;
	}
	return result;
}

///////////////////////////////////////////

static const sksc_shader_var_t* decl_var(material_decl_t decl) {
	return sksc_shader_meta_get_var_info(&decl.shader->gpu_shader.meta, decl.idx);
}

///////////////////////////////////////////
// Properties                            //
///////////////////////////////////////////

static material_prop_t* material_skip_unset(material_prop_t *prop) {
	while (prop != nullptr && !atomic_load_i32_acq(&prop->set)) prop = prop->next;
	return prop;
}

///////////////////////////////////////////

material_prop_t* material_first_prop(const material_t material) {
	return material_skip_unset((material_prop_t*)atomic_load_ptr_acq(&material->props));
}

///////////////////////////////////////////

material_prop_t* material_next_prop(const material_prop_t *prop) {
	return material_skip_unset(prop->next);
}

///////////////////////////////////////////

static material_prop_t* material_edit_prop(material_t material, material_prop_ kind, id_hash_t name) {
	material_prop_t *prop = material_first_prop(material);
	while (prop != nullptr && (prop->name != name || prop->kind != kind)) prop = material_next_prop(prop);
	return prop;
}

///////////////////////////////////////////

const material_prop_t* material_find_prop(const material_t material, material_prop_ kind, id_hash_t name) {
	return material_edit_prop(material, kind, name);
}

///////////////////////////////////////////

const uint8_t* material_prop_data(const material_prop_t *prop) {
	return (const uint8_t*)(prop + 1);
}

///////////////////////////////////////////

// Un-set until it's published, so fill the content in first
static material_prop_t* material_prop_alloc(material_t material, material_prop_ kind, id_hash_t name, uint16_t type, uint32_t size) {
	material_prop_t *result = (material_prop_t*)sk_calloc(sizeof(material_prop_t) + size);
	result->name = name;
	result->kind = kind;
	result->type = type;
	result->size = size;
	do    { result->next = (material_prop_t*)atomic_load_ptr_acq(&material->props); }
	while (!atomic_cas_ptr(&material->props, result->next, result));
	return result;
}

///////////////////////////////////////////

// Same as alloc, but reuses a matching un-set property if there is one
static material_prop_t* material_prop_claim(material_t material, material_prop_ kind, id_hash_t name, uint16_t type, uint32_t size) {
	for (material_prop_t *prop = (material_prop_t*)atomic_load_ptr_acq(&material->props); prop != nullptr; prop = prop->next)
		if (!prop->set && prop->name == name && prop->kind == kind && prop->type == type && prop->size == size) return prop;
	return material_prop_alloc(material, kind, name, type, size);
}

///////////////////////////////////////////

static void material_prop_publish(material_prop_t *prop) {
	atomic_store_i32_rel(&prop->set, 1);
}

///////////////////////////////////////////

static void material_prop_unset(material_prop_t *prop) {
	atomic_store_i32_rel(&prop->set, 0);
	if (prop->kind & material_prop_asset) assets_releaseref(prop->asset);
}

///////////////////////////////////////////

// Starts from the declaration's default, then data covers the start of it
static void material_prop_add_value(material_t material, const sksc_shader_var_t *var, const uint8_t *opt_default, const void *data, uint32_t data_size) {
	material_prop_t *prop = material_prop_claim(material, material_prop_value, var->name_hash, var->type, var->size);
	uint8_t         *dest = (uint8_t*)material_prop_data(prop);
	if (opt_default != nullptr) memcpy(dest, opt_default, var->size);
	else                        memset(dest, 0,           var->size);
	memcpy(dest, data, data_size);
	material_prop_publish(prop);
}

///////////////////////////////////////////

static uint32_t shader_var_type_size(uint16_t type) {
	switch (type) {
	case sksc_shader_var_int:
	case sksc_shader_var_uint:
	case sksc_shader_var_float:  return 4;
	case sksc_shader_var_double: return 8;
	case sksc_shader_var_uint8:  return 1;
	default:                     return 0;
	}
}

///////////////////////////////////////////

static uint32_t shader_var_copy_size(const sksc_shader_var_t *var, uint32_t count) {
	uint32_t size = shader_var_type_size(var->type) * count;
	return size < var->size ? size : var->size;
}

///////////////////////////////////////////

// Smaller data sets the start of a larger value, and extra data is cut off
static void material_write_value(material_t material, material_decl_t decl, uint32_t count, const void *data) {
	const sksc_shader_var_t *var  = decl_var(decl);
	uint32_t                 size = shader_var_copy_size(var, count);
	if (size == 0) return;

	material_prop_t *prop = material_edit_prop(material, material_prop_value, var->name_hash);
	if (prop != nullptr && prop->type == var->type && prop->size == var->size) {
		uint8_t *dest = (uint8_t*)material_prop_data(prop);
		if (memcmp(dest, data, size) == 0) return;
		memcpy(dest, data, size);
	} else {
		if (prop != nullptr) material_prop_unset(prop);
		material_prop_add_value(material, var, shader_value_default(decl.shader, var), data, size);
	}
	atomic_increment(&material->version);
}

///////////////////////////////////////////

static void material_write_spec(material_t material, material_decl_t decl, double value) {
	const sksc_shader_spec_constant_t *sc = &decl.shader->gpu_shader.meta.spec_constants[decl.idx];
	value = spec_constant_value(sc, spec_constant_bits(sc, value));

	material_prop_t *prop = material_edit_prop(material, material_prop_spec, sc->name_hash);
	if (prop != nullptr) {
		if (prop->spec == value) return;
		prop->spec = value;
	} else {
		prop = material_prop_claim(material, material_prop_spec, sc->name_hash, 0, 0);
		prop->spec = value;
		material_prop_publish(prop);
	}
	atomic_increment(&material->version);
}

///////////////////////////////////////////

// Holds its own reference, null goes back to the shader default or a global
static void material_write_asset(material_t material, material_prop_ kind, id_hash_t name, asset_header_t *opt_asset) {
	material_prop_t *prop = material_edit_prop(material, kind, name);
	if (opt_asset == nullptr) {
		if (prop == nullptr) return;
		material_prop_unset(prop);
	} else if (prop == nullptr) {
		assets_addref(opt_asset);
		prop = material_prop_claim(material, kind, name, 0, 0);
		atomic_store_ptr(&prop->asset, opt_asset);
		material_prop_publish(prop);
	} else {
		asset_header_t *old = prop->asset;
		if (old == opt_asset) return;
		assets_addref    (opt_asset);
		atomic_store_ptr (&prop->asset, opt_asset);
		assets_releaseref(old);
	}
	atomic_increment(&material->version);
}

///////////////////////////////////////////

static void material_set_value(material_t material, const char *name, sksc_shader_var_ type, uint32_t count, const void *data) {
	material_decl_t decl = material_find_decl(material, material_prop_value, hash_string(name));
	if (decl.shader == nullptr) {
		log_warnf("Material parameter '%s' not found", name);
		return;
	}
	if (decl_var(decl)->type != type) {
		log_warnf("Material parameter '%s' type mismatch", name);
		return;
	}
	material_write_value(material, decl, count, data);
}

///////////////////////////////////////////

// Scalars can also be spec constants
static void material_set_scalar(material_t material, const char *name, sksc_shader_var_ type, const void *data, double spec_value) {
	material_decl_t decl = material_find_decl(material, material_prop_value | material_prop_spec, hash_string(name));
	if (decl.shader != nullptr && decl.kind == material_prop_spec)
		material_write_spec(material, decl, spec_value);
	else
		material_set_value(material, name, type, 1, data);
}

///////////////////////////////////////////

static bool32_t material_read_value(const material_t material, material_decl_t decl, uint32_t count, void *out_data) {
	const sksc_shader_var_t *var    = decl_var(decl);
	const material_prop_t   *prop   = material_find_prop(material, material_prop_value, var->name_hash);
	const uint8_t           *source = prop != nullptr && prop->type == var->type && prop->size == var->size
		? material_prop_data  (prop)
		: shader_value_default(decl.shader, var);

	uint32_t size = shader_var_copy_size(var, count);
	if (source != nullptr) memcpy(out_data, source, size);
	else                   memset(out_data, 0,      size);
	return true;
}

///////////////////////////////////////////

// Leaves out_data alone if there's nothing to read
static void material_get_value(const material_t material, const char *name, sksc_shader_var_ type, uint32_t count, void *out_data) {
	material_decl_t decl = material_find_decl(material, material_prop_value, hash_string(name));
	if (decl.shader == nullptr) {
		log_warnf("Material parameter '%s' not found", name);
		return;
	}
	if (decl_var(decl)->type != type) {
		log_warnf("Material parameter '%s' type mismatch", name);
		return;
	}
	material_read_value(material, decl, count, out_data);
}

///////////////////////////////////////////

static double material_read_spec(const material_t material, material_decl_t decl) {
	const sksc_shader_spec_constant_t *sc   = &decl.shader->gpu_shader.meta.spec_constants[decl.idx];
	const material_prop_t             *prop = material_find_prop(material, material_prop_spec, sc->name_hash);
	return spec_constant_value(sc, prop ? spec_constant_bits(sc, prop->spec) : sc->default_value);
}

///////////////////////////////////////////

static bool material_get_spec(const material_t material, const char *name, double *out_value) {
	material_decl_t decl = material_find_decl(material, material_prop_value | material_prop_spec, hash_string(name));
	if (decl.shader == nullptr || decl.kind != material_prop_spec) return false;

	*out_value = material_read_spec(material, decl);
	return true;
}

///////////////////////////////////////////

// Drops properties that no attached shader declares any more, and refits
// values whose size changed.
static void material_prune_props(material_t material) {
	for (material_prop_t *prop = material_first_prop(material); prop != nullptr; prop = material_next_prop(prop)) {
		material_decl_t decl = material_find_decl(material, prop->kind, prop->name);

		bool keep   = decl.shader != nullptr;
		bool resize = false;
		if (keep && prop->kind == material_prop_value) {
			const sksc_shader_var_t *var = decl_var(decl);
			keep   = var->type == prop->type && var->size == prop->size;
			resize = var->type == prop->type && var->size != prop->size;
		} else if (keep && prop->kind == material_prop_constant) {
			const material_buffer_t buffer = (material_buffer_t)prop->asset;
			keep = material_buffer_gpu_size(buffer->size) >= (int32_t)decl.shader->gpu_shader.meta.buffers[decl.idx].size;
		}
		if (!keep) material_prop_unset(prop);

		// Added after un-setting the old one, so a copy can't end up with both
		if (resize) {
			const sksc_shader_var_t *var = decl_var(decl);
			material_prop_add_value(material, var, shader_value_default(decl.shader, var), material_prop_data(prop), prop->size < var->size ? prop->size : var->size);
		}
	}
}

///////////////////////////////////////////
// Material                              //
///////////////////////////////////////////

material_t material_find(const char *id) {
	return (material_t)assets_find(id, asset_type_material);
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

material_t material_create(shader_t shader) {
	material_t result = (material_t)assets_allocate(asset_type_material);
	if (shader == nullptr) {
		log_warn("material_create was provided a null shader, defaulting to an unlit shader.");
		result->shader = shader_find(default_id_shader_unlit);
	} else {
		shader_addref(shader);
		result->shader = shader;
	}
	result->state.cull         = skr_cull_back;
	result->state.depth_test   = skr_compare_less;
	result->state.transparency = transparency_none;
	result->state.depth_write  = true;
	return result;
}

///////////////////////////////////////////

material_t material_copy(material_t material) {
	if (material == nullptr) return nullptr;

	material_t result = (material_t)assets_allocate(asset_type_material);
	result->shader = material->shader;
	result->state  = material->state;
	result->chain  = material->chain;
	shader_addref(result->shader);
	if (result->chain != nullptr) material_addref(result->chain);

	for (const material_prop_t *src = material_first_prop(material); src != nullptr; src = material_next_prop(src)) {
		asset_header_t *asset = nullptr;
		if (src->kind & material_prop_asset) {
			asset = (asset_header_t*)atomic_load_ptr(&src->asset);
			if (!assets_try_addref(asset)) continue;
		}
		material_prop_t *prop = material_prop_alloc(result, src->kind, src->name, src->type, src->size);
		if      (asset != nullptr)                prop->asset = asset;
		else if (src->kind == material_prop_spec) prop->spec  = src->spec;
		else                                      memcpy((uint8_t*)material_prop_data(prop), material_prop_data(src), src->size);
		material_prop_publish(prop);
	}
	for (int32_t i = 0; i < MATERIAL_VARIANT_MAX; i++) {
		material_t variant = material->variants[i].material;
		if (variant == nullptr) continue;
		material_addref(variant);
		result->variants[i].material = variant;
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
	material_result_release(&material->result);
	for (int32_t i = 0; i < MATERIAL_VARIANT_MAX; i++) {
		material_result_release(&material->variants[i].result);
		material_release       ( material->variants[i].material);
	}
	for (material_prop_t *prop = material->props; prop != nullptr;) {
		material_prop_t *next = prop->next;
		if (prop->set) material_prop_unset(prop);
		sk_free(prop);
		prop = next;
	}

	material_release(material->chain);
	shader_release  (material->shader);
	*material = {};
}

///////////////////////////////////////////

void material_set_shader(material_t material, shader_t shader) {
	// We can't really go without a shader, so unlit is our default fallback.
	if (shader == nullptr)
		shader = sk_default_shader_unlit;

	if (shader == material->shader)
		return;

	shader_t old_shader = material->shader;
	shader_addref(shader);
	material->shader = shader;

	material_prune_props(material);
	atomic_increment(&material->version);
	shader_release(old_shader);
}

///////////////////////////////////////////

shader_t material_get_shader(material_t material) {
	shader_addref(material->shader);
	return material->shader;
}

///////////////////////////////////////////

void material_set_transparency(material_t material, transparency_ mode) {
	if (material->state.transparency == mode) return;
	material->state.transparency = mode;
	atomic_increment(&material->version);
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
	if (material->state.cull == skr_mode) return;
	material->state.cull = skr_mode;
	atomic_increment(&material->version);
}

///////////////////////////////////////////

void material_set_wireframe(material_t material, bool32_t wireframe) {
	wireframe = wireframe ? true : false;
	if (material->state.wireframe == wireframe) return;
	material->state.wireframe = wireframe;
	atomic_increment(&material->version);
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
	if (material->state.depth_test == skr_mode) return;
	material->state.depth_test = skr_mode;
	atomic_increment(&material->version);
}

///////////////////////////////////////////

void material_set_depth_write(material_t material, bool32_t write_enabled) {
	write_enabled = write_enabled ? true : false;
	if (material->state.depth_write == write_enabled) return;
	material->state.depth_write = write_enabled;
	atomic_increment(&material->version);
}

///////////////////////////////////////////

void material_set_depth_clamp(material_t material, bool32_t clamp_enabled) {
	clamp_enabled = clamp_enabled ? true : false;
	if (material->state.depth_clamp == clamp_enabled) return;
	material->state.depth_clamp = clamp_enabled;
	atomic_increment(&material->version);
}

///////////////////////////////////////////

void material_set_queue_offset(material_t material, int32_t offset) {
	// sk_renderer stores this as an int8_t, clamp so big values don't wrap
	offset = offset < -128 ? -128 : (offset > 127 ? 127 : offset);
	if (material->state.queue_offset == offset) return;
	material->state.queue_offset = offset;
	atomic_increment(&material->version);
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

static bool material_variant_valid(int32_t variant_idx) {
	if (variant_idx >= 1 && variant_idx <= MATERIAL_VARIANT_MAX) return true;
	log_errf("Variant index must be 1 to %d!", MATERIAL_VARIANT_MAX);
	return false;
}

///////////////////////////////////////////

void material_set_variant(material_t material, int32_t variant_idx, material_t shared_variant) {
	if (!material_variant_valid(variant_idx)) return;
	if (shared_variant == material) {
		log_err("A Material can't be its own variant!");
		return;
	}

	material_variant_t *slot = &material->variants[variant_idx - 1];
	material_t          prev = slot->material;
	if (prev == shared_variant) return;

	if (shared_variant != nullptr) material_addref(shared_variant);
	material_result_release(&slot->result);
	slot->material = shared_variant;

	// Only a removal can leave a property without a declaration
	if (prev != nullptr) {
		material_release    (prev);
		material_prune_props(material);
		atomic_increment(&material->version);
	}
}

///////////////////////////////////////////

transparency_ material_get_transparency(material_t material) { 
	return (transparency_)material->state.transparency;
}

///////////////////////////////////////////

cull_ material_get_cull(material_t material) {
	switch (material->state.cull) {
	case skr_cull_back:  return cull_back;
	case skr_cull_front: return cull_front;
	case skr_cull_none:  return cull_none;
	default:             return cull_back;
	}
}

///////////////////////////////////////////

bool32_t material_get_wireframe(material_t material) {
	return material->state.wireframe;
}

///////////////////////////////////////////

depth_test_ material_get_depth_test(material_t material) {
	switch (material->state.depth_test) {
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
	return material->state.depth_write;
}

///////////////////////////////////////////

bool32_t material_get_depth_clamp(material_t material) {
	return material->state.depth_clamp;
}

///////////////////////////////////////////

int32_t material_get_queue_offset(material_t material) {
	return material->state.queue_offset;
}

///////////////////////////////////////////

material_t material_get_chain(material_t material) {
	if (material->chain) material_addref(material->chain);
	return material->chain;
}

///////////////////////////////////////////

material_t material_get_variant(material_t material, int32_t variant_idx) {
	if (!material_variant_valid(variant_idx)) return nullptr;

	material_t result = material->variants[variant_idx - 1].material;
	if (result != nullptr) material_addref(result);
	return result;
}

///////////////////////////////////////////

void material_set_float(material_t material, const char *name, float value) {
	material_set_scalar(material, name, sksc_shader_var_float, &value, (double)value);
}

///////////////////////////////////////////

void material_set_color32(material_t material, const char *name, color32 value) {
	color128 linear = color_to_linear(color32_to_128(value));
	material_set_value(material, name, sksc_shader_var_float, 4, &linear);
}

///////////////////////////////////////////

void material_set_color(material_t material, const char *name, color128 value) {
	color128 linear = color_to_linear(value);
	material_set_value(material, name, sksc_shader_var_float, 4, &linear);
}

///////////////////////////////////////////

void material_set_vector4(material_t material, const char *name, vec4 value) {
	material_set_value(material, name, sksc_shader_var_float, 4, &value);
}

///////////////////////////////////////////

void material_set_vector3(material_t material, const char *name, vec3 value) {
	material_set_value(material, name, sksc_shader_var_float, 3, &value);
}

///////////////////////////////////////////

void material_set_vector2(material_t material, const char *name, vec2 value) {
	material_set_value(material, name, sksc_shader_var_float, 2, &value);
}

///////////////////////////////////////////

void material_set_int(material_t material, const char *name, int32_t value) {
	material_set_scalar(material, name, sksc_shader_var_int, &value, (double)value);
}

///////////////////////////////////////////

void material_set_int2(material_t material, const char *name, int32_t value1, int32_t value2) {
	int32_t values[2] = { value1, value2 };
	material_set_value(material, name, sksc_shader_var_int, 2, values);
}

///////////////////////////////////////////

void material_set_int3(material_t material, const char *name, int32_t value1, int32_t value2, int32_t value3) {
	int32_t values[3] = { value1, value2, value3 };
	material_set_value(material, name, sksc_shader_var_int, 3, values);
}

///////////////////////////////////////////

void material_set_int4(material_t material, const char *name, int32_t value1, int32_t value2, int32_t value3, int32_t value4) {
	int32_t values[4] = { value1, value2, value3, value4 };
	material_set_value(material, name, sksc_shader_var_int, 4, values);
}

///////////////////////////////////////////

void material_set_bool(material_t material, const char *name, bool32_t value) {
	uint32_t v = value > 0 ? 1 : 0;
	material_set_scalar(material, name, sksc_shader_var_uint, &v, value > 0 ? 1.0 : 0.0);
}

///////////////////////////////////////////

void material_set_uint(material_t material, const char *name, uint32_t value) {
	material_set_scalar(material, name, sksc_shader_var_uint, &value, (double)value);
}

///////////////////////////////////////////

void material_set_uint2(material_t material, const char *name, uint32_t value1, uint32_t value2) {
	uint32_t values[2] = { value1, value2 };
	material_set_value(material, name, sksc_shader_var_uint, 2, values);
}

///////////////////////////////////////////

void material_set_uint3(material_t material, const char *name, uint32_t value1, uint32_t value2, uint32_t value3) {
	uint32_t values[3] = { value1, value2, value3 };
	material_set_value(material, name, sksc_shader_var_uint, 3, values);
}

///////////////////////////////////////////

void material_set_uint4(material_t material, const char *name, uint32_t value1, uint32_t value2, uint32_t value3, uint32_t value4) {
	uint32_t values[4] = { value1, value2, value3, value4 };
	material_set_value(material, name, sksc_shader_var_uint, 4, values);
}

///////////////////////////////////////////

void material_set_matrix(material_t material, const char *name, matrix value) {
	material_set_value(material, name, sksc_shader_var_float, 16, &value);
}

///////////////////////////////////////////

bool32_t material_set_texture_id(material_t material, id_hash_t id, tex_t value) {
	if (material_find_decl(material, material_prop_tex, id).shader == nullptr) return false;
	material_write_asset(material, material_prop_tex, id, (asset_header_t*)value);
	return true;
}

///////////////////////////////////////////

bool32_t material_set_texture(material_t material, const char *name, tex_t value) {
	if (material_set_texture_id(material, hash_string(name), value)) return true;
	log_warnf("Material parameter '%s' not found", name);
	return false;
}

///////////////////////////////////////////

bool32_t material_set_storage(material_t material, const char *name, compute_buffer_t buffer) {
	// The slot lookup logs the wrong kind of resource, so textures count here
	id_hash_t       id   = hash_string(name);
	material_decl_t decl = material_find_decl(material, material_prop_storage | material_prop_tex, id);
	if (decl.shader == nullptr) {
		log_warnf("Material parameter '%s' not found", name);
		return false;
	}
	if (shader_meta_storage_slot(&decl.shader->gpu_shader.meta, name) < 0) return false;

	material_write_asset(material, material_prop_storage, id, (asset_header_t*)buffer);
	return true;
}

///////////////////////////////////////////

bool32_t material_set_constant(material_t material, const char *name, material_buffer_t buffer) {
	id_hash_t       id   = hash_string(name);
	material_decl_t decl = material_find_decl(material, material_prop_constant, id);
	if (decl.shader == nullptr) {
		log_warnf("Material parameter '%s' not found", name);
		return false;
	}
	if (shader_meta_constant_slot(&decl.shader->gpu_shader.meta, name, buffer) < 0) return false;

	material_write_asset(material, material_prop_constant, id, (asset_header_t*)buffer);
	return true;
}

///////////////////////////////////////////

float material_get_float(material_t material, const char* name) {
	double spec;
	if (material_get_spec(material, name, &spec)) return (float)spec;
	float result = 0.0f;
	material_get_value(material, name, sksc_shader_var_float, 1, &result);
	return result;
}

///////////////////////////////////////////

vec2 material_get_vector2(material_t material, const char* name) {
	vec2 result = {};
	material_get_value(material, name, sksc_shader_var_float, 2, &result);
	return result;
}

///////////////////////////////////////////

vec3 material_get_vector3(material_t material, const char* name) {
	vec3 result = {};
	material_get_value(material, name, sksc_shader_var_float, 3, &result);
	return result;
}

///////////////////////////////////////////

color128 material_get_color(material_t material, const char* name) {
	color128 result = {1,1,1,1};
	material_get_value(material, name, sksc_shader_var_float, 4, &result);
	return result;
}

///////////////////////////////////////////

vec4 material_get_vector4(material_t material, const char* name) {
	vec4 result = {};
	material_get_value(material, name, sksc_shader_var_float, 4, &result);
	return result;
}

///////////////////////////////////////////

int32_t material_get_int(material_t material, const char* name) {
	double spec;
	if (material_get_spec(material, name, &spec)) return (int32_t)spec;
	int32_t result = 0;
	material_get_value(material, name, sksc_shader_var_int, 1, &result);
	return result;
}

///////////////////////////////////////////

bool32_t material_get_bool(material_t material, const char* name) {
	double spec;
	if (material_get_spec(material, name, &spec)) return spec != 0;
	uint32_t result = 0;
	material_get_value(material, name, sksc_shader_var_uint, 1, &result);
	return result != 0;
}

///////////////////////////////////////////

uint32_t material_get_uint(material_t material, const char* name) {
	double spec;
	if (material_get_spec(material, name, &spec)) return (uint32_t)spec;
	uint32_t result = 0;
	material_get_value(material, name, sksc_shader_var_uint, 1, &result);
	return result;
}

///////////////////////////////////////////

matrix material_get_matrix(material_t material, const char* name) {
	matrix result = matrix_identity;
	material_get_value(material, name, sksc_shader_var_float, 16, &result);
	return result;
}

///////////////////////////////////////////

tex_t material_get_texture(material_t material, const char* name) {
	const material_prop_t *prop = material_find_prop(material, material_prop_tex, hash_string(name));
	if (prop == nullptr) return nullptr;
	tex_addref((tex_t)prop->asset);
	return (tex_t)prop->asset;
}

///////////////////////////////////////////

// Which kinds of property a type can refer to, spec constants are only scalars
static int32_t material_param_kinds(material_param_ type) {
	switch (type) {
	case material_param_texture: return material_prop_tex;
	case material_param_buffer:  return material_prop_storage;
	case material_param_unknown:
	case material_param_float:
	case material_param_int:
	case material_param_uint:    return material_prop_value | material_prop_spec;
	default:                     return material_prop_value;
	}
}

///////////////////////////////////////////

// Unknown data is already in the constant's own type
static sksc_shader_var_ material_param_spec_type(material_param_ type, const sksc_shader_spec_constant_t *sc) {
	switch (type) {
	case material_param_float: return sksc_shader_var_float;
	case material_param_int:   return sksc_shader_var_int;
	case material_param_uint:  return sksc_shader_var_uint;
	default:                   return (sksc_shader_var_)sc->type;
	}
}

///////////////////////////////////////////

bool32_t material_has_param(material_t material, const char *name, material_param_ type) {
	return material_find_decl(material, material_param_kinds(type), hash_string(name)).shader != nullptr;
}

///////////////////////////////////////////

void material_reset_param(material_t material, const char *name) {
	const int32_t all_kinds = material_prop_value | material_prop_spec | material_prop_asset;
	id_hash_t     id        = hash_string(name);
	if (material_find_decl(material, all_kinds, id).shader == nullptr) {
		log_warnf("Material parameter '%s' not found", name);
		return;
	}

	// Different kinds can share a name
	for (material_prop_t *prop = material_first_prop(material); prop != nullptr; prop = material_next_prop(prop)) {
		if (prop->name != id) continue;
		material_prop_unset(prop);
		atomic_increment(&material->version);
	}
}

///////////////////////////////////////////

void material_set_param(material_t material, const char *name, material_param_ type, const void *value) {
	if (!material_has_param(material, name, type)) {
		log_warnf("Material parameter '%s' not found", name);
		return;
	}
	material_set_param_id(material, hash_string(name), type, value);
}

///////////////////////////////////////////

void material_set_param_id(material_t material, id_hash_t id, material_param_ type, const void *value) {
	if (type == material_param_texture) {
		material_set_texture_id(material, id, (tex_t)value);
		return;
	}
	material_decl_t decl = material_find_decl(material, material_param_kinds(type), id);
	if (decl.shader == nullptr) return;
	if (decl.kind == material_prop_spec) {
		sksc_shader_spec_constant_t source = decl.shader->gpu_shader.meta.spec_constants[decl.idx];
		source.type = material_param_spec_type(type, &source);
		uint32_t bits;
		memcpy(&bits, value, sizeof(bits));
		material_write_spec(material, decl, spec_constant_value(&source, bits));
	} else if (decl.kind == material_prop_value) {
		material_write_value(material, decl, decl_var(decl)->type_count, value);
	}
}

///////////////////////////////////////////

bool32_t material_get_param(material_t material, const char *name, material_param_ type, void *out_value) {
	return material_get_param_id(material, hash_string(name), type, out_value);
}

///////////////////////////////////////////

bool32_t material_get_param_id(material_t material, id_hash_t id, material_param_ type, void *out_value) {
	if (type == material_param_texture) {
		const material_prop_t *prop = material_find_prop(material, material_prop_tex, id);
		if (prop != nullptr) assets_addref(prop->asset);
		*(tex_t*)out_value = prop != nullptr ? (tex_t)prop->asset : nullptr;
		return material_find_decl(material, material_prop_tex, id).shader != nullptr;
	}
	material_decl_t decl = material_find_decl(material, material_param_kinds(type), id);
	if (decl.shader == nullptr) return false;
	if (decl.kind == material_prop_spec) {
		sksc_shader_spec_constant_t target = decl.shader->gpu_shader.meta.spec_constants[decl.idx];
		target.type = material_param_spec_type(type, &target);
		uint32_t bits = spec_constant_bits(&target, material_read_spec(material, decl));
		memcpy(out_value, &bits, sizeof(bits));
		return true;
	}
	if (decl.kind != material_prop_value) return false;
	return material_read_value(material, decl, decl_var(decl)->type_count, out_value);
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
		sksc_shader_resource_t *res = &meta->resources[index - buffer_ct];
		if (out_type != nullptr) *out_type = shader_register_is_buffer(res->bind.register_type) ? material_param_buffer : material_param_texture;
		if (out_name != nullptr) *out_name = res->name;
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
	int32_t      gpu_size = material_buffer_gpu_size(size);
	skr_buffer_t buffer   = {};
	void*        data     = sk_calloc(gpu_size);
	skr_err_     err      = skr_buffer_create(data, (uint32_t)gpu_size, 1, skr_buffer_type_constant, skr_use_dynamic, &buffer);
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

} // namespace sk
