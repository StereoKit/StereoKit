// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2019-2024 Nick Klingensmith
// Copyright (c) 2024 Qualcomm Technologies, Inc.

#define _CRT_SECURE_NO_WARNINGS 1

// profiler.h must be included before sk_math.h to avoid SAL macro pollution
#include "../libraries/profiler.h"

#include "model.h"
#include "material.h"
#include "mesh_.h"
#include "../systems/vert_format.h"
#include "texture_.h"
#include "../sk_math.h"
#include "../sk_memory.h"
#include "../systems/defaults.h"
#include "../libraries/ferr_hash.h"
#include "../libraries/stref.h"
#include "../platforms/platform.h"
#include "../libraries/cgltf.h"

#include <meshoptimizer.h>
#include <sk_draco.h>

#include <stdarg.h>
#include <stdio.h>

namespace sk {

// GLTF spec can be found here:
// https://www.khronos.org/registry/glTF/specs/2.0/glTF-2.0.html

// GLTF uses a right-handed system, but it also defines +Z as forward. Here, we 
// rotate the gltf matrices so that they use -Z as forward, simplifying lookat math
matrix gltf_orientation_correction = matrix_trs(vec3_zero, quat_from_angles(0, 180, 0));

///////////////////////////////////////////

struct gltf_warnings_t {
	array_t<id_hash_t> hashes;
	const char        *filename;
};

struct gltf_load_t {
	cgltf_data                             *data;
	cgltf_options                           options;
	hashmap_t<cgltf_node*, model_node_id>   node_map;
	gltf_warnings_t                         warnings;
};

matrix     gltf_build_node_matrix     (cgltf_node *curr);
matrix     gltf_build_world_matrix    (cgltf_node *curr, cgltf_node *root);
void       gltf_add_warning           (gltf_warnings_t *warnings, const char *fmt, ...);
material_t gltf_parsematerial         (cgltf_data *data, cgltf_material *material, const char *filename, shader_t shader, gltf_warnings_t *warnings);
void       gltf_parsematerial_textures(cgltf_data *data, cgltf_material *material, const char *filename, int32_t priority, tex_data_ tex_flags, gltf_warnings_t *warnings);
void       gltf_parse_extras          (model_t model, model_node_id node, const char* extras_json, size_t extras_size);

///////////////////////////////////////////

void gltf_add_warning(gltf_warnings_t *warnings, const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	char buffer[256];
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);

	id_hash_t hash = hash_fnv64_string(buffer);
	for (int32_t i = 0; i < warnings->hashes.count; i++) {
		if (warnings->hashes[i] == hash)
			return;
	}
	warnings->hashes.add(hash);
	log_warnf("<~wht>[%s]<~clr> %s", warnings->filename, buffer);
}

///////////////////////////////////////////

// Null when the accessor has no bufferView, which glTF defines as all zeros
const uint8_t* gltf_accessor_data(const cgltf_accessor* accessor) {
	return accessor->buffer_view
		? cgltf_buffer_view_data(accessor->buffer_view) + accessor->offset
		: nullptr;
}

///////////////////////////////////////////

bool gltf_parseskin(mesh_t sk_mesh, cgltf_node *node, int primitive_id, const char *filename) {
	if (node->skin == nullptr)
		return false;
	
	cgltf_mesh      *m = node->mesh;
	cgltf_primitive *p = &m->primitives[primitive_id];

	uint16_t *bone_ids   = nullptr;
	int32_t   bone_id_ct = 0;
	vec4     *weights    = nullptr;
	int32_t   weight_ct  = 0;
	matrix   *bone_trs   = nullptr;
	int32_t   bone_tr_ct = 0;

	// Load the mesh's joint bindings and weights
	for (size_t a = 0; a < p->attributes_count; a++) {
		const cgltf_attribute*attr           = &p->attributes[a];
		const cgltf_accessor* accessor       =  p->attributes[a].data;
		const uint8_t*        source_buff    = gltf_accessor_data    (accessor);
		const cgltf_size      component_num  = cgltf_num_components  (accessor->type);
		const cgltf_size      component_size = cgltf_component_size  (accessor->component_type);

		if (attr->type == cgltf_attribute_type_joints && attr->index == 0) {
			if (component_num > 4) {
				log_errf("[%s] JOINTS_0 must have at most 4 components, skipping skin", filename);
				continue;
			}
			bone_id_ct = (int32_t)accessor->count;
			bone_ids   = sk_malloc_t(uint16_t, (size_t)bone_id_ct * 4);
			memset(bone_ids, 0, sizeof(uint16_t) * bone_id_ct * 4);

			if (accessor->is_sparse) {
				log_errf("[%s] Sparse joints not implemented", filename);
			} else if (source_buff == nullptr) {
				// No bufferView means all zeros, which bone_ids already is
			} else if (accessor->component_type == cgltf_component_type_r_16u) {
				cgltf_size com_bytes = component_num * component_size;
				for (cgltf_size i = 0; i < accessor->count; i++)
					memcpy(&bone_ids[i * 4], &source_buff[i * accessor->stride], com_bytes);
			} else if (accessor->component_type == cgltf_component_type_r_8u) {
				for (cgltf_size i = 0; i < accessor->count; i++) {
					uint8_t*  source = (uint8_t *)&source_buff[i * accessor->stride];
					uint16_t* dest   =            &bone_ids   [i * 4];

					for (int32_t c = 0; c < component_num; c++) dest[c] = source[c];
				}
			} else if (accessor->component_type == cgltf_component_type_r_32u){
				for (cgltf_size i = 0; i < accessor->count; i++) {
					uint32_t* source = (uint32_t*)&source_buff[i * accessor->stride];
					uint16_t* dest   =            &bone_ids   [i * 4];

					for (int32_t c = 0; c < component_num; c++) dest[c] = (uint16_t)source[c];
				}
			} else {
				log_errf("[%s] joint format (%d) not implemented", filename, accessor->component_type);
				sk_free(bone_ids);
				bone_ids = nullptr;
			}
		} else if (attr->type == cgltf_attribute_type_weights && attr->index == 0) {
			size_t       count  = cgltf_accessor_unpack_floats(accessor, nullptr, 0);
			cgltf_float *floats = sk_malloc_t(cgltf_float, count);
			cgltf_accessor_unpack_floats(attr->data, floats, count);

			weight_ct = (int32_t)attr->data->count;
			weights   = sk_malloc_t(vec4, weight_ct);
			memset(weights, 0, sizeof(vec4) *weight_ct);

			if (component_num == 1) for (int32_t j = 0; j < weight_ct; j++) {
				weights[j].x = 1; // one weight? Must be 1
			} else if (component_num == 2) for (int32_t j = 0; j < weight_ct; j++) {
				cgltf_size jc = j * component_num;
				vec4   *w  = &weights[j];
				w->x = floats[jc];
				w->y = floats[jc+1];
				float sum = 1/(w->x + w->y);
				w->x = w->x * sum;
				w->y = w->y * sum;
			} else if (component_num == 3) for (int32_t j = 0; j < weight_ct; j++) {
				cgltf_size jc = j * component_num;
				vec4   *w  = &weights[j];
				w->x = floats[jc];
				w->y = floats[jc+1];
				w->z = floats[jc+2];
				float sum = 1/(w->x + w->y + w->z);
				w->x = w->x * sum;
				w->y = w->y * sum;
				w->z = w->z * sum;
			}
			if (component_num == 4) {
				sk_free(weights);
				weights = (vec4*)floats;
				for (int32_t j = 0; j < weight_ct; j++) {
					vec4 *w   = &weights[j];
					float sum = 1/(w->x + w->y + w->z + w->w);
					w->x = w->x * sum;
					w->y = w->y * sum;
					w->z = w->z * sum;
					w->w = w->w * sum;
				}
			} else {
				sk_free(floats);
			}
		}
	}

	if (!bone_ids || !weights) {
		log_errf("[%s] mesh skin incomplete", filename);
		sk_free(bone_ids);
		sk_free(weights);
		return false;
	}

	// Skinning trusts its data at runtime, so weighted bad joint ids stop here.
	bone_tr_ct = (int32_t)node->skin->joints_count;
	for (int32_t i = 0; i < bone_id_ct * 4; i++) {
		if (bone_ids[i] < bone_tr_ct) continue;
		if (i/4 < weight_ct && (&weights[i/4].x)[i%4] == 0) { bone_ids[i] = 0; continue; }
		log_errf("[%s] joint id %d is outside the skin's %d joints, skipping skin", filename, (int32_t)bone_ids[i], bone_tr_ct);
		sk_free(bone_ids);
		sk_free(weights);
		return false;
	}

	// Find the skeleton for the mesh
	bone_trs   = sk_malloc_t(matrix, bone_tr_ct);
	if (node->skin->inverse_bind_matrices != nullptr) {
		// Through cgltf rather than the raw buffer: meshopt compression
		// decodes into the view, leaving the view's buffer a dataless fallback
		cgltf_size floats = cgltf_accessor_unpack_floats(node->skin->inverse_bind_matrices, bone_trs[0].m, (cgltf_size)bone_tr_ct * 16);
		for (int32_t i = 0; i < bone_tr_ct; i++) {
			bone_trs[i] = (cgltf_size)(i + 1) * 16 <= floats ? matrix_invert(bone_trs[i]) : matrix_identity;
		}
	} else {
		for (int32_t i = 0; i < bone_tr_ct; i++) {
			bone_trs[i] = gltf_build_world_matrix(node->skin->joints[i], node->skin->skeleton ? node->skin->skeleton : node);
		}
	}

	// And assign the skin!
	mesh_set_skin(sk_mesh, bone_ids, bone_id_ct, weights, weight_ct, bone_trs, bone_tr_ct);

	sk_free(bone_ids);
	sk_free(weights);
	sk_free(bone_trs);

	return true;
}

///////////////////////////////////////////

bool gltf_material_is_hacked_unlit(cgltf_material *mat) {
	return
		mat != nullptr &&
		!mat->unlit &&
		mat->has_pbr_metallic_roughness &&
		mat->pbr_metallic_roughness.base_color_factor[0] == 0 &&
		mat->pbr_metallic_roughness.base_color_factor[1] == 0 &&
		mat->pbr_metallic_roughness.base_color_factor[2] == 0 &&
		mat->pbr_metallic_roughness.base_color_texture.texture == nullptr &&
		mat->emissive_texture.texture != nullptr;
}

bool gltf_material_is_lightmap(cgltf_material *mat) {
	return
		mat != nullptr &&
		mat->emissive_texture .texture != nullptr &&
		mat->occlusion_texture.texture != nullptr &&
		mat->occlusion_texture.texcoord == 1 &&
		mat->pbr_metallic_roughness.base_color_texture.texture == nullptr &&
		mat->pbr_metallic_roughness.metallic_roughness_texture.texture == nullptr;
}

///////////////////////////////////////////

// cgltf_validate's size math can wrap on huge file values, so check first.
static bool gltf_ranges_valid(const cgltf_data* data) {
	for (cgltf_size i = 0; i < data->buffer_views_count; i++) {
		const cgltf_buffer_view* view = &data->buffer_views[i];
		if (view->buffer && (view->offset > view->buffer->size || view->size > view->buffer->size - view->offset)) return false;
		if (view->has_meshopt_compression) {
			const cgltf_meshopt_compression* mc = &view->meshopt_compression;
			if (mc->buffer == nullptr || mc->offset > mc->buffer->size || mc->size > mc->buffer->size - mc->offset) return false;
			if (mc->stride == 0 || mc->count > view->size / mc->stride) return false;
		}
	}
	for (cgltf_size i = 0; i < data->accessors_count; i++) {
		const cgltf_accessor* acc  = &data->accessors[i];
		cgltf_size            elem = cgltf_calc_size(acc->type, acc->component_type);
		if (acc->count < 1 || acc->count > INT32_MAX || elem == 0) return false;
		if (acc->buffer_view) {
			cgltf_size size = acc->buffer_view->size;
			if (acc->offset > size || elem > size - acc->offset) return false;
			if (acc->stride > 0 && acc->count - 1 > (size - acc->offset - elem) / acc->stride) return false;
		}
		if (acc->is_sparse) {
			const cgltf_accessor_sparse* sparse   = &acc->sparse;
			cgltf_size                   ind_size = cgltf_calc_size(cgltf_type_scalar, sparse->indices_component_type);
			if (sparse->indices_buffer_view == nullptr || sparse->values_buffer_view == nullptr || ind_size == 0) return false;
			if (sparse->count > acc->count) return false;
			if (sparse->indices_byte_offset > sparse->indices_buffer_view->size || sparse->count > (sparse->indices_buffer_view->size - sparse->indices_byte_offset) / ind_size) return false;
			if (sparse->values_byte_offset  > sparse->values_buffer_view ->size || sparse->count > (sparse->values_buffer_view ->size - sparse->values_byte_offset ) / elem    ) return false;
		}
	}
	return true;
}

///////////////////////////////////////////

void gltf_meshopt_decode(cgltf_data* gltf_data) {
	for (cgltf_size i = 0; i < gltf_data->buffer_views_count; i++) {
		if (gltf_data->buffer_views[i].has_meshopt_compression == false) continue;
		cgltf_meshopt_compression* comp = &gltf_data->buffer_views[i].meshopt_compression;

		const uint8_t* meshopt_buff = (const uint8_t*)comp->buffer->data + comp->offset;
		uint8_t*       data         = sk_malloc_t(uint8_t, comp->stride * comp->count);

		int32_t result = 0;
		switch (comp->mode) {
		case cgltf_meshopt_compression_mode_attributes: result = meshopt_decodeVertexBuffer (data, comp->count, comp->stride, meshopt_buff, comp->size); break;
		case cgltf_meshopt_compression_mode_triangles:  result = meshopt_decodeIndexBuffer  (data, comp->count, comp->stride, meshopt_buff, comp->size); break;
		case cgltf_meshopt_compression_mode_indices:    result = meshopt_decodeIndexSequence(data, comp->count, comp->stride, meshopt_buff, comp->size); break;
		default: result = -1; break;
		}

		if (result != 0) { log_warnf("Meshopt decode failed: %d", result); sk_free(data); continue; }

		switch (comp->filter) {
		case cgltf_meshopt_compression_filter_none: break;
		case cgltf_meshopt_compression_filter_octahedral:  meshopt_decodeFilterOct  (data, comp->count, comp->stride); break;
		case cgltf_meshopt_compression_filter_quaternion:  meshopt_decodeFilterQuat (data, comp->count, comp->stride); break;
		case cgltf_meshopt_compression_filter_exponential: meshopt_decodeFilterExp  (data, comp->count, comp->stride); break;
		case cgltf_meshopt_compression_filter_color:       meshopt_decodeFilterColor(data, comp->count, comp->stride); break;
		default: sk_free(data); continue;
		}

		gltf_data->buffer_views[i].data   = data;
		gltf_data->buffer_views[i].offset = 0;
	}
}

///////////////////////////////////////////

// Draco data names the primitive's semantics by unique id. cgltf stores that
// id as an offset into the accessors.
static const draco_attr_t *gltf_draco_attr(const cgltf_data *data, const cgltf_primitive *p, const draco_mesh_t *mesh, const char *name) {
	const cgltf_draco_mesh_compression *dc = &p->draco_mesh_compression;
	for (cgltf_size i = 0; i < dc->attributes_count; i++)
		if (strcmp(dc->attributes[i].name, name) == 0)
			return draco_find_attr(mesh, (uint32_t)(dc->attributes[i].data - data->accessors));
	return nullptr;
}

///////////////////////////////////////////

static float gltf_draco_norm_scale(cgltf_component_type type) {
	switch (type) {
	case cgltf_component_type_r_8u:  return 1.0f / 255.0f;
	case cgltf_component_type_r_8:   return 1.0f / 127.0f;
	case cgltf_component_type_r_16u: return 1.0f / 65535.0f;
	case cgltf_component_type_r_16:  return 1.0f / 32767.0f;
	default:                         return 0;
	}
}

///////////////////////////////////////////

static void gltf_draco_point_at(cgltf_accessor *ref_acc, cgltf_buffer_view *view, cgltf_component_type type, size_t offset, size_t stride) {
	ref_acc->component_type = type;
	ref_acc->normalized     = false;
	ref_acc->offset         = offset;
	ref_acc->stride         = stride;
	ref_acc->buffer_view    = view;
	ref_acc->is_sparse      = false;
}

///////////////////////////////////////////

// Identical primitives can share a compressed view and its accessors, so an earlier one may have decoded it
static bool gltf_draco_is_decoded(const cgltf_primitive *p) {
	const cgltf_draco_mesh_compression *dc = &p->draco_mesh_compression;
	if (dc->buffer_view == nullptr || dc->buffer_view->data == nullptr) return false;
	if (p->indices      == nullptr || p->indices->buffer_view != dc->buffer_view) return false;
	for (cgltf_size a = 0; a < p->attributes_count; a++)
		for (cgltf_size i = 0; i < dc->attributes_count; i++)
			if (strcmp(dc->attributes[i].name, p->attributes[a].name) == 0 && p->attributes[a].data->buffer_view != dc->buffer_view)
				return false;
	return true;
}

///////////////////////////////////////////

// Decodes into the compressed view, with the accessors pointed at it as plain data
static bool gltf_draco_decode(cgltf_data *data, cgltf_primitive *p, draco_scratch_t *ref_scratch) {
	cgltf_buffer_view    *view = p->draco_mesh_compression.buffer_view;
	const cgltf_accessor *pos  = cgltf_find_accessor(p, cgltf_attribute_type_position, 0);
	if (gltf_draco_is_decoded(p)) {
		p->has_draco_mesh_compression = false;
		return true;
	}
	if (view == nullptr || view->data != nullptr || p->indices == nullptr || p->indices->buffer_view != nullptr || pos == nullptr) return false;
	const uint8_t *src = cgltf_buffer_view_data(view);
	if (src == nullptr) return false;

	draco_limits_t limits = { (uint32_t)(p->indices->count / 3), (uint32_t)pos->count };
	draco_mesh_t   mesh   = {};
	if (draco_decode_with(ref_scratch, src, view->size, &limits, &mesh) != draco_result_success) return false;

	// Everything is checked before anything changes, a failure leaves the primitive as it was
	size_t ind_bytes = sizeof(uint32_t) * (size_t)mesh.face_count * 3;
	size_t total     = ind_bytes;
	bool   ok        = (size_t)mesh.face_count * 3 == p->indices->count && mesh.point_count == pos->count;
	for (cgltf_size a = 0; ok && a < p->attributes_count; a++) {
		const cgltf_accessor *acc = p->attributes[a].data;
		const draco_attr_t   *d   = gltf_draco_attr(data, p, &mesh, p->attributes[a].name);
		if (d == nullptr) continue;
		ok = acc->buffer_view == nullptr && acc->count == mesh.point_count && (cgltf_size)d->components == cgltf_num_components(acc->type)
			&& (!d->integer || !acc->normalized || gltf_draco_norm_scale(acc->component_type) != 0);
		total += sizeof(float) * (size_t)mesh.point_count * d->components;
	}
	if (!ok) { draco_mesh_free(&mesh); return false; }

	uint8_t *blob = (uint8_t*)sk_malloc(total);
	memcpy(blob, mesh.indices, ind_bytes);
	gltf_draco_point_at(p->indices, view, cgltf_component_type_r_32u, 0, sizeof(uint32_t));
	p->indices->type = cgltf_type_scalar;

	size_t at = ind_bytes;
	for (cgltf_size a = 0; a < p->attributes_count; a++) {
		cgltf_accessor     *acc = p->attributes[a].data;
		const draco_attr_t *d   = gltf_draco_attr(data, p, &mesh, p->attributes[a].name);
		if (d == nullptr) continue;
		size_t values  = (size_t)mesh.point_count * d->components;
		bool   as_ints = d->integer && !acc->normalized;
		if (d->integer && acc->normalized) {
			float scale = gltf_draco_norm_scale(acc->component_type);
			for (size_t v = 0; v < values; v++) ((float*)(blob + at))[v] = ((const int32_t*)d->data)[v] * scale;
		} else {
			memcpy(blob + at, d->data, sizeof(float) * values);
		}
		gltf_draco_point_at(acc, view, as_ints ? cgltf_component_type_r_32u : cgltf_component_type_r_32f, at, sizeof(float) * d->components);
		at += sizeof(float) * values;
	}
	view->data   = blob;
	view->offset = 0;
	view->size   = total;
	view->stride = 0;
	p->has_draco_mesh_compression = false;
	draco_mesh_free(&mesh);
	return true;
}

///////////////////////////////////////////

// dest_floats caps the copy, a file's attribute can be wider than its field.
void gltf_view_to_vert_f(void* destination_buffer, size_t dest_step, size_t vert_offset, cgltf_size dest_floats, cgltf_accessor *accessor) {
	uint8_t*       destination = ((uint8_t*)destination_buffer) + vert_offset;
	const uint8_t* source_buff = gltf_accessor_data(accessor);

	cgltf_size source_num     = cgltf_num_components(accessor->type);
	cgltf_size component_num  = source_num < dest_floats ? source_num : dest_floats;
	cgltf_size component_size = cgltf_component_size(accessor->component_type);
	bool standard_path = source_buff == nullptr || accessor->is_sparse ||
		(accessor->type == cgltf_type_mat3 && component_size == 2) ||
		(accessor->type == cgltf_type_mat3 && component_size == 1) ||
		(accessor->type == cgltf_type_mat2 && component_size == 1);

	// Here we provide a number of fast paths that also avoid a memory allocation
	if (standard_path == false && accessor->component_type == cgltf_component_type_r_32f) {
		cgltf_size com_bytes = component_num * component_size;
		for (cgltf_size i = 0; i < accessor->count; i++)
			memcpy(&destination[i * dest_step], &source_buff[i * accessor->stride], com_bytes);

	} else if (standard_path == false && accessor->component_type == cgltf_component_type_r_16) {
		for (cgltf_size i = 0; i < accessor->count; i++) {
			int16_t* source = (int16_t*)&source_buff[i * accessor->stride];
			float*   dest   = (float  *)&destination[i * dest_step];

			if (accessor->normalized) for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c] / (float)INT16_MAX;
			else                      for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c];
		}
	} else if (standard_path == false && accessor->component_type == cgltf_component_type_r_16u) {
		for (cgltf_size i = 0; i < accessor->count; i++) {
			uint16_t* source = (uint16_t*)&source_buff[i * accessor->stride];
			float*    dest   = (float   *)&destination[i * dest_step];

			if (accessor->normalized) for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c] / (float)UINT16_MAX;
			else                      for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c];
		}
	} else if (standard_path == false && accessor->component_type == cgltf_component_type_r_8) {
		for (cgltf_size i = 0; i < accessor->count; i++) {
			int8_t* source = (int8_t*)&source_buff[i * accessor->stride];
			float*  dest   = (float *)&destination[i * dest_step];

			if (accessor->normalized) for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c] / (float)INT8_MAX;
			else                      for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c];
		}
	} else if (standard_path == false && accessor->component_type == cgltf_component_type_r_8u) {
		for (cgltf_size i = 0; i < accessor->count; i++) {
			uint8_t* source = (uint8_t*)&source_buff[i * accessor->stride];
			float*   dest   = (float  *)&destination[i * dest_step];

			if (accessor->normalized) for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c] / (float)UINT8_MAX;
			else                      for (int32_t c = 0; c < component_num; c++) dest[c] = (float)source[c];
		}
	} else {
		// For everything else, we'll use cgltf to convert to floats, and use that
		size_t       count  = cgltf_accessor_unpack_floats(accessor, nullptr, 0);
		cgltf_float *floats = sk_malloc_t(cgltf_float, count);
		cgltf_accessor_unpack_floats(accessor, floats, count);

		cgltf_size com_bytes = component_num * sizeof(cgltf_float);
		for (cgltf_size i = 0; i < accessor->count; i++)
			memcpy(&destination[i * dest_step], &floats[i * source_num], com_bytes);
		sk_free(floats);
	}
}

///////////////////////////////////////////

bool gltf_can_parse_primitive(cgltf_primitive *p) {
	if (p->type != cgltf_primitive_type_triangles && p->type != cgltf_primitive_type_points)
		return false;
	if (p->has_draco_mesh_compression)
		return false;
	return true;
}

///////////////////////////////////////////

// An accessor's values as a strided array. This points straight into the
// file when the file's layout allows, and at an unpacked copy otherwise.
struct gltf_stream_t {
	const void* data;
	uint32_t    stride;
	void*       owned;
};

///////////////////////////////////////////

static gltf_stream_t gltf_stream_floats(const cgltf_accessor *accessor, cgltf_size components) {
	gltf_stream_t result = {};
	cgltf_size    count  = cgltf_num_components(accessor->type);
	if (count < components) return result;

	const uint8_t *buff = gltf_accessor_data(accessor);
	if (buff != nullptr && !accessor->is_sparse && accessor->component_type == cgltf_component_type_r_32f) {
		result.data   = buff;
		result.stride = (uint32_t)accessor->stride;
		return result;
	}

	cgltf_float *floats = sk_malloc_t(cgltf_float, accessor->count * count);
	cgltf_accessor_unpack_floats(accessor, floats, accessor->count * count);
	result.data   = floats;
	result.stride = (uint32_t)(count * sizeof(cgltf_float));
	result.owned  = floats;
	return result;
}

///////////////////////////////////////////

static gltf_stream_t gltf_stream_colors(const cgltf_accessor *accessor) {
	gltf_stream_t  result = {};
	cgltf_size     count  = cgltf_num_components(accessor->type);
	const uint8_t *buff   = gltf_accessor_data(accessor);
	if (buff != nullptr && !accessor->is_sparse && accessor->component_type == cgltf_component_type_r_8u && accessor->normalized && count == 4) {
		result.data   = buff;
		result.stride = (uint32_t)accessor->stride;
		return result;
	}
	if (count < 3) return result;

	color32 *colors = sk_malloc_t(color32, accessor->count);
	for (cgltf_size i = 0; i < accessor->count; i++) {
		// A vec3 color has no alpha of its own, and that should be opaque
		cgltf_float c[4] = { 0, 0, 0, 1 };
		cgltf_accessor_read_float(accessor, i, c, count);
		colors[i] = color_to_32_sat({ c[0], c[1], c[2], c[3] });
	}
	result.data   = colors;
	result.stride = sizeof(color32);
	result.owned  = colors;
	return result;
}

///////////////////////////////////////////

// Reads indices into uint16_t or vind_t, by ind_stride. An index that doesn't
// point at a vertex becomes 0, rather than wrapping when it narrows.
static void gltf_read_indices(const cgltf_accessor *accessor, void *out_inds, int32_t ind_stride, uint32_t vert_count) {
	const uint8_t *buff   = gltf_accessor_data(accessor);
	cgltf_size     count  = accessor->count;
	uint16_t      *out_16 = (uint16_t*)out_inds;
	vind_t        *out_32 = (vind_t  *)out_inds;

	// The file's indices are usually already the width we want
	bool dense = buff != nullptr && !accessor->is_sparse;
	if (dense && accessor->component_type == cgltf_component_type_r_16u && ind_stride == 2 && accessor->stride == 2) {
		memcpy(out_inds, buff, count * sizeof(uint16_t));
	} else if (dense && accessor->component_type == cgltf_component_type_r_32u && ind_stride == 4 && accessor->stride == 4) {
		memcpy(out_inds, buff, count * sizeof(vind_t));
	} else if (ind_stride == 2) {
		for (cgltf_size i = 0; i < count; i++) {
			cgltf_size index = cgltf_accessor_read_index(accessor, i);
			out_16[i] = index < vert_count ? (uint16_t)index : 0;
		}
	} else {
		for (cgltf_size i = 0; i < count; i++)
			out_32[i] = (vind_t)cgltf_accessor_read_index(accessor, i);
	}
}

///////////////////////////////////////////

// Loads a triangle primitive from the file's accessors straight into a
// packed vertex format. Null means it needs the vert_t loader instead.
static mesh_t gltf_parsemesh_packed(cgltf_primitive *p, vert_storage_t storage, gltf_warnings_t *warnings) {
	if (p->type != cgltf_primitive_type_triangles) return nullptr;

	const cgltf_accessor *pos = nullptr, *norm = nullptr, *uv = nullptr, *col = nullptr;
	for (size_t a = 0; a < p->attributes_count; a++) {
		cgltf_attribute *attr = &p->attributes[a];
		if (attr->index != 0) continue;
		switch (attr->type) {
		case cgltf_attribute_type_position: pos  = attr->data; break;
		case cgltf_attribute_type_normal:   norm = attr->data; break;
		case cgltf_attribute_type_texcoord: uv   = attr->data; break;
		case cgltf_attribute_type_color:    col  = attr->data; break;
		default: break;
		}
	}
	// Missing normals get generated by the vert_t loader
	if (pos == nullptr || norm == nullptr || pos->count == 0) return nullptr;
	if (norm->count < pos->count || (uv && uv->count < pos->count) || (col && col->count < pos->count)) return nullptr;

	int32_t       vert_count = (int32_t)pos->count;
	gltf_stream_t s_pos      = gltf_stream_floats(pos,  3);
	gltf_stream_t s_norm     = gltf_stream_floats(norm, 3);
	gltf_stream_t s_uv       = uv  ? gltf_stream_floats(uv, 2) : gltf_stream_t{};
	gltf_stream_t s_col      = col ? gltf_stream_colors(col)   : gltf_stream_t{};

	mesh_t result = nullptr;
	if (s_pos.data != nullptr && s_norm.data != nullptr) {
		// Automatic storage picks its uv format from the range of the uvs,
		// which the file often has as the accessor's min and max.
		int32_t format_id = storage.format;
		if (storage.automatic && format_id == VERT_FORMAT_PACKED && s_uv.data != nullptr) {
			bool fits = uv->has_min && uv->has_max && s_uv.owned == nullptr
				? vert_format_uv_range_fits(vec2{ uv->min[0], uv->min[1] }, vec2{ uv->max[0], uv->max[1] })
				: vert_format_uvs_fit_unorm(s_uv.data, s_uv.stride, vert_count);
			if (!fits) format_id = VERT_FORMAT_PACKED_F16;
		}

		vert_packed_t *verts   = sk_malloc_t(vert_packed_t, vert_count);
		vert_streams_t streams = {
			s_pos .data, s_pos .stride,
			s_norm.data, s_norm.stride,
			s_uv  .data, s_uv  .stride,
			s_col .data, s_col .stride };
		vert_format_pack_streams(streams, verts, vert_count, format_id == VERT_FORMAT_PACKED_F16);

		int32_t ind_stride = vert_count <= 65536 ? sizeof(uint16_t) : sizeof(vind_t);
		int32_t ind_count  = p->indices != nullptr ? (int32_t)p->indices->count : vert_count;
		void   *inds       = sk_malloc(ind_count * ind_stride);
		if (p->indices != nullptr) {
			gltf_read_indices(p->indices, inds, ind_stride, vert_count);
		} else if (ind_stride == 2) {
			for (int32_t i = 0; i < ind_count; i++) ((uint16_t*)inds)[i] = (uint16_t)i;
		} else {
			for (int32_t i = 0; i < ind_count; i++) ((vind_t  *)inds)[i] = (vind_t  )i;
		}

		// Float positions always come with their bounds in the file
		bool file_bounds = pos->has_min && pos->has_max && s_pos.owned == nullptr;
		result = mesh_create_fmt(storage.format, storage.automatic);
		if (file_bounds) {
			vec3 min = { pos->min[0], pos->min[1], pos->min[2] };
			vec3 max = { pos->max[0], pos->max[1], pos->max[2] };
			mesh_set_bounds(result, bounds_t{ (min + max) * 0.5f, max - min });
		}
		mesh_set_data_owned(result, format_id, verts, vert_count, inds, ind_count, ind_stride, !file_bounds);

		for (size_t a = 0; a < p->attributes_count; a++) {
			cgltf_attribute *attr = &p->attributes[a];
			if (attr->index == 0) continue;
			const char *name =
				attr->type == cgltf_attribute_type_position ? "position" :
				attr->type == cgltf_attribute_type_normal   ? "normal"   :
				attr->type == cgltf_attribute_type_texcoord ? "uv"       :
				attr->type == cgltf_attribute_type_color    ? "color"    : nullptr;
			if (name != nullptr)
				gltf_add_warning(warnings, "Too many vertex <~YLW>%s<~clr> channels! Only one supported, the rest will be ignored.", name);
		}
	}

	sk_free(s_pos .owned);
	sk_free(s_norm.owned);
	sk_free(s_uv  .owned);
	sk_free(s_col .owned);
	return result;
}

///////////////////////////////////////////

// A custom vertex format is also a request, components beyond what vert_t
// has get filled from the file when the format asks for them.
static bool gltf_format_wants(vert_storage_t storage, vert_semantic_ semantic, int32_t slot) {
	return storage.format >= VERT_FORMAT_BUILTIN_COUNT && vert_format_semantic_offset(storage.format, semantic, slot, nullptr, nullptr) >= 0;
}

///////////////////////////////////////////

static void gltf_attr_to_component(const cgltf_accessor *accessor, int32_t format_id, void *verts, int32_t vert_count, vert_semantic_ semantic, int32_t slot) {
	if (vert_format_semantic_offset(format_id, semantic, slot, nullptr, nullptr) < 0)
		return;

	uint32_t   stride     = vert_format_get_stride(format_id);
	cgltf_size components = cgltf_num_components(accessor->type);
	cgltf_size count      = accessor->count < (cgltf_size)vert_count ? accessor->count : (cgltf_size)vert_count;
	for (cgltf_size i = 0; i < count; i++) {
		// A vec3 color has no alpha of its own, and that should be opaque
		cgltf_float v[16] = { 0, 0, 0, semantic == vert_semantic_color ? 1.0f : 0.0f };
		cgltf_accessor_read_float(accessor, i, v, components);
		vert_format_encode(format_id, (uint8_t*)verts + i * stride, semantic, slot, vec4{ v[0], v[1], v[2], v[3] });
	}
}

///////////////////////////////////////////

mesh_t gltf_parsemesh(cgltf_mesh *mesh, int node_id, int primitive_id, const char *filename, vert_storage_t storage, gltf_warnings_t *warnings) {
	profiler_zone();
	cgltf_mesh      *m = mesh;
	cgltf_primitive *p = &m->primitives[primitive_id];

	if (!gltf_can_parse_primitive(p)) {
		if (p->has_draco_mesh_compression) gltf_add_warning(warnings, "GLTF Draco mesh couldn't be decoded");
		else                               gltf_add_warning(warnings, "Unimplemented GLTF primitive mode: %d", p->type);
		return nullptr;
	}

	char id[512];
	snprintf(id, sizeof(id), "%s/mesh/%d_%d_%s", filename, node_id, primitive_id, m->name);
	mesh_t result = mesh_find(id);
	if (result != nullptr) {
		return result;
	}

	// The lightmap shader reads its second uv from the normal, which the
	// packed formats can't carry.
	if (storage.format <= VERT_FORMAT_PACKED_F16 && !gltf_material_is_lightmap(p->material)) {
		result = gltf_parsemesh_packed(p, storage, warnings);
		if (result != nullptr) {
			assets_claim_id((void**)&result, id);
			return result;
		}
	}

	vert_t *verts = nullptr;
	int32_t vert_count = 0;

	bool has_normals      = false;
	bool has_lightmap_uvs = false;
	for (size_t a = 0; a < p->attributes_count; a++) {
		cgltf_attribute* attr = &p->attributes[a];
		const uint8_t*   buff = gltf_accessor_data(attr->data);
		
		// Make sure we have memory for our verts
		if (vert_count < (int32_t)attr->data->count) {
			vert_count = (int32_t)attr->data->count;
			verts      = sk_realloc_t(vert_t, verts, vert_count);
			for (int32_t i = 0; i < vert_count; i++) {
				verts[i] = vert_t{ vec3_zero, vec3_zero, vec2_zero, {255,255,255,255} };
			}
		}

		// Check what info is in this attribute, and copy it over to our mesh
		if (attr->type == cgltf_attribute_type_position) {
			if (attr->index != 0) {
				gltf_add_warning(warnings, "Too many vertex <~YLW>%s<~clr> channels! Only one supported, the rest will be ignored.", "position");
			} else gltf_view_to_vert_f(verts, sizeof(vert_t), offsetof(vert_t, pos), 3, attr->data);
		} else if (attr->type == cgltf_attribute_type_normal && has_lightmap_uvs == false) {
			has_normals = true;
			if (attr->index != 0) {
				gltf_add_warning(warnings, "Too many vertex <~YLW>%s<~clr> channels! Only one supported, the rest will be ignored.", "normal");
			} else gltf_view_to_vert_f(verts, sizeof(vert_t), offsetof(vert_t, norm), 3, attr->data);
		} else if (attr->type == cgltf_attribute_type_texcoord) {
			if (attr->index == 1 && gltf_material_is_lightmap(p->material)) {
				// If this is lightmapped, we don't need normals and can just pack our data in there.
				gltf_view_to_vert_f(verts, sizeof(vert_t), offsetof(vert_t, norm), 3, attr->data);
				has_lightmap_uvs = true;
			} else if (attr->index != 0) {
				if (!gltf_format_wants(storage, vert_semantic_texcoord, attr->index))
					gltf_add_warning(warnings, "Too many vertex <~YLW>%s<~clr> channels! Only one supported, the rest will be ignored.", "uv");
			} else gltf_view_to_vert_f(verts, sizeof(vert_t), offsetof(vert_t, uv), 2, attr->data);
		} else if (attr->type == cgltf_attribute_type_color) {
			if (attr->index != 0) {
				if (!gltf_format_wants(storage, vert_semantic_color, attr->index))
					gltf_add_warning(warnings, "Too many vertex <~YLW>%s<~clr> channels! Only one supported, the rest will be ignored.", "color");
			} else if (buff && !attr->data->is_sparse && attr->data->component_type == cgltf_component_type_r_8u && attr->data->type == cgltf_type_vec4) {
				// Ideal case is vec4 uint8_t colors
				for (size_t v = 0; v < attr->data->count; v++) {
					color32 *col = (color32 *)(buff + (attr->data->stride * v));
					verts[v].col = *col;
				}
			} else if (buff && !attr->data->is_sparse && attr->data->component_type == cgltf_component_type_r_32f && attr->data->type == cgltf_type_vec4) {
				// vec4 float colors are also pretty straightforward
				for (size_t v = 0; v < attr->data->count; v++) {
					color128 *col = (color128 *)(buff + (attr->data->stride * v));
					verts[v].col = color_to_32(*col);
				}
			} else {
				// For everything else, we'll just load them as floats, and
				// then convert down to color32
				size_t       count  = cgltf_accessor_unpack_floats(attr->data, nullptr, 0);
				cgltf_float *floats = sk_malloc_t(cgltf_float, count);
				cgltf_accessor_unpack_floats(attr->data, floats, count);

				if (attr->data->type == cgltf_type_vec4) {
					for (size_t v = 0; v < attr->data->count; v++) {
						color128 *col = (color128 *)&floats[v * 4];
						verts[v].col = color_to_32(*col);
					}
				} else if (attr->data->type == cgltf_type_vec3) {
					for (size_t v = 0; v < attr->data->count; v++) {
						cgltf_float *col = (cgltf_float *)&floats[v * 3];
						verts[v].col = color_to_32({ col[0], col[1], col[2], 1 });
					}
				} else {
					gltf_add_warning(warnings, "Unimplemented vertex color type: %d", attr->data->type);
				}
				sk_free(floats);
			}
		}
	}

	// Now grab the mesh indices
	
	size_t  ind_count = 0;
	vind_t *inds      = nullptr;
	if (p->indices == nullptr) {
		// No indices listed, create indices that map to one index per vertex
		if (p->type == cgltf_primitive_type_triangles) {
			ind_count = vert_count;
			inds      = sk_malloc_t(vind_t, ind_count);
			for (size_t i = 0; i < ind_count; i++) {
				inds[i] = (vind_t)i;
			}
		}
	} else {
		// Extract indices from the index buffer
		ind_count = p->indices->count;
		inds      = sk_malloc_zero_t(vind_t, ind_count);

		if (cgltf_accessor_unpack_indices(p->indices, inds, sizeof(vind_t), ind_count) != ind_count)
			gltf_add_warning(warnings, "Sparse or missing vertex indices aren't supported");
	}

	if (!has_normals && p->type == cgltf_primitive_type_triangles) {
		mesh_calculate_normals(VERT_FORMAT_VERT, verts, vert_count, inds, (int32_t)ind_count);
	}

	/*uint32_t* remap = sk_malloc_t(uint32_t, vert_count);
	size_t    final_vertex_count = meshopt_generateVertexRemap(remap, inds, ind_count, verts, vert_count, sizeof(vert_t));
	vert_t*   final_verts        = sk_malloc_t(vert_t, final_vertex_count);

	meshopt_remapIndexBuffer   (inds, inds, ind_count, &remap[0]);
	meshopt_remapVertexBuffer  (final_verts, &verts[0], vert_count, sizeof(vert_t), &remap[0]);
	meshopt_optimizeVertexCache(inds, inds, ind_count, final_vertex_count);
	meshopt_optimizeOverdraw   (inds, inds, ind_count, &final_verts[0].pos.x, final_vertex_count, sizeof(vert_t), 1.05f);
	meshopt_optimizeVertexFetch(final_verts, inds, ind_count, final_verts,    final_vertex_count, sizeof(vert_t));
	
	result = mesh_create();
	mesh_set_data(result, final_verts, final_vertex_count, inds, (int32_t)ind_count);

	sk_free(final_verts);
	sk_free(remap);
	*/

	// The lightmap shader reads its second uv from the normal, and only the
	// full vert_t layout can carry that.
	if (has_lightmap_uvs) storage = { VERT_FORMAT_VERT, false };

	result = mesh_create_fmt(storage.format, storage.automatic);
	if (storage.format < VERT_FORMAT_BUILTIN_COUNT) {
		mesh_set_data_auto(result, verts, vert_count, inds, (int32_t)ind_count, mesh_data_calc_bounds);
	} else {
		void *custom = sk_malloc(vert_count * vert_format_get_stride(storage.format));
		vert_format_convert(VERT_FORMAT_VERT, verts, storage.format, custom, vert_count);
		for (size_t a = 0; a < p->attributes_count; a++) {
			cgltf_attribute *attr = &p->attributes[a];
			switch (attr->type) {
			case cgltf_attribute_type_tangent:  gltf_attr_to_component(attr->data, storage.format, custom, vert_count, vert_semantic_tangent,      attr->index); break;
			case cgltf_attribute_type_joints:   gltf_attr_to_component(attr->data, storage.format, custom, vert_count, vert_semantic_blendindices, attr->index); break;
			case cgltf_attribute_type_weights:  gltf_attr_to_component(attr->data, storage.format, custom, vert_count, vert_semantic_blendweight,  attr->index); break;
			case cgltf_attribute_type_texcoord: if (attr->index != 0) gltf_attr_to_component(attr->data, storage.format, custom, vert_count, vert_semantic_texcoord, attr->index); break;
			case cgltf_attribute_type_color:    if (attr->index != 0) gltf_attr_to_component(attr->data, storage.format, custom, vert_count, vert_semantic_color,    attr->index); break;
			default: break;
			}
		}

		int32_t                 component_count = 0;
		const vert_component_t *components      = vert_format_get_components(storage.format, &component_count);
		if (vert_count <= 65536 && ind_count > 0) {
			uint16_t *narrow = sk_malloc_t(uint16_t, ind_count);
			mesh_narrow_inds(inds, narrow, (int32_t)ind_count, vert_count);
			mesh_set_data_as(result, components, component_count, custom, vert_count, vert_fmt_u16, narrow, (int32_t)ind_count, mesh_data_calc_bounds);
			sk_free(narrow);
		} else {
			mesh_set_data_as(result, components, component_count, custom, vert_count, vert_fmt_u32, inds, (int32_t)ind_count, mesh_data_calc_bounds);
		}
		sk_free(custom);
	}
	assets_claim_id((void**)&result, id);
	sk_free(verts);
	sk_free(inds );

	return result;
}

///////////////////////////////////////////

// Exporters can point several images at the same bytes, and those should all
// share the first image's texture.
size_t gltf_image_canonical(cgltf_data *data, size_t index) {
	const cgltf_buffer_view *view = data->images[index].buffer_view;
	if (view == nullptr) return index;

	for (size_t i = 0; i < index; i++) {
		const cgltf_buffer_view *other = data->images[i].buffer_view;
		if (other != nullptr &&
			other->buffer == view->buffer &&
			other->offset == view->offset &&
			other->size   == view->size)
			return i;
	}
	return index;
}

///////////////////////////////////////////

void gltf_imagename(cgltf_data *data, cgltf_image *image, const char *filename, char *dest, int dest_length) {
	if (image->uri != nullptr && strncmp(image->uri, "data:", 5) != 0 && strstr(image->uri, "://") == nullptr) {
		char *last1 = strrchr((char *)filename, '/');
		char *last2 = strrchr((char *)filename, '\\');
		char *last  = (char*)maxi((uint64_t)last1, (uint64_t)last2);
		if (last == nullptr) {
			snprintf(dest, dest_length, "%s", image->uri);
		} else {
			snprintf(dest, dest_length, "%.*s/%s", (int)(last - filename), filename, image->uri);
		}
		return;
	}

	for (size_t i = 0; i < data->images_count; i++) {
		if (&data->images[i] == image) {
			snprintf(dest, dest_length, "%s/tex/%d", filename, (int)gltf_image_canonical(data, i));
			return;
		}
	}

	snprintf(dest, dest_length, "%s/unknown_image", filename);
}


///////////////////////////////////////////

void gltf_apply_sampler(tex_t to_tex, cgltf_sampler *sampler) {
	if (sampler == nullptr) return;

	tex_sample_ sample = tex_get_sample(to_tex);
	switch (sampler->mag_filter) {
	case cgltf_filter_type_nearest:
	case cgltf_filter_type_nearest_mipmap_nearest:
	case cgltf_filter_type_nearest_mipmap_linear:
		sample = tex_sample_point;
		break;
	default:
		sample = tex_sample_linear;
		break;
	}

	tex_address_ address = tex_get_address(to_tex);
	switch (sampler->wrap_s) {
	case cgltf_wrap_mode_clamp_to_edge:   address = tex_address_clamp;  break;
	case cgltf_wrap_mode_mirrored_repeat: address = tex_address_mirror; break;
	case cgltf_wrap_mode_repeat:          address = tex_address_wrap;   break;
	}
	tex_set_options(to_tex, sample, address);
}

///////////////////////////////////////////

// Decodes a base64 data URI into a newly allocated buffer. Returns
// true on success. The caller must free the returned buffer with
// sk_free.
bool gltf_decode_data_uri(const char *uri, void **out_data, size_t *out_size) {
	if (uri == nullptr || strncmp(uri, "data:", 5) != 0)
		return false;

	const char *comma = strchr(uri, ',');
	if (!comma || comma - uri < 7 || strncmp(comma - 7, ";base64", 7) != 0)
		return false;

	const char *base64      = comma + 1;
	size_t      base64_len  = strlen(base64);
	size_t      decoded_size = base64_len - base64_len / 4;
	if (base64_len >= 2) {
		decoded_size -= base64[base64_len - 2] == '=';
		decoded_size -= base64[base64_len - 1] == '=';
	}

	cgltf_options options = {};
	options.memory.alloc_func = [](void *, cgltf_size size) { return sk_malloc(size); };
	options.memory.free_func  = [](void *, void*      data) { sk_free(data); };
	if (cgltf_load_buffer_base64(&options, decoded_size, base64, out_data) != cgltf_result_success)
		return false;

	*out_size = decoded_size;
	return true;
}

///////////////////////////////////////////

// Resolves image data from a cgltf_image into a pointer+size or
// filename. Returns false if the image can't be resolved. When
// out_data is non-null, the data either points into the glTF buffer
// (buffer_view case, not owned) or is a new allocation (base64 case,
// caller must free). Check image->buffer_view to distinguish.
bool gltf_resolve_image(cgltf_data *data, cgltf_image *image, const char *filename, void **out_data, size_t *out_size, char *out_filename, int32_t out_filename_size) {
	*out_data = nullptr;
	*out_size = 0;

	if (image->buffer_view != nullptr && image->buffer_view->buffer->data != nullptr) {
		*out_data = (void*)((uint8_t*)image->buffer_view->buffer->data + image->buffer_view->offset);
		*out_size = image->buffer_view->size;
		return true;
	} else if (gltf_decode_data_uri(image->uri, out_data, out_size)) {
		return true;
	} else if (image->uri != nullptr && strstr(image->uri, "://") == nullptr) {
		gltf_imagename(data, image, filename, out_filename, out_filename_size);
		return true;
	}
	return false;
}

///////////////////////////////////////////

tex_t gltf_parsetexture(cgltf_data* data, cgltf_texture *tex, const char *filename, tex_data_ flags, int32_t priority, gltf_warnings_t* warnings, tex_t fallback = nullptr) {
	cgltf_image *image = tex->has_basisu
		? tex->basisu_image
		: tex->image;
	if (image == nullptr) {
		return nullptr;
	}

	// Check if we've already loaded this image
	char id[512];
	gltf_imagename(data, image, filename, id, 512);
	tex_t result = tex_find(id);
	if (result != nullptr) {
		return result;
	}

	void   *img_data = nullptr;
	size_t  img_size = 0;
	if (!gltf_resolve_image(data, image, filename, &img_data, &img_size, id, 512))
		return nullptr;

	if (img_data != nullptr) {
		result = tex_create_mem(id, img_data, img_size, flags, priority);
		// Free base64-decoded data (tex_create_mem copies it).
		// Buffer view pointers are into the cgltf buffer, not ours.
		if (image->buffer_view == nullptr)
			sk_free(img_data);
		if (result == nullptr)
			gltf_add_warning(warnings, "Couldn't load texture: %s", image->name);
	} else if (image->uri != nullptr && strstr(image->uri, "://") == nullptr) {
		// If it's a file path to an external image file
		result = tex_create_file(id, flags, priority);
	}
	if (result != nullptr) {
		gltf_apply_sampler(result, tex->sampler);
		if (fallback != nullptr)
			tex_set_fallback(result, fallback);
	}

	return result;
}

///////////////////////////////////////////

void gltf_set_material_transform(material_t material, const cgltf_texture_view *view) {
	if (view->has_transform == false || material_has_param(material, "tex_trans", material_param_vector4) == false)
		return;

	material_set_vector4(material, "tex_trans", {
		view->transform.offset[0],
		view->transform.offset[1],
		view->transform.scale[0],
		view->transform.scale[1] });
}

///////////////////////////////////////////

static void gltf_material_id(char *id, size_t id_size, const char *filename, cgltf_material *material) {
	if      (material == nullptr)        snprintf(id, id_size, "%s/mat/null", filename);
	else if (material->name == nullptr)  snprintf(id, id_size, "%s/mat/%u", filename, hash_fnv32_data(material, sizeof(cgltf_material)));
	else                                 snprintf(id, id_size, "%s/mat/%s", filename, material->name);
}

///////////////////////////////////////////

void gltf_parsematerial_textures(cgltf_data *data, cgltf_material *material, const char *filename, int32_t priority, tex_data_ tex_flags, gltf_warnings_t *warnings) {
	if (material == nullptr) return;

	char id[512];
	gltf_material_id(id, sizeof(id), filename, material);
	material_t result = material_find(id);
	if (result == nullptr) return;

	bool is_lightmap  = gltf_material_is_lightmap    (material);
	bool hacked_unlit = gltf_material_is_hacked_unlit(material);

	const int32_t pri_diffuse   = priority;
	const int32_t pri_occlusion = priority + 1;
	const int32_t pri_emission  = priority + 2;
	const int32_t pri_detail    = priority + 3;

	// Content comes from the slot, the model only picks the compression.
	const tex_data_ flags_color  = tex_flags | tex_data_srgb;
	const tex_data_ flags_data   = tex_flags;
	const tex_data_ flags_normal = tex_flags | tex_data_normal;

	cgltf_texture *tex = nullptr;
	if (material->has_pbr_metallic_roughness) {
		tex = material->pbr_metallic_roughness.base_color_texture.texture;
		if (tex != nullptr && material_has_param(result, "diffuse", material_param_texture)) {
			gltf_set_material_transform(result, &material->pbr_metallic_roughness.base_color_texture);
			tex_t slot_default = material_get_default_tex(result, "diffuse");
			tex_t parse_tex    = gltf_parsetexture(data, tex, filename, flags_color, pri_diffuse, warnings, slot_default);
			tex_release(slot_default);
			if (parse_tex != nullptr) {
				material_set_texture(result, "diffuse", parse_tex);
				tex_release(parse_tex);
			}
		}

		tex = material->pbr_metallic_roughness.metallic_roughness_texture.texture;
		if (tex != nullptr && material_has_param(result, "metal", material_param_texture)) {
			tex_t slot_default = material_get_default_tex(result, "metal");
			tex_t parse_tex    = gltf_parsetexture(data, tex, filename, flags_data, pri_detail, warnings, slot_default);
			tex_release(slot_default);
			if (parse_tex != nullptr) {
				material_set_texture(result, "metal", parse_tex);
				tex_release(parse_tex);
			}
		}
	} else if (material->has_pbr_specular_glossiness) {
		tex = material->pbr_specular_glossiness.diffuse_texture.texture;
		if (tex != nullptr && material_has_param(result, "diffuse", material_param_texture)) {
			gltf_set_material_transform(result, &material->pbr_specular_glossiness.diffuse_texture);
			tex_t slot_default = material_get_default_tex(result, "diffuse");
			tex_t parse_tex    = gltf_parsetexture(data, tex, filename, flags_color, pri_diffuse, warnings, slot_default);
			tex_release(slot_default);
			if (parse_tex != nullptr) {
				material_set_texture(result, "diffuse", parse_tex);
				tex_release(parse_tex);
			}
		}
	}

	tex = material->normal_texture.texture;
	if (tex != nullptr && material_has_param(result, "normal", material_param_texture)) {
		tex_t slot_default = material_get_default_tex(result, "normal");
		tex_t parse_tex    = gltf_parsetexture(data, tex, filename, flags_normal, pri_detail, warnings, slot_default);
		tex_release(slot_default);
		if (parse_tex != nullptr) {
			material_set_texture(result, "normal", parse_tex);
			tex_release(parse_tex);
		}
	}

	tex = material->occlusion_texture.texture;
	const char* param = is_lightmap ? "lightmap" : "occlusion";
	if (tex != nullptr && material_has_param(result, param, material_param_texture)) {
		tex_t slot_default = material_get_default_tex(result, param);
		tex_t parse_tex    = gltf_parsetexture(data, tex, filename, is_lightmap ? flags_color : flags_data, pri_occlusion, warnings, slot_default);
		tex_release(slot_default);
		if (parse_tex != nullptr) {
			material_set_texture(result, param, parse_tex);
			tex_release(parse_tex);
		}
	}

	tex = material->emissive_texture.texture;
	param = (is_lightmap || hacked_unlit) ? "diffuse" : "emission";
	if (tex != nullptr && material_has_param(result, param, material_param_texture)) {
		gltf_set_material_transform(result, &material->emissive_texture);
		int32_t pri_emissive = hacked_unlit ? pri_diffuse : pri_emission;
		tex_t   slot_default = material_get_default_tex(result, param);
		tex_t   parse_tex    = gltf_parsetexture(data, tex, filename, flags_color, pri_emissive, warnings, slot_default);
		tex_release(slot_default);
		if (parse_tex != nullptr) {
			material_set_texture(result, param, parse_tex);
			tex_release(parse_tex);
		}
	}

	material_release(result);
}

///////////////////////////////////////////

material_t gltf_parsematerial(cgltf_data *data, cgltf_material *material, const char *filename, shader_t shader, gltf_warnings_t *warnings) {
	// Check if we've already loaded this material
	char id[512];
	gltf_material_id(id, sizeof(id), filename, material);
	material_t result = material_find(id);
	if (result != nullptr) {
		return result;
	}

	// Detect "hacked PBR" unlit: black base color, no diffuse texture,
	// but has an emissive texture. This is a common workaround for
	// exporters that don't support KHR_materials_unlit.
	bool hacked_unlit = gltf_material_is_hacked_unlit(material);

	// Use the shader that was provided, or pick a shader based on the
	// material's attributes.
	if (shader != nullptr) {
		result = material_create(shader);
	} else {
		if (material == nullptr) {
			result = material_copy_id(default_id_material);
		} else if (gltf_material_is_lightmap(material)) {
			shader_t lightmap = shader_find(default_id_shader_lightmap);
			result = material_create(lightmap);
			shader_release(lightmap);
		} else if (material->unlit || hacked_unlit) {
			result = material->alpha_mode == cgltf_alpha_mode_mask
				? material_copy_id(default_id_material_unlit_clip)
				: material_copy_id(default_id_material_unlit);
		} else if (material->has_pbr_metallic_roughness) {
			result = material->alpha_mode == cgltf_alpha_mode_mask
				? material_copy_id(default_id_material_pbr_clip)
				: material_copy_id(default_id_material_pbr);
		} else {
			result = material_copy_id(default_id_material);
		}
	}

	// If we failed to create a material, we can just stop here
	if (result == nullptr)
		return nullptr;

	// If we don't actually have material information, ditch out here using
	// the base material's defaults
	if (material == nullptr) {
		assets_claim_id((void**)&result, id);
		return result;
	}

	if (material->has_pbr_specular_glossiness) {
		gltf_add_warning(warnings, "StereoKit doesn't fully support specular/glossy PBR yet.");

		float *c = material->pbr_specular_glossiness.diffuse_factor;
		if (material_has_param(result, "color", material_param_color128))
			material_set_color(result, "color", color_to_gamma({ c[0], c[1], c[2], c[3] }));
	} else if (hacked_unlit) {
		// Hacked unlit uses emissive factor as the tint color instead
		// of the black base color.
		float *e = material->emissive_factor;
		float  a = material->pbr_metallic_roughness.base_color_factor[3];
		if (material_has_param(result, "color", material_param_color128))
			material_set_color(result, "color", color_to_gamma({ e[0], e[1], e[2], a }));
	} else {
		// pbrMetallicRoughness is the default material model per the GLTF
		// spec, so we always read its properties even when the block isn't
		// explicitly present (cgltf defaults to zeroes, GLTF spec defaults
		// to white/1.0, but explicit values should be respected).
		float *c = material->pbr_metallic_roughness.base_color_factor;
		if (material_has_param(result, "color", material_param_color128))
			material_set_color(result, "color", color_to_gamma({ c[0], c[1], c[2], c[3] }));

		if (material_has_param(result, "metallic",  material_param_float))
			material_set_float(result, "metallic",  material->pbr_metallic_roughness.metallic_factor);
		if (material_has_param(result, "roughness", material_param_float))
			material_set_float(result, "roughness", material->pbr_metallic_roughness.roughness_factor);
	}
	if (material->double_sided)
		material_set_cull(result, cull_none);
	if (material->alpha_mode == cgltf_alpha_mode_blend)
		material_set_transparency(result, transparency_blend);
	if (material->alpha_mode == cgltf_alpha_mode_mask && material_has_param(result, "cutoff", material_param_float))
		material_set_float(result, "cutoff", material->alpha_cutoff);
	if (material_has_param  (result, "emission_factor", material_param_vector4))
		material_set_vector4(result, "emission_factor", { material->emissive_factor[0], material->emissive_factor[1], material->emissive_factor[2], 0 });

	assets_claim_id((void**)&result, id);
	return result;
}

///////////////////////////////////////////

anim_t gltf_parseanim(const cgltf_animation *anim, hashmap_t<cgltf_node*, model_node_id> *node_map, gltf_warnings_t *warnings) {
	anim_t result = {};
	result.name = anim->name ? string_copy(anim->name) : string_copy("(none)");

	for (size_t c = 0; c < anim->channels_count; c++) {
		cgltf_animation_channel* ch            = &anim->channels[c];
		model_node_id*           anim_node_ptr = node_map->get(ch->target_node);
		if (anim_node_ptr == nullptr) continue;

		anim_curve_t curve = {};
		curve.node_id = *anim_node_ptr;

		switch (ch->sampler->interpolation) {
		case cgltf_interpolation_type_linear:       curve.interpolation = anim_interpolation_linear; break;
		case cgltf_interpolation_type_step:         curve.interpolation = anim_interpolation_step;   break;
		case cgltf_interpolation_type_cubic_spline: curve.interpolation = anim_interpolation_cubic;  break;
		case cgltf_interpolation_type_max_enum: break;
		}
		switch (ch->target_path) {
		case cgltf_animation_path_type_translation: curve.applies_to = anim_element_translation; break;
		case cgltf_animation_path_type_rotation:    curve.applies_to = anim_element_rotation;    break;
		case cgltf_animation_path_type_scale:       curve.applies_to = anim_element_scale;       break;
		case cgltf_animation_path_type_weights:     curve.applies_to = anim_element_weights;     break;
		case cgltf_animation_path_type_invalid:
		case cgltf_animation_path_type_max_enum: continue;
		}

		// Sampling indexes values by keyframe, so the accessors must agree.
		size_t output_size = cgltf_accessor_unpack_floats(ch->sampler->output, nullptr, 0);
		size_t key_count   = cgltf_accessor_unpack_floats(ch->sampler->input,  nullptr, 0);
		size_t comps       = curve.applies_to == anim_element_rotation ? 4 : curve.applies_to == anim_element_weights ? 0 : 3;
		size_t expected    = key_count * comps * (curve.interpolation == anim_interpolation_cubic ? 3 : 1);
		if (key_count < 1 || key_count > INT32_MAX || ch->sampler->input->type != cgltf_type_scalar || (comps > 0 && output_size != expected)) {
			gltf_add_warning(warnings, "Malformed animation channel skipped");
			continue;
		}
		curve.keyframe_count  = (int32_t)key_count;
		curve.keyframe_times  = sk_malloc_t(float, curve.keyframe_count);
		curve.keyframe_values = sk_malloc(sizeof(float) * output_size);
		cgltf_accessor_unpack_floats(ch->sampler->input,                curve.keyframe_times,  curve.keyframe_count);
		cgltf_accessor_unpack_floats(ch->sampler->output, (cgltf_float*)curve.keyframe_values, output_size);

		if (result.duration < curve.keyframe_times[curve.keyframe_count-1])
			result.duration = curve.keyframe_times[curve.keyframe_count-1];

		// We only need to apply transform corrections to this if it's a root node!
		if (ch->target_node->parent == nullptr) {
			const int32_t skip   = curve.interpolation == anim_interpolation_cubic?3:1;
			const int32_t offset = curve.interpolation == anim_interpolation_cubic?1:0;

			switch (curve.applies_to) {
			case anim_element_translation: {
				vec3 *tr = (vec3*)curve.keyframe_values + offset;
				for (int32_t k = 0; k < curve.keyframe_count; k++)
					tr[k*skip] = matrix_transform_pt(gltf_orientation_correction, tr[k*skip]);
			} break;
			case anim_element_scale: {
				vec3 *sc = (vec3*)curve.keyframe_values + offset;
				for (int32_t k = 0; k < curve.keyframe_count; k++)
					sc[k*skip] = matrix_transform_dir(gltf_orientation_correction, sc[k*skip]);
			} break;
			case anim_element_rotation: {
				quat *rot = (quat*)curve.keyframe_values + offset;
				quat r = matrix_extract_rotation(gltf_orientation_correction);
				for (int32_t k = 0; k < curve.keyframe_count; k++)
					rot[k*skip] = rot[k*skip] * r;
			} break;
			case anim_element_weights: {
				gltf_add_warning(warnings, "Animated weights unsupported");
			}
			}
		}

		result.curves.add(curve);
	}

	return result;
}

///////////////////////////////////////////

matrix gltf_build_node_matrix(cgltf_node *curr) {
	matrix mat;
	if (!curr->has_matrix) {
		vec3   pos   = curr->has_translation ? vec3{ curr->translation[0], curr->translation[1], curr->translation[2] } : vec3_zero;
		vec3   scale = curr->has_scale       ? vec3{ curr->scale      [0], curr->scale      [1], curr->scale      [2] } : vec3_one;
		quat   rot   = curr->has_rotation    ? quat{ curr->rotation   [0], curr->rotation   [1], curr->rotation   [2], curr->rotation[3] } : quat_identity;
		mat = matrix_trs(pos, rot, scale);
	} else {
		memcpy(&mat, curr->matrix, sizeof(matrix));
	}
	return mat;
}

///////////////////////////////////////////

matrix gltf_build_world_matrix(cgltf_node *curr, cgltf_node *root) {
	return curr->parent == nullptr || curr == root 
		? gltf_build_node_matrix(curr)
		: gltf_build_node_matrix(curr) * gltf_build_world_matrix(curr->parent, root);
}

///////////////////////////////////////////

int32_t gltf_node_index(cgltf_data *data, cgltf_node *node) {
	return (int32_t)(((uint8_t*)node - (uint8_t*)data->nodes)/sizeof(cgltf_node));
}

///////////////////////////////////////////

void gltf_add_node(model_t model, shader_t shader, model_node_id parent, const char *filename, cgltf_data *data, cgltf_node *node, hashmap_t<cgltf_node*, model_node_id> *node_map, gltf_warnings_t *warnings) {
	model_node_id node_id = -1;

	matrix transform = gltf_build_node_matrix(node);
	if (parent == -1)
		transform = transform * gltf_orientation_correction;

	for (cgltf_size p = 0; node->mesh && p < node->mesh->primitives_count; p++) {
		cgltf_primitive *prim = &node->mesh->primitives[p];

		// Only assign a material if we can produce a mesh for this
		// primitive, otherwise the node ends up in the visuals list
		// with a material but no mesh.
		material_t material = gltf_can_parse_primitive(prim)
			? gltf_parsematerial(data, prim->material, filename, shader, warnings)
			: nullptr;

		// If we're splitting this node into multiple meshes, then add the
		// additional nodes as children of the first, which should help
		// preserve animations and such.
		model_node_id primitive_parent = parent;
		matrix        node_transform   = transform;
		if (node_id != -1) {
			primitive_parent = node_id;
			node_transform   = matrix_identity;
		}

		model_node_id new_node = model_node_add_child(model, primitive_parent, node->name, node_transform, nullptr, material);
		if (node_id == -1)
			node_id = new_node;

		material_release(material);
	}

	if (node_id == -1) {
		node_id = model_node_add_child(model, parent, node->name, transform, nullptr, nullptr);
	}
	node_map->set(node, node_id);

	// Copy the GLTF's extras into a dictionary
	if (node->extras.data) {
		gltf_parse_extras(model, node_id, node->extras.data, strlen(node->extras.data));
	}

	for (size_t i = 0; i < node->children_count; i++) {
		gltf_add_node(model, shader, node_id, filename, data, node->children[i], node_map, warnings);
	}
}

///////////////////////////////////////////

static cgltf_options gltf_make_options() {
	cgltf_options options = {};
	options.file.read = [](const struct cgltf_memory_options*, const struct cgltf_file_options*, const char* path, cgltf_size* size, void** data) {
		return platform_read_file_direct(path, data, size)
			? cgltf_result_success
			: cgltf_result_file_not_found;
	};
	options.file.release = [](const struct cgltf_memory_options*, const struct cgltf_file_options*, void* data, cgltf_size) {
		sk_free(data);
	};
	options.memory.alloc_func = [](void *, cgltf_size size) { return sk_malloc(size); };
	options.memory.free_func  = [](void *, void*      data) { sk_free(data); };
	return options;
}

///////////////////////////////////////////

bool modelfmt_gltf_metadata(model_t model, const char *filename, const void *file_data, size_t file_size, shader_t shader, int32_t priority, tex_data_, void **out_format_data) {
	profiler_zone();
	*out_format_data = nullptr;

	gltf_load_t *load = sk_malloc_zero_t(gltf_load_t, 1);
	load->options           = gltf_make_options();
	load->warnings.filename = filename;

	cgltf_result result = cgltf_parse(&load->options, file_data, file_size, &load->data);
	if (result != cgltf_result_success) {
		log_diagf("[%s] gltf parse err %d", filename, result);
		cgltf_free(load->data);
		sk_free(load);
		return false;
	}

	char* model_file = assets_file(filename);
	result = cgltf_load_buffers(&load->options, load->data, model_file);
	sk_free(model_file);
	if (result != cgltf_result_success) {
		log_diagf("[%s] gltf buffer load err %d", filename, result);
		cgltf_free(load->data);
		sk_free(load);
		return false;
	}

	if (!gltf_ranges_valid(load->data)) result = cgltf_result_data_too_short;
	else                                result = cgltf_validate(load->data);
	if (result != cgltf_result_success) {
		log_warnf("[%s] gltf invalid %d", filename, result);
		cgltf_free(load->data);
		sk_free(load);
		return false;
	}

	gltf_meshopt_decode(load->data);

	// A view still without bytes failed to decode, or was compressed by an
	// extension we can't decode
	for (cgltf_size i = 0; i < load->data->buffer_views_count; i++) {
		if (cgltf_buffer_view_data(&load->data->buffer_views[i]) != nullptr) continue;

		char required[256] = "";
		for (cgltf_size e = 0; e < load->data->extensions_required_count; e++) {
			size_t len = strlen(required);
			snprintf(required + len, sizeof(required) - len, "%s%s", e > 0 ? ", " : "", load->data->extensions_required[e]);
		}
		log_warnf("[%s] can't load: some buffer data is corrupt or needs a compression extension StereoKit doesn't support. Required extensions: %s", filename, required);
		cgltf_free(load->data);
		sk_free(load);
		return false;
	}

	// A primitive that fails to decode stays flagged, and is skipped with a warning
	draco_scratch_t draco_scratch = {};
	for (cgltf_size m = 0; m < load->data->meshes_count; m++) {
		cgltf_mesh *mesh = &load->data->meshes[m];
		for (cgltf_size i = 0; i < mesh->primitives_count; i++)
			if (mesh->primitives[i].has_draco_mesh_compression) gltf_draco_decode(load->data, &mesh->primitives[i], &draco_scratch);
	}
	draco_scratch_free(&draco_scratch);

	// Build the node hierarchy with materials (no textures) and no meshes
	for (cgltf_size i = 0; i < load->data->nodes_count; i++) {
		cgltf_node *n = &load->data->nodes[i];
		if (n->parent == nullptr)
			gltf_add_node(model, shader, -1, filename, load->data, n, &load->node_map, &load->warnings);
	}

	*out_format_data = load;
	return true;
}

///////////////////////////////////////////

bool modelfmt_gltf_meshes(model_t model, const char *filename, shader_t shader, int32_t priority, tex_data_ tex_flags, vert_storage_t storage, void *format_data) {
	profiler_zone();
	gltf_load_t *load = (gltf_load_t *)format_data;
	if (load == nullptr) return false;

	// Kick off async texture loads first so they overlap with mesh parsing
	for (cgltf_size i = 0; i < load->data->materials_count; i++) {
		gltf_parsematerial_textures(load->data, &load->data->materials[i], filename, priority, tex_flags & (tex_data_policy_mask | tex_data_blocking), &load->warnings);
	}

	// Parse meshes synchronously (we're already on an asset thread)
	for (cgltf_size i = 0; i < load->data->nodes_count; i++) {
		cgltf_node    *node        = &load->data->nodes[i];
		model_node_id *node_id_ptr = load->node_map.get(node);
		if (node->mesh == nullptr || node_id_ptr == nullptr) continue;

		int32_t       index   = (int32_t)(node - load->data->nodes);
		model_node_id node_id = *node_id_ptr;

		for (cgltf_size p = 0; p < node->mesh->primitives_count; p++) {
			mesh_t mesh = gltf_parsemesh(node->mesh, index, (int)p, filename, storage, &load->warnings);
			if (mesh == nullptr) continue;

			// For multi-primitive nodes, the first primitive is node_id,
			// subsequent ones are node_id+1, node_id+2, etc.
			model_node_id target_node = node_id + (model_node_id)p;
			model_node_set_mesh(model, target_node, mesh);

			// Cached meshes may already be skinned, and in use on other threads.
			if (node->skin && !mesh_has_skin(mesh))
				gltf_parseskin(mesh, node, (int)p, filename);

			mesh_release(mesh);
		}
	}

	// Load animations
	for (cgltf_size i = 0; i < load->data->animations_count; i++) {
		model->anim_data.anims.add(gltf_parseanim(&load->data->animations[i], &load->node_map, &load->warnings));
	}

	// Load skeletons/skins
	for (size_t i = 0; i < load->data->nodes_count; i++) {
		if (load->data->nodes[i].skin == nullptr) continue;
		cgltf_skin*    skin          =  load->data->nodes[i].skin;
		cgltf_node*    node          = &load->data->nodes[i];
		model_node_id* skin_node_ptr =  load->node_map.get(&load->data->nodes[i]);
		if (skin_node_ptr == nullptr) continue;

		for (cgltf_size p = 0; node->mesh && p < node->mesh->primitives_count; p++) {
			// Skip primitives whose skin was rejected, animation would skin them anyway.
			int32_t vis = model->nodes[*skin_node_ptr + (int)p].visual;
			if (vis < 0 || model->visuals[vis].mesh == nullptr || !mesh_has_skin(model->visuals[vis].mesh))
				continue;

			anim_skeleton_t skel = {};
			skel.bone_count       = (int32_t)skin->joints_count;
			skel.bone_to_node_map = sk_malloc_t(int32_t, skel.bone_count);
			skel.skin_node        = *skin_node_ptr + (int)p;
			for (int32_t b = 0; b < skel.bone_count; b++) {
				model_node_id *bone_ptr = load->node_map.get(skin->joints[b]);
				skel.bone_to_node_map[b] = bone_ptr ? *bone_ptr : -1;
			}
			model->anim_data.skeletons.add(skel);
		}
	}

	return true;
}

///////////////////////////////////////////

void modelfmt_gltf_free(void *format_data) {
	gltf_load_t *load = (gltf_load_t *)format_data;
	if (load == nullptr) return;
	load->warnings.hashes.free();
	load->node_map.free();
	cgltf_free(load->data);
	sk_free(load);
}

}