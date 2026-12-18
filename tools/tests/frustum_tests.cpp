// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#include "frustum_tests.h"

#include <stereokit.h>
#include <utils/frustum.h>

#include <math.h>
#include <stdint.h>

using namespace sk;

///////////////////////////////////////////

static int frt_failures = 0;

#define FRT_CHECK(condition, description) do { \
	if (condition) { log_infof("[frustum_test] pass: %s", description); } \
	else           { log_errf ("[frustum_test] FAIL: %s", description); frt_failures += 1; } \
	} while (0)

static bool frt_near(float a, float b, float eps = 0.001f) {
	return fabsf(a - b) < eps;
}

static bool frt_fov_near(fov_info_t a, fov_info_t b, float eps = 0.001f) {
	return frt_near(a.left,   b.left,   eps)
		&& frt_near(a.right,  b.right,  eps)
		&& frt_near(a.top,    b.top,    eps)
		&& frt_near(a.bottom, b.bottom, eps);
}

static float frt_rand01(uint32_t* state) {
	*state = (*state) * 1664525u + 1013904223u;
	return (float)((*state) >> 8) * (1.0f / 16777216.0f);
}

///////////////////////////////////////////

static void frt_check_views(
	const char*        name,
	const view_info_t* views,
	int32_t            count,
	float              near_plane,
	float              far_plane,
	bool               expect_exact_overlap) {

	frustum_t eye_frustums[4] = {};
	for (int32_t i = 0; i < count; i++)
		eye_frustums[i] = frustum_from_view(views[i], near_plane, far_plane);

	frustum_t  total       = views_frustum_total  (views, count, near_plane, far_plane);
	frustum_t  overlap     = views_frustum_overlap(views, count, near_plane, far_plane);
	fov_info_t fov_total   = views_fov_total      (views, count);
	fov_info_t fov_overlap = views_fov_overlap    (views, count);

	bool fov_nested =
		fov_total.left   <= fov_overlap.left   + 0.001f &&
		fov_total.right  >= fov_overlap.right  - 0.001f &&
		fov_total.top    >= fov_overlap.top    - 0.001f &&
		fov_total.bottom <= fov_overlap.bottom + 0.001f &&
		fov_overlap.left   <= fov_overlap.right &&
		fov_overlap.bottom <= fov_overlap.top;
	FRT_CHECK(fov_nested, name);

	uint32_t rng          = 0x12345678u;
	int32_t  seen_any     = 0;
	int32_t  seen_overlap = 0;
	int32_t  miss_total   = 0;
	int32_t  leak_overlap = 0;
	int32_t  miss_exact   = 0;

	// Sample both near-field (where IPD/apex effects dominate) and full depth.
	for (int32_t i = 0; i < 40000; i++) {
		bool  near_pass = i < 20000;
		float span_xy   = near_pass ? 2.0f : far_plane;
		float max_z     = near_pass ? 2.0f : far_plane + 2.0f;
		vec3  pt        = {
			(frt_rand01(&rng) * 2.0f - 1.0f) * span_xy,
			(frt_rand01(&rng) * 2.0f - 1.0f) * span_xy,
			-frt_rand01(&rng) * max_z + 0.1f,
		};

		bool in_all = true;
		bool in_any = false;
		for (int32_t e = 0; e < count; e++) {
			bool in_eye = frustum_point_contains(eye_frustums[e], pt) != 0;
			in_all = in_all && in_eye;
			in_any = in_any || in_eye;
		}
		bool in_total   = frustum_point_contains(total,   pt) != 0;
		bool in_overlap = frustum_point_contains(overlap, pt) != 0;

		if (in_any)                 seen_any++;
		if (in_overlap)             seen_overlap++;
		if (in_any && !in_total)    miss_total++;
		if (in_overlap && !in_all)  leak_overlap++;
		if (expect_exact_overlap && in_all && !in_overlap) miss_exact++;
	}

	if (miss_total > 0 || leak_overlap > 0 || miss_exact > 0 || seen_any < 500 || seen_overlap < 500) {
		log_errf("[frustum_test] FAIL: %s (seen_any=%d seen_overlap=%d miss_total=%d leak_overlap=%d miss_exact=%d)",
			name, seen_any, seen_overlap, miss_total, leak_overlap, miss_exact);
		frt_failures += 1;
	} else {
		log_infof("[frustum_test] pass: %s containment (seen_any=%d seen_overlap=%d)",
			name, seen_any, seen_overlap);
	}
}

///////////////////////////////////////////

int frustum_tests_run() {
	frt_failures = 0;
	log_info("[frustum_test] Running frustum and multi-view FOV tests");

	// Empty view list returns zeroed FOVs and zeroed (all-containing) frustums.
	{
		fov_info_t fov_t = views_fov_total  (nullptr, 0);
		fov_info_t fov_o = views_fov_overlap(nullptr, 0);
		frustum_t  fr_t  = views_frustum_total  (nullptr, 0, 0.05f, 50.0f);
		frustum_t  fr_o  = views_frustum_overlap(nullptr, 0, 0.05f, 50.0f);
		FRT_CHECK(frt_fov_near(fov_t, {}) && frt_fov_near(fov_o, {}), "empty views return zero FOV");
		FRT_CHECK(frustum_point_contains (fr_t, { 10, -5, 20 }) &&
		          frustum_bounds_contains(fr_o, { { 0, 0, 50 }, { 1, 1, 1 } }) &&
		          frustum_sphere_contains(fr_o, { { 0, 0, 50 }, 0.5f }), "zeroed frustum contains everything");
	}

	// Single view, ortho frustum, transform, FromMatrix, and containment primitives.
	{
		view_info_t single = { pose_identity, { -45, 45, 30, -30 } };
		frt_check_views("single view", &single, 1, 0.05f, 50.0f, true);

		frustum_t ortho = frustum_ortho({ 4.0f, 2.0f }, 0.1f, 10.0f);
		FRT_CHECK( frustum_point_contains(ortho, {  1.9f,  0.9f, -5.0f }) &&
		          !frustum_point_contains(ortho, {  2.1f,  0.0f, -5.0f }) &&
		          !frustum_point_contains(ortho, {  0.0f,  1.1f, -5.0f }) &&
		          !frustum_point_contains(ortho, {  0.0f,  0.0f, -0.05f }) &&
		          !frustum_point_contains(ortho, {  0.0f,  0.0f, -10.5f }), "frustum_ortho bounds");

		// frustum_from_matrix matches frustum_from_view for perspective and ortho.
		view_info_t sym90    = { pose_identity, { -45, 45, 45, -45 } };
		frustum_t   from_vw  = frustum_from_view(sym90, 0.1f, 50.0f);
		matrix      persp    = matrix_perspective(90.0f, 1.0f, 0.1f, 50.0f);
		frustum_t   from_mat = frustum_from_matrix(persp);
		bool        mat_ok   = true;
		vec3        probes[] = {
			{ 0, 0, -5 }, { 4.5f, 0, -5 }, { 5.5f, 0, -5 },
			{ 0, 4.5f, -5 }, { 0, 5.5f, -5 }, { 0, 0, -0.05f }, { 0, 0, -55 },
		};
		for (int32_t i = 0; i < 7; i++) {
			if (frustum_point_contains(from_vw, probes[i]) != frustum_point_contains(from_mat, probes[i]))
				mat_ok = false;
		}
		matrix    ortho_mat  = matrix_orthographic(4.0f, 2.0f, 0.1f, 10.0f);
		frustum_t ortho_from = frustum_from_matrix(ortho_mat);
		mat_ok = mat_ok
			&&  frustum_point_contains(ortho_from, { 1.9f, 0.9f, -5.0f })
			&& !frustum_point_contains(ortho_from, { 2.1f, 0.0f, -5.0f })
			&& !frustum_point_contains(ortho_from, { 0.0f, 0.0f, -0.05f })
			&& !frustum_point_contains(ortho_from, { 0.0f, 0.0f, -10.5f });
		FRT_CHECK(mat_ok, "frustum_from_matrix matches perspective and orthographic");

		// frustum_transform_pose and frustum_transform (matrix) agree on rigid transforms.
		pose_t    pose          = { { 3.0f, 1.0f, -2.0f }, quat_from_angles(15, 90, 0) };
		frustum_t base_frustum  = frustum_from_view(single, 0.05f, 50.0f);
		frustum_t transformed   = frustum_transform_pose(base_frustum, pose);
		matrix    pose_mat      = pose_matrix(pose);
		frustum_t transformed_m = frustum_transform(base_frustum, pose_mat);
		vec3      forward       = pose.orientation * vec3_forward;
		vec3      ahead         = pose.position + forward * 2.0f;
		vec3      behind        = pose.position - forward * 2.0f;
		FRT_CHECK( frustum_point_contains (transformed,   ahead)  &&
		          !frustum_point_contains (transformed,   behind) &&
		           frustum_point_contains (transformed_m, ahead)  &&
		          !frustum_point_contains (transformed_m, behind) &&
		           frustum_sphere_contains(transformed,   { behind, 3.0f }) &&
		          !frustum_sphere_contains(transformed,   { behind, 0.5f }) &&
		           frustum_bounds_contains(transformed,   { behind, { 6.0f, 6.0f, 6.0f } }) &&
		          !frustum_bounds_contains(transformed,   { behind, { 1.0f, 1.0f, 1.0f } }),
		          "frustum_transform_pose, frustum_transform, and containment");

		// Tight OBB check: a thin bar rotated parallel to the right frustum plane
		// sits just outside it; world AABB inflation would fail to cull it, while
		// frustum_bounds_matrix_contains and frustum_transform(inv) both cull it.
		bounds_t thin_bar    = { { 0, 0, 0 }, { 0.1f, 0.1f, 4.0f } };
		matrix   outside_mat = matrix_trs({ 5.4f, 0, -5.0f }, quat_from_angles(0, -45, 0), vec3_one);
		matrix   inside_mat  = matrix_trs({ 4.6f, 0, -5.0f }, quat_from_angles(0, -45, 0), vec3_one);
		matrix   outside_inv = matrix_invert(outside_mat);
		matrix   inside_inv  = matrix_invert(inside_mat);
		frustum_t local_out  = frustum_transform(from_vw, outside_inv);
		frustum_t local_in   = frustum_transform(from_vw, inside_inv);
		FRT_CHECK(!frustum_bounds_matrix_contains(from_vw, thin_bar, outside_mat) &&
		           frustum_bounds_matrix_contains(from_vw, thin_bar, inside_mat)  &&
		           frustum_bounds_contains       (from_vw, bounds_transform(thin_bar, outside_mat)) &&
		          !frustum_bounds_contains       (local_out, thin_bar) &&
		           frustum_bounds_contains       (local_in,  thin_bar),
		          "frustum_bounds_matrix_contains and inverse transform test tight OBB");
	}

	// Parallel symmetric stereo: both eyes have identical FOVs separated by IPD.
	// Overlap must hit the exact fast path (top/bottom planes stay at d == 0).
	{
		view_info_t sym[2] = {
			{ { { -0.032f, 0, 0 }, quat_identity }, { -45, 45, 45, -45 } },
			{ { {  0.032f, 0, 0 }, quat_identity }, { -45, 45, 45, -45 } },
		};
		frt_check_views("parallel symmetric stereo", sym, 2, 0.05f, 50.0f, true);

		frustum_t overlap = views_frustum_overlap(sym, 2, 0.05f, 50.0f);
		FRT_CHECK(frt_near(overlap.planes[2].d, 0.0f, 0.0001f) &&
		          frt_near(overlap.planes[3].d, 0.0f, 0.0001f) &&
		          frustum_point_contains(overlap, { 0, 0.99f, -1.0f }),
		          "parallel symmetric overlap keeps exact top/bottom planes");
	}

	// Parallel asymmetric stereo (typical headset with wider outer FOV).
	{
		view_info_t asym[2] = {
			{ { { -0.032f, 0, 0 }, quat_identity }, { -54, 44, 48, -48 } },
			{ { {  0.032f, 0, 0 }, quat_identity }, { -44, 54, 48, -48 } },
		};
		FRT_CHECK(frt_fov_near(views_fov_total  (asym, 2), { -54, 54, 48, -48 }) &&
		          frt_fov_near(views_fov_overlap(asym, 2), { -44, 44, 48, -48 }),
		          "parallel asymmetric stereo FOV total and overlap");
		frt_check_views("parallel asymmetric stereo", asym, 2, 0.05f, 50.0f, true);
	}

	// Parallel stereo with vertical and Z eye offsets, still exact.
	{
		view_info_t voff[2] = {
			{ { { -0.032f, -0.005f,  0.0f   }, quat_identity }, { -50, 40, 45, -45 } },
			{ { {  0.032f,  0.005f, -0.015f }, quat_identity }, { -40, 50, 45, -45 } },
		};
		frt_check_views("parallel stereo with Y and Z offsets", voff, 2, 0.05f, 50.0f, true);
	}

	// Parallel stereo where right eye has a 0.01 deg wider left angle, yet IPD
	// still keeps its left plane strictly inside the left eye's across [0.05, 50].
	{
		view_info_t slight[2] = {
			{ { { -0.032f, 0, 0 }, quat_identity }, { -45.00f, 45.00f, 45, -45 } },
			{ { {  0.032f, 0, 0 }, quat_identity }, { -45.01f, 45.00f, 45, -45 } },
		};
		frt_check_views("parallel stereo slight angle diff", slight, 2, 0.05f, 50.0f, true);
	}

	// Canted stereo eyes (10 deg and 15 deg outward yaw).
	{
		view_info_t cant10[2] = {
			{ { { -0.032f, 0, 0 }, quat_from_angles(0,  10, 0) }, { -50, 40, 45, -45 } },
			{ { {  0.032f, 0, 0 }, quat_from_angles(0, -10, 0) }, { -40, 50, 45, -45 } },
		};
		frt_check_views("canted 10 deg stereo", cant10, 2, 0.05f, 50.0f, false);

		view_info_t cant15[2] = {
			{ { { -0.032f, 0, 0.01f }, quat_from_angles(0,  15, 0) }, { -55, 45, 45, -45 } },
			{ { {  0.032f, 0, 0.01f }, quat_from_angles(0, -15, 0) }, { -45, 55, 45, -45 } },
		};
		frt_check_views("canted 15 deg stereo", cant15, 2, 0.05f, 50.0f, false);
	}

	// Canted + pitched + slightly rolled stereo eyes.
	{
		view_info_t tilted[2] = {
			{ { { -0.032f, 0, 0 }, quat_from_angles(-8,  12,  3) }, { -50, 42, 44, -46 } },
			{ { {  0.032f, 0, 0 }, quat_from_angles(-8, -12, -3) }, { -42, 50, 44, -46 } },
		};
		frt_check_views("canted pitched rolled stereo", tilted, 2, 0.05f, 50.0f, false);
	}

	log_infof("[frustum_test] %d failure(s)", frt_failures);
	return frt_failures;
}
