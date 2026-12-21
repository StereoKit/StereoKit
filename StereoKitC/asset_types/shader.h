#pragma once

#include <sk_renderer.h>
#include "../stereokit.h"
#include "assets.h"

namespace sk {

extern const size_t shaderarg_sz[];

struct _shader_t {
	asset_header_t header;
	skr_shader_t   gpu_shader;
};

void shader_destroy(shader_t shader);

// Slot lookups shared by Material and Compute. These log why a buffer can't
// bind, and return -1 then, or when the shader has no such name.
int32_t shader_meta_storage_slot (const sksc_shader_meta_t* meta, const char* name);
int32_t shader_meta_constant_slot(const sksc_shader_meta_t* meta, const char* name, material_buffer_t buffer);

} // namespace sk