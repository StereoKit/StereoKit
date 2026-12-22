#include "../stereokit.h"
#include "../sk_memory.h"
#include "../platforms/platform.h"
#include "../libraries/stref.h"
#include "shader.h"
#include "assets.h"
#include "material.h"

#include <stdlib.h>

namespace sk {

void shader_update_label(shader_t shader);

///////////////////////////////////////////

shader_t shader_find(const char *id) {
	return (shader_t)assets_find(id, asset_type_shader);
}

///////////////////////////////////////////

void shader_set_id(shader_t shader, const char *id) {
	assets_set_id(&shader->header, id);
	shader_update_label(shader);
}

///////////////////////////////////////////

const char* shader_get_id(const shader_t shader) {
	return shader->header.id_text;
}

///////////////////////////////////////////

void shader_update_label(shader_t shader) {
#if defined(_DEBUG) || defined(SK_GPU_LABELS)
	if (shader->header.id_text != nullptr)
		skr_shader_set_name(&shader->gpu_shader, shader->header.id_text);
#else
	(void)shader;
#endif
}

///////////////////////////////////////////

const char *shader_get_name(shader_t shader) {
	return shader->gpu_shader.meta.name;
}

///////////////////////////////////////////

shader_t shader_create_mem(const void *data, size_t data_size) {
	char     name[256];
	uint16_t version = 0;
	if (!sksc_shader_file_verify(data, (uint32_t)data_size, &version, name, sizeof(name)))
		return nullptr;
	if (version != SKSC_FILE_VERSION) {
		log_errf("Shader '%s' is .sks v%u, this StereoKit needs v%u. Recompile it with this StereoKit's skshaderc.", name, (uint32_t)version, (uint32_t)SKSC_FILE_VERSION);
		return nullptr;
	}

	skr_shader_t shader = {};
	if (skr_shader_create(data, (uint32_t)data_size, &shader) != skr_err_success) {
		return nullptr;
	}
	if (!skr_shader_is_valid(&shader)) {
		skr_shader_destroy(&shader);
		return nullptr;
	}

	shader_t result = (shader_t)assets_allocate(asset_type_shader);
	result->gpu_shader = shader;

	return result;
}

///////////////////////////////////////////

shader_t shader_create_file(const char *filename) {
	shader_t result = shader_find(filename);
	if (result != nullptr)
		return result;

	// If it doesn't end with .sks, auto-add the .sks extension. We can't 
	// load .hlsl files directly at runtime, but it can be nice to just refer
	// to them by that name.
	const char *final_file = filename;
	char       *with_ext   = nullptr;
	if (!string_endswith(filename, ".sks", false)) {
		with_ext   = string_append(nullptr, 2, filename, ".sks");
		final_file = with_ext;
	}

	// Load from file
	void  *data;
	size_t size;
	bool   loaded         = platform_read_file(final_file, &data, &size);
	if (!loaded) log_warnf("Shader file failed to load: %s", filename);
	sk_free(with_ext);

	result = loaded ? shader_create_mem(data, size) : nullptr;
	if (result)
		assets_claim_id((void**)&result, filename);
	return result;
}

///////////////////////////////////////////

void shader_addref(shader_t shader) {
	assets_addref(&shader->header);
}

///////////////////////////////////////////

void shader_release(shader_t shader) {
	if (shader == nullptr)
		return;
	assets_releaseref(&shader->header);
}

///////////////////////////////////////////

void shader_destroy(shader_t shader) {
	material_cache_drop_shader(shader);
	skr_shader_destroy(&shader->gpu_shader);
	*shader = {};
}

///////////////////////////////////////////

int32_t shader_meta_storage_slot(const sksc_shader_meta_t* meta, const char* name) {
	id_hash_t hash = hash_string(name);
	for (uint32_t i = 0; i < meta->resource_count; i++) {
		if (meta->resources[i].name_hash != hash) continue;

		skr_register_ reg = (skr_register_)meta->resources[i].bind.register_type;
		if (reg != skr_register_read_buffer && reg != skr_register_readwrite) {
			log_warnf("'%s' is not a storage buffer.", name);
			return -1;
		}
		return (int32_t)i;
	}
	return -1;
}

///////////////////////////////////////////

int32_t shader_meta_constant_slot(const sksc_shader_meta_t* meta, const char* name, material_buffer_t buffer) {
	id_hash_t hash = hash_string(name);
	for (uint32_t i = 0; i < meta->buffer_count; i++) {
		if (meta->buffers[i].name_hash != hash) continue;

		skr_register_ reg = (skr_register_)meta->buffers[i].bind.register_type;
		if (reg != skr_register_constant) {
			log_warnf("'%s' is not a constant buffer.", name);
			return -1;
		}
		if ((int32_t)i == meta->global_buffer_id) {
			log_warnf("'%s' holds the shader's parameters, set them by name instead.", name);
			return -1;
		}
		if (buffer != nullptr && material_buffer_gpu_size(buffer->size) < (int32_t)meta->buffers[i].size) {
			log_warnf("Buffer for '%s' is %d bytes, but the shader needs %u.", name, buffer->size, meta->buffers[i].size);
			return -1;
		}
		return (int32_t)i;
	}
	return -1;
}

} // namespace sk
