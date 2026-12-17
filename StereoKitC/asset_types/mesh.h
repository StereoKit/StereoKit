#pragma once

#include <stdint.h>

#include <sk_renderer.h>

#include "../stereokit.h"
#include "../systems/bvh.h"
#include "../systems/vert_format.h"
#include "assets.h"
#include "mesh_.h"

namespace sk {

struct mesh_weights_t {
	bone_weight_t *bone_data;
	matrix   *bone_inverse_transforms;
	matrix   *bone_transforms;
	// A full vertex buffer in the mesh's own vertex format and stride.
	void     *deformed_verts;
	int32_t   bone_count;
};

struct _mesh_t {
	asset_header_t    header;
	skr_mesh_t        gpu_mesh;
	uint32_t          ind_draw;
	bounds_t          bounds;
	bool32_t          discard_data;
	// Vertex format registry id, verts is vert_stride sized vertices in
	// this format, the same bytes that the gpu mesh holds.
	int32_t           vert_format;
	bool32_t          vert_auto; // vert_t uploads pick the uv format
	uint32_t          vert_stride;
	void*             verts;
	void*             inds;       // ind_stride sized indices, uint16_t or vind_t
	uint32_t          ind_stride;
	uint32_t          vert_count;
	uint32_t          vert_capacity_bytes;
	uint32_t          ind_count;
	uint32_t          ind_capacity_bytes;
	mesh_collision_t* collision_data;
	mesh_bvh_t*       bvh_data;
	mesh_weights_t    skin_data;
};

void    mesh_destroy      (mesh_t mesh);
// Creates a mesh with a specific storage format, ignoring the app's default.
mesh_t  mesh_create_fmt   (int32_t format_id, bool32_t automatic);
// mesh_set_verts_as for a format that's already registered, this skips the
// registry lookup, which matters for meshes that upload every frame.
void    mesh_set_verts_id (mesh_t mesh, int32_t format_id, const void *vertex_data, int32_t vertex_count, bool32_t calculate_bounds);
// mesh_set_data for StereoKit's own meshes, this stores 16 bit indices
// whenever the vertex count allows for it.
void    mesh_set_data_auto(mesh_t mesh, const vert_t *vertices, int32_t vertex_count, const vind_t *indices, int32_t index_count, mesh_data_ flags = mesh_data_calc_bounds, int32_t priority = 0);
// Indices that don't point at a vertex become 0 rather than wrapping.
void    mesh_narrow_inds (const vind_t *src, uint16_t *dst, int32_t index_count, int32_t vertex_count);
// Converts vertices into a mesh's storage format, and returns the format that
// got used. Automatic storage may switch vert_t data to half float uvs.
int32_t mesh_convert_verts(int32_t src_id, const void* src, int32_t format_id, bool32_t automatic, void* dst, int32_t count);

// Shared tail of an async mesh load, so other loaders can build vertex data
// on an asset thread and hand it off. The load owns its own format ref.
struct mesh_load_t {
	void*    verts;
	void*    inds;
	int32_t  vert_count;
	int32_t  ind_count;
	int32_t  ind_stride; // 2 for uint16_t, anything else is vind_t
	int32_t  vert_format;
	bool32_t calc_bounds;
};
// Uploads buffers that came from sk_malloc, without copying them. The mesh
// keeps them as its own data if it keeps data, and frees them otherwise.
void                 mesh_set_data_owned(mesh_t mesh, int32_t format_id, void *verts, int32_t vert_count, void *inds, int32_t ind_count, int32_t ind_stride, bool32_t calc_bounds);
asset_action_result_ mesh_load_process(asset_task_t* task, asset_header_t* asset, void* data);
asset_action_result_ mesh_load_upload (asset_task_t* task, asset_header_t* asset, void* data);
void                 mesh_load_free   (asset_header_t* asset, void* data);
void                 mesh_load_on_failure(asset_header_t* asset, void* data);

} // namespace sk