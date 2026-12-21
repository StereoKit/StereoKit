#include "model.h"
#include "mesh_.h"
#include "../systems/vert_format.h"
#include "../libraries/stref.h"
#include "../libraries/array.h"
#include "../sk_memory.h"

#include <stdio.h>

namespace sk {

struct simple_load_t {
	const void *file_data;
	size_t      file_size;
};

///////////////////////////////////////////

// 1-based, or relative to the end when negative. -1 if missing or invalid.
static int32_t obj_resolve(stref_t ind, int32_t count) {
	if (ind.length == 0) return -1;
	int32_t i = stref_to_i(ind);
	if      (i > 0) i = i - 1;
	else if (i < 0) i = count + i;
	else            return -1;
	return i >= 0 && i < count ? i : -1;
}

///////////////////////////////////////////

static vind_t obj_vert_index(int32_t iV, int32_t iT, int32_t iN, array_t<vec3> *verts, array_t<vec3> *norms, array_t<vec2> *uvs, hashmap_t<vert_t, vind_t> *indmap, array_t<vert_t> *mesh_verts) {
	vert_t v = vert_t{
		verts->get(iV),
		iN >= 0 ? norms->get(iN) : vec3{0,1,0},
		iT >= 0 ? uvs  ->get(iT) : vec2{0,0},
		{255,255,255,255} };

	int32_t index = indmap->contains(v);
	if (index < 0) {
		index = mesh_verts->add(v);
		indmap->set(v, (vind_t)index);
	} else {
		index = indmap->items[index].value;
	}
	return (vind_t)index;
}

///////////////////////////////////////////

static mesh_t obj_load_mesh(const void *file_data, const char *filename, int32_t priority, vert_storage_t storage) {
	char id[512];
	snprintf(id, sizeof(id), "%s/mesh", filename);
	mesh_t mesh = mesh_find(id);
	if (mesh) return mesh;

	array_t<vec3>   poss  = {};
	array_t<vec3>   norms = {};
	array_t<vec2>   uvs   = {};
	array_t<vert_t> verts = {};
	array_t<vind_t> faces = {};
	array_t<vind_t> face  = {};
	hashmap_t<vert_t, vind_t> indmap = {};
	int32_t         skipped_faces = 0;

	vec3 in;

	stref_t data = stref_make((const char *)file_data);
	stref_t line = {};
	while (stref_nextline(data, line)) {
		stref_t word = {};
		if (!stref_nextword(line, word))
			continue;

		if        (stref_equals(word, "v" )) {
			in = {};
			if (stref_nextword(line, word)) in.x = stref_to_f(word);
			if (stref_nextword(line, word)) in.y = stref_to_f(word);
			if (stref_nextword(line, word)) in.z = stref_to_f(word);
			poss.add(in);
		} else if (stref_equals(word, "vn")) {
			in = {};
			if (stref_nextword(line, word)) in.x = stref_to_f(word);
			if (stref_nextword(line, word)) in.y = stref_to_f(word);
			if (stref_nextword(line, word)) in.z = stref_to_f(word);
			norms.add(in);
		} else if (stref_equals(word, "vt")) {
			in = {};
			if (stref_nextword(line, word)) in.x = stref_to_f(word);
			if (stref_nextword(line, word)) in.y = stref_to_f(word);
			uvs.add(vec2{ in.x, in.y });
		} else if (stref_equals(word, "f" )) {
			// Fan triangulated, and a face with a missing position is skipped.
			face.clear();
			bool valid = true;
			while (stref_nextword(line, word)) {
				stref_t ind = {}, i_pos = {}, i_uv = {}, i_norm = {};
				if (stref_nextword(word, ind, '/')) i_pos  = ind;
				if (stref_nextword(word, ind, '/')) i_uv   = ind;
				if (stref_nextword(word, ind, '/')) i_norm = ind;
				int32_t pos = obj_resolve(i_pos, poss.count);
				if (pos < 0) { valid = false; break; }
				face.add(obj_vert_index(pos, obj_resolve(i_uv, uvs.count), obj_resolve(i_norm, norms.count), &poss, &norms, &uvs, &indmap, &verts));
			}
			if (!valid || face.count < 3) {
				skipped_faces += 1;
				continue;
			}
			for (int32_t i = 2; i < face.count; i++) {
				faces.add(face[0]);
				faces.add(face[i-1]);
				faces.add(face[i]);
			}
		}
	}

	if (skipped_faces > 0)
		log_warnf("[%s] skipped %d bad OBJ faces", filename, skipped_faces);
	if (faces.count == 0) {
		verts.add(vert_t{ {}, {0,1,0}, {}, {255,255,255,255} });
		faces.add(0); faces.add(0); faces.add(0);
	}

	if (norms.count <= 0)
		mesh_calculate_normals(VERT_FORMAT_VERT, &verts[0], verts.count, &faces[0], faces.count);

	mesh = mesh_create_fmt(storage.format, storage.automatic);
	mesh_set_data_auto(mesh, &verts[0], verts.count, &faces[0], faces.count, mesh_data_calc_bounds, priority);
	assets_claim_id((void**)&mesh, id);

	poss  .free();
	norms .free();
	uvs   .free();
	verts .free();
	faces .free();
	face  .free();
	indmap.free();
	return mesh;
}

///////////////////////////////////////////

bool modelfmt_obj_metadata(model_t model, const char *filename, const void *file_data, size_t file_size, shader_t shader, int32_t, tex_data_, void **out_format_data) {
	material_t material = shader == nullptr
		? material_find  (default_id_material)
		: material_create(shader);

	model_node_add(model, nullptr, matrix_identity, nullptr, material, true);
	material_release(material);

	simple_load_t *load = sk_malloc_zero_t(simple_load_t, 1);
	load->file_data = file_data;
	load->file_size = file_size;
	*out_format_data = load;
	return true;
}

///////////////////////////////////////////

bool modelfmt_obj_meshes(model_t model, const char *filename, shader_t, int32_t priority, tex_data_, vert_storage_t storage, void *format_data) {
	simple_load_t *load = (simple_load_t *)format_data;

	mesh_t mesh = obj_load_mesh(load->file_data, filename, priority, storage);
	if (mesh) {
		model_node_set_mesh(model, 0, mesh);
		mesh_release(mesh);
	}
	return true;
}

///////////////////////////////////////////

void modelfmt_obj_free(void *format_data) {
	sk_free(format_data);
}

}