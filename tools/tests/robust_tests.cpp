// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#include "robust_tests.h"

#include <stereokit.h>
#include <stereokit_ui.h>
#include <libraries/atomic_util.h>
#include <libraries/ferr_thread.h>

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <limits.h>

using namespace sk;

///////////////////////////////////////////

static int rt_failures = 0;

#define RT_CHECK(condition, description) do { \
	if (condition) { log_infof("[robust_test] pass: %s", description); } \
	else           { log_errf ("[robust_test] FAIL: %s", description); rt_failures += 1; } \
	} while (0)

static bool rt_near(vec3 a, vec3 b) { return vec3_distance(a, b) < 0.001f; }

// Loads finish on asset threads and the main thread, so this pumps both.
static void rt_finish_loads() { assets_block_for_priority(INT_MAX); }

static model_t rt_model(const char* id, const char* data) {
	model_t model = model_create_mem(id, data, strlen(data));
	rt_finish_loads();
	return model;
}

// Wraps glTF JSON in a .glb container, so loads can rely on its signature.
static int32_t rt_make_glb(const char* json, uint8_t* out, int32_t out_size) {
	int32_t json_len = (int32_t)strlen(json);
	int32_t padded   = (json_len + 3) & ~3;
	int32_t total    = 12 + 8 + padded;
	if (total > out_size) return 0;
	uint32_t header[5] = { 0x46546C67, 2, (uint32_t)total, (uint32_t)padded, 0x4E4F534A };
	memcpy(out, header, sizeof(header));
	memcpy(out + 20, json, json_len);
	memset(out + 20 + json_len, ' ', padded - json_len);
	return total;
}

static const char* rt_anim_gltf(const char* times_and_values_b64, int32_t buffer_len, int32_t key_count) {
	static char json[2048];
	snprintf(json, sizeof(json),
		"{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"root\"}],"
		"\"buffers\":[{\"byteLength\":%d,\"uri\":\"data:application/octet-stream;base64,%s\"}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":%d},{\"buffer\":0,\"byteOffset\":%d,\"byteLength\":%d}],"
		"\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":%d,\"type\":\"SCALAR\"},{\"bufferView\":1,\"componentType\":5126,\"count\":%d,\"type\":\"VEC3\"}],"
		"\"animations\":[{\"name\":\"a\",\"samplers\":[{\"input\":0,\"output\":1,\"interpolation\":\"LINEAR\"}],\"channels\":[{\"sampler\":0,\"target\":{\"node\":0,\"path\":\"translation\"}}]}]}",
		buffer_len, times_and_values_b64, key_count*4, key_count*4, key_count*12, key_count, key_count);
	return json;
}

///////////////////////////////////////////

static void rt_gradient() {
	gradient_t grad = gradient_create();
	gradient_add   (grad, { 1,0,0,1 }, 0);
	gradient_add   (grad, { 0,1,0,1 }, 1);
	gradient_remove(grad, 0);
	RT_CHECK(gradient_count(grad) == 1, "Gradient.Remove drops the key");
	gradient_add(grad, { 0,0,1,1 }, 0.5f);
	gradient_add(grad, { 1,1,1,1 }, 0.75f);
	RT_CHECK(gradient_count(grad) == 3, "Gradient.Add after a Remove grows correctly");
	log_info("[robust_test] Expected errors:");
	gradient_remove(grad, 7);
	gradient_set   (grad, -1, { 1,1,1,1 }, 0);
	RT_CHECK(gradient_count(grad) == 3, "out of range Gradient indices are ignored");
	gradient_destroy(grad);
}

///////////////////////////////////////////

static void rt_hierarchy() {
	matrix up      = matrix_t({ 0,1,0 });
	matrix forward = matrix_t({ 0,0,1 });
	hierarchy_push(matrix_identity);
	hierarchy_pop ();
	log_info("[robust_test] Expected error:");
	hierarchy_pop ();
	hierarchy_push(up);
	hierarchy_push(forward);
	RT_CHECK(rt_near(hierarchy_to_world_point(vec3_zero), { 0,1,1 }), "an extra Hierarchy.Pop doesn't corrupt the stack");
	hierarchy_pop();
	hierarchy_pop();
}

///////////////////////////////////////////

static void rt_model_node_mesh() {
	mesh_t     mesh  = mesh_gen_cube(vec3_one);
	material_t mat   = material_find(default_id_material);
	model_t    model = model_create();
	model_node_add(model, "a", matrix_identity);
	model_node_id b = model_node_add(model, "b", matrix_t({ 0,2,0 }));
	model_node_set_mesh    (model, b, mesh);
	model_node_set_material(model, b, mat);

	RT_CHECK(model_node_get_visible(model, b),          "a mesh given to an empty node is visible");
	RT_CHECK(model_node_visual_index(model, 0) == b,    "the new visual points at its own node");
	RT_CHECK(rt_near(model_get_bounds(model).center, { 0,2,0 }), "the new visual is placed at its node");

	model_release   (model);
	mesh_release    (mesh);
	material_release(mat);
}

///////////////////////////////////////////

static void rt_animation() {
	// Keys at 0 and 1, moving up one meter.
	model_t model = rt_model("rt_anim.gltf", rt_anim_gltf("AAAAAAAAgD8AAAAAAAAAAAAAAAAAAAAAAACAPwAAAAA=", 32, 2));
	model_play_anim_idx(model, 0, anim_mode_manual);
	model_set_anim_time(model, 0.25f);
	model_step_anim    (model);

	model_node_id root  = model_node_get_root(model);
	model_node_id child = model_node_add_child(model, root, "child", matrix_t({ 0,0,1 }));
	model_set_anim_time(model, 0.5f);
	model_step_anim    (model);
	vec3 expected = matrix_transform_pt(model_node_get_transform_model(model, root), { 0,0,1 });
	vec3 actual   = matrix_transform_pt(model_node_get_transform_model(model, child), vec3_zero);
	RT_CHECK(rt_near(expected, actual), "nodes added after an animation plays follow it");
	model_release(model);

	// Every key at time 0, a zero length clip.
	model = rt_model("rt_zero.gltf", rt_anim_gltf("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAIA/AAAAAAAAAAA=", 32, 2));
	model_play_anim_idx(model, 0, anim_mode_loop);
	model_step_anim    (model);
	RT_CHECK(model_anim_active_time(model) == 0 && model_anim_active_completion(model) == 1, "a looping zero length animation doesn't hang");
	model_release(model);

	// Keys at 0, 1, 1, 2, a duplicated key time.
	model = rt_model("rt_dupe.gltf", rt_anim_gltf("AAAAAAAAgD8AAIA/AAAAQAAAAAAAAAAAAAAAAAAAAAAAAIA/AAAAAAAAAAAAAABAAAAAAAAAAAAAAEBAAAAAAA==", 64, 4));
	model_play_anim_idx(model, 0, anim_mode_manual);
	model_set_anim_time(model, 1.0f);
	model_step_anim    (model);
	RT_CHECK(model_anim_active_time(model) == 1, "landing exactly on a duplicated key time doesn't hang");
	model_release(model);

	// 16 key times with only 2 values.
	const char* short_out = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"root\"}],"
		"\"buffers\":[{\"byteLength\":88,\"uri\":\"data:application/octet-stream;base64,AAAAAAAAgD8AAABAAABAQAAAgEAAAKBAAADAQAAA4EAAAABBAAAQQQAAIEEAADBBAABAQQAAUEEAAGBBAABwQQAAAAAAAAAAAAAAAAAAgD8AAAAAAAAAAA==\"}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":64},{\"buffer\":0,\"byteOffset\":64,\"byteLength\":24}],"
		"\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":16,\"type\":\"SCALAR\"},{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"}],"
		"\"animations\":[{\"name\":\"a\",\"samplers\":[{\"input\":0,\"output\":1,\"interpolation\":\"LINEAR\"}],\"channels\":[{\"sampler\":0,\"target\":{\"node\":0,\"path\":\"translation\"}}]}]}";
	log_info("[robust_test] Expected error:");
	model = rt_model("rt_short_out.gltf", short_out);
	RT_CHECK(model_asset_state(model) < 0, "a glTF animation with too few values fails to load");
	model_release(model);
}

///////////////////////////////////////////

static void rt_gltf() {
	// A triangle whose third index points past its three vertices.
	const char* bad_index = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
		"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]}],"
		"\"buffers\":[{\"byteLength\":44,\"uri\":\"data:application/octet-stream;base64,AAAAAAAAAAAAAAAAAACAPwAAAAAAAAAAAAAAAAAAgD8AAAAAAAABAAcAAAA=\"}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},{\"buffer\":0,\"byteOffset\":36,\"byteLength\":6}],"
		"\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]},{\"bufferView\":1,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}]}";
	log_info("[robust_test] Expected error:");
	model_t model = rt_model("rt_bad_index.gltf", bad_index);
	RT_CHECK(model_asset_state(model) < 0, "a glTF index past the vertex count fails to load");
	model_release(model);

	// A byteOffset large enough to wrap cgltf's own size math.
	const char* wrap = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
		"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
		"\"buffers\":[{\"byteLength\":44,\"uri\":\"data:application/octet-stream;base64,AAAAAAAAAAAAAAAAAACAPwAAAAAAAAAAAAAAAAAAgD8AAAAAAAABAAcAAAA=\"}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36}],"
		"\"accessors\":[{\"bufferView\":0,\"byteOffset\":18446744073709551600,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]}]}";
	log_info("[robust_test] Expected error:");
	model = rt_model("rt_wrap.gltf", wrap);
	RT_CHECK(model_asset_state(model) < 0, "a glTF offset that wraps the size math fails to load");
	model_release(model);
}

///////////////////////////////////////////

static void rt_memory_ids() {
	const char* json_a = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"a\"}]}";
	const char* json_b = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0,1]}],\"nodes\":[{\"name\":\"b\"},{\"name\":\"c\"}]}";
	uint8_t glb_a[512], glb_b[512];
	int32_t size_a = rt_make_glb(json_a, glb_a, sizeof(glb_a));
	int32_t size_b = rt_make_glb(json_b, glb_b, sizeof(glb_b));

	model_t a       = model_create_mem("rt_model_a", glb_a, size_a);
	model_t b       = model_create_mem("rt_model_b", glb_b, size_b);
	model_t a_again = model_create_mem("rt_model_a", glb_b, size_b);
	rt_finish_loads();
	RT_CHECK(a != nullptr && model_asset_state(a) == asset_state_loaded, "a .glb loads from its signature without an extension");
	RT_CHECK(a != b,                                                       "different ids give different models");
	RT_CHECK(a == a_again,                                                 "the same id gives back the same model");
	RT_CHECK(model_node_count(a) == 1 && model_node_count(b) == 2,         "models with different ids keep their own data");
	model_release(a);
	model_release(b);
	model_release(a_again);

	log_info("[robust_test] Expected error:");
	model_t no_ext = model_create_mem("rt_model_text", json_a, strlen(json_a));
	RT_CHECK(no_ext == nullptr, "a .gltf without an extension isn't guessed at");
}

///////////////////////////////////////////

static const int32_t RT_THREADS = 8;
static const int32_t RT_ROUNDS  = 60;

struct rt_race_t {
	int32_t started;
	int32_t finished;
	int32_t round;
	model_t models[RT_THREADS];
	mesh_t  meshes[RT_THREADS];
	tex_t   texs  [RT_THREADS];
	sound_t sounds[RT_THREADS];
};

static const char rt_race_ply[] =
	"ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\nproperty float y\nproperty float z\n"
	"element face 1\nproperty list uchar int vertex_indices\nend_header\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n";
static const uint8_t rt_race_wav[48] = { 'R','I','F','F', 40,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0, 1,0, 1,0,
	0x80,0xBB,0,0, 0x00,0x77,0x01,0, 2,0, 16,0, 'd','a','t','a', 4,0,0,0, 0,0,0,0 };
static const uint8_t rt_race_tga[22] = { 0,0,2, 0,0,0,0,0, 0,0,0,0, 1,0,1,0, 32,8, 255,255,255,255 };

static int32_t rt_race_thread(void* arg) {
	rt_race_t* race = (rt_race_t*)arg;
	int32_t    idx  = atomic_increment(&race->started) - 1;
	while (atomic_load_i32_acq(&race->started) < RT_THREADS) {}

	char id[64];
	snprintf(id, sizeof(id), "rt_race_%d", race->round);
	race->texs  [idx] = tex_create_mem  (id, rt_race_tga, sizeof(rt_race_tga));
	race->sounds[idx] = sound_create_mem(id, rt_race_wav, sizeof(rt_race_wav));
	race->models[idx] = model_create_mem(id, rt_race_ply, sizeof(rt_race_ply) - 1);
	// The id the Model loader gives its own mesh, so this races the asset threads too
	snprintf(id, sizeof(id), "rt_race_%d/mesh", race->round);
	race->meshes[idx] = mesh_create_mem (id, rt_race_ply, sizeof(rt_race_ply) - 1);
	atomic_increment(&race->finished);
	return 0;
}

static void rt_same_id_threads() {
	int32_t split = 0, split_mesh = 0, unloaded = 0;
	for (int32_t r = 0; r < RT_ROUNDS; r++) {
		rt_race_t race = {};
		race.round = r;
		for (int32_t t = 0; t < RT_THREADS; t++) ft_thread_create(rt_race_thread, &race);
		while (atomic_load_i32_acq(&race.finished) < RT_THREADS) ft_yield();
		rt_finish_loads();

		mesh_t model_mesh = model_node_get_mesh(race.models[0], model_node_visual_index(race.models[0], 0));
		if (model_mesh != race.meshes[0]) split_mesh += 1;
		mesh_release(model_mesh);
		for (int32_t t = 0; t < RT_THREADS; t++) {
			if (race.models[t] != race.models[0] || race.meshes[t] != race.meshes[0] || race.texs[t] != race.texs[0] || race.sounds[t] != race.sounds[0]) split += 1;
			if (model_asset_state(race.models[t]) != asset_state_loaded || mesh_asset_state (race.meshes[t]) != asset_state_loaded ||
			    tex_asset_state  (race.texs  [t]) != asset_state_loaded || sound_asset_state(race.sounds[t]) != asset_state_loaded) unloaded += 1;
			model_release(race.models[t]);
			mesh_release (race.meshes[t]);
			tex_release  (race.texs  [t]);
			sound_release(race.sounds[t]);
		}
		sk_step(nullptr);
	}
	RT_CHECK(split      == 0, "threads loading the same id share one asset");
	RT_CHECK(split_mesh == 0, "a Mesh and a Model loading the same file share the mesh");
	RT_CHECK(unloaded   == 0, "assets loaded by racing threads all finish");
}

///////////////////////////////////////////

static int32_t rt_ind_count(model_t model) {
	if (model == nullptr || model_asset_state(model) < 0) return -1;
	mesh_t  mesh  = model_node_get_mesh(model, model_node_visual_index(model, 0));
	int32_t count = mesh ? mesh_get_ind_count(mesh) : -1;
	mesh_release(mesh);
	return count;
}

// STL and PLY parse in the mesh's load, so a bad file errors the mesh.
static bool rt_mesh_failed(model_t model) {
	if (model == nullptr || model_asset_state(model) < 0) return true;
	mesh_t mesh   = model_node_get_mesh(model, model_node_visual_index(model, 0));
	bool   failed = mesh == nullptr || mesh_asset_state(mesh) < 0;
	mesh_release(mesh);
	return failed;
}

// A unit cube of 8 points and 12 triangles, through draco_encoder -cl 7.
// Its byte length, POSITION count and the base64 are filled in per case.
static const char* rt_draco_gltf(int32_t byte_length, int32_t position_count, const char* b64) {
	static char json[2048];
	snprintf(json, sizeof(json),
		"{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
		"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":1},\"indices\":0,"
			"\"extensions\":{\"KHR_draco_mesh_compression\":{\"bufferView\":0,\"attributes\":{\"POSITION\":0}}}}]}],"
		"\"accessors\":[{\"componentType\":5123,\"count\":36,\"type\":\"SCALAR\"},"
			"{\"componentType\":5126,\"count\":%d,\"type\":\"VEC3\",\"min\":[-0.5,-0.5,-0.5],\"max\":[0.5,0.5,0.5]}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteLength\":%d}],"
		"\"buffers\":[{\"byteLength\":%d,\"uri\":\"data:application/octet-stream;base64,%s\"}],"
		"\"extensionsUsed\":[\"KHR_draco_mesh_compression\"],\"extensionsRequired\":[\"KHR_draco_mesh_compression\"]}",
		position_count, byte_length, byte_length, b64);
	return json;
}

static void rt_draco() {
	const char* cube = "RFJBQ08CAgEBAAAACAwACwAAA2+rFAEBEAH/AAABAAkDAAACAQEBAAMDATABEAMAmJYUGAAEAAAAAP8HAAAAAAC/AAAAvwAAAL8AAIA/Cw==";
	model_t model = rt_model("rt_draco.gltf", rt_draco_gltf(79, 8, cube));
	RT_CHECK(model_node_visual_count(model) == 1 && rt_near(model_get_bounds(model).dimensions, vec3_one), "a Draco compressed glTF loads");
	mesh_t mesh = model_node_visual_count(model) == 1 ? model_node_get_mesh(model, model_node_visual_index(model, 0)) : nullptr;
	RT_CHECK(mesh != nullptr && mesh_get_ind_count(mesh) == 36 && mesh_get_vert_count(mesh) == 8, "a Draco mesh keeps its triangles and points");
	mesh_release (mesh);
	model_release(model);

	// Exporters point identical primitives at one compressed view and its accessors.
	static char shared[2560];
	const char* single = rt_draco_gltf(79, 8, cube);
	const char* meshes = strstr(single, "\"primitives\":[") + strlen("\"primitives\":[");
	const char* end    = strstr(meshes, "]}],\"accessors\"");
	snprintf(shared, sizeof(shared), "%.*s,%.*s%s", (int)(end - single), single, (int)(end - meshes), meshes, end);
	model = rt_model("rt_draco_shared.gltf", shared);
	RT_CHECK(model_node_visual_count(model) == 2, "primitives sharing one Draco view both load");
	model_release(model);

	log_info("[robust_test] Expected warning:");
	model = rt_model("rt_draco_count.gltf", rt_draco_gltf(79, 9, cube));
	RT_CHECK(model_node_visual_count(model) == 0, "a Draco mesh that disagrees with its accessors is skipped");
	model_release(model);

	log_info("[robust_test] Expected warning:");
	model = rt_model("rt_draco_short.gltf", rt_draco_gltf(48, 8, "RFJBQ08CAgEBAAAACAwACwAAA2+rFAEBEAH/AAABAAkDAAACAQEBAAMDATABEAMAmJYUGAAEAAAA"));
	RT_CHECK(model_node_visual_count(model) == 0, "truncated Draco data is skipped");
	model_release(model);
}

///////////////////////////////////////////

static void rt_obj_stl_ply() {
	model_t model = rt_model("rt_neg.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf -1 -2 -3\n");
	RT_CHECK(rt_ind_count(model) == 3, "OBJ relative indices load");
	model_release(model);

	model = rt_model("rt_pent.obj", "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0.5 2 0\nv 0 1 0\nf 1 2 3 4 5\n");
	RT_CHECK(rt_ind_count(model) == 9, "OBJ n-gons triangulate fully");
	model_release(model);

	log_info("[robust_test] Expected warning:");
	model = rt_model("rt_short.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2\nf 1 2 9\nf 1 2 3\n");
	RT_CHECK(rt_ind_count(model) == 3, "OBJ faces that are too short or out of range are skipped");
	model_release(model);

	// 84 byte header claiming two million triangles.
	uint8_t big_stl[84] = {};
	uint32_t tri_count  = 2000000;
	memcpy(big_stl + 80, &tri_count, sizeof(tri_count));
	log_info("[robust_test] Expected error:");
	model = model_create_mem("rt_big.stl", big_stl, sizeof(big_stl));
	rt_finish_loads();
	RT_CHECK(rt_mesh_failed(model), "a binary STL that claims more triangles than it holds fails");
	model_release(model);

	// A binary STL whose header starts with "solid", as many exporters write.
	uint8_t solid_stl[84 + 50] = {};
	memcpy(solid_stl, "solid exporter", 14);
	tri_count = 1;
	memcpy(solid_stl + 80, &tri_count, sizeof(tri_count));
	float tri[12] = { 0,0,1,  0,0,0,  1,0,0,  0,1,0 };
	memcpy(solid_stl + 84, tri, sizeof(tri));
	model = model_create_mem("rt_solid.stl", solid_stl, sizeof(solid_stl));
	rt_finish_loads();
	RT_CHECK(rt_ind_count(model) == 3, "a binary STL starting with \"solid\" loads as binary");
	model_release(model);

	const char* bad_plys[] = {
		"ply\nformat ascii 1.0\nproperty float x\nelement vertex 1\nend_header\n0\n",
		"ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\nproperty float y\nproperty fmoat z\nend_header\n0 0 0\n1 YYYY",
		"ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\nproperty float y\nproperty float z\nelement face 1\nproperty list uchar int vertex_index\nend_header\n0 0 0\n1 0 0\n0 1 0\n-5 0 1 2\n",
		"ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\nproperty float y\nproperty float z\nelement face 1\nproperty list uchar int vertex_index\nend_header\n0 0 0\n1 0 0\n0 1 0\n3 0 1 9\n",
		"ply\nformat ascii 1.0\nelement vertex 2000000000\nproperty float x\nend_header\n0\n",
	};
	for (int32_t i = 0; i < (int32_t)(sizeof(bad_plys)/sizeof(bad_plys[0])); i++) {
		char id[32];
		snprintf(id, sizeof(id), "rt_bad_%d.ply", i);
		log_info("[robust_test] Expected warning:");
		model = rt_model(id, bad_plys[i]);
		RT_CHECK(rt_mesh_failed(model), "a malformed PLY fails to load");
		model_release(model);
	}

	model = rt_model("rt_quad.ply", "ply\nformat ascii 1.0\nelement vertex 4\nproperty float x\nproperty float y\nproperty float z\nelement face 1\nproperty list uchar int vertex_index\nend_header\n0 0 0\n1 0 0\n1 1 0\n0 1 0\n4 0 1 2 3\n");
	RT_CHECK(rt_ind_count(model) == 6, "a PLY quad becomes two triangles");
	model_release(model);
}

///////////////////////////////////////////

static void rt_texture() {
	RT_CHECK(tex_format_size(tex_format_rgba32, 4, 4) == 64, "tex_format_size reports bytes");

	char hdr[128];
	int32_t len = snprintf(hdr, sizeof(hdr), "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 64 +X 128\n");
	hdr[len++] = 2; hdr[len++] = 2; hdr[len++] = 0; hdr[len++] = (char)128;
	log_info("[robust_test] Expected warning:");
	tex_t tex = tex_create_mem(nullptr, hdr, len, tex_data_none);
	rt_finish_loads();
	RT_CHECK(tex_asset_state(tex) < 0, "a truncated .hdr fails to load");
	tex_release(tex);

	// 20000x1, with all of its pixels, so only the size limit can reject it.
	static uint8_t tga[18 + 20000*4] = { 0,0,2, 0,0,0,0,0, 0,0,0,0, 20000 & 0xFF,20000 >> 8, 1,0, 32,8 };
	log_info("[robust_test] Expected warning:");
	tex = tex_create_mem("rt_wide.tga", tga, sizeof(tga), tex_data_none);
	rt_finish_loads();
	RT_CHECK(tex_asset_state(tex) < 0, "an image over the size limit fails to load");
	tex_release(tex);
}

///////////////////////////////////////////

static void rt_sound() {
	// A valid 48kHz mono 16 bit WAV with an empty data chunk.
	uint8_t wav[44] = { 'R','I','F','F', 36,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0, 1,0, 1,0,
		0x80,0xBB,0,0, 0x00,0x77,0x01,0, 2,0, 16,0, 'd','a','t','a', 0,0,0,0 };
	log_info("[robust_test] Expected error:");
	sound_t sound = sound_create_mem("rt_empty.wav", wav, sizeof(wav));
	rt_finish_loads();
	RT_CHECK(sound_asset_state(sound) < 0, "a sound with no frames fails to load");
	sound_play_t play = {};
	play.flags = sound_flags_loop;
	sound_play(sound, vec3_zero, &play);
	RT_CHECK(true, "playing an empty sound with Loop doesn't hang");
	sound_release(sound);

	sound_t stream = sound_create_stream(1);
	sound_write_samples(stream, nullptr, 100);
	RT_CHECK(true, "writing a null sample buffer is ignored");
	sound_release(stream);
}

///////////////////////////////////////////

static int32_t   rt_ui_frame = 0;
static id_hash_t rt_ui_hashes[3];

static void rt_ui_step() {
	rt_ui_hashes[rt_ui_frame] = ui_stack_hash("btn");
	if (rt_ui_frame == 0) {
		ui_push_id     ("leaked");
		ui_push_enabled(false);
		log_info("[robust_test] Expected errors:");
		ui_layout_pop  ();
		ui_panel_end   ();
		ui_window_end  ();
		ui_handle_end  ();
	}
	if (rt_ui_frame == 2) {
		pose_t pose = pose_identity;
		ui_window_begin("rt_window", &pose);
		ui_window_end  ();
	}
	rt_ui_frame += 1;
}

static void rt_ui() {
	rt_ui_frame = 0;
	log_info("[robust_test] Expected errors on the next step:");
	for (int32_t i = 0; i < 3; i++) sk_step(rt_ui_step);
	RT_CHECK(rt_ui_hashes[0] == rt_ui_hashes[1] && rt_ui_hashes[1] == rt_ui_hashes[2], "an unpopped UI id doesn't carry into the next frame");
	RT_CHECK(ui_is_enabled(), "an unpopped UI enabled state doesn't carry into the next frame");
}

///////////////////////////////////////////

int robust_tests_run() {
	rt_failures = 0;
	log_info("[robust_test] Running malformed input and misuse tests");

	sk_settings_t settings = {};
	settings.app_name      = "StereoKitC Robustness Tests";
	settings.mode          = app_mode_offscreen;
	settings.standby_mode  = standby_mode_none;
	if (!sk_init(settings)) {
		log_err("[robust_test] sk_init failed");
		return 1;
	}

	rt_gradient       ();
	rt_hierarchy      ();
	rt_model_node_mesh();
	rt_animation      ();
	rt_gltf           ();
	rt_memory_ids     ();
	rt_same_id_threads();
	rt_draco          ();
	rt_obj_stl_ply    ();
	rt_texture        ();
	rt_sound          ();
	rt_ui             ();

	sk_shutdown();

	if (rt_failures == 0) log_info("[robust_test] all tests passed!");
	else                  log_errf("[robust_test] %d checks failed!", rt_failures);
	return rt_failures;
}
