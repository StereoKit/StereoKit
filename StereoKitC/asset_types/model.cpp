#define _CRT_SECURE_NO_WARNINGS 1

// profiler.h must be included before sk_math.h to avoid SAL macro pollution
// (sal.h defines __valid, __in, etc. which break STL headers Tracy uses)
#include "../libraries/profiler.h"

#include "../sk_math.h"
#include "../sk_math_dx.h"
#include "../sk_memory.h"
#include "model.h"
#include "mesh.h"
#include "../systems/vert_format.h"
#include "../libraries/stref.h"
#include "../platforms/platform.h"

using namespace DirectX;

#include <stdio.h>
#include <string.h>
#include <float.h>

namespace sk {

///////////////////////////////////////////
// Async model loading infrastructure    //
///////////////////////////////////////////

enum model_format_ {
	model_format_gltf,
	model_format_obj,
	model_format_stl,
	model_format_ply,
	model_format_svg,
	model_format_none,
};

struct model_load_t {
	char*             filename;
	shader_t          shader;
	void*             file_data;
	size_t            file_size;
	asset_file_read_t file_read;
	int32_t           priority;
	tex_data_         tex_flags;
	model_format_     format;
	void*             format_data;
	vert_storage_t    storage; // default vertex format at request time
};

typedef bool (*modelfmt_metadata_fn)(model_t model, const char *filename, const void *file_data, size_t file_size, shader_t shader, int32_t priority, tex_data_ tex_flags, void **out_format_data);
typedef bool (*modelfmt_meshes_fn)  (model_t model, const char *filename, shader_t shader, int32_t priority, tex_data_ tex_flags, vert_storage_t storage, void *format_data);
typedef void (*modelfmt_free_fn)    (void *format_data);

struct model_fmt_t {
	modelfmt_metadata_fn metadata;
	modelfmt_meshes_fn   meshes;
	modelfmt_free_fn     free;
};

///////////////////////////////////////////

static const model_fmt_t model_format_fns[] = {
	{ modelfmt_gltf_metadata, modelfmt_gltf_meshes, modelfmt_gltf_free },
	{ modelfmt_obj_metadata,  modelfmt_obj_meshes,  modelfmt_obj_free  },
	{ modelfmt_stl_metadata,  modelfmt_stl_meshes,  modelfmt_stl_free  },
	{ modelfmt_ply_metadata,  modelfmt_ply_meshes,  modelfmt_ply_free  },
	{ modelfmt_svg_metadata,  modelfmt_svg_meshes,  modelfmt_svg_free  },
};

static model_format_ model_get_format(const char *filename) {
	if      (string_endswith(filename, ".glb",  false) ||
	         string_endswith(filename, ".gltf", false) ||
	         string_endswith(filename, ".vrm",  false)) return model_format_gltf;
	else if (string_endswith(filename, ".obj",  false)) return model_format_obj;
	else if (string_endswith(filename, ".stl",  false)) return model_format_stl;
	else if (string_endswith(filename, ".ply",  false)) return model_format_ply;
	else if (string_endswith(filename, ".svg",  false)) return model_format_svg;
	return model_format_none;
}

///////////////////////////////////////////

// Formats with a signature don't need an extension, the rest go by extension.
static model_format_ model_get_format_mem(const char *id, const void *data, size_t data_size) {
	const char *bytes = (const char *)data;
	if (data_size >= 4 && memcmp(bytes, "glTF", 4) == 0)                                           return model_format_gltf;
	if (data_size >= 4 && memcmp(bytes, "ply",  3) == 0 && (bytes[3] == '\n' || bytes[3] == '\r')) return model_format_ply;
	return model_get_format(id);
}

///////////////////////////////////////////

static asset_action_result_ model_load_file(asset_task_t *task, asset_header_t *, void *data) {
	profiler_zone();
	model_load_t *load = (model_load_t *)data;

	asset_read_ read = assets_task_read_file(task, load->filename, &load->file_read);
	if (read == asset_read_in_flight)
		return asset_action_wait;
	if (read == asset_read_failed) {
		log_warnf("Model file failed to load: %s", load->filename);
		return asset_action_fail;
	}
	load->file_data = load->file_read.data;
	load->file_size = load->file_read.size;
	load->file_read = {};
	return asset_action_done;
}

///////////////////////////////////////////

static asset_action_result_ model_load_metadata(asset_task_t *, asset_header_t *asset, void *data) {
	profiler_zone();
	model_t       model = (model_t)asset;
	model_load_t *load  = (model_load_t *)data;

	if (!model_format_fns[load->format].metadata(model, load->filename, load->file_data, load->file_size, load->shader, load->priority, load->tex_flags, &load->format_data)) {
		log_errf("Issue loading metadata for: %s", load->filename);
		return asset_action_fail;
	}

	model->header.state = asset_state_loaded_meta;
	return asset_action_done;
}

///////////////////////////////////////////

static asset_action_result_ model_load_meshes(asset_task_t *, asset_header_t *asset, void *data) {
	profiler_zone();
	model_t       model = (model_t)asset;
	model_load_t *load  = (model_load_t *)data;

	if (!model_format_fns[load->format].meshes(model, load->filename, load->shader, load->priority, load->tex_flags, load->storage, load->format_data)) {
		log_errf("Issue loading mesh data for: %s", load->filename);
		return asset_action_fail;
	}
	
	model_format_fns[load->format].free(load->format_data);
	sk_free                            (load->file_data);
	load->file_data   = nullptr;
	load->format_data = nullptr;

	model->header.state = asset_state_loaded;
	return asset_action_done;
}

///////////////////////////////////////////

static void model_load_free(asset_header_t *, void *data) {
	model_load_t *load = (model_load_t *)data;

	model_format_fns[load->format].free(load->format_data);
	sk_free                            (load->filename);
	sk_free                            (load->file_data);
	sk_free                            (load->file_read.data);
	vert_format_release                (load->storage.format);
	shader_release                     (load->shader);
	sk_free                            (load);
}

///////////////////////////////////////////

static void model_load_on_failure(asset_header_t *asset, void *) {
	((model_t)asset)->header.state = asset_state_error;
}

///////////////////////////////////////////

model_t model_create() {
	model_t result = (_model_t*)assets_allocate(asset_type_model);
	result->header.state      = asset_state_loaded;
	result->anim_inst.anim_id = -1;
	return result;
}

///////////////////////////////////////////

void model_set_id(model_t model, const char *id) {
	assets_set_id(&model->header, id);
}

///////////////////////////////////////////

const char* model_get_id(const model_t model) {
	return model->header.id_text;
}

///////////////////////////////////////////

model_t model_find(const char *id) {
	return (model_t)assets_find(id, asset_type_model);
}

///////////////////////////////////////////

model_t model_copy(model_t model) {
	profiler_zone();

	if (model == nullptr) {
		log_err("model_copy was provided a null model!");
		return nullptr;
	}
	assets_block_until(&model->header, asset_state_loaded);

	model_t result = (model_t)assets_allocate(asset_type_model);
	result->header.state = asset_state_loaded;
	result->visuals      = model->visuals.copy();
	result->nodes        = model->nodes  .copy();
	result->bounds       = model->bounds;
	result->nodes_used   = model->nodes_used;
	result->anim_inst.anim_id = -1;
	for (int32_t i = 0; i < result->visuals.count; i++) {
		model_visual_t* vis = &result->visuals[i];
		if (vis->material) material_addref(vis->material);
		if (vis->mesh    ) mesh_addref    (vis->mesh);
	}
	for (int32_t i = 0; i < result->nodes.count; i++) {
		model_node_t*       node = &result->nodes[i];
		dictionary_t<char*> src  = node->info;
		node->name = string_copy(node->name);
		node->info = {};
		for (int32_t e = 0; e < src.capacity; e++) {
			if (src.items[e].hash != 0) node->info.set(src.items[e].key, string_copy(src.items[e].value));
		}
	}

	// If the original Model is animating, we want to set this Model up with
	// the original meshes, not the active, modified meshes.
	if (model->anim_inst.skinned_meshes != nullptr) {
		for (int32_t i = 0; i < model->anim_inst.skinned_mesh_count; i++) {
			model_node_id   node = model->anim_data.skeletons[i].skin_node;
			model_visual_t* vis  = &result->visuals[result->nodes[node].visual];

			mesh_t old_mesh = vis->mesh;
			vis->mesh = model->anim_inst.skinned_meshes[i].original_mesh;
			mesh_addref (vis->mesh);
			mesh_release(old_mesh);
		}
	}
	result->anim_data = anim_data_copy(&model->anim_data);

	return result;
}

///////////////////////////////////////////

model_t model_create_mesh(mesh_t mesh, material_t material) {
	model_t result = model_create();
	model_node_add(result, nullptr, matrix_identity, mesh, material, true);
	return result;
}

///////////////////////////////////////////

model_t model_create_mem(const char *unique_id, const void *data, size_t data_size, shader_t shader, int32_t priority, tex_data_ tex_flags) {
	profiler_zone();

	model_t result = model_find(unique_id);
	if (result != nullptr)
		return result;

	model_format_ format = model_get_format_mem(unique_id, data, data_size);
	if (format == model_format_none) {
		log_errf("Issue loading %s! Unrecognized file extension.", unique_id);
		return nullptr;
	}

	result = model_create();
	result->header.state = asset_state_loading;
	if (!assets_claim_id((void**)&result, unique_id)) return result;

	model_load_t *load = sk_malloc_zero_t(model_load_t, 1);
	load->filename  = string_copy(unique_id);
	load->shader    = shader;
	load->priority  = priority;
	load->tex_flags = tex_flags;
	load->format    = format;
	load->storage   = vert_format_default_ref();
	if (shader) shader_addref(shader);

	load->file_size = data_size;
	// Text formats parse up to a terminator, like file reads give them.
	load->file_data = sk_malloc(data_size + 1);
	memcpy(load->file_data, data, data_size);
	((uint8_t*)load->file_data)[data_size] = 0;

	static const asset_action_t actions[] = {
		{ model_load_metadata, asset_affinity_heavy },
		{ model_load_meshes,   asset_affinity_heavy },
	};

	asset_task_t task = {};
	task.asset        = &result->header;
	task.load_data    = load;
	task.actions      = (asset_action_t *)actions;
	task.action_count = _countof(actions);
	task.free_data    = model_load_free;
	task.on_failure   = model_load_on_failure;
	task.priority     = priority;
	task.sort         = asset_sort(priority, asset_complexity_bytes(data_size));

	if (tex_flags & tex_data_blocking) assets_run_blocking(task);
	else                               assets_add_task    (task);
	return result;
}

///////////////////////////////////////////

model_t model_create_file(const char *filename, shader_t shader, int32_t priority, tex_data_ tex_flags) {
	profiler_zone();

	model_t result = model_find(filename);
	if (result != nullptr)
		return result;

	model_format_ format = model_get_format(filename);
	if (format == model_format_none) {
		log_errf("Issue loading %s! Unrecognized file extension.", filename);
		return nullptr;
	}

	result = model_create();
	result->header.state = asset_state_loading;
	if (!assets_claim_id((void**)&result, filename)) return result;

	model_load_t *load = sk_malloc_zero_t(model_load_t, 1);
	load->filename  = string_copy(filename);
	load->shader    = shader;
	load->priority  = priority;
	load->tex_flags = tex_flags;
	load->format    = format;
	load->storage   = vert_format_default_ref();
	if (shader) shader_addref(shader);

	static const asset_action_t actions[] = {
		{ model_load_file },
		{ model_load_metadata, asset_affinity_heavy },
		{ model_load_meshes,   asset_affinity_heavy },
	};

	asset_task_t task = {};
	task.asset        = &result->header;
	task.load_data    = load;
	task.actions      = (asset_action_t *)actions;
	task.action_count = _countof(actions);
	task.free_data    = model_load_free;
	task.on_failure   = model_load_on_failure;
	task.priority     = priority;
	task.sort         = asset_sort(priority, asset_complexity_bytes(platform_file_size(filename)));

	if (tex_flags & tex_data_blocking) assets_run_blocking(task);
	else                               assets_add_task    (task);
	return result;
}

///////////////////////////////////////////

void model_recalculate_bounds(model_t model) {
	model->bounds_dirty = false;

	vec3 min = {  FLT_MAX,  FLT_MAX,  FLT_MAX };
	vec3 max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
	bool has_bounds = false;

	// Find the corners for each bounding cube, and factor them in!
	for (int32_t m = 0; m < model->visuals.count; m += 1) {
		const model_visual_t* vis = &model->visuals[m];
		if (vis->mesh == nullptr) continue;
		has_bounds = true;

		bounds_t bounds = mesh_get_bounds(vis->mesh);
		for (int32_t i = 0; i < 8; i += 1) {
			vec3 corner = bounds_corner      (bounds, i);
			vec3 pt     = matrix_transform_pt(vis->transform_model, corner);
			min.x = fminf(pt.x, min.x);
			min.y = fminf(pt.y, min.y);
			min.z = fminf(pt.z, min.z);

			max.x = fmaxf(pt.x, max.x);
			max.y = fmaxf(pt.y, max.y);
			max.z = fmaxf(pt.z, max.z);
		}
	}
	
	// Final bounds value
	model->bounds = has_bounds
		? bounds_t{ min / 2 + max / 2, max - min }
		: bounds_t{ };
}

///////////////////////////////////////////

void model_recalculate_bounds_exact(model_t model) {
	model->bounds_dirty = false;

	XMFLOAT3 xmmin = {  FLT_MAX,   FLT_MAX,   FLT_MAX };
	XMFLOAT3 xmmax = { -FLT_MAX,  -FLT_MAX,  -FLT_MAX };
	XMVECTOR min   = XMLoadFloat3(&xmmin);
	XMVECTOR max   = XMLoadFloat3(&xmmax);
	bool has_bounds = false;

	// Use all the transformed vertices, and factor them in!
	for (int32_t m = 0; m < model->visuals.count; m += 1) {
		const model_visual_t* vis = &model->visuals[m];
		if (vis->mesh == nullptr) continue;
		has_bounds = true;

		XMMATRIX      transform_model = XMLoadFloat4x4((XMFLOAT4X4*)&vis->transform_model.row);
		const mesh_t  mesh            = vis->mesh;

		// Positions read through the vertex format, so custom formats get
		// exact bounds too. No readable position falls back to the mesh's
		// precalculated bounds.
		const uint8_t* pos_at = nullptr;
		if (mesh->verts != nullptr) {
			vert_fmt_ pos_fmt   = vert_fmt_none;
			int32_t   pos_count = 0;
			int32_t   pos_off   = vert_format_semantic_offset(mesh->vert_format, vert_semantic_position, 0, &pos_fmt, &pos_count);
			if (pos_off >= 0 && pos_fmt == vert_fmt_f32 && pos_count >= 3)
				pos_at = (const uint8_t*)mesh->verts + pos_off;
		}

		if (pos_at != nullptr) {
			for (uint32_t i = 0; i < mesh->vert_count; i += 1) {
				vec3 p;
				memcpy(&p, pos_at + i*mesh->vert_stride, sizeof(p));
				XMVECTOR pt = matrix_mul_pointx(transform_model, p);

				min = XMVectorMin(min, pt);
				max = XMVectorMax(max, pt);
			}
		} else {
			for (int32_t i = 0; i < 8; i += 1) {
				vec3     corner = bounds_corner(mesh->bounds, i);
				XMVECTOR pt     = matrix_mul_pointx(transform_model, corner);

				min = XMVectorMin(min, pt);
				max = XMVectorMax(max, pt);
			}
		}
	}

	// Final bounds value
	if (has_bounds) {
		XMVECTOR center     = XMVectorMultiplyAdd(min, g_XMOneHalf, XMVectorMultiply(max, g_XMOneHalf));
		XMVECTOR dimensions = XMVectorSubtract   (max, min);

		XMStoreFloat3((XMFLOAT3*)&(model->bounds.center),     center);
		XMStoreFloat3((XMFLOAT3*)&(model->bounds.dimensions), dimensions);
	} else {
		model->bounds = bounds_t{ };
	}
}

///////////////////////////////////////////

void model_addref(model_t model) {
	assets_addref(&model->header);
}

///////////////////////////////////////////

void model_release(model_t model) {
	if (model == nullptr)
		return;

	assets_releaseref(&model->header);
}

///////////////////////////////////////////

asset_state_ model_asset_state(const model_t model) {
	return model->header.state;
}

///////////////////////////////////////////

void model_on_load(model_t model, void (*on_load)(model_t model, void *context), void *context) {
	assets_on_load(&model->header, (void(*)(asset_header_t*,void*))on_load, context);
}

///////////////////////////////////////////

void model_on_load_remove(model_t model, void (*on_load)(model_t model, void *context)) {
	assets_on_load_remove(&model->header, (void(*)(asset_header_t*,void*))on_load);
}

///////////////////////////////////////////

void model_draw(model_t model, matrix transform, color128 color_linear, render_layer_ layer) {
	render_add_model_mat(model, nullptr, transform, color_linear, layer);
}

///////////////////////////////////////////

void model_draw_mat(model_t model, material_t material_override, matrix transform, color128 color_linear, render_layer_ layer) {
	render_add_model_mat(model, material_override, transform, color_linear, layer);
}

///////////////////////////////////////////

void model_set_bounds(model_t model, const bounds_t &bounds) {
	model->bounds = bounds;
}

///////////////////////////////////////////

bounds_t model_get_bounds(model_t model) {
	if (model->header.state < asset_state_loaded_meta)
		return bounds_t{ vec3_zero, {0.1f, 0.1f, 0.1f} };
	if (model->bounds_dirty) {
		model_recalculate_bounds(model);
	}
	return model->bounds;
}

///////////////////////////////////////////

bool32_t model_ray_intersect(model_t model, ray_t model_space_ray, cull_ cull_mode, ray_t *out_pt) {
	*out_pt = {};
	if (model->header.state < asset_state_loaded && model->header.state > asset_state_none)
		return false;

	vec3 bounds_at;
	if (!bounds_ray_intersect(model->bounds, model_space_ray, &bounds_at))
		return false;

	float closest = FLT_MAX;
	for (int32_t i = 0; i < model->nodes.count; i++) {
		const model_node_t *n = &model->nodes[i];
		if (!n->solid || n->visual == -1 || model->visuals[n->visual].mesh == nullptr)
			continue;

		matrix inverse   = matrix_invert(n->transform_model);
		ray_t  local_ray = matrix_transform_ray(inverse, model_space_ray);
		ray_t  at;
		if (mesh_ray_intersect(model->visuals[n->visual].mesh, local_ray, cull_mode, &at, nullptr)) {
			float d = vec3_distance_sq(local_ray.pos, at.pos);
			if (closest > d) {
				closest = d;
				*out_pt = matrix_transform_ray(n->transform_model, at);
			}
		}
	}
	return closest != FLT_MAX;
}

///////////////////////////////////////////

bool32_t model_ray_intersect_bvh(model_t model, ray_t model_space_ray, cull_ cull_mode, ray_t *out_pt) {
	*out_pt = {};
	if (model->header.state < asset_state_loaded && model->header.state > asset_state_none)
		return false;

	vec3 bounds_at;
	if (!bounds_ray_intersect(model->bounds, model_space_ray, &bounds_at))
		return false;

	float closest = FLT_MAX;
	for (int32_t i = 0; i < model->nodes.count; i++) {
		const model_node_t *n = &model->nodes[i];
		if (!n->solid || n->visual == -1 || model->visuals[n->visual].mesh == nullptr)
			continue;

		matrix inverse   = matrix_invert(n->transform_model);
		ray_t  local_ray = matrix_transform_ray(inverse, model_space_ray);
		ray_t  at;
		if (mesh_ray_intersect_bvh(model->visuals[n->visual].mesh, local_ray, cull_mode, &at, nullptr)) {
			float d = vec3_distance_sq(local_ray.pos, at.pos);
			if (closest > d) {
				closest = d;
				*out_pt = matrix_transform_ray(n->transform_model, at);
			}
		}
	}
	return closest != FLT_MAX;
}

///////////////////////////////////////////

// Same as model_ray_intersect_bvh, but returns mesh, mesh transform and start index if intersection found
bool32_t model_ray_intersect_bvh_detailed(model_t model, ray_t model_space_ray, cull_ cull_mode, ray_t *out_pt, mesh_t *opt_out_mesh, matrix *opt_out_matrix, uint32_t* opt_out_start_inds) {
	*out_pt = {};
	if (opt_out_mesh      ) *opt_out_mesh       = nullptr;
	if (opt_out_matrix    ) *opt_out_matrix     = {};
	if (opt_out_start_inds) *opt_out_start_inds = 0;
	if (model->header.state < asset_state_loaded && model->header.state > asset_state_none)
		return false;

	vec3 bounds_at;
	if (!bounds_ray_intersect(model->bounds, model_space_ray, &bounds_at))
		return false;

	float  closest      = FLT_MAX;
	mesh_t closest_mesh = nullptr;
	for (int32_t i = 0; i < model->nodes.count; i++) {
		const model_node_t *n = &model->nodes[i];
		if (!n->solid || n->visual == -1 || model->visuals[n->visual].mesh == nullptr)
			continue;

		matrix   inverse   = matrix_invert(n->transform_model);
		ray_t    local_ray = matrix_transform_ray(inverse, model_space_ray);
		ray_t    at;
		uint32_t local_start_inds;
		if (mesh_ray_intersect_bvh(model->visuals[n->visual].mesh, local_ray, cull_mode , &at, &local_start_inds)) {
			float d = vec3_distance_sq(local_ray.pos, at.pos);
			if (closest > d) {
				closest = d;
				closest_mesh = model->visuals[n->visual].mesh;
				if (opt_out_start_inds) *opt_out_start_inds = local_start_inds;
				if (opt_out_matrix    ) *opt_out_matrix     = n->transform_model;
				*out_pt = matrix_transform_ray(n->transform_model, at);
			}
		}
	}
	if (opt_out_mesh && closest_mesh) { mesh_addref(closest_mesh); *opt_out_mesh = closest_mesh; }
	return closest != FLT_MAX;
}

///////////////////////////////////////////

void model_destroy(model_t model) {
	anim_inst_destroy(&model->anim_inst);
	anim_data_destroy(&model->anim_data);
	for (int32_t i = 0; i < model->nodes.count; i++) {
		sk_free(model->nodes[i].name);
		model_node_info_clear(model, i);
	}
	for (int32_t i = 0; i < model->visuals.count; i++) {
		mesh_release    (model->visuals[i].mesh);
		material_release(model->visuals[i].material);
	}
	model->nodes  .free();
	model->visuals.free();
	*model = {};
}

///////////////////////////////////////////

model_node_id model_node_add(model_t model, const char *name, matrix transform, mesh_t mesh, material_t material, bool32_t solid) {
	return model_node_add_child(model, -1, name, transform, mesh, material, solid);
}

///////////////////////////////////////////

model_node_id model_node_add_child(model_t model, model_node_id parent, const char *name, matrix local_transform, mesh_t mesh, material_t material, bool32_t solid) {
	model_node_id node_id = (model_node_id)model->nodes.count;
	char          tmp_name[32];
	if (name == nullptr) {
		snprintf(tmp_name, sizeof(tmp_name), "node%d", node_id);
		name = tmp_name;
	}

	model_node_t node = {};
	node.name            = string_copy(name);
	node.parent          = parent >= 0 ? parent : -1;
	node.child           = -1;
	node.sibling         = -1;
	node.visual          = -1;
	node.solid           = solid;
	node.transform_local = local_transform;
	if (node.parent >= 0) {
		node.transform_model = local_transform * model->nodes[node.parent].transform_model;
		// Find the parent's last child, and tack this one onto the chain after
		// it.
		if (model->nodes[node.parent].child == -1)
			model->nodes[node.parent].child = node_id;
		else {
			model_node_id curr = model->nodes[node.parent].child;
			while (model->nodes[curr].sibling != -1)
				curr = model->nodes[curr].sibling;
			model->nodes[curr].sibling = node_id;
		}
	} else {
		if (model->nodes.count > 0) {
			model_node_id sibling_id = 0;
			while (model->nodes[sibling_id].sibling != -1)
				sibling_id = model->nodes[sibling_id].sibling;
			model->nodes[sibling_id].sibling = node_id;
		}
		node.transform_model = local_transform;
	}

	if (mesh != nullptr || material != nullptr) {
		if (material) material_addref(material);
		if (mesh    ) mesh_addref    (mesh);

		model_visual_t visual = {};
		visual.material        = material;
		visual.mesh            = mesh;
		visual.transform_model = node.transform_model;
		visual.node            = node_id;
		visual.visible         = true;
		node.visual = model->visuals.add(visual);
		if (mesh) {
			model->bounds = model->visuals.count == 1
				? bounds_transform(mesh_get_bounds(mesh), node.transform_model)
				: bounds_grow_to_fit_box(model->bounds, mesh_get_bounds(mesh), &node.transform_model);
		}
	}

	model->nodes.add(node);
	return node_id;
}

///////////////////////////////////////////

model_node_id model_node_find(model_t model, const char *name) {
	assets_block_until(&model->header, asset_state_loaded_meta);
	for (int32_t i = 0; i < model->nodes.count; i++) {
		if (string_eq(model->nodes[i].name, name))
			return (model_node_id)i;
	}
	return -1;
}

///////////////////////////////////////////

model_node_id model_node_sibling(model_t model, model_node_id node) {
	return model->nodes[node].sibling;
}

///////////////////////////////////////////

model_node_id model_node_parent(model_t model, model_node_id node) {
	return model->nodes[node].parent;
}

///////////////////////////////////////////

model_node_id model_node_child(model_t model, model_node_id node) {
	if (node < 0)
		return model_node_get_root(model);
	return model->nodes[node].child;
}

///////////////////////////////////////////

int32_t model_node_count(model_t model) {
	assets_block_until(&model->header, asset_state_loaded_meta);
	return model->nodes.count;
}

///////////////////////////////////////////

model_node_id model_node_index(model_t, int32_t index) {
	return index;
}

///////////////////////////////////////////

// Visuals only exist once the meshes have been attached, which is the last
// step of every loader, so these wait for the whole load.
int32_t model_node_visual_count(model_t model){
	assets_block_until(&model->header, asset_state_loaded);
	return model->visuals.count;
}

///////////////////////////////////////////

model_node_id model_node_visual_index(model_t model, int32_t index) {
	assets_block_until(&model->header, asset_state_loaded);
	if (index < 0 || index >= model->visuals.count) return -1;
	return model->visuals[index].node;
}

///////////////////////////////////////////

model_node_id model_node_iterate(model_t model, model_node_id node) {
	if (node == -1) return model_node_get_root(model);

	// walk down
	if (model->nodes[node].child != -1)
		return model->nodes[node].child;

	// if not down, check to the right
	if (model->nodes[node].sibling != -1)
		return model->nodes[node].sibling;

	// if not to the right, then see if we can go up and right
	while (model->nodes[node].parent != -1) {
		node = model->nodes[node].parent;
		if (model->nodes[node].sibling != -1)
			return model->nodes[node].sibling;
	}

	return -1;
}

///////////////////////////////////////////

model_node_id model_node_get_root(model_t model) {
	assets_block_until(&model->header, asset_state_loaded_meta);
	return model->nodes.count > 0
		? 0
		: -1;
}

///////////////////////////////////////////

const char* model_node_get_name(model_t model, model_node_id node) {
	return model->nodes[node].name;
}

///////////////////////////////////////////

bool32_t model_node_get_solid(model_t model, model_node_id node) {
	return model->nodes[node].solid;
}

///////////////////////////////////////////

bool32_t model_node_get_visible(model_t model, model_node_id node) {
	int32_t vis = model->nodes[node].visual;
	return vis == -1
		? false
		: model->visuals[vis].visible;
}

///////////////////////////////////////////

material_t  model_node_get_material(model_t model, model_node_id node) {
	assets_block_until(&model->header, asset_state_loaded_meta);
	int32_t vis = model->nodes[node].visual;
	if (vis < 0 || model->visuals[vis].material == nullptr) {
		return nullptr;
	} else {
		material_addref(model->visuals[vis].material);
		return model->visuals[vis].material;
	}
}

///////////////////////////////////////////

mesh_t model_node_get_mesh(model_t model, model_node_id node) {
	assets_block_until(&model->header, asset_state_loaded);
	int32_t vis = model->nodes[node].visual;
	if (vis < 0 || model->visuals[vis].mesh == nullptr) {
		return nullptr;
	} else {
		mesh_addref(model->visuals[vis].mesh);
		return model->visuals[vis].mesh;
	}
}

///////////////////////////////////////////

matrix model_node_get_transform_model(model_t model, model_node_id node) {
	return model->nodes[node].transform_model;
}

///////////////////////////////////////////

matrix model_node_get_transform_local(model_t model, model_node_id node) {
	return model->nodes[node].transform_local;
}

///////////////////////////////////////////

void model_node_set_name(model_t model, model_node_id node, const char* name) {
	sk_free(model->nodes[node].name);
	char tmp_name[32];
	if (name == nullptr) {
		snprintf(tmp_name, sizeof(tmp_name), "node%d", node);
		name = tmp_name;
	}
	model->nodes[node].name = string_copy(name);
}

///////////////////////////////////////////

void model_node_set_solid(model_t model, model_node_id node, bool32_t solid) {
	model->nodes[node].solid = solid;
}

///////////////////////////////////////////

void model_node_set_visible(model_t model, model_node_id node, bool32_t visible) {
	int32_t vis = model->nodes[node].visual;
	if (vis != -1)
		model->visuals[vis].visible = visible;
}

///////////////////////////////////////////

// A node with no visual gets one placed and shown like model_node_add_child's.
static int32_t _model_node_add_visual(model_t model, model_node_id node) {
	model_visual_t visual = {};
	visual.node            = node;
	visual.transform_model = model->nodes[node].transform_model;
	visual.visible         = true;
	int32_t vis = model->visuals.add(visual);
	model->nodes[node].visual = vis;
	return vis;
}

///////////////////////////////////////////

void model_node_set_material(model_t model, model_node_id node, material_t material) {
	int32_t vis = model->nodes[node].visual;
	if (vis < 0) {
		if (material == nullptr) return;
		vis = _model_node_add_visual(model, node);
	}
	material_t prev_material = model->visuals[vis].material;
	model->visuals[vis].material = material;
	if (material)
		material_addref(material);
	material_release(prev_material);
}

///////////////////////////////////////////

void model_node_set_mesh(model_t model, model_node_id node, mesh_t mesh) {
	int32_t vis = model->nodes[node].visual;
	if (vis < 0) {
		if (mesh == nullptr) return;
		vis = _model_node_add_visual(model, node);
	}
	mesh_t prev_mesh = model->visuals[vis].mesh;
	model->visuals[vis].mesh = mesh;
	model->bounds_dirty = true;
	if (mesh)
		mesh_addref(mesh);
	mesh_release(prev_mesh);
}

///////////////////////////////////////////

void _model_node_update_transforms(model_t model, model_node_id node) {
	if (model->nodes[node].parent >= 0)
		model->nodes[node].transform_model = model->nodes[node].transform_local * model->nodes[model->nodes[node].parent].transform_model;
	else
		model->nodes[node].transform_model = model->nodes[node].transform_local;

	if (model->nodes[node].visual >= 0)
		model->visuals[model->nodes[node].visual].transform_model = model->nodes[node].transform_model;

	model_node_id curr = model->nodes[node].child;
	while (curr >= 0) {
		_model_node_update_transforms(model, curr);
		curr = model->nodes[curr].sibling;
	}
}

///////////////////////////////////////////

void model_node_set_transform_model(model_t model, model_node_id node, matrix transform_model_space) {
	model->nodes[node].transform_model = transform_model_space;
	if (model->nodes[node].parent >= 0) {
		matrix inv = matrix_invert(model->nodes[model->nodes[node].parent].transform_model);
		model->nodes[node].transform_local = transform_model_space * inv;
	} else {
		model->nodes[node].transform_local = transform_model_space;
	}

	if (model->nodes[node].visual >= 0)
		model->visuals[model->nodes[node].visual].transform_model = model->nodes[node].transform_model;

	model_node_id curr = model->nodes[node].child;
	while (curr >= 0) {
		_model_node_update_transforms(model, curr);
		curr = model->nodes[curr].sibling;
	}
	model->transforms_changed = true;
	model->bounds_dirty       = true;
}

///////////////////////////////////////////

void model_node_set_transform_local(model_t model, model_node_id node, matrix transform_local_space) {
	model->nodes[node].transform_local = transform_local_space;
	_model_node_update_transforms(model, node);
	model->transforms_changed = true;
	model->bounds_dirty       = true;
}

///////////////////////////////////////////

const char* model_node_info_get(model_t model, model_node_id node, const char* info_key_u8) {
	char** result = model->nodes[node].info.get(info_key_u8);
	return result == nullptr
		? nullptr
		: *result;
}

///////////////////////////////////////////

void model_node_info_set(model_t model, model_node_id node, const char* info_key_u8, const char* info_value_u8) {
	if (info_value_u8 == nullptr) {
		model_node_info_remove(model, node, info_key_u8);
		return;
	}

	dictionary_t<char*>* info = &model->nodes[node].info;
	int32_t              at   = info->contains(info_key_u8);
	if (at != -1) {
		sk_free(info->items[at].value);
		info->items[at].value = string_copy(info_value_u8);
	} else {
		info->set(info_key_u8, string_copy(info_value_u8));
	}
}

///////////////////////////////////////////

bool32_t model_node_info_remove(model_t model, model_node_id node, const char* info_key_u8) {
	int32_t idx = model->nodes[node].info.contains(info_key_u8);
	if (idx < 0) return false;

	sk_free(model->nodes[node].info.items[idx].value);
	model->nodes[node].info.remove_at(idx);

	return true;
}

///////////////////////////////////////////

void model_node_info_clear(model_t model, model_node_id node) {
	model->nodes[node].info.each([](char*& val) { sk_free(val); });
	model->nodes[node].info.free();
}

///////////////////////////////////////////

int32_t model_node_info_count(model_t model, model_node_id node) {
	return model->nodes[node].info.count;
}

///////////////////////////////////////////

bool32_t model_node_info_iterate(model_t model, model_node_id node, int32_t* ref_iterator, const char** out_key_utf8, const char** out_value_utf8) {
	dictionary_t<char*> *info = &model->nodes[node].info;

	if (*ref_iterator >= info->capacity) return false;
	while (info->items[*ref_iterator].hash == 0) {
		*ref_iterator = *ref_iterator + 1;
		if (*ref_iterator >= info->capacity) return false;
	}

	if (out_key_utf8   != nullptr) *out_key_utf8   = info->items[*ref_iterator].key;
	if (out_value_utf8 != nullptr) *out_value_utf8 = info->items[*ref_iterator].value;
	*ref_iterator = *ref_iterator + 1;

	return true;
}

///////////////////////////////////////////

void model_step_anim(model_t model) {
	anim_update_model(model);
}

///////////////////////////////////////////

bool32_t model_play_anim(model_t model, const char *animation_name, anim_mode_ mode) {
	int32_t idx = model_anim_find(model, animation_name);
	if (idx >= 0)
		model_play_anim_idx(model, idx, mode);
	return idx >= 0;
}

///////////////////////////////////////////

void model_play_anim_idx(model_t model, int32_t index, anim_mode_ mode) {
	anim_inst_play(model, index, mode);
}

///////////////////////////////////////////

void model_set_anim_time(model_t model, float time) {
	if (model->anim_inst.anim_id < 0)
		return;

	if (model->anim_inst.mode == anim_mode_manual) {
		float max_time = model->anim_data.anims[model->anim_inst.anim_id].duration;
		model->anim_inst.start_time = fmaxf(0, fminf(time, max_time));
	} else {
		model->anim_inst.start_time = time_totalf() - time;
	}
}

///////////////////////////////////////////

void model_set_anim_completion(model_t model, float percent) {
	if (model->anim_inst.anim_id < 0)
		return;
	model_set_anim_time(model, model->anim_data.anims[model->anim_inst.anim_id].duration * percent);
}

///////////////////////////////////////////

int32_t model_anim_find(model_t model, const char *animation_name) {
	assets_block_until(&model->header, asset_state_loaded);
	for (int32_t i = 0; i < model->anim_data.anims.count; i++)
		if (string_eq(model->anim_data.anims[i].name, animation_name))
			return i;
	return -1;
}

///////////////////////////////////////////

int32_t model_anim_count(model_t model) {
	assets_block_until(&model->header, asset_state_loaded);
	return model->anim_data.anims.count;
}

///////////////////////////////////////////

int32_t model_anim_active(model_t model) {
	return model->anim_inst.anim_id;
}

///////////////////////////////////////////

anim_mode_ model_anim_active_mode(model_t model) {
	return model->anim_inst.mode;
}

///////////////////////////////////////////

float model_anim_active_time(model_t model) {
	if (model->anim_inst.anim_id < 0)
		return 0;

	float max_time = model->anim_data.anims[model->anim_inst.anim_id].duration;
	if (!(max_time > 0)) return 0;
	switch (model->anim_inst.mode) {
	case anim_mode_manual: return fminf(                model->anim_inst.start_time, max_time);
	case anim_mode_once:   return fminf(time_totalf() - model->anim_inst.start_time, max_time);
	case anim_mode_loop:   return fmodf(time_totalf() - model->anim_inst.start_time, max_time);
	default:               return 0;
	}
}

///////////////////////////////////////////

float model_anim_active_completion(model_t model) {
	if (model->anim_inst.anim_id < 0)
		return 0;
	float duration = model->anim_data.anims[model->anim_inst.anim_id].duration;
	if (!(duration > 0)) return 1;
	return model_anim_active_time(model) / duration;
}

///////////////////////////////////////////

const char *model_anim_get_name(model_t model, int32_t index) {
	assert(index < model->anim_data.anims.count);
	return model->anim_data.anims[index].name;
}

///////////////////////////////////////////

float model_anim_get_duration(model_t model, int32_t index) {
	assert(index < model->anim_data.anims.count);
	return model->anim_data.anims[index].duration;
}

} // namespace sk
