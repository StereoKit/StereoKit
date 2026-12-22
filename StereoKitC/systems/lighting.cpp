// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith
// Copyright (c) 2026 Qualcomm Technologies, Inc.

#include "lighting.h"
#include "render.h"
#include "defaults.h"
#include "../stereokit.h"
#include "../sk_math.h"
#include "../device.h"
#include "../spherical_harmonics.h"
#include "../asset_types/mesh.h"
#include "../asset_types/material.h"
#include "../asset_types/texture.h"
#include "../asset_types/shader.h"
#include "../xr_backends/extensions/light_estimation.h"
#include "../log.h"

namespace sk {

///////////////////////////////////////////

struct lighting_state_t {
	mesh_t                  sky_mesh;
	material_t              sky_mat;
	material_t              sky_mat_default;
	bool32_t                sky_show;
	bool32_t                sky_drawn; // Sky was added to this frame's list
	tex_t                   sky_tex;
	tex_t                   sky_pending_tex;

	lighting_source_        source;
	lighting_mode_          mode;
	vec4                    ambient[7];
	spherical_harmonics_t   ambient_src;
	sh_light_t              main_light;          // black color means none
	vec4                    main_light_fast[2];  // shader copy, dir + color
	tex_t                   reflection;
	tex_t                   reflection_pending_tex;
	tex_t                   reflection_default;  // restored when set to null
	tex_t                   env_pending_tex;     // SetEnvironment's reflection, the
	                                             // SH source while pending
	bool                    ambient_overridden;    // written after SetEnvironment,
	bool                    main_light_overridden; // the pending env won't replace it
	tex_t                   world_env;           // raw environment estimate
	tex_t                   world_reflection;    // the estimate, convolved
	spherical_harmonics_t   world_reflected_sh;  // SH at the last reflection rebuild
	bool                    world_reflected;     // world_reflection has been built
	spherical_harmonics_t   env_sh;              // SH lighting was derived from
	bool                    env_sh_valid;        // env_sh has been received

	bool                    pending_world_permission; // world source starts on grant
};
static lighting_state_t local = {};

///////////////////////////////////////////

static void _lighting_set_reflection(tex_t ibl_cubemap);
static void _lighting_set_ambient   (const spherical_harmonics_t& ambient_lighting);
static void _lighting_set_main_light(const sh_light_t& light);
static void _lighting_apply_sh      (const spherical_harmonics_t& sh, bool skip_ambient, bool skip_main_light);

///////////////////////////////////////////

// Drops an in-flight SetEnvironment apply, and the overrides shadowing it.
static void env_pending_cancel() {
	if (local.env_pending_tex != nullptr) {
		tex_release(local.env_pending_tex);
		local.env_pending_tex = nullptr;
	}
	local.ambient_overridden    = false;
	local.main_light_overridden = false;
}

///////////////////////////////////////////

static tex_t check_pending_cubemap(tex_t* ref_pending, const char* description) {
	if (*ref_pending == nullptr) return nullptr;

	asset_state_ state = tex_asset_state(*ref_pending);

	// Check if it's errored out
	if (state < 0) {
		tex_release(*ref_pending);
		*ref_pending = nullptr;
		return nullptr;
	}

	// Check if it's a valid asset, we'll know for sure once the metadata is
	// loaded.
	if (state >= asset_state_loaded_meta && ((*ref_pending)->type & tex_type_cubemap) == 0) {
		log_warnf("%s must be a cubemap, ignoring %s", description, tex_get_id(*ref_pending));
		tex_release(*ref_pending);
		*ref_pending = nullptr;
		return nullptr;
	}

	// Check if it's loaded, transfer ownership out
	if (state >= asset_state_loaded) {
		tex_t result = *ref_pending;
		*ref_pending = nullptr;
		return result;
	}

	return nullptr;
}

///////////////////////////////////////////

// TODO: back-compat? Apps that only set a sky texture used to get reflections
// from it for free. Could derive one here if the app never set a reflection.
static void check_pending_skytex() {
	tex_t tex = check_pending_cubemap(&local.sky_pending_tex, "Skybox texture");
	if (tex != nullptr) {
		if (local.sky_tex != nullptr) tex_release(local.sky_tex);
		local.sky_tex = tex;

		// Custom sky materials need a 'source' cubemap parameter for this.
		if (local.sky_mat != nullptr && !material_set_texture_id(local.sky_mat, hash_string("source"), local.sky_tex))
			log_warn("Skybox material has no 'source' texture parameter, the skybox texture was not applied.");
	}
}

///////////////////////////////////////////

static void check_pending_reflection() {
	tex_t tex = check_pending_cubemap(&local.reflection_pending_tex, "Reflection texture");
	if (tex != nullptr) {
		if (local.reflection != nullptr) tex_release(local.reflection);
		local.reflection = tex;

		// Shaders read the reflection cubemap from the sk_cubemap global.
		render_set_global_tex(render_reflection_global, local.reflection);
	}
}

///////////////////////////////////////////

void lighting_check_pending() {
	check_pending_skytex();
	check_pending_reflection();

	// The generated reflection carries its lighting data once it loads. It's
	// tracked apart from the bound reflection, so an explicit Reflection
	// assignment replaces only the visual, not this pending derivation.
	if (local.env_pending_tex != nullptr && local.source != lighting_source_world) {
		asset_state_ state = tex_asset_state(local.env_pending_tex);
		if (state < 0) {
			// The environment died, so its lighting never arrives.
			env_pending_cancel();
		} else if (state >= asset_state_loaded) {
			spherical_harmonics_t sh = tex_get_cubemap_lighting(local.env_pending_tex);
			// An overridden Ambient is the newer total lighting, keep it as
			// the SH a Mode change re-shapes.
			if (!local.ambient_overridden) {
				local.env_sh       = sh;
				local.env_sh_valid = true;
			}
			_lighting_apply_sh(sh, local.ambient_overridden, local.main_light_overridden);
			env_pending_cancel();
		}
	}
}

///////////////////////////////////////////

bool lighting_init() {
	// Create a default skybox mesh
	local.sky_mesh = mesh_create_fmt(VERT_FORMAT_PACKED, true);
	vind_t inds [] = {2,1,0, 3,2,0};
	vert_t verts[] = {
		vert_t{ {-1, 1,1}, {0,0,1}, {0,0}, {255,255,255,255} },
		vert_t{ { 1, 1,1}, {0,0,1}, {1,0}, {255,255,255,255} },
		vert_t{ { 1,-1,1}, {0,0,1}, {1,1}, {255,255,255,255} },
		vert_t{ {-1,-1,1}, {0,0,1}, {0,1}, {255,255,255,255} }, };
	mesh_set_data(local.sky_mesh, verts, _countof(verts), inds, _countof(inds), mesh_data_calc_bounds);
	mesh_set_id  (local.sky_mesh, "sk/lighting/skybox_mesh");

	// Create a default skybox material
	shader_t shader_sky = shader_find(default_id_shader_sky);
	local.sky_mat_default = material_create(shader_sky);
	material_set_id          (local.sky_mat_default, "sk/lighting/skybox_material");
	material_set_queue_offset(local.sky_mat_default, 100);
	material_set_depth_write (local.sky_mat_default, false);
	material_set_depth_test  (local.sky_mat_default, depth_test_less_or_eq);
	render_set_skybox_material(local.sky_mat_default);
	shader_release(shader_sky);

	// Create a default skybox texture
	tex_t sky_cubemap = tex_find(default_id_cubemap);

	render_set_skybox_tex    (sky_cubemap);
	render_set_skybox_visible(true);

	// The default cubemap is a mip 0 skybox, and reflections need a mip chain.
	local.reflection_default = tex_gen_cubemap_reflection(sky_cubemap, nullptr, SK_LIGHTING_REFLECTION_SIZE);
	if (local.reflection_default != nullptr) {
		tex_set_id(local.reflection_default, "sk/lighting/reflection_default");
		lighting_set_reflection(local.reflection_default);
	}

	// The default lighting counts as environment-derived:
	// lighting_set_mode can re-shape it, and MainLight derives from it.
	local.env_sh       = sk_default_lighting;
	local.env_sh_valid = true;
	_lighting_apply_sh(sk_default_lighting, false, false);

	tex_release(sky_cubemap);

	return true;
}

///////////////////////////////////////////

void lighting_step() {
	lighting_check_pending();

	// If we asked for permission to do world lighting, check on the status of
	// that.
	if (local.pending_world_permission) {
		permission_state_ state = permission_state(permission_type_ambient_estimation);
		if (state == permission_state_granted) {
			local.pending_world_permission = false;
			lighting_request_source(lighting_source_world);
		} else if (state != permission_state_requesting) {
			// Denied, or otherwise settled without a grant. Stay in manual.
			local.pending_world_permission = false;
		}
	}

	if (local.source == lighting_source_world) {
		spherical_harmonics_t sh;
		// Ambient is cheap to apply, so it tracks every estimate. Rebuilding
		// the reflection is not (a runtime cubemap render + readback, then a
		// full convolution), so it only rebuilds when the lighting has moved
		// meaningfully since the last rebuild. Comparing against the last
		// *rebuilt* SH rather than the previous frame's lets slow drift
		// accumulate until it crosses the threshold instead of never firing.
		if (xr_ext_light_estimation_update_sh(&sh)) {
			// Reflections represent the whole environment, so they always work
			// from the total estimate, never the main light remainder.
			local.env_sh       = sh;
			local.env_sh_valid = true;
			_lighting_apply_sh(sh, false, false);

			// A rebuild can't reuse the reflection texture until its previous
			// generation task has landed; skip and let later estimates retry.
			bool reflection_busy = local.world_reflection != nullptr &&
			                       tex_asset_state(local.world_reflection) < asset_state_loaded;
			if (!reflection_busy && (!local.world_reflected || sh_delta(sh, local.world_reflected_sh) > 0.05f)) {
				// Reflections come from the cubemap estimate when the device
				// has one, otherwise they're approximated from the SH. Either
				// way it convolves into a persistent texture, created on the
				// first update.
				tex_t       env        = nullptr;
				tex_format_ env_format = tex_format_none;
				int32_t     env_size   = 0;
				if (xr_ext_light_estimation_reflection_info(&env_format, &env_size)) {
					if (local.world_env == nullptr)
						local.world_env = tex_create((tex_type_)(tex_type_image_nomips | tex_type_cubemap | tex_type_dynamic), env_format);
					if (xr_ext_light_estimation_fetch_reflection(local.world_env)) {
						env = local.world_env;
						tex_addref(env);
					}
				} else {
					env = tex_gen_cubemap_sh(local.env_sh, SK_LIGHTING_REFLECTION_SIZE / 2, 0.2f, 2.0f);
				}

				if (env != nullptr) {
					tex_t refl = tex_gen_cubemap_reflection(env, local.world_reflection, SK_LIGHTING_REFLECTION_SIZE);
					if (refl != nullptr) {
						if (local.world_reflection == nullptr) local.world_reflection = refl;
						else                                   tex_release(refl);
						_lighting_set_reflection(local.world_reflection);
						local.world_reflected    = true;
						local.world_reflected_sh = sh;
					}
					tex_release(env);
				}
			}
		}
	}

	bool32_t show = local.sky_show && device_display_get_blend() == display_blend_opaque;
	if (show) {
		render_add_mesh(local.sky_mesh, local.sky_mat, matrix_identity, {1,1,1,1}, render_sky_layer);
	}

	// The mesh is a clip space quad at z=1, so it covers every pixel, but only
	// if the material is opaque and its depth test passes against that same 1.
	depth_test_ depth   = material_get_depth_test(local.sky_mat);
	bool32_t    covers  = depth == depth_test_less_or_eq
	                   || depth == depth_test_greater_or_eq
	                   || depth == depth_test_equal
	                   || depth == depth_test_always;
	local.sky_drawn = show && covers && material_get_transparency(local.sky_mat) == transparency_none;
}

///////////////////////////////////////////

bool32_t render_sky_covers(render_layer_ filter) {
	return local.sky_drawn && (filter & render_sky_layer) != 0;
}

///////////////////////////////////////////

void lighting_shutdown() {
	tex_release     (local.sky_tex);
	tex_release     (local.sky_pending_tex);
	tex_release     (local.reflection);
	tex_release     (local.reflection_pending_tex);
	tex_release     (local.reflection_default);
	tex_release     (local.env_pending_tex);
	tex_release     (local.world_env);
	tex_release     (local.world_reflection);
	material_release(local.sky_mat_default);
	material_release(local.sky_mat);
	mesh_release    (local.sky_mesh);

	local = {};
}

///////////////////////////////////////////

void render_set_skybox_tex(tex_t skybox_texture) {
	// Null restores the default sky, like the material and reflection do.
	if (skybox_texture != nullptr) tex_addref(skybox_texture);
	else                           skybox_texture = tex_find(default_id_cubemap);
	if (skybox_texture == nullptr) return;

	if (local.sky_pending_tex != nullptr) tex_release(local.sky_pending_tex);
	local.sky_pending_tex = skybox_texture;

	// This is also checked every step, but if the texture is already valid, we
	// can set it up right away and avoid any potential frame delays.
	check_pending_skytex();
}

///////////////////////////////////////////

tex_t render_get_skybox_tex() {
	if (local.sky_pending_tex != nullptr) {
		tex_addref(local.sky_pending_tex);
		return local.sky_pending_tex;
	}

	if (local.sky_tex != nullptr) tex_addref(local.sky_tex);
	return local.sky_tex;
}

///////////////////////////////////////////

void render_set_skybox_material(material_t skybox_material) {
	// Don't allow null, fall back to the default sky material on null.
	if (skybox_material == nullptr) {
		skybox_material = local.sky_mat_default;
	}
	// No default either, so lighting has shut down or never started
	if (skybox_material == nullptr) return;

	// Safe swap the material reference
	material_addref(skybox_material);
	if (local.sky_mat != nullptr) material_release(local.sky_mat);
	local.sky_mat = skybox_material;

	// Apply the current sky texture, so texture and material can be set in
	// either order.
	if (local.sky_tex != nullptr && !material_set_texture_id(local.sky_mat, hash_string("source"), local.sky_tex))
		log_warn("Skybox material has no 'source' texture parameter, the skybox texture was not applied.");
}

///////////////////////////////////////////

material_t render_get_skybox_material(void) {
	material_addref(local.sky_mat);
	return local.sky_mat;
}

///////////////////////////////////////////

void render_set_skybox_visible(bool32_t visible) {
	local.sky_show = visible;
}

///////////////////////////////////////////

bool32_t render_get_skybox_visible() {
	return local.sky_show;
}

///////////////////////////////////////////

const vec4* lighting_get_lighting() {
	return local.ambient;
}

///////////////////////////////////////////

const vec4* lighting_get_main_light_fast() {
	return local.main_light_fast;
}

///////////////////////////////////////////

bool32_t lighting_source_available(lighting_source_ source) {
	switch (source) {
	case lighting_source_manual: return true;
	case lighting_source_world:  return xr_ext_android_light_estimation_available();
	default:                     return false;
	}
}

///////////////////////////////////////////

void lighting_request_source(lighting_source_ source) {
	// Silent, lighting_source_available answers this before the call.
	if (source == lighting_source_world && !lighting_source_available(lighting_source_world))
		return;

	// A non-world request cancels a pending world permission request even
	// when the source is unchanged, since pending requests apply on grant.
	if (source != lighting_source_world)
		local.pending_world_permission = false;

	if (local.source == source) return;

	if (source == lighting_source_world) {
		// Ambient estimation gates the world source itself, while reflection
		// estimation additionally unlocks cubemap estimates. Denied
		// permissions are only re-asked by an explicit permission_request.
		permission_type_ request[2];
		int32_t          request_count = 0;
		if (permission_state(permission_type_ambient_estimation) == permission_state_capable)
			request[request_count++] = permission_type_ambient_estimation;
		if (xr_ext_light_estimation_cubemap_available() &&
		    permission_state(permission_type_reflection_estimation) == permission_state_capable)
			request[request_count++] = permission_type_reflection_estimation;
		if (request_count > 0)
			permission_request(request, request_count);

		// Permissions may be granted immediately
		permission_state_ perms = permission_state(permission_type_ambient_estimation);

		if (perms != permission_state_granted && perms != permission_state_unknown) {
			// While the request is in flight, the world source applies on
			// grant. Anything else just settles in manual, which the app can
			// see for itself in lighting_get_source and permission_state.
			// 'unknown' proceeds instead: StereoKit has no permission string
			// for this runtime, so the runtime arbitrates on its own when
			// estimation starts.
			if (perms == permission_state_requesting)
				local.pending_world_permission = true;
			source = lighting_source_manual;
		}
	}

	// Stop light estimation if we're leaving the world source
	if (local.source == lighting_source_world) {
		xr_ext_light_estimation_stop();
	}

	local.source = source;

	// Start light estimation if we're entering the world source. Force a
	// reflection rebuild on entry: the manual source may have replaced the
	// bound reflection since the last world session.
	if (source == lighting_source_world) {
		if (!xr_ext_light_estimation_start()) {
			// The extension warns with the reason on its own.
			local.source = lighting_source_manual;
			return;
		}
		local.world_reflected = false;
		local.env_sh_valid    = false;
		env_pending_cancel();
	}
}

///////////////////////////////////////////

lighting_source_ lighting_get_source(void) {
	return local.source;
}

///////////////////////////////////////////

bool32_t lighting_source_pending(void) {
	return local.pending_world_permission;
}

///////////////////////////////////////////

void lighting_set_mode(lighting_mode_ mode) {
	if (local.mode == mode) return;
	local.mode = mode;

	// A mode change re-shapes the scene's newest total lighting, replacing
	// Ambient and MainLight: last write wins.
	if (local.env_sh_valid)
		_lighting_apply_sh(local.env_sh, false, false);
}

///////////////////////////////////////////

lighting_mode_ lighting_get_mode(void) {
	return local.mode;
}

///////////////////////////////////////////

void lighting_set_environment(tex_t sky_cubemap, tex_t* out_reflection) {
	if (out_reflection != nullptr) *out_reflection = nullptr;
	// Silent, like the other setters the world source ignores. Callers can
	// see the source for themselves in lighting_get_source.
	if (local.source == lighting_source_world) return;

	// Null resets the whole environment to StereoKit's defaults, matching
	// lighting_init: sky, reflection, ambient, and main light.
	if (sky_cubemap == nullptr) {
		render_set_skybox_tex   (nullptr);
		_lighting_set_reflection(nullptr);
		local.env_sh       = sk_default_lighting;
		local.env_sh_valid = true;
		_lighting_apply_sh(sk_default_lighting, false, false);
		// A previous environment still loading would overwrite this reset
		// when its lighting lands, so cancel it.
		env_pending_cancel();
		return;
	}

	render_set_skybox_tex(sky_cubemap);

	tex_t reflection = tex_gen_cubemap_reflection(sky_cubemap);
	if (reflection == nullptr) return;
	_lighting_set_reflection(reflection);
	// Once the reflection's SH readback lands, it becomes the ambient and
	// main light too. Overrides come after this call: assignments made
	// while that's still loading win over it.
	tex_addref(reflection);
	env_pending_cancel();
	local.env_pending_tex = reflection;
	// The reference transfers to the caller when they want it.
	if (out_reflection != nullptr) *out_reflection = reflection;
	else                           tex_release(reflection);
}

///////////////////////////////////////////

static void _lighting_set_ambient(const spherical_harmonics_t& ambient_lighting) {
	local.ambient_src = ambient_lighting;
	sh_to_fast(ambient_lighting, local.ambient);
}

///////////////////////////////////////////

void lighting_set_ambient(const spherical_harmonics_t& ambient_lighting) {
	if (local.source == lighting_source_world) return;
	// This wins over an in-flight SetEnvironment, even after it resolves.
	if (local.env_pending_tex != nullptr) local.ambient_overridden = true;
	// It's also the scene's newest total lighting, so a Mode change
	// re-delivers from it rather than from a stale environment.
	local.env_sh       = ambient_lighting;
	local.env_sh_valid = true;
	_lighting_set_ambient(ambient_lighting);
}

///////////////////////////////////////////

spherical_harmonics_t lighting_get_ambient(void) {
	return local.ambient_src;
}

///////////////////////////////////////////

// Stores the main light along with the shader-ready copy of it. A black color
// or a zero direction both mean there is no main light at all.
static void _lighting_set_main_light(const sh_light_t& light) {
	vec3 color = { light.color.r, light.color.g, light.color.b };
	vec3 dir   = light.dir_to;
	if ((color.x <= 0 && color.y <= 0 && color.z <= 0) || vec3_magnitude_sq(dir) < 0.000001f) {
		local.main_light         = {};
		local.main_light_fast[0] = {};
		local.main_light_fast[1] = {};
		return;
	}

	// The stored direction is normalized, so readers can rely on it.
	dir = vec3_normalize(dir);
	local.main_light.dir_to  = dir;
	local.main_light.color   = { color.x, color.y, color.z, 1 };
	local.main_light_fast[0] = { dir.x, dir.y, dir.z, 0 };
	local.main_light_fast[1] = { color.x, color.y, color.z, 1 };
}

///////////////////////////////////////////

// Delivers environment lighting to Ambient and MainLight, shaped by the
// mode. In the world source the runtime's own ambient/directional split is
// preferred when it has one, with sh_dominant_light as the fallback. The
// skip flags serve SetEnvironment's async apply, so values overridden after
// that call aren't overwritten when its lighting lands.
static void _lighting_apply_sh(const spherical_harmonics_t& sh, bool skip_ambient, bool skip_main_light) {
	if (skip_ambient && skip_main_light) return;

	// The runtime split only describes the world source's own estimate, so
	// it never applies to a manually provided environment.
	spherical_harmonics_t ambient    = {};
	sh_light_t            light      = {};
	bool                  have_split = local.source == lighting_source_world &&
	                                   xr_ext_light_estimation_get_split(&ambient, &light);
	if (!have_split)
		light = sh_dominant_light(sh);

	if (local.mode == lighting_mode_main_light) {
		if (have_split) {
			// Runtime SH quality varies, so dering it like the local split
			// does. Only this mode reads the split's ambient.
			sh_window_fit(ambient);
		} else {
			// Splitting clamps to what the SH actually holds, and MainLight
			// reports what was removed, so ambient plus light stays total.
			ambient = sh;
			light   = sh_subtract_light(&ambient, light);
		}
		if (!skip_ambient)
			_lighting_set_ambient(ambient);
	} else if (!skip_ambient) {
		// In ambient mode the main light is informational: its energy stays
		// in Ambient, so shading with both would count it twice.
		_lighting_set_ambient(sh);
	}
	if (!skip_main_light)
		_lighting_set_main_light(light);
}

///////////////////////////////////////////

void lighting_set_main_light(const sh_light_t& light) {
	if (local.source == lighting_source_world) return;
	// This wins over an in-flight SetEnvironment, even after it resolves.
	if (local.env_pending_tex != nullptr) local.main_light_overridden = true;
	_lighting_set_main_light(light);
}

///////////////////////////////////////////

sh_light_t lighting_get_main_light(void) {
	return local.main_light;
}

///////////////////////////////////////////

static void _lighting_set_reflection(tex_t ibl_cubemap) {
	// Null restores the default reflection, like the skybox material does.
	if (ibl_cubemap == nullptr) ibl_cubemap = local.reflection_default;
	if (ibl_cubemap == nullptr) return;

	tex_addref(ibl_cubemap);
	if (local.reflection_pending_tex != nullptr) tex_release(local.reflection_pending_tex);
	local.reflection_pending_tex = ibl_cubemap;

	// This is also checked every step, but if the texture is already valid, we
	// can set it up right away and avoid any potential frame delays.
	check_pending_reflection();
}

///////////////////////////////////////////

void lighting_set_reflection(tex_t ibl_cubemap) {
	if (local.source == lighting_source_world) return;
	_lighting_set_reflection(ibl_cubemap);
}

///////////////////////////////////////////

tex_t lighting_get_reflection(void) {
	if (local.reflection_pending_tex != nullptr) {
		tex_addref(local.reflection_pending_tex);
		return local.reflection_pending_tex;
	}

	if (local.reflection != nullptr) tex_addref(local.reflection);
	return local.reflection;
}

} // namespace sk
