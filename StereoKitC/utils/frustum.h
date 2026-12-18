// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#pragma once

#include "../stereokit.h"

namespace sk {

// These take views relative to a shared parent, like the head, and answer
// in that parent's space.
fov_info_t views_fov_total      (const view_info_t* views, int32_t count);
fov_info_t views_fov_overlap    (const view_info_t* views, int32_t count);
frustum_t  views_frustum_total  (const view_info_t* views, int32_t count, float near_plane, float far_plane);
frustum_t  views_frustum_overlap(const view_info_t* views, int32_t count, float near_plane, float far_plane);

frustum_t  frustum_ortho        (vec2 size, float near_plane, float far_plane);

}
