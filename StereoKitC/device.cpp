// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2019-2023 Nick Klingensmith
// Copyright (c) 2023 Qualcomm Technologies, Inc.

#include "device.h"
#include "stereokit.h"
#include "sk_memory.h"
#include "xr_backends/openxr_view.h"
#include "systems/render.h"
#include "utils/frustum.h"

namespace sk {

device_data_t device_data = {};

///////////////////////////////////////////

void device_data_init(device_data_t* data) {
	*data = {};
	// TODO: get actual refresh rate from sk_app when available
	data->display_refresh_rate = 90.0f;
}

///////////////////////////////////////////

void device_data_free(device_data_t* data) {
	sk_free(data->name);
	sk_free(data->runtime);
	sk_free(data->gpu);
	*data = {};
}

///////////////////////////////////////////

display_type_ device_display_get_type() {
	return device_data.display_type;
}

///////////////////////////////////////////

display_blend_ device_display_get_blend() {
	return device_data.display_blend;
}

///////////////////////////////////////////

bool32_t device_display_set_blend(display_blend_ blend) {
#if defined(SK_XR_OPENXR)
	if (backend_xr_get_type() == backend_xr_type_openxr) {
		return xr_set_blend(blend);
	}
#endif
	return false;
}

///////////////////////////////////////////

bool32_t device_display_valid_blend(display_blend_ blend) {
#if defined(SK_XR_OPENXR)
	if (backend_xr_get_type() == backend_xr_type_openxr) {
		return xr_blend_valid(blend);
	}
#endif
	return blend == display_blend_opaque;
}

///////////////////////////////////////////

float device_display_get_refresh_rate() {
	return device_data.display_refresh_rate;
}

///////////////////////////////////////////

int32_t device_display_get_width() {
	return device_data.display_width;
}

///////////////////////////////////////////

int32_t device_display_get_height() {
	return device_data.display_height;
}

///////////////////////////////////////////

// Views past the first two are insets inside them, like Varjo's quad views.
static int32_t device_eye_count() {
	return device_data.display_view_count < 2 ? device_data.display_view_count : 2;
}

///////////////////////////////////////////

fov_info_t device_display_get_fov() {
	return views_fov_total(device_data.display_views, device_eye_count());
}

///////////////////////////////////////////

fov_info_t device_display_get_fov_overlap() {
	return views_fov_overlap(device_data.display_views, device_eye_count());
}

///////////////////////////////////////////

int32_t device_display_view_count() {
	return device_data.display_view_count;
}

///////////////////////////////////////////

view_info_t device_display_get_view(int32_t index) {
	if (index < 0 || index >= device_data.display_view_count)
		return { pose_identity, {} };

	pose_t      head = input_head();
	view_info_t view = device_data.display_views[index];
	view.pose.position    = head.position + head.orientation * view.pose.position;
	view.pose.orientation = view.pose.orientation * head.orientation;
	return view;
}

///////////////////////////////////////////

static frustum_t device_display_frustum(bool overlap) {
	if (device_data.display_view_count == 0) return {};

	frustum_t local;
	if (backend_xr_get_type() != backend_xr_type_openxr && render_get_projection() == projection_ortho) {
		float aspect = device_data.display_height > 0 ? (float)device_data.display_width / device_data.display_height : 1;
		float height = render_get_ortho_size();
		vec2  clip   = render_get_ortho_clip();
		local = frustum_ortho({ height * aspect, height }, clip.x, clip.y);
	} else {
		vec2 clip = render_get_clip();
		local = overlap
			? views_frustum_overlap(device_data.display_views, device_eye_count(), clip.x, clip.y)
			: views_frustum_total  (device_data.display_views, device_eye_count(), clip.x, clip.y);
	}
	pose_t head = input_head();
	return frustum_transform_pose(local, head);
}

///////////////////////////////////////////

frustum_t device_display_get_frustum() {
	return device_display_frustum(false);
}

///////////////////////////////////////////

frustum_t device_display_get_frustum_overlap() {
	return device_display_frustum(true);
}

///////////////////////////////////////////

device_tracking_ device_get_tracking() {
	return device_data.tracking;
}

///////////////////////////////////////////

const char* device_get_name() {
	return device_data.name;
}

///////////////////////////////////////////

const char* device_get_runtime() {
	return device_data.runtime;
}

///////////////////////////////////////////

uint64_t device_get_runtime_version() {
	return device_data.runtime_version;
}

///////////////////////////////////////////

const char* device_get_gpu() {
	return device_data.gpu;
}

///////////////////////////////////////////

bool32_t device_has_eye_gaze() {
	return device_data.has_eye_gaze;
}

///////////////////////////////////////////

bool32_t device_has_hand_tracking() {
	return device_data.has_hand_tracking;
}

}