// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#include "vert_tests.h"

#include <stereokit.h>

// The converter and the built-in format ids are internal, reached through
// StereoKitC's public include root.
#include <systems/vert_format.h>
#include <asset_types/mesh.h>
#include <libraries/sokol_time.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace sk;

///////////////////////////////////////////

static int vt_failures = 0;

#define VT_CHECK(condition, description) do { \
	if (condition) { log_infof("[vert_test] pass: %s", description); } \
	else           { log_errf ("[vert_test] FAIL: %s", description); vt_failures += 1; } \
	} while (0)

///////////////////////////////////////////

// The texcoord format a mesh is storing right now, which is what tells the
// built-in formats apart.
static vert_fmt_ vt_uv_format(mesh_t mesh) {
	vert_component_t format[16];
	int32_t          format_count = mesh_get_vert_type(mesh, format, _countof(format));
	for (int32_t i = 0; i < format_count; i++)
		if (format[i].semantic == vert_semantic_texcoord) return (vert_fmt_)format[i].format;
	return vert_fmt_none;
}

///////////////////////////////////////////

static void vt_pack() {
	vert_t src[4] = {
		{ { 1, 2, 3 },       { 0, 1, 0 },       { 0,    1     }, { 255, 0, 10, 128 } },
		{ { -4, 5.5f, 0 },   { 0.6f, 0.8f, 0 }, { 0.5f, 0.25f }, { 1, 2, 3, 4 } },
		{ { 0, 0, 0 },       { 0, 3, 0 },       { 1,    0     }, { 255, 255, 255, 255 } },
		{ { 9, 9, 9 },       { 0.0001f, 0, 0 }, { 0.1f, 0.9f  }, { 0, 0, 0, 0 } } };
	vert_packed_t packed[4];
	vert_t        back  [4];

	VT_CHECK(vert_format_pack(src, packed, 4, false), "uvs within 0-1 report as fitting");
	vert_format_unpack(packed, back, 4, false);

	bool pos_exact = true, col_exact = true, uv_close = true;
	for (int32_t i = 0; i < 4; i++) {
		if (memcmp(&src[i].pos, &back[i].pos, sizeof(vec3))    != 0) pos_exact = false;
		if (memcmp(&src[i].col, &back[i].col, sizeof(color32)) != 0) col_exact = false;
		if (fabsf(src[i].uv.x - back[i].uv.x) > 1.0f / 65535 ||
		    fabsf(src[i].uv.y - back[i].uv.y) > 1.0f / 65535)        uv_close  = false;
	}
	VT_CHECK(pos_exact, "positions survive packing exactly");
	VT_CHECK(col_exact, "colors survive packing exactly");
	VT_CHECK(uv_close,  "unorm uvs land within one step");

	VT_CHECK(packed[0].uv[0] == 0 && packed[0].uv[1] == 65535, "uvs of 0 and 1 are exact");
	VT_CHECK(packed[1].uv[0] == 32768,                         "a uv of 0.5 rounds to nearest");

	VT_CHECK(packed[0].norm[1] == 127 && packed[0].norm[0] == 0,                  "a unit normal packs to full scale");
	VT_CHECK(packed[2].norm[1] == 127,                                            "a long normal gets normalized instead of clamped");
	VT_CHECK(packed[3].norm[0] == 127,                                            "a short normal gets normalized instead of rounding to zero");
	VT_CHECK(fabsf(back[1].norm.x - 0.6f) < 0.005f && fabsf(back[1].norm.y - 0.8f) < 0.005f, "normals land within a byte step");

	vert_t zero_src = { { 0,0,0 }, { 0,0,0 }, { 0,0 }, { 255,255,255,255 } };
	vert_packed_t zero_packed;
	vert_format_pack(&zero_src, &zero_packed, 1, false);
	VT_CHECK(zero_packed.norm[0] == 0 && zero_packed.norm[1] == 0 && zero_packed.norm[2] == 0, "a zero normal stays zero");

	// Packing what was already packed must not drift
	vert_packed_t again[4];
	vert_format_pack(back, again, 4, false);
	VT_CHECK(memcmp(packed, again, sizeof(packed)) == 0, "repacking unpacked vertices gives the same bytes");

	src[1].uv = { -2, 3.5f };
	VT_CHECK(!vert_format_pack(src, packed, 4, false), "uvs outside 0-1 report as not fitting");
	vert_format_pack  (src,    packed, 4, true);
	vert_format_unpack(packed, back,   4, true);
	VT_CHECK(back[1].uv.x == -2 && back[1].uv.y == 3.5f, "half float uvs hold values outside 0-1");
}

///////////////////////////////////////////

static void vt_convert() {
	// A format with less than vert_t, in a different order
	struct pos_uv_t { uint16_t uv[2]; vec3 pos; };
	vert_component_t format[] = {
		vert_component(vert_semantic_texcoord, vert_fmt_u16_normalized, 2),
		vert_component(vert_semantic_position, vert_fmt_f32,            3) };
	int32_t id = vert_format_ref(format, 2);
	VT_CHECK(id >= VERT_FORMAT_BUILTIN_COUNT && vert_type_stride(format, 2) == (int32_t)sizeof(pos_uv_t), "a custom format registers");

	pos_uv_t src[2] = { { { 0, 65535 }, { 1, 2, 3 } }, { { 32768, 16384 }, { 4, 5, 6 } } };
	vert_t   wide[2];
	vert_format_convert(id, src, VERT_FORMAT_VERT, wide, 2);
	VT_CHECK(wide[1].pos.x == 4 && wide[1].pos.z == 6,                   "custom to vert_t carries position");
	VT_CHECK(wide[0].uv.x == 0 && wide[0].uv.y == 1,                     "custom to vert_t carries uv");
	VT_CHECK(wide[0].norm.x == 0 && wide[0].norm.y == 1,                 "a missing normal reads as up");
	VT_CHECK(wide[0].col.r == 255 && wide[0].col.a == 255,               "a missing color reads as white");

	vert_packed_t packed[2];
	vert_format_convert(id, src, VERT_FORMAT_PACKED, packed, 2);
	VT_CHECK(packed[1].uv[0] == 32768 && packed[1].pos.y == 5 && packed[0].norm[1] == 127 && packed[0].col.g == 255, "custom converts straight to packed");

	pos_uv_t back[2];
	vert_format_convert(VERT_FORMAT_VERT, wide, id, back, 2);
	VT_CHECK(memcmp(src, back, sizeof(src)) == 0, "vert_t back to custom drops what it can't hold");

	// A custom float normal that isn't unit length keeps its direction
	struct pos_norm_t { vec3 pos; vec3 norm; };
	vert_component_t norm_format[] = {
		vert_component(vert_semantic_position, vert_fmt_f32, 3),
		vert_component(vert_semantic_normal,   vert_fmt_f32, 3) };
	int32_t       norm_id  = vert_format_ref(norm_format, 2);
	pos_norm_t    norm_src = { { 0, 0, 0 }, { 0, 3, 0.5f } };
	vert_packed_t norm_packed;
	vert_format_convert(norm_id, &norm_src, VERT_FORMAT_PACKED, &norm_packed, 1);
	VT_CHECK(norm_packed.norm[1] == vert_pack_snorm8(3 / sqrtf(9.25f)) && norm_packed.norm[2] == vert_pack_snorm8(0.5f / sqrtf(9.25f)), "custom normals normalize on their way to packed");
	vert_format_release(norm_id);

	vert_format_release(id);
}

///////////////////////////////////////////

static void vt_mesh_storage() {
	vert_t verts[3] = {
		{ { 0, 0, 0 }, { 0, 1, 0 }, { 0, 0 }, { 255, 255, 255, 255 } },
		{ { 1, 0, 0 }, { 0, 1, 0 }, { 1, 0 }, { 255, 255, 255, 255 } },
		{ { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1 }, { 255, 255, 255, 255 } } };
	vind_t inds[3] = { 0, 1, 2 };

	mesh_t mesh = mesh_create();
	mesh_set_data(mesh, verts, 3, inds, 3);
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_u16_normalized, "vert_t stores as packed by default");

	bounds_t bounds = mesh_get_bounds(mesh);
	VT_CHECK(fabsf(bounds.dimensions.x - 1) < 0.0001f && fabsf(bounds.dimensions.z - 1) < 0.0001f, "bounds come from the vert_t positions");

	vert_t back[3];
	VT_CHECK(!mesh_get_verts(mesh, back, 2), "a buffer that's too small gets refused");
	VT_CHECK( mesh_get_verts(mesh, back, 3) && back[1].pos.x == 1 && back[2].uv.y == 1, "packed storage reads back as vert_t");
	vind_t inds_back[3];
	VT_CHECK(mesh_get_inds(mesh, inds_back, 3) && inds_back[2] == 2, "indices read back");

	verts[1].uv = { 2, 0 };
	mesh_set_verts(mesh, verts, 3);
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_f16, "uvs past 0-1 switch the mesh to half floats");
	verts[1].uv = { 1, 0 };
	mesh_set_verts(mesh, verts, 3);
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_f16, "and it stays there, rather than switching back and forth");

	vert_component_t wide[] = {
		vert_component(vert_semantic_position, vert_fmt_f32,           3),
		vert_component(vert_semantic_normal,   vert_fmt_f32,           3),
		vert_component(vert_semantic_texcoord, vert_fmt_f32,           2),
		vert_component(vert_semantic_color,    vert_fmt_u8_normalized, 4) };
	// A mesh takes on the format of vertices that come with one, and then
	// keeps it when it's given plain vert_t afterwards.
	verts[0].norm = { 5, 6, 7 };
	mesh_set_verts_as(mesh, wide, 4, verts, 3);
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_f32 && mesh_get_verts(mesh, back, 3) && back[0].norm.x == 5, "vertices given with a format are stored in it exactly");

	verts[0].norm = { 7, 6, 5 };
	mesh_set_verts(mesh, verts, 3);
	mesh_get_verts(mesh, back,  3);
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_f32 && back[0].norm.x == 7, "and vert_t converts to the format the mesh already has");
	mesh_release(mesh);
}

///////////////////////////////////////////

static void vt_inds() {
	vert_t verts[4] = {
		{ { 0, 0, 0 }, { 0, 1, 0 }, { 0, 0 }, { 255, 255, 255, 255 } },
		{ { 1, 0, 0 }, { 0, 1, 0 }, { 1, 0 }, { 255, 255, 255, 255 } },
		{ { 1, 0, 1 }, { 0, 1, 0 }, { 1, 1 }, { 255, 255, 255, 255 } },
		{ { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1 }, { 255, 255, 255, 255 } } };
	vind_t   inds  [6] = { 0, 1, 2, 0, 2, 3 };
	uint16_t inds16[6] = { 0, 1, 2, 0, 2, 3 };
	vind_t   back  [6];
	uint16_t back16[6];

	mesh_t mesh = mesh_create();
	mesh_set_data(mesh, verts, 4, inds, 6);
	VT_CHECK(!mesh_get_inds_as(mesh, vert_fmt_u16, back16, 6),   "vind_t indices store at 32 bits");
	VT_CHECK( mesh_get_inds  (mesh, back,   6) && back[5] == 3,  "and read back as they went in");

	VT_CHECK(mesh_get_ind_type (mesh) == vert_fmt_u32, "and report as 32 bit");
	VT_CHECK(mesh_get_vert_type(mesh, nullptr, 0) == 4, "the vertex type's size can be asked for without a buffer");

	mesh_set_inds_as(mesh, vert_fmt_u16, inds16, 6);
	VT_CHECK(mesh_get_ind_type(mesh) == vert_fmt_u16, "the index type follows the indices");
	VT_CHECK(mesh_get_inds_as(mesh, vert_fmt_u16, back16, 6) && back16[5] == 3, "a mesh can switch to 16 bit indices");
	VT_CHECK(mesh_get_inds_as(mesh, vert_fmt_u32, back,   6) && back  [5] == 3, "mesh_get_inds_as widens to 32 bits too");
	VT_CHECK(mesh_get_inds  (mesh, back,   6) && back  [4] == 2, "16 bit indices widen for mesh_get_inds");

	vert_fmt_ raw_format;
	void*     raw_data;
	int32_t   raw_count;
	mesh_get_inds_raw(mesh, &raw_format, &raw_data, &raw_count, memory_reference);
	VT_CHECK(raw_format == vert_fmt_u16 && raw_count == 6 && ((uint16_t*)raw_data)[5] == 3, "raw indices come back in their stored format");
	void* raw_ref = raw_data;
	mesh_get_inds_raw(mesh, &raw_format, &raw_data, &raw_count, memory_copy);
	VT_CHECK(raw_data != raw_ref && ((uint16_t*)raw_data)[5] == 3, "and copying them gives a separate buffer");
	free(raw_data);

	vert_t a, b, c;
	VT_CHECK(mesh_get_triangle(mesh, 3, &a, &b, &c) && c.pos.z == 1 && c.pos.x == 0, "triangles read through 16 bit indices");
	ray_t hit;
	VT_CHECK(mesh_ray_intersect(mesh, ray_t{ { 0.25f, 1, 0.75f }, { 0, -1, 0 } }, cull_none, &hit) && fabsf(hit.pos.y) < 0.0001f, "raycasts work with 16 bit indices");

	mesh_set_inds(mesh, inds, 6);
	VT_CHECK(!mesh_get_inds_as(mesh, vert_fmt_u16, back16, 6), "and it can switch back to 32");
	mesh_get_inds_raw(mesh, &raw_format, &raw_data, &raw_count, memory_reference);
	VT_CHECK(raw_format == vert_fmt_u32 && ((vind_t*)raw_data)[5] == 3, "raw 32 bit indices report as 32 bit");
	log_info("[vert_test] Expected error:");
	mesh_set_inds_as(mesh, vert_fmt_f32, inds, 6);
	VT_CHECK(mesh_get_inds(mesh, back, 6) && back[5] == 3, "a format that isn't an index format changes nothing");
	mesh_release(mesh);

	// No vertex format means the vertices are vert_t
	mesh = mesh_create();
	mesh_set_data_as(mesh, nullptr, 0, verts, 4, vert_fmt_u16, inds16, 6);
	VT_CHECK(mesh_get_inds_as(mesh, vert_fmt_u16, back16, 6) && back16[2] == 2,  "mesh_set_data_as stores 16 bit indices");
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_u16_normalized,                      "and vert_t still packs when it's given without a format");
	mesh_release(mesh);

	mesh_t cube = mesh_gen_cube(vec3_one);
	uint16_t* cube_inds = (uint16_t*)malloc(sizeof(uint16_t) * mesh_get_ind_count(cube));
	VT_CHECK(mesh_get_inds_as(cube, vert_fmt_u16, cube_inds, mesh_get_ind_count(cube)), "generated meshes pick 16 bit indices on their own");
	free(cube_inds);
	mesh_release(cube);

	// Out of range indices can't be allowed to wrap into range
	vind_t   wild[3] = { 1, 70000, 65536 + 2 };
	uint16_t narrow[3];
	mesh_narrow_inds(wild, narrow, 3, 4);
	VT_CHECK(narrow[0] == 1 && narrow[1] == 0 && narrow[2] == 0, "narrowing zeroes indices that are out of range");
}

///////////////////////////////////////////

static void vt_skin() {
	vert_t verts[3] = {
		{ { 0, 0, 0 }, { 0, 1, 0 }, { 0, 0 }, { 255, 255, 255, 255 } },
		{ { 1, 0, 0 }, { 0, 1, 0 }, { 1, 0 }, { 255, 255, 255, 255 } },
		{ { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1 }, { 255, 255, 255, 255 } } };
	vind_t   inds   [3]  = { 0, 1, 2 };
	uint16_t bone_ids[12] = {};
	vec4     weights [3]  = { { 1,0,0,0 }, { 1,0,0,0 }, { 1,0,0,0 } };
	matrix   rest         = matrix_identity;

	mesh_t mesh = mesh_create();
	mesh_set_data(mesh, verts, 3, inds, 3);
	mesh_set_skin(mesh, bone_ids, 3, weights, 3, &rest, 1);

	// A scaled bone makes deformed normals long, which bytes can't hold
	matrix scaled = matrix_trs({ 0, 2, 0 }, quat_identity, { 4, 4, 4 });
	mesh_update_skin(mesh, &scaled, 1);

	vert_component_t* format = nullptr;
	vert_packed_t*    data   = nullptr;
	int32_t           format_count, vert_count;
	mesh_get_verts_raw(mesh, &format, &format_count, (void**)&data, &vert_count, memory_reference);
	VT_CHECK(vt_uv_format(mesh) == vert_fmt_u16_normalized, "a skinned mesh stays packed");
	VT_CHECK(data[0].norm[1] == 127 && data[1].uv[0] == 65535, "the rest pose is untouched by skinning");

	bounds_t bounds = mesh_get_bounds(mesh);
	VT_CHECK(fabsf(bounds.center.y - 2) < 0.0001f && fabsf(bounds.dimensions.x - 4) < 0.0001f, "skinned bounds follow the bone");

	// Skinning again replaces the old skin, here with more bones
	uint16_t second_ids [12] = { 1,0,0,0, 1,0,0,0, 1,0,0,0 };
	matrix   second_rest[2]  = { matrix_identity, matrix_identity };
	matrix   second_pose[2]  = { matrix_identity, matrix_trs({ 0, 5, 0 }, quat_identity, vec3_one) };
	mesh_set_skin   (mesh, second_ids, 3, weights, 3, second_rest, 2);
	mesh_update_skin(mesh, second_pose, 2);
	bounds = mesh_get_bounds(mesh);
	VT_CHECK(fabsf(bounds.center.y - 5) < 0.0001f && fabsf(bounds.dimensions.x - 1) < 0.0001f, "a second skin replaces the first");
	mesh_release(mesh);
}

///////////////////////////////////////////

// The default format can only be chosen before StereoKit initializes, and
// that choice shouldn't leak into the session after it.
typedef struct vt_vert_tangent_t {
	vec3    pos;
	vec3    norm;
	vec4    tangent;
	vec2    uv;
	color32 col;
} vt_vert_tangent_t;

static void vt_before_init(sk_settings_t settings) {
	vert_component_t tangent_fmt[] = {
		vert_component(vert_semantic_position, vert_fmt_f32,           3),
		vert_component(vert_semantic_normal,   vert_fmt_f32,           3),
		vert_component(vert_semantic_tangent,  vert_fmt_f32,           4),
		vert_component(vert_semantic_texcoord, vert_fmt_f32,           2),
		vert_component(vert_semantic_color,    vert_fmt_u8_normalized, 4) };
	vert_component_t invalid[] = {
		vert_component(vert_semantic_position, vert_fmt_f32, 9) };

	assets_set_vert_type(tangent_fmt, _countof(tangent_fmt));
	log_info("[vert_test] Expected error:");
	assets_set_vert_type(invalid, 1);

	if (!sk_init(settings)) { VT_CHECK(false, "StereoKit initializes with a default format set early"); return; }
	mesh_t set = mesh_gen_cube(vec3_one);
	VT_CHECK(vt_uv_format(set) == vert_fmt_f32, "a format set before init becomes the default, and a later invalid one is ignored");

	const char* obj = "v 0 0 0\nv 1 0 0\nv 1 1 0\nf 1 2 3\n";
	model_t obj_model = model_create_mem("default_format.obj", obj, strlen(obj));
	mesh_t  obj_mesh  = model_node_get_mesh(obj_model, model_node_visual_index(obj_model, 0));
	VT_CHECK(obj_mesh != nullptr && vt_uv_format(obj_mesh) == vert_fmt_f32, "models load in the default format");

	// None of the test assets have tangents, so this is a one triangle GLTF
	// with a position and a tangent stream.
	const char* gltf =
		"{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
		"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TANGENT\":1}}]}],"
		"\"accessors\":["
			"{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]},"
			"{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC4\"}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},{\"buffer\":0,\"byteOffset\":36,\"byteLength\":48}],"
		"\"buffers\":[{\"byteLength\":84,\"uri\":\"data:application/octet-stream;base64,"
			"AAAAAAAAAAAAAAAAAACAPwAAAAAAAAAAAAAAAAAAgD8AAAAAAACAPwAAAAAAAAAAAACAPwAAAAAAAIA/AAAAAAAAgD8AAAAAAAAAAAAAgD8AAIC/\"}]}";
	model_t gltf_model = model_create_mem("tangent_test.gltf", gltf, strlen(gltf));
	mesh_t  gltf_mesh  = model_node_get_mesh(gltf_model, model_node_visual_index(gltf_model, 0));
	vt_vert_tangent_t verts[3];
	VT_CHECK(gltf_mesh != nullptr
		&& mesh_get_verts_as(gltf_mesh, tangent_fmt, _countof(tangent_fmt), verts, 3)
		&& verts[1].pos.x == 1 && verts[1].tangent.y == 1 && verts[2].tangent.z == 1 && verts[2].tangent.w == -1,
		"a default format with a tangent gets it filled from a GLTF");

	log_info("[vert_test] Expected error:");
	assets_set_vert_type(nullptr, 0);
	mesh_t late = mesh_gen_cube(vec3_one);
	VT_CHECK(vt_uv_format(late) == vert_fmt_f32, "setting the format after init changes nothing");

	mesh_release (late);
	mesh_release (gltf_mesh);
	model_release(gltf_model);
	mesh_release (obj_mesh);
	model_release(obj_model);
	mesh_release (set);
	sk_shutdown();

	if (!sk_init(settings)) { VT_CHECK(false, "StereoKit initializes again"); return; }
	mesh_t fresh = mesh_gen_cube(vec3_one);
	VT_CHECK(vt_uv_format(fresh) == vert_fmt_u16_normalized, "the next session starts from StereoKit's default");
	mesh_release(fresh);
	sk_shutdown();
}

///////////////////////////////////////////

int vert_tests_run() {
	vt_failures = 0;
	log_info("[vert_test] Running vertex format tests");

	sk_settings_t settings = {};
	settings.app_name      = "StereoKitC Vertex Format Tests";
	settings.mode          = app_mode_offscreen;
	settings.standby_mode  = standby_mode_none;
	if (!sk_init(settings)) {
		log_err("[vert_test] sk_init failed");
		return 1;
	}

	vt_pack        ();
	vt_convert     ();
	vt_mesh_storage();
	vt_inds        ();
	vt_skin        ();

	sk_shutdown();

	vt_before_init(settings);
	return vt_failures;
}

///////////////////////////////////////////

int vert_bench_run() {
	const int32_t count  = 1000000;
	const int32_t passes = 20;

	vert_t*        src    = (vert_t*       )malloc(sizeof(vert_t)        * count);
	vert_t*        copy   = (vert_t*       )malloc(sizeof(vert_t)        * count);
	vert_packed_t* packed = (vert_packed_t*)malloc(sizeof(vert_packed_t) * count);
	for (int32_t i = 0; i < count; i++) {
		float t = i / (float)count;
		src[i] = { { t, t * 2, t * 3 }, vec3_normalize({ t + 0.1f, 1 - t, 0.5f }), { t, 1 - t }, { 255, 128, 0, 255 } };
	}

	stm_setup();
	double   ns_copy = 1e30, ns_pack = 1e30, ns_pack_f16 = 1e30, ns_unpack = 1e30;
	for (int32_t p = 0; p < passes; p++) {
		uint64_t start = stm_now();
		memcpy(copy, src, sizeof(vert_t) * count);
		ns_copy     = fmin(ns_copy,     stm_ns(stm_since(start)) / count);

		start = stm_now();
		vert_format_pack(src, packed, count, false);
		ns_pack     = fmin(ns_pack,     stm_ns(stm_since(start)) / count);

		start = stm_now();
		vert_format_unpack(packed, copy, count, false);
		ns_unpack   = fmin(ns_unpack,   stm_ns(stm_since(start)) / count);

		start = stm_now();
		vert_format_pack(src, packed, count, true);
		ns_pack_f16 = fmin(ns_pack_f16, stm_ns(stm_since(start)) / count);
	}

	// A mesh small enough to stay in cache shows the math, not the memory.
	// Half of these normals need normalizing, which is the slower path.
	const int32_t small       = 4096;
	const int32_t small_reps  = 256;
	double        ns_small    = 1e30, ns_small_norm = 1e30;
	for (int32_t p = 0; p < passes; p++) {
		uint64_t start = stm_now();
		for (int32_t r = 0; r < small_reps; r++) vert_format_pack(src, packed, small, false);
		ns_small = fmin(ns_small, stm_ns(stm_since(start)) / (small * small_reps));
	}
	for (int32_t i = 0; i < small; i += 2) src[i].norm = src[i].norm * 3.0f;
	for (int32_t p = 0; p < passes; p++) {
		uint64_t start = stm_now();
		for (int32_t r = 0; r < small_reps; r++) vert_format_pack(src, packed, small, false);
		ns_small_norm = fmin(ns_small_norm, stm_ns(stm_since(start)) / (small * small_reps));
	}

	printf("[vert_bench] %d vertices in cache, ns per vertex\n", small);
	printf("[vert_bench]   vert_t to packed, unit normals     %6.2f\n", ns_small);
	printf("[vert_bench]   vert_t to packed, half need fixing %6.2f\n", ns_small_norm);
	printf("[vert_bench] %d vertices, best of %d passes, ns per vertex\n", count, passes);
	printf("[vert_bench]   memcpy vert_t        %6.2f\n", ns_copy);
	printf("[vert_bench]   vert_t to packed     %6.2f  (%.1fx memcpy)\n", ns_pack,     ns_pack     / ns_copy);
	printf("[vert_bench]   vert_t to packed f16 %6.2f  (%.1fx memcpy)\n", ns_pack_f16, ns_pack_f16 / ns_copy);
	printf("[vert_bench]   packed to vert_t     %6.2f  (%.1fx memcpy)\n", ns_unpack,   ns_unpack   / ns_copy);

	free(src);
	free(copy);
	free(packed);
	return 0;
}
