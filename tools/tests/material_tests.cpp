// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#include "material_tests.h"

#include <stereokit.h>
#include <asset_types/material.h>
#include <asset_types/shader.h>
#include <asset_types/texture.h>
#include <asset_types/texture_.h>
#include <libraries/atomic_util.h>
#include <libraries/ferr_thread.h>
#include <spec_constant_test.hlsl.h>

#include <string.h>

using namespace sk;

///////////////////////////////////////////

static int mt_failures = 0;

#define MT_CHECK(condition, description) do { \
	if (condition) { log_infof("[material_test] pass: %s", description); } \
	else           { log_errf ("[material_test] FAIL: %s", description); mt_failures += 1; } \
	} while (0)

static const int32_t mt_shadow = 1;

static material_t mt_create(const char* shader_id) {
	shader_t   shader = shader_find(shader_id);
	material_t result = material_create(shader);
	shader_release(shader);
	return result;
}

static float mt_gpu_float(skr_material_t* gpu, const char* name) {
	float result = -1;
	skr_material_get_param(gpu, name, sksc_shader_var_float, 1, &result);
	return result;
}

static int32_t mt_prop_count(material_t material) {
	int32_t result = 0;
	for (material_prop_t* prop = material_first_prop(material); prop != nullptr; prop = material_next_prop(prop)) result += 1;
	return result;
}

static tex_t mt_tex(int32_t size) {
	color32 colors[8 * 8] = {};
	tex_t   result        = tex_create(tex_type_image, tex_format_rgba32);
	tex_set_colors(result, size, size, colors, tex_data_immediate);
	return result;
}

///////////////////////////////////////////

static void mt_properties() {
	material_t mat = mt_create(default_id_shader_pbr);

	MT_CHECK(material_get_float(mat, "roughness") == 1,       "an unset float reads the shader's default");
	MT_CHECK(material_get_texture(mat, "diffuse") == nullptr, "an unset texture reads null");
	material_set_float(mat, "roughness", 0.25f);
	MT_CHECK(material_get_float(mat, "roughness") == 0.25f,   "a float round trips");

	vec4 trans = { 1,2,3,4 };
	material_set_vector4(mat, "tex_trans", trans);
	material_set_vector2(mat, "tex_trans", vec2{ 8,9 });
	vec4 got = material_get_vector4(mat, "tex_trans");
	MT_CHECK(got.x == 8 && got.y == 9 && got.z == 3 && got.w == 4, "a smaller value only writes the start");
	material_set_vector4(mat, "metallic", trans);
	MT_CHECK(material_get_float(mat, "metallic") == 1 && material_get_float(mat, "roughness") == 0.25f, "a larger value doesn't reach the next parameter");

	tex_t tex = mt_tex(4);
	MT_CHECK(material_set_texture(mat, "diffuse", tex), "a declared texture is accepted");
	tex_t got_tex = material_get_texture(mat, "diffuse");
	MT_CHECK(got_tex == tex, "a texture round trips");
	tex_release(got_tex);
	material_set_texture(mat, "diffuse", nullptr);
	MT_CHECK(material_get_texture(mat, "diffuse") == nullptr, "null clears a texture");
	material_set_texture(mat, "diffuse", tex);
	material_reset_param(mat, "diffuse");
	material_reset_param(mat, "roughness");
	MT_CHECK(material_get_texture(mat, "diffuse") == nullptr && material_get_float(mat, "roughness") == 1, "reset puts back the defaults");
	uint32_t version = mat->version;
	material_reset_param(mat, "roughness");
	log_info("[material_test] Expected warning:");
	material_reset_param(mat, "not_declared");
	MT_CHECK(mat->version == version, "resetting something unset changes nothing");
	material_set_float(mat, "roughness", 0.25f);

	MT_CHECK(!material_set_texture(mat, "not_declared", tex), "an undeclared texture is refused");
	material_set_float(mat, "not_declared", 1);
	MT_CHECK(mt_prop_count(mat) == 3, "an undeclared float isn't kept");

	material_set_texture(mat, "diffuse", tex);
	material_t copy = material_copy(mat);
	MT_CHECK(material_resolve(mat, 0) == material_resolve(copy, 0), "a copy resolves the same as its source");

	shader_t unlit = shader_find(default_id_shader_unlit);
	material_set_shader(mat, unlit);
	got = material_get_vector4(mat, "tex_trans");
	MT_CHECK(got.x == 8 && got.w == 4,                       "a shader swap keeps shared values");
	got_tex = material_get_texture(mat, "diffuse");
	MT_CHECK(got_tex == tex,                                 "a shader swap keeps shared textures");
	MT_CHECK(mt_prop_count(mat) == 2,                          "a shader swap drops the rest");
	MT_CHECK(material_get_float(copy, "roughness") == 0.25f, "a copy is independent of its source");
	tex_release     (got_tex);
	tex_release     (tex);
	shader_release  (unlit);
	material_release(mat);
	material_release(copy);
	sk_step(nullptr);
}

///////////////////////////////////////////

static void mt_spec_params() {
	shader_t   shader = shader_create_mem((void*)sks_spec_constant_test_hlsl, sizeof(sks_spec_constant_test_hlsl));
	material_t mat    = material_create(shader);
	shader_release(shader);

	int32_t  i = 7,     got_i = 0;
	float    f = 0.75f, got_f = 0;
	uint32_t off = 0,   got_u = 1;
	material_set_param(mat, "COLOR_STEPS", material_param_int,     &i);
	material_set_param(mat, "BRIGHTNESS",  material_param_unknown, &f);
	material_set_param(mat, "USE_TINT",    material_param_uint,    &off);
	MT_CHECK(material_get_int(mat, "COLOR_STEPS") == 7 && material_get_float(mat, "BRIGHTNESS") == 0.75f && !material_get_bool(mat, "USE_TINT"), "set_param reaches spec constants");
	bool found =
		material_get_param(mat, "COLOR_STEPS", material_param_unknown, &got_i) &&
		material_get_param(mat, "BRIGHTNESS",  material_param_float,   &got_f) &&
		material_get_param(mat, "USE_TINT",    material_param_uint,    &got_u);
	MT_CHECK(found && got_i == 7 && got_f == 0.75f && got_u == 0, "get_param reads spec constants");
	material_set_param(mat, "COLOR_STEPS", material_param_float, &f);
	MT_CHECK(material_get_int(mat, "COLOR_STEPS") == 0, "set_param converts to the constant's type");
	MT_CHECK(!material_has_param(mat, "COLOR_STEPS", material_param_vector4), "a spec constant is never a vector");

	material_release(mat);
	sk_step(nullptr);
}

///////////////////////////////////////////

static void mt_sharing() {
	material_t mats[8];
	int32_t    start = material_cache_count();
	for (int32_t i = 0; i < 8; i++) {
		mats[i] = mt_create(default_id_shader_pbr);
		material_set_float(mats[i], "metallic", 0.123f);
		material_resolve(mats[i], 0);
	}
	MT_CHECK(material_cache_count() == start + 1, "identical Materials share a GPU material");

	material_set_float(mats[3], "metallic", 0.5f);
	MT_CHECK(material_resolve(mats[3], 0) != material_resolve(mats[0], 0), "a changed Material stops sharing");
	MT_CHECK(mt_gpu_float(material_resolve(mats[0], 0), "metallic") == 0.123f, "the rest keep their value");
	MT_CHECK(mt_gpu_float(material_resolve(mats[3], 0), "metallic") == 0.5f,   "the changed one has its own");
	MT_CHECK(material_cache_count() == start + 2, "a change makes one more GPU material");

	material_set_float(mats[3], "metallic", 0.123f);
	MT_CHECK(material_resolve(mats[3], 0) == material_resolve(mats[0], 0), "changing back shares again");
	MT_CHECK(material_cache_count() == start + 1, "changing back frees the extra");

	material_set_float(mats[3], "metallic", 0.6f);
	skr_material_t* animated = material_resolve(mats[3], 0);
	bool            stable   = true;
	for (int32_t i = 0; i < 100; i++) {
		material_set_float(mats[3], "metallic", 0.7f + i * 0.001f);
		skr_material_t* gpu = material_resolve(mats[3], 0);
		stable = stable && gpu == animated && mt_gpu_float(gpu, "metallic") == 0.7f + i * 0.001f;
	}
	MT_CHECK(stable, "animating a Material updates it in place");

	material_set_cull(mats[4], cull_front);
	MT_CHECK(material_resolve(mats[4], 0) != material_resolve(mats[0], 0), "render state separates Materials");
	MT_CHECK(material_resolve(mats[4], 0)->key.cull == skr_cull_front,     "render state reaches the GPU material");
	material_set_queue_offset(mats[5], -300);
	MT_CHECK(material_resolve(mats[5], 0) != material_resolve(mats[0], 0), "queue offset separates Materials");
	MT_CHECK(material_resolve(mats[5], 0)->queue_offset == -128,           "queue offset clamps");

	const int32_t many_count = 200;
	material_t    many[many_count];
	bool          correct = true;
	int32_t       before  = material_cache_count();
	for (int32_t i = 0; i < many_count; i++) {
		many[i] = mt_create(default_id_shader_pbr);
		material_set_float(many[i], "roughness", i / 1000.0f);
		material_resolve(many[i], 0);
	}
	MT_CHECK(material_cache_count() == before + many_count, "distinct Materials each get a GPU material");
	for (int32_t i = 0; i < many_count; i++) {
		correct = correct && mt_gpu_float(material_resolve(many[i], 0), "roughness") == i / 1000.0f;
		material_release(many[i]);
	}
	MT_CHECK(correct, "many Materials each keep their own value");

	tex_t tex = mt_tex(4);
	material_set_texture(mats[0], "diffuse", tex);
	material_set_texture(mats[1], "diffuse", tex);
	MT_CHECK(material_resolve(mats[0], 0) == material_resolve(mats[1], 0), "the same texture shares");
	MT_CHECK(material_resolve(mats[0], 0) != material_resolve(mats[2], 0), "another texture doesn't");
	uint64_t uid = tex->gpu_tex.bind_uid;
	color32  colors[64] = {};
	tex_set_colors(tex, 8, 8, colors, tex_data_immediate);
	MT_CHECK(uid != tex->gpu_tex.bind_uid,                                 "resizing swaps the GPU texture");
	MT_CHECK(material_resolve(mats[0], 0) == material_resolve(mats[1], 0), "users follow a resized texture together");

	material_set_texture(mats[0], "diffuse", nullptr);
	material_set_texture(mats[1], "diffuse", nullptr);
	MT_CHECK(tex->header.refs == 1, "a replaced texture is let go without another draw");
	tex_release(tex);

	for (int32_t i = 0; i < 8; i++) material_release(mats[i]);
	sk_step(nullptr);
	MT_CHECK(material_cache_count() <= start, "released Materials free their GPU materials");
}

///////////////////////////////////////////

static void mt_variants() {
	material_t base   = mt_create(default_id_shader_unlit);
	material_t base2  = mt_create(default_id_shader_unlit);
	material_t caster = mt_create(default_id_shader_pbr_clip);
	material_set_cull(caster, cull_none);

	MT_CHECK(material_resolve(base, mt_shadow) == nullptr, "a Material without the variant doesn't draw");
	MT_CHECK(material_resolve(base, -1)        == nullptr, "a negative variant doesn't draw");
	MT_CHECK(material_resolve(base, 1000)      == nullptr, "an unknown variant doesn't draw");

	log_info("[material_test] Expected errors:");
	material_set_variant(base, mt_shadow, base);
	material_set_variant(base, 0, caster);
	MT_CHECK(material_get_variant(base, mt_shadow) == nullptr, "a Material can't be its own variant, or replace itself");
	material_set_float(base, "cutoff", 0.9f);
	MT_CHECK(mt_prop_count(base) == 0, "a property is refused before its variant is attached");

	material_set_variant(base,  mt_shadow, caster);
	material_set_variant(base2, mt_shadow, caster);
	skr_material_t* base_gpu   = material_resolve(base, 0);
	skr_material_t* shadow_gpu = material_resolve(base, mt_shadow);
	MT_CHECK(shadow_gpu != nullptr && shadow_gpu != base_gpu,         "an attached variant draws");
	MT_CHECK(shadow_gpu == material_resolve(base2, mt_shadow),        "matching bases share a variant GPU material");
	MT_CHECK(shadow_gpu->key.cull == skr_cull_none,                   "a variant uses its own render state");
	material_set_cull(base, cull_front);
	MT_CHECK(material_resolve(base, mt_shadow)->key.cull == skr_cull_none, "the base's render state isn't inherited");
	material_set_cull(base, cull_back);

	base_gpu = material_resolve(base, 0);
	material_set_float(base, "cutoff", 0.9f);
	MT_CHECK(material_get_float(base, "cutoff") == 0.9f,                          "a property only the variant declares is kept");
	MT_CHECK(material_resolve(base, 0) == base_gpu,                               "it doesn't affect the base's GPU material");
	MT_CHECK(material_resolve(base, 0) == material_resolve(base2, 0),             "bases that differ by it still share");
	MT_CHECK(mt_gpu_float(material_resolve(base,  mt_shadow), "cutoff") == 0.9f,  "it reaches the variant");
	MT_CHECK(mt_gpu_float(material_resolve(base2, mt_shadow), "cutoff") == 0.5f,  "other bases keep the variant's value");
	material_set_float(caster, "cutoff", 0.3f);
	MT_CHECK(mt_gpu_float(material_resolve(base,  mt_shadow), "cutoff") == 0.3f,  "the variant's own value beats the base's");
	MT_CHECK(material_resolve(base, mt_shadow) == material_resolve(base2, mt_shadow), "an overridden base value doesn't stop sharing");

	material_reset_param(caster, "cutoff");
	MT_CHECK(mt_gpu_float(material_resolve(base,  mt_shadow), "cutoff") == 0.9f, "resetting the variant's value uses the base's again");
	MT_CHECK(mt_gpu_float(material_resolve(base2, mt_shadow), "cutoff") == 0.5f, "with neither set, it's the shader's default");
	material_set_float(caster, "cutoff", 0.3f);

	tex_t tex = mt_tex(4);
	shadow_gpu = material_resolve(base2, mt_shadow);
	material_set_texture(base, "diffuse", tex);
	MT_CHECK(material_resolve(base, mt_shadow) != shadow_gpu, "a base's texture reaches the variant");
	material_set_texture(caster, "diffuse", tex);
	MT_CHECK(material_resolve(base, mt_shadow) == material_resolve(base2, mt_shadow), "the variant's texture beats the base's");
	tex_release(tex);

	// Swapped, so the base has inputs the variant doesn't
	material_t rich  = mt_create(default_id_shader_pbr);
	material_t plain = mt_create(default_id_shader_unlit);
	material_set_variant(rich, mt_shadow, plain);
	shadow_gpu = material_resolve(rich, mt_shadow);
	material_set_float(rich, "roughness", 0.2f);
	MT_CHECK(material_resolve(rich, mt_shadow) == shadow_gpu, "a base only property leaves the variant alone");

	material_set_variant(rich, MATERIAL_VARIANT_MAX, caster);
	material_t got = material_get_variant(rich, MATERIAL_VARIANT_MAX);
	MT_CHECK(got == caster && material_resolve(rich, MATERIAL_VARIANT_MAX) != nullptr, "the last variant works");
	material_release(got);
	log_info("[material_test] Expected errors:");
	material_set_variant(rich, MATERIAL_VARIANT_MAX + 1, caster);
	MT_CHECK(material_get_variant(rich, MATERIAL_VARIANT_MAX + 1) == nullptr, "a variant past the last is refused");
	MT_CHECK(material_resolve    (rich, MATERIAL_VARIANT_MAX + 1) == nullptr, "a variant past the last doesn't draw");

	// These shaders have different default colors
	material_t swapped = mt_create(default_id_shader_ui_box);
	shader_t   unlit   = shader_find(default_id_shader_unlit);
	material_set_shader (swapped, unlit);
	shader_release      (unlit);
	material_set_variant(plain, mt_shadow, swapped);
	material_set_vector4(plain, "color", vec4{ 0.25f,0,0,1 });
	MT_CHECK(mt_prop_count(swapped) == 0 && material_get_vector4(swapped, "color").x == 1, "unset values take a new shader's defaults");
	MT_CHECK(mt_gpu_float(material_resolve(plain, mt_shadow), "color") == 0.25f,         "a variant with a swapped shader still uses the base's value");
	material_release(swapped);

	material_set_variant(base, mt_shadow, nullptr);
	MT_CHECK(material_resolve(base, mt_shadow) == nullptr, "a removed variant doesn't draw");
	MT_CHECK(material_find_prop(base, material_prop_value, hash_string("cutoff")) == nullptr, "removing a variant drops its properties");

	material_release(rich);
	material_release(plain);
	material_release(base);
	material_release(base2);
	material_release(caster);
	sk_step(nullptr);
}

///////////////////////////////////////////

// A Material that missed a change won't share with one made after it
static bool mt_tex_current(material_t mat, tex_t tex) {
	material_t fresh  = mt_create(default_id_shader_unlit);
	material_t caster = material_get_variant(mat, mt_shadow);
	material_set_texture(fresh, "diffuse", tex);
	material_set_variant(fresh, mt_shadow, caster);
	bool result =
		material_resolve(mat, 0        ) == material_resolve(fresh, 0        ) &&
		material_resolve(mat, mt_shadow) == material_resolve(fresh, mt_shadow);
	material_release(caster);
	material_release(fresh);
	return result;
}

static void mt_texture_changes() {
	material_t mat      = mt_create(default_id_shader_unlit);
	material_t caster   = mt_create(default_id_shader_unlit_clip);
	tex_t      tex      = tex_create(tex_type_image_nomips, tex_format_rgba32);
	tex_t      fallback = mt_tex(4);
	color32    colors[8 * 8] = {};
	material_set_texture(mat, "diffuse", tex);
	material_set_variant(mat, mt_shadow, caster);
	MT_CHECK(mt_tex_current(mat, tex), "an empty texture resolves");

	tex_set_fallback(tex, fallback);
	MT_CHECK(mt_tex_current(mat, tex), "a new fallback is noticed");
	tex_set_colors(tex, 4, 4, colors, tex_data_immediate);
	MT_CHECK(mt_tex_current(mat, tex), "a texture's first data is noticed");
	tex_set_colors(tex, 4, 4, colors, tex_data_immediate);
	MT_CHECK(mt_tex_current(mat, tex), "a replaced image is noticed");
	tex_set_colors(tex, 8, 8, colors, tex_data_immediate);
	MT_CHECK(mt_tex_current(mat, tex), "a resize is noticed");
	tex_set_sample(tex, tex_sample_point);
	MT_CHECK(mt_tex_current(mat, tex), "a sampler change is noticed");

	skr_material_t *gpu   = material_resolve(mat, 0);
	tex_t           other = mt_tex(4);
	MT_CHECK(material_resolve(mat, 0) == gpu, "another texture's change leaves a Material alone");

	tex_release(other);
	tex_release(fallback);
	tex_release(tex);
	material_release(caster);
	material_release(mat);
	sk_step(nullptr);
}

///////////////////////////////////////////

struct mt_thread_t {
	material_t material;
	tex_t      tex;
	int32_t    stop;     // atomic
	int32_t    done;     // atomic
	int32_t    count;    // atomic, iterations so far
	int32_t    limit;    // atomic, pauses here so released copies don't pile up
	int32_t    bad;      // copies holding the wrong texture
};

// Adds and removes every kind of storage a property can have
static void mt_edit(material_t material, tex_t tex, int32_t i) {
	material_set_texture(material, "diffuse",   tex);
	material_set_float  (material, "roughness", (i % 100) / 100.0f);
	material_set_vector4(material, "tex_trans", vec4{ 1,2,3,4 });
	material_set_texture(material, "metal",     tex);
	material_reset_param(material, "diffuse");
	material_reset_param(material, "roughness");
	material_reset_param(material, "tex_trans");
	material_set_texture(material, "metal",     nullptr);
}

static int32_t mt_copy_thread(void* arg) {
	mt_thread_t* data = (mt_thread_t*)arg;
	while (!atomic_load_i32(&data->stop)) {
		if (atomic_load_i32(&data->count) >= atomic_load_i32(&data->limit)) { ft_yield(); continue; }
		material_t copy = material_copy(data->material);
		for (material_prop_t* prop = material_first_prop(copy); prop != nullptr; prop = material_next_prop(prop))
			if (prop->kind == material_prop_tex && prop->asset != &data->tex->header) data->bad += 1;
		material_release(copy);
		atomic_increment(&data->count);
	}
	atomic_store_i32_rel(&data->done, 1);
	return 0;
}

static int32_t mt_edit_thread(void* arg) {
	mt_thread_t* data = (mt_thread_t*)arg;
	while (!atomic_load_i32(&data->stop)) mt_edit(data->material, data->tex, atomic_increment(&data->count));
	atomic_store_i32_rel(&data->done, 1);
	return 0;
}

static void mt_threads() {
	mt_thread_t data = {};
	data.material = mt_create(default_id_shader_pbr);
	data.tex      = mt_tex(4);
	data.limit    = 500;

	// Model loads copy the default Materials while an app may be editing them
	ft_thread_create(mt_copy_thread, &data);
	for (int32_t frame = 0; frame < 200; frame++) {
		for (int32_t i = 0; i < 500; i++) mt_edit(data.material, data.tex, i);
		sk_step(nullptr);
		atomic_store_i32(&data.limit, atomic_load_i32(&data.count) + 500);
	}
	atomic_store_i32(&data.stop, 1);
	while (!atomic_load_i32_acq(&data.done)) ft_yield();
	MT_CHECK(data.count > 0 && data.bad == 0, "Materials can be copied while they're edited");

	// Loading Models fill in Materials that may already be drawing
	data.stop  = 0;
	data.done  = 0;
	data.count = 0;
	ft_thread_create(mt_edit_thread, &data);
	bool resolved = true;
	for (int32_t frame = 0; frame < 200; frame++) {
		for (int32_t i = 0; i < 100; i++) resolved = resolved && material_resolve(data.material, 0) != nullptr;
		sk_step(nullptr);
	}
	atomic_store_i32(&data.stop, 1);
	while (!atomic_load_i32_acq(&data.done)) ft_yield();
	material_t fresh = mt_create(default_id_shader_pbr);
	MT_CHECK(data.count > 0 && resolved && material_resolve(data.material, 0) == material_resolve(fresh, 0), "Materials can resolve while they're edited");

	int32_t nodes = 0;
	for (material_prop_t* prop = data.material->props; prop != nullptr; prop = prop->next) nodes += 1;
	MT_CHECK(nodes == 4, "un-set properties get reused");

	material_release(fresh);
	material_release(data.material);
	sk_step(nullptr);
	sk_step(nullptr);
	MT_CHECK(data.tex->header.refs == 1, "every texture reference is returned");
	tex_release(data.tex);
	sk_step(nullptr);
}

///////////////////////////////////////////

int material_tests_run() {
	mt_failures = 0;
	log_info("[material_test] Running material tests");

	sk_settings_t settings = {};
	settings.app_name      = "StereoKitC Material Tests";
	settings.mode          = app_mode_offscreen;
	settings.standby_mode  = standby_mode_none;
	if (!sk_init(settings)) {
		log_err("[material_test] sk_init failed");
		return 1;
	}

	mt_properties     ();
	mt_spec_params    ();
	mt_sharing        ();
	mt_variants       ();
	mt_texture_changes();
	mt_threads        ();

	sk_shutdown();

	log_infof("[material_test] %d failure(s)", mt_failures);
	return mt_failures;
}
