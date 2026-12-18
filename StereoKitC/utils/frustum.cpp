// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#include "frustum.h"

#include <math.h>
#include <float.h>

namespace sk {

enum {
	frustum_left,
	frustum_right,
	frustum_top,
	frustum_bottom,
	frustum_near,
	frustum_far,
};

const int32_t views_max = 4;

///////////////////////////////////////////

// Top left, top right, bottom left, bottom right, unit distance forward.
static void view_corner_dirs(const view_info_t* view, vec3 out_dirs[4]) {
	float l = tanf(view->fov.left   * deg2rad);
	float r = tanf(view->fov.right  * deg2rad);
	float t = tanf(view->fov.top    * deg2rad);
	float b = tanf(view->fov.bottom * deg2rad);
	out_dirs[0] = view->pose.orientation * vec3{ l, t, -1 };
	out_dirs[1] = view->pose.orientation * vec3{ r, t, -1 };
	out_dirs[2] = view->pose.orientation * vec3{ l, b, -1 };
	out_dirs[3] = view->pose.orientation * vec3{ r, b, -1 };
}

///////////////////////////////////////////

static void view_corner_pts(const view_info_t* view, float near_plane, float far_plane, vec3 out_pts[8]) {
	vec3 dirs[4];
	view_corner_dirs(view, dirs);
	for (int32_t i = 0; i < 4; i++) {
		out_pts[i    ] = view->pose.position + dirs[i] * near_plane;
		out_pts[i + 4] = view->pose.position + dirs[i] * far_plane;
	}
}

///////////////////////////////////////////

static vec2 dir_angles(vec3 dir) {
	return { atan2f(dir.x, -dir.z) * rad2deg, atan2f(dir.y, -dir.z) * rad2deg };
}

///////////////////////////////////////////

// An axis aligned rectangle of angles that fits inside the view. Rotation
// slants the view's edges, so each side takes its edge's inner end.
static fov_info_t view_inner_fov(const view_info_t* view) {
	vec3 dirs[4];
	view_corner_dirs(view, dirs);
	vec2 tl = dir_angles(dirs[0]);
	vec2 tr = dir_angles(dirs[1]);
	vec2 bl = dir_angles(dirs[2]);
	vec2 br = dir_angles(dirs[3]);
	return { fmaxf(tl.x, bl.x), fminf(tr.x, br.x), fminf(tl.y, tr.y), fmaxf(bl.y, br.y) };
}

///////////////////////////////////////////

static frustum_t frustum_from_fov(fov_info_t fov, float near_plane, float far_plane) {
	float l = fov.left   * deg2rad;
	float r = fov.right  * deg2rad;
	float t = fov.top    * deg2rad;
	float b = fov.bottom * deg2rad;
	frustum_t result;
	result.planes[frustum_left  ] = { {  cosf(l), 0,        sinf(l) }, 0 };
	result.planes[frustum_right ] = { { -cosf(r), 0,       -sinf(r) }, 0 };
	result.planes[frustum_top   ] = { {  0,      -cosf(t), -sinf(t) }, 0 };
	result.planes[frustum_bottom] = { {  0,       cosf(b),  sinf(b) }, 0 };
	result.planes[frustum_near  ] = { {  0,       0,       -1       }, -near_plane };
	result.planes[frustum_far   ] = { {  0,       0,        1       },  far_plane  };
	return result;
}

///////////////////////////////////////////

static bool planes_intersect(plane_t a, plane_t b, plane_t c, vec3* out_pt) {
	vec3  bc  = vec3_cross(b.normal, c.normal);
	float det = vec3_dot(a.normal, bc);
	if (fabsf(det) < 0.000001f) return false;
	*out_pt = -(bc * a.d + vec3_cross(c.normal, a.normal) * b.d + vec3_cross(a.normal, b.normal) * c.d) / det;
	return true;
}

///////////////////////////////////////////

static bool planes_contain(const frustum_t* frustum, vec3 pt, float tolerance) {
	for (int32_t i = 0; i < 6; i++) {
		if (!(vec3_dot(frustum->planes[i].normal, pt) + frustum->planes[i].d >= -tolerance))
			return false;
	}
	return true;
}

///////////////////////////////////////////

// Corners are wherever three planes cross with no other plane cutting them
// away. Side planes can cross before the near plane does.
static bool frustum_inside_views(const frustum_t* frustum, const frustum_t* views, int32_t count) {
	const float tolerance = 0.001f;
	for (int32_t a = 0;     a < 6; a++)
	for (int32_t b = a + 1; b < 6; b++)
	for (int32_t c = b + 1; c < 6; c++) {
		vec3 pt;
		if (!planes_intersect(frustum->planes[a], frustum->planes[b], frustum->planes[c], &pt)) continue;
		if (!planes_contain  (frustum, pt, tolerance)) continue;
		for (int32_t v = 0; v < count; v++) {
			if (!planes_contain(&views[v], pt, tolerance)) return false;
		}
	}
	return true;
}

///////////////////////////////////////////

fov_info_t views_fov_total(const view_info_t* views, int32_t count) {
	if (count <= 0) return {};

	fov_info_t result = { FLT_MAX, -FLT_MAX, -FLT_MAX, FLT_MAX };
	for (int32_t v = 0; v < count; v++) {
		vec3 dirs[4];
		view_corner_dirs(&views[v], dirs);
		for (int32_t i = 0; i < 4; i++) {
			vec2 angles = dir_angles(dirs[i]);
			result.left   = fminf(result.left,   angles.x);
			result.right  = fmaxf(result.right,  angles.x);
			result.top    = fmaxf(result.top,    angles.y);
			result.bottom = fminf(result.bottom, angles.y);
		}
	}
	return result;
}

///////////////////////////////////////////

fov_info_t views_fov_overlap(const view_info_t* views, int32_t count) {
	if (count <= 0) return {};

	fov_info_t result = { -FLT_MAX, FLT_MAX, FLT_MAX, -FLT_MAX };
	for (int32_t v = 0; v < count; v++) {
		fov_info_t inner = view_inner_fov(&views[v]);
		result.left   = fmaxf(result.left,   inner.left);
		result.right  = fminf(result.right,  inner.right);
		result.top    = fminf(result.top,    inner.top);
		result.bottom = fmaxf(result.bottom, inner.bottom);
	}
	if (result.right < result.left  ) result.left   = result.right = (result.left + result.right) / 2;
	if (result.top   < result.bottom) result.bottom = result.top   = (result.top  + result.bottom) / 2;
	return result;
}

///////////////////////////////////////////

// Normals come from the total field of view, then each plane moves out
// until every view's corners are inside it.
frustum_t views_frustum_total(const view_info_t* views, int32_t count, float near_plane, float far_plane) {
	if (count <= 0) return {};

	frustum_t result = frustum_from_fov(views_fov_total(views, count), 0, 0);
	for (int32_t p = 0; p < 6; p++)
		result.planes[p].d = -FLT_MAX;

	for (int32_t v = 0; v < count; v++) {
		vec3 pts[8];
		view_corner_pts(&views[v], near_plane, far_plane, pts);
		for (int32_t i = 0; i < 8; i++) {
			for (int32_t p = 0; p < 6; p++)
				result.planes[p].d = fmaxf(result.planes[p].d, -vec3_dot(result.planes[p].normal, pts[i]));
		}
	}
	return result;
}

///////////////////////////////////////////

frustum_t views_frustum_overlap(const view_info_t* views, int32_t count, float near_plane, float far_plane) {
	if (count <= 0) return {};
	if (count > views_max) count = views_max;

	frustum_t view_frustums[views_max];
	float     near_z = FLT_MAX;
	float     far_z  = -FLT_MAX;
	for (int32_t v = 0; v < count; v++) {
		view_frustums[v] = frustum_from_view(views[v], near_plane, far_plane);

		vec3 pts[8];
		view_corner_pts(&views[v], near_plane, far_plane, pts);
		for (int32_t i = 0; i < 4; i++) {
			near_z = fminf(near_z, pts[i    ].z);
			far_z  = fmaxf(far_z,  pts[i + 4].z);
		}
	}
	plane_t near_pl = { { 0, 0, -1 },  near_z };
	plane_t far_pl  = { { 0, 0,  1 }, -far_z  };

	// Each side uses the plane of the view that's innermost on that side,
	// which is exact when the views are parallel. Measuring outward reach at
	// far_z accounts for both FOV angle and eye offset (like IPD on symmetric
	// eyes).
	int32_t pick[4] = {};
	for (int32_t s = 0; s < 4; s++) {
		float best_reach = FLT_MAX;
		for (int32_t v = 0; v < count; v++) {
			plane_t pl   = view_frustums[v].planes[s];
			float   axis = fabsf(s < 2 ? pl.normal.x : pl.normal.y);
			if (axis <= 0.000001f) continue;
			float reach = (pl.normal.z * far_z + pl.d) / axis;
			if (reach < best_reach || (reach == best_reach && pl.d < view_frustums[pick[s]].planes[s].d)) {
				best_reach = reach;
				pick[s]    = v;
			}
		}
	}
	frustum_t result;
	for (int32_t s = 0; s < 4; s++)
		result.planes[s] = view_frustums[pick[s]].planes[s];
	result.planes[frustum_near] = near_pl;
	result.planes[frustum_far ] = far_pl;
	if (frustum_inside_views(&result, view_frustums, count))
		return result;

	// Canted views can leave that poking outside a view. Building from the
	// overlap's angles with the apex moved forward into every view can't.
	fov_info_t fov = views_fov_overlap(views, count);
	result = frustum_from_fov(fov, 0, 0);
	float apex = -FLT_MAX;
	for (int32_t v = 0; v < count; v++) {
		for (int32_t s = 0; s < 4; s++) {
			plane_t pl = view_frustums[v].planes[s];
			if (-pl.normal.z > 0.000001f)
				apex = fmaxf(apex, pl.d / pl.normal.z);
		}
	}
	vec3 apex_pt = { 0, 0, apex == -FLT_MAX ? 0 : -apex };
	for (int32_t s = 0; s < 4; s++)
		result.planes[s].d = -vec3_dot(result.planes[s].normal, apex_pt);

	// Near and far only need to hold where this cone's edges cross each
	// view's clip planes, which is much less than every corner of a view.
	view_info_t edges_view = { { apex_pt, quat_identity }, fov };
	vec3   edges[4];
	view_corner_dirs(&edges_view, edges);
	near_z = FLT_MAX;
	far_z  = -FLT_MAX;
	for (int32_t v = 0; v < count; v++) {
		plane_t view_near = view_frustums[v].planes[frustum_near];
		plane_t view_far  = view_frustums[v].planes[frustum_far ];
		for (int32_t i = 0; i < 4; i++) {
			float near_rate = vec3_dot(view_near.normal, edges[i]);
			float far_rate  = vec3_dot(view_far .normal, edges[i]);
			if (near_rate > 0.000001f) {
				float t = -(vec3_dot(view_near.normal, apex_pt) + view_near.d) / near_rate;
				near_z = fminf(near_z, apex_pt.z + edges[i].z * fmaxf(t, 0));
			}
			if (far_rate < -0.000001f) {
				float t = (vec3_dot(view_far.normal, apex_pt) + view_far.d) / -far_rate;
				far_z = fmaxf(far_z, apex_pt.z + edges[i].z * t);
			}
		}
	}
	result.planes[frustum_near] = near_z == FLT_MAX  ? near_pl : plane_t{ { 0, 0, -1 },  near_z };
	result.planes[frustum_far ] = far_z  == -FLT_MAX ? far_pl  : plane_t{ { 0, 0,  1 }, -far_z  };
	return result;
}

///////////////////////////////////////////

frustum_t frustum_ortho(vec2 size, float near_plane, float far_plane) {
	frustum_t result;
	result.planes[frustum_left  ] = { {  1,  0,  0 }, size.x / 2  };
	result.planes[frustum_right ] = { { -1,  0,  0 }, size.x / 2  };
	result.planes[frustum_top   ] = { {  0, -1,  0 }, size.y / 2  };
	result.planes[frustum_bottom] = { {  0,  1,  0 }, size.y / 2  };
	result.planes[frustum_near  ] = { {  0,  0, -1 }, -near_plane };
	result.planes[frustum_far   ] = { {  0,  0,  1 },  far_plane  };
	return result;
}

///////////////////////////////////////////

static plane_t plane_normalize(vec3 normal, float d) {
	float len = sqrtf(vec3_dot(normal, normal));
	if (len <= 0.000001f) return {};
	float inv = 1.0f / len;
	return { normal * inv, d * inv };
}

///////////////////////////////////////////

frustum_t frustum_transform_pose(const frustum_t& frustum, const pose_t& pose) {
	frustum_t result;
	for (int32_t i = 0; i < 6; i++) {
		vec3 normal = pose.orientation * frustum.planes[i].normal;
		result.planes[i] = { normal, frustum.planes[i].d - vec3_dot(normal, pose.position) };
	}
	return result;
}

///////////////////////////////////////////

frustum_t frustum_transform(const frustum_t& frustum, const matrix& transform) {
	matrix inv;
	matrix_inverse(transform, &inv);
	frustum_t result;
	for (int32_t i = 0; i < 6; i++) {
		plane_t pl = frustum.planes[i];
		vec3    n  = {
			inv.row[0].x * pl.normal.x + inv.row[0].y * pl.normal.y + inv.row[0].z * pl.normal.z + inv.row[0].w * pl.d,
			inv.row[1].x * pl.normal.x + inv.row[1].y * pl.normal.y + inv.row[1].z * pl.normal.z + inv.row[1].w * pl.d,
			inv.row[2].x * pl.normal.x + inv.row[2].y * pl.normal.y + inv.row[2].z * pl.normal.z + inv.row[2].w * pl.d,
		};
		float d =
			inv.row[3].x * pl.normal.x + inv.row[3].y * pl.normal.y + inv.row[3].z * pl.normal.z + inv.row[3].w * pl.d;
		result.planes[i] = plane_normalize(n, d);
	}
	return result;
}

///////////////////////////////////////////

frustum_t frustum_from_view(view_info_t view, float near_plane, float far_plane) {
	frustum_t local = frustum_from_fov(view.fov, near_plane, far_plane);
	return frustum_transform_pose(local, view.pose);
}

///////////////////////////////////////////

// Extracts the six inward-facing clip planes from a row-major view-projection
// matrix using [0, 1] clip-space depth (matching Matrix.Perspective / Ortho).
frustum_t frustum_from_matrix(const matrix& vp) {
	vec3  c0n = { vp.row[0].x, vp.row[1].x, vp.row[2].x }; float c0d = vp.row[3].x;
	vec3  c1n = { vp.row[0].y, vp.row[1].y, vp.row[2].y }; float c1d = vp.row[3].y;
	vec3  c2n = { vp.row[0].z, vp.row[1].z, vp.row[2].z }; float c2d = vp.row[3].z;
	vec3  c3n = { vp.row[0].w, vp.row[1].w, vp.row[2].w }; float c3d = vp.row[3].w;

	frustum_t result;
	result.planes[frustum_left  ] = plane_normalize(c3n + c0n, c3d + c0d);
	result.planes[frustum_right ] = plane_normalize(c3n - c0n, c3d - c0d);
	result.planes[frustum_top   ] = plane_normalize(c3n - c1n, c3d - c1d);
	result.planes[frustum_bottom] = plane_normalize(c3n + c1n, c3d + c1d);
	result.planes[frustum_near  ] = plane_normalize(c2n,       c2d      );
	result.planes[frustum_far   ] = plane_normalize(c3n - c2n, c3d - c2d);
	return result;
}

///////////////////////////////////////////

bool32_t frustum_point_contains(const frustum_t& frustum, vec3 pt) {
	for (int32_t i = 0; i < 6; i++) {
		if (vec3_dot(frustum.planes[i].normal, pt) + frustum.planes[i].d < 0)
			return false;
	}
	return true;
}

///////////////////////////////////////////

// A box just past a corner of the frustum can still pass, which is fine for
// culling.
bool32_t frustum_bounds_contains(const frustum_t& frustum, bounds_t bounds) {
	vec3 half = bounds.dimensions / 2;
	for (int32_t i = 0; i < 6; i++) {
		vec3  n     = frustum.planes[i].normal;
		float reach = fabsf(n.x) * half.x + fabsf(n.y) * half.y + fabsf(n.z) * half.z;
		if (vec3_dot(n, bounds.center) + frustum.planes[i].d < -reach)
			return false;
	}
	return true;
}

///////////////////////////////////////////

// Tests an oriented bounding box (local bounds placed by transform) directly
// against the frustum planes without inflating to a world AABB.
bool32_t frustum_bounds_matrix_contains(const frustum_t& frustum, bounds_t bounds, const matrix& transform) {
	vec3 half   = bounds.dimensions * 0.5f;
	vec3 center = matrix_transform_pt(transform, bounds.center);
	vec3 ex     = vec3{ transform.row[0].x, transform.row[0].y, transform.row[0].z } * half.x;
	vec3 ey     = vec3{ transform.row[1].x, transform.row[1].y, transform.row[1].z } * half.y;
	vec3 ez     = vec3{ transform.row[2].x, transform.row[2].y, transform.row[2].z } * half.z;
	for (int32_t i = 0; i < 6; i++) {
		vec3  n     = frustum.planes[i].normal;
		float reach = fabsf(vec3_dot(n, ex)) + fabsf(vec3_dot(n, ey)) + fabsf(vec3_dot(n, ez));
		if (vec3_dot(n, center) + frustum.planes[i].d < -reach)
			return false;
	}
	return true;
}

///////////////////////////////////////////

bool32_t frustum_sphere_contains(const frustum_t& frustum, sphere_t sphere) {
	for (int32_t i = 0; i < 6; i++) {
		if (vec3_dot(frustum.planes[i].normal, sphere.center) + frustum.planes[i].d < -sphere.radius)
			return false;
	}
	return true;
}

}
