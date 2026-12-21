// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2019-2023 Nick Klingensmith
// Copyright (c) 2023 Qualcomm Technologies, Inc.

// profiler.h must be included before sk_math.h to avoid SAL macro pollution
#include "../libraries/profiler.h"

#include "window.h"
#include "ska_input.h"

#include <sk_app.h>
#include <sk_renderer.h>

#include "../_stereokit.h"
#include "../device.h"
#include "../log.h"
#include "../sk_math.h"
#include "../sk_memory.h"
#include "../platforms/_platform.h"
#include "../asset_types/texture.h"
#include "../systems/world.h"
#include "../systems/input.h"
#include "../systems/input_keyboard.h"
#include "../systems/render.h"
#include "../systems/render_pipeline.h"
#include "../systems/frame_pacer.h"
#include "../ui/interactor_modes.h"
#include "../libraries/stref.h"
#include "../libraries/sokol_time.h"

///////////////////////////////////////////

using namespace sk;

struct window_backend_state_t {
	ska_window_t*       ska_win;
	skr_surface_t       skr_surface;
	frame_pacer_t       pacer;
	pipeline_surface_id surface;
};
static window_backend_state_t* local = {};

///////////////////////////////////////////

namespace sk {

///////////////////////////////////////////

void        window_physical_key_interact();
void        window_surface_resize     (pipeline_surface_id surface, int32_t width, int32_t height);
bool        window_skr_surface_create (ska_window_t* window, skr_surface_t* out_surface);
skr_vec2i_t window_drawable_size      (ska_window_t* window);

///////////////////////////////////////////

bool window_init() {
	const sk_settings_t* settings = sk_get_settings_ref();

	device_data.has_hand_tracking = false;
	device_data.has_eye_gaze      = false;
	device_data.tracking          = device_tracking_none;
	device_data.display_blend     = display_blend_opaque;
	device_data.display_type      = display_type_flatscreen;
	device_data.name              = string_copy("Window");
	device_data.runtime           = string_copy("None");
	device_data.runtime_version   = 0;

	world_origin_mode   = origin_mode_local;
	world_origin_offset = { {0,0,0}, quat_identity };

	local = sk_malloc_zero_t(window_backend_state_t, 1);

	// Load window position from persistent storage
	ska_rect_t win_size = {};
	size_t loaded_size = 0;
	if (!ska_kvpstore_load("WindowLocation", &win_size, sizeof(win_size), &loaded_size) || loaded_size != sizeof(win_size)) {
		win_size.x = settings->flatscreen_pos_x;
		win_size.y = settings->flatscreen_pos_y;
		win_size.w = settings->flatscreen_width;
		win_size.h = settings->flatscreen_height;
	}
	win_size.w = maxi(1, win_size.w);
	win_size.h = maxi(1, win_size.h);

	// Create window with sk_app
	uint32_t win_flags = ska_window_resizable;
	if (settings->fullscreen) win_flags |= ska_window_fullscreen;
	local->ska_win = ska_window_create(
		settings->app_name,
		win_size.x, win_size.y,
		win_size.w, win_size.h,
		win_flags
	);
	if (local->ska_win == nullptr) {
		log_errf("Failed to create window: %s", ska_error_get() ? ska_error_get() : "unknown error");
		log_fail_reason(90, log_error, "Window creation failed");
		sk_free(local);
		local = nullptr;
		return false;
	}

	// Create Vulkan surface for the window
	if (!window_skr_surface_create(local->ska_win, &local->skr_surface)) {
		log_fail_reason(90, log_error, "Vulkan surface creation failed");
		ska_window_destroy(local->ska_win);
		sk_free(local);
		local = nullptr;
		return false;
	}

	// The OS swapchain stays BGRA, other formats go through the present blit.
	tex_format_ color_fmt = settings->color_format != tex_format_none ? settings->color_format : tex_format_bgra32;
	local->surface = render_pipeline_surface_create(color_fmt, render_preferred_depth_fmt(), 1);
	skr_vec2i_t surface_size = skr_surface_get_size(&local->skr_surface);
	if (surface_size.x > 0 && surface_size.y > 0)
		window_surface_resize(local->surface, surface_size.x, surface_size.y);

	// The pacer refines this every frame; this is for the startup log
	float refresh_hz = ska_window_get_refresh_rate(local->ska_win);
	if (refresh_hz > 0.0f) device_data.display_refresh_rate = refresh_hz;
	frame_pacer_set_main(&local->pacer);

	interactor_modes_set_default(default_interactors_mouse);
	platform_set_active_window(local->ska_win);
	input_mouse_set_window(local->ska_win);
	input_hand_visible(handed_max, false);
	input_set_finger_glow(false);
	return true;
}
///////////////////////////////////////////

void window_physical_key_interact() {
	// On desktop, we want to hide soft keyboards on physical presses
	input_set_last_physical_keypress_time(time_totalf_unscaled());
	ska_virtual_keyboard_show(false, ska_text_input_type_text);
}

///////////////////////////////////////////

// The display size stays in window pixels, since that's the space mouse
// coordinates arrive in. Only the render target follows the scale, capped at
// 1 because a window is already at the display's real resolution.
void window_surface_resize(pipeline_surface_id surface, int32_t width, int32_t height) {
	device_data.display_width  = width;
	device_data.display_height = height;

	int32_t render_width, render_height;
	render_scaled_size(width, height, 1, &render_width, &render_height);
	render_pipeline_surface_resize(surface, render_width, render_height, render_get_multisample());
}

///////////////////////////////////////////

skr_vec2i_t window_drawable_size(ska_window_t* window) {
	skr_vec2i_t size = {};
	ska_window_get_drawable_size(window, &size.x, &size.y);
	return size;
}

///////////////////////////////////////////

bool window_skr_surface_create(ska_window_t* window, skr_surface_t* out_surface) {
	VkSurfaceKHR vk_surface = VK_NULL_HANDLE;
	if (!ska_vk_create_surface(window, skr_get_vk_instance(), &vk_surface)) {
		log_errf("Failed to create Vulkan surface: %s", ska_error_get());
		return false;
	}
	// Wayland surfaces report no extent of their own, so the swapchain is sized
	// from this. Ignored where the surface reports a real one.
	skr_surface_info_t info = {};
	info.native_surface = vk_surface;
	info.size           = window_drawable_size(window);
	if (skr_surface_create(info, out_surface) != skr_err_success) {
		log_err("Failed to create renderer surface");
		vkDestroySurfaceKHR(skr_get_vk_instance(), vk_surface, nullptr);
		return false;
	}
	return true;
}

///////////////////////////////////////////

void window_shutdown() {
	// Save window position to persistent storage. A fullscreen window would
	// save the size of the whole output, so leave the stored spot alone.
	if (local->ska_win && !window_get_fullscreen(window_get_main())) {
		ska_rect_t r;
		ska_window_get_frame_position(local->ska_win, &r.x, &r.y);
		ska_window_get_frame_size    (local->ska_win, &r.w, &r.h);
		ska_kvpstore_save("WindowLocation", &r, sizeof(r));
	}

	render_pipeline_shutdown();

	input_mouse_set_window    (nullptr);
	platform_set_active_window(nullptr);

	// Destroy the renderer surface before the window
	skr_surface_destroy(&local->skr_surface);
	frame_pacer_set_main(nullptr);
	ska_window_destroy (local->ska_win);

	*local = {};
	sk_free(local);
}

///////////////////////////////////////////

void window_step_begin() {
	// Process events from sk_app
	ska_event_t evt;
	while (ska_event_poll(&evt)) {
		switch (evt.type) {
		// Backend-specific: physical key events hide soft keyboard
		case ska_event_key_down:
		case ska_event_key_up:
			ska_handle_event(&evt);
			window_physical_key_interact();
			break;
		// Native window destroyed (screen off, app backgrounded) — VkSurfaceKHR is now invalid
		case ska_event_window_hidden:
			log_diag("Window hidden - destroying surface");
			skr_surface_destroy(&local->skr_surface); // idles the device itself, under the queue locks
			frame_pacer_reset(&local->pacer);
			break;
		// New native window available — recreate Vulkan surface
		case ska_event_window_shown: {
			// Skip the initial shown event: the surface was already created during startup
			if (skr_surface_is_valid(&local->skr_surface)) break;
			if (!window_skr_surface_create(local->ska_win, &local->skr_surface)) break;
			skr_vec2i_t size = skr_surface_get_size(&local->skr_surface);
			if (size.x > 0 && size.y > 0)
				window_surface_resize(local->surface, size.x, size.y);
			break;
		}
		// All other events use common handling
		default:
			ska_handle_event(&evt);
			break;
		}
	}

	// Before input, so the run ahead wait doesn't sit between sampling input
	// and using it
	if (skr_surface_is_valid(&local->skr_surface))
		frame_pacer_begin(&local->pacer, &local->skr_surface, local->ska_win, window_get_fullscreen(window_get_main()));

	input_step();

	// Reconcile the swapchain with the drawable between frames, where resizing
	// is safe. Waiting for acquire's needs_resize skips that frame's present,
	// and a Wayland window only takes a new size when a buffer commits, so
	// skipping through a drag freezes the window at its grabbed size.
	if (skr_surface_is_valid(&local->skr_surface)) {
		skr_vec2i_t drawable = window_drawable_size(local->ska_win);
		skr_vec2i_t current  = skr_surface_get_size(&local->skr_surface);
		if (drawable.x > 0 && drawable.y > 0 && (drawable.x != current.x || drawable.y != current.y)) {
			skr_surface_resize(&local->skr_surface, drawable);
			skr_vec2i_t settled = skr_surface_get_size(&local->skr_surface);
			window_surface_resize(local->surface, settled.x, settled.y);
		}
	}

	// Begin the render frame early so that any graphics operations the
	// application performs during step are captured.
	render_pipeline_begin_frame();
}

///////////////////////////////////////////

void window_step_end() {
	profiler_zone();
	input_step_late();

	matrix view = matrix_invert(render_get_cam_final());
	matrix proj = render_get_projection_matrix();
	render_pipeline_surface_set_clear         (local->surface, render_get_clear_color_ln(), render_sky_covers(render_get_filter()));
	render_pipeline_surface_set_layer         (local->surface, render_get_filter());
	render_pipeline_surface_set_perspective   (local->surface, &view, &proj, 1);
	render_pipeline_surface_set_viewport_scale(local->surface, render_get_viewport_scaling());

	// Acquire swapchain image before rendering - it becomes the MSAA resolve target
	skr_acquire_ acquire = skr_acquire_success;
	if (skr_surface_is_valid(&local->skr_surface)) {
		skr_vec2i_t drawable = window_drawable_size(local->ska_win);
		acquire = render_pipeline_surface_acquire_swapchain(local->surface, &local->skr_surface, drawable);
		render_pipeline_surface_set_enabled(local->surface, acquire == skr_acquire_success);
	}

	// The render pipeline works with more than just our sim_surface, so we
	// can't skip it based on sim_surface validity
	render_pipeline_draw();

	if (skr_surface_is_valid(&local->skr_surface)) {
		render_pipeline_surface_present_swapchain(local->surface, &local->skr_surface);
		frame_pacer_end(&local->pacer, &local->skr_surface);
	} else {
		render_pipeline_skip_present();
	}

	// Resize AFTER frame_end (not mid-frame) to avoid command buffer ref_count imbalance
	if (acquire == skr_acquire_surface_lost) {
		skr_surface_destroy(&local->skr_surface);
		frame_pacer_reset(&local->pacer);
	} else if (skr_surface_is_valid(&local->skr_surface)) {
		if (acquire == skr_acquire_needs_resize)
			skr_surface_resize(&local->skr_surface, window_drawable_size(local->ska_win));
		// Also picks up multisample changes, and no-ops when nothing changed.
		skr_vec2i_t size = skr_surface_get_size(&local->skr_surface);
		if (size.x > 0 && size.y > 0)
			window_surface_resize(local->surface, size.x, size.y);
	}
}

}