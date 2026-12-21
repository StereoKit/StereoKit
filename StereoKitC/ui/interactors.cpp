/* SPDX-License-Identifier: MIT */
/* The authors below grant copyright rights under the MIT license:
 * Copyright (c) 2019-2025 Nick Klingensmith
 * Copyright (c) 2024-2025 Qualcomm Technologies, Inc.
 */

#include "interactors.h"
#include "ui_theming.h"
#include "ui_core.h"

#include "../_stereokit.h"
#include "../sk_math.h"
#include "../libraries/array.h"
#include "../libraries/gen_ids.h"
#include "../systems/input.h"

#include <float.h>
#include <limits.h>

///////////////////////////////////////////

namespace sk {

///////////////////////////////////////////

struct interactor_state_t {
	array_t<_interactor_t> interactors;
	int32_t                interactors_live;
	id_hash_t              last_element;
	bool32_t               show_volumes;
	material_t             show_volume_mat;
	mesh_t                 show_volume_mesh;

	array_t<bool32_t>      enabled_stack;
	array_t<id_hash_t>     id_stack;

	array_t<bool>          preserve_keyboard_stack;
	id_hash_t              keyboard_focus_lost;
	id_hash_t              keyboard_focus_lost_write;
};
static interactor_state_t local = {};

///////////////////////////////////////////

void interaction_init() {
	local = {};
	local.id_stack.add({ default_hash_root });

	local.show_volume_mesh = mesh_find       (default_id_mesh_cube);
	local.show_volume_mat  = material_copy_id(default_id_material_unlit);
	material_set_transparency(local.show_volume_mat, transparency_add);
	material_set_color       (local.show_volume_mat, "color", color_hsv(0.4f, 0.6f, 0.2f, 1));
	material_set_depth_write (local.show_volume_mat, false);
}

///////////////////////////////////////////

void interaction_shutdown() {
	mesh_release    (local.show_volume_mesh);
	material_release(local.show_volume_mat);
	local.interactors            .free();
	local.enabled_stack          .free();
	local.id_stack               .free();
	local.preserve_keyboard_stack.free();
	local = {};
}

///////////////////////////////////////////
#include <stdio.h>
void interaction_update() {
	const matrix *to_local = hierarchy_to_local();
	pose_t        head     = input_head();

	for (int32_t i = 0; i < local.interactors.count; i++) {
		_interactor_t* actor = &local.interactors[i];

		// Visualize the interactors.
		/*if (actor->tracked & button_state_active) {
			color32 color_start = {255,255,255,255};
			color32 color_end   = {255,255,255,0};
			if (actor->focused_prev != 0) {
				color_start = {255,255,0,255};
				color_end   = {255,255,0,0};
			}
			if (actor->active_prev != 0) {
				color_start = {0,255,0,255};
				color_end   = {0,255,0,0};
			}
			line_add(actor->capsule_start_world, actor->capsule_end_world, color_start, color_end, 0.003f);

			if (actor->focused != 0) {
				vec3 pt = matrix_transform_pt(pose_matrix(actor->focus_pose_world), actor->focus_bounds_local.center);
				mesh_draw(local.show_volume_mesh, local.show_volume_mat, matrix_trs(pt, actor->focus_pose_world.orientation, actor->focus_bounds_local.dimensions));
			}
			if (actor->focus_priority < 1000) {
				char txt[32];
				snprintf(txt, 32, "%.2f", actor->focus_priority);
				text_add_at(txt, matrix_trs(actor->capsule_start_world, quat_lookat(actor->capsule_start_world, head.position)), 1);
			}
		}*/

		actor->focused_prev_prev   = actor->focused_prev;
		actor->focused_prev        = actor->focused;
		actor->active_prev_prev    = actor->active_prev;
		actor->active_prev         = actor->active;
		actor->motion_prev         = actor->motion;

		actor->secondary_motion    = vec3_zero;
		actor->focus_priority      = SHRT_MIN;
		actor->focus_distance      = FLT_MAX;
		actor->focused             = 0;
		actor->active              = 0;

		actor->tracked             = button_state_inactive;
		actor->pinch_state         = button_state_inactive;
	}

	// Clear current keyboard ignore elements
	local.keyboard_focus_lost       = local.keyboard_focus_lost_write;
	local.keyboard_focus_lost_write = 0;
}

///////////////////////////////////////////

inline bounds_t size_box(vec3 top_left, vec3 dimensions) {
	return { top_left - dimensions / 2, dimensions };
}

///////////////////////////////////////////

// Claims the focus distance without taking focus, so nothing behind this
// volume can win it. Blocks every event type, this is geometry, not a control.
void interaction_block(bounds_t bounds, int32_t priority) {
	const interactor_event_ any_event = (interactor_event_)(interactor_event_poke | interactor_event_grip | interactor_event_pinch);
	for (int32_t i = 0; i < local.interactors.count; i++) {
		_interactor_t* actor = &local.interactors[i];
		if (interactor_is_preoccupied(actor, 0, any_event, false))
			continue;

		vec3  at;
		float distance;
		if (!interactor_check_box(actor, bounds, &at, &distance))
			continue;
		if (distance <= actor->focus_distance || (distance <= actor->capsule_radius && priority >= actor->focus_priority)) {
			actor->focused        = 0;
			actor->focus_priority = priority;
			actor->focus_distance = distance;
		}
	}
}

///////////////////////////////////////////

void interaction_1h_plate(id_hash_t id, interactor_event_ event_mask, int32_t priority, vec3 plate_start, vec3 plate_size, button_state_ *out_focus_candidacy, interactor_t* out_interactor, vec3 *out_interaction_at_local, float* out_cancel_dist) {
	*out_interactor           = GEN_EMPTY_ID;
	*out_focus_candidacy      = button_state_inactive;
	*out_interaction_at_local = vec3_zero;
	*out_cancel_dist          = 0;

	local.last_element = id;
	if (!ui_is_enabled()) {
		// The plate's own physical volume, from its face back to the surface.
		interaction_block(size_box({ plate_start.x, plate_start.y, plate_start.z + plate_size.z }, plate_size), priority);
		return;
	}

	for (int32_t i = 0; i < local.interactors.count; i++) {
		_interactor_t *actor = &local.interactors[i];
		if (interactor_is_preoccupied(actor, id, event_mask, false))
			continue;

		// Button interaction focus is detected out in front of the button to 
		// prevent 'reverse' or 'side' presses where the finger comes from the
		// back or side.
		//
		// Once focused is gained, interaction is tracked within a volume that
		// extends from the detection plane, to a good distance through the
		// button's back. This is to help when the user's finger inevitably goes
		// completely through the button. Width and height is added to this 
		// volume to account for vertical or horizontal movement during a press,
		// such as the downward motion often accompanying a 'poke' motion.

		float    surface_offset = actor->activation_type == interactor_activation_position ? actor->capsule_radius*2 : 0;

		bool     was_focused = actor->focused_prev == id;
		bool     was_active  = actor->active_prev  == id;
		float    depth  = fmaxf(0.0001f, 8 * plate_size.z);
		bounds_t bounds = was_focused && actor->activation_type == interactor_activation_position
			? size_box({ plate_start.x, plate_start.y, (plate_start.z + depth) - surface_offset }, { plate_size.x, plate_size.y, depth })
			: size_box({ plate_start.x, plate_start.y, plate_start.z           - surface_offset }, { plate_size.x, plate_size.y, 0.0001f });

		float         distance = 0;
		vec3          interact_at = vec3_zero;
		bool          facing   = actor->shape_type == interactor_type_line ? vec3_dot(hierarchy_to_local_direction(actor->capsule_end_world - actor->capsule_start_world), vec3_forward) < 0 : true;
		bool          in_box   = facing && interactor_check_box(actor, bounds, &interact_at, &distance);
		button_state_ focus    = interactor_set_focus(actor, id, in_box, (actor->activation_type == interactor_activation_state && was_active), priority, distance, pose_identity, size_box({ plate_start.x, plate_start.y, plate_start.z - surface_offset }, { plate_size.x, plate_size.y, 0.0001f }), interact_at);
		if (focus != button_state_inactive) {
			*out_interactor           = gen_id_make(i, actor->generation);
			*out_focus_candidacy      = focus;
			*out_interaction_at_local = interact_at;

			// Distance from the interactor's ray/point to the plate, valid even
			// when it's no longer pointing at it (interactor_check_box returns
			// nothing off-box). Used to cancel a button activation.
			vec3  cap_start = hierarchy_to_local_point(actor->capsule_start_world);
			vec3  cap_end   = hierarchy_to_local_point(actor->capsule_end_world);
			vec3  seg_dir   = cap_end - cap_start;
			float seg_len2  = vec3_dot(seg_dir, seg_dir);
			float seg_t     = seg_len2 < 1e-9f ? 0 : fminf(1, fmaxf(0, vec3_dot(bounds.center - cap_start, seg_dir) / seg_len2));
			*out_cancel_dist = bounds_sdf(bounds, cap_start + seg_dir * seg_t);
		}
	}
}

///////////////////////////////////////////

void interaction_1h_box(id_hash_t id, interactor_event_ event_mask, int32_t priority, vec3 box_unfocused_start, vec3 box_unfocused_size, vec3 box_focused_start, vec3 box_focused_size, button_state_ *out_focus_candidacy, interactor_t* out_interactor) {
	*out_interactor      = GEN_EMPTY_ID;
	*out_focus_candidacy = button_state_inactive;
	
	local.last_element = id;
	if (!ui_is_enabled()) {
		interaction_block(size_box(box_unfocused_start, box_unfocused_size), priority);
		return;
	}

	for (int32_t i = 0; i < local.interactors.count; i++) {
		_interactor_t* actor = &local.interactors[i];
		if (interactor_is_preoccupied(actor, id, event_mask, false))
			continue;

		bool     was_focused = actor->focused_prev == id;
		bool     was_active  = actor->active_prev == id;
		bounds_t bounds      = was_focused
			? size_box(box_focused_start,   box_focused_size)
			: size_box(box_unfocused_start, box_unfocused_size);

		vec3          at;
		float         distance;
		bool          in_box = interactor_check_box(actor, bounds, &at, &distance);
		button_state_ focus  = interactor_set_focus(actor, id, in_box, (actor->activation_type == interactor_activation_state && was_active), priority, distance, pose_identity, size_box(box_unfocused_start, box_unfocused_size), at);
		if (focus != button_state_inactive) {
			*out_interactor      = gen_id_make(i, actor->generation);
			*out_focus_candidacy = focus;
		}
	}
}

///////////////////////////////////////////

// Solves for the rotation that best maps a set of 'from' vectors onto a set of
// 'to' vectors, using Horn's quaternion method. The cross-covariance matrix is
// provided as `m`, where m[r][c] = sum( from_r * to_c ).
static quat ui_multi_solve_rotation(const float m[3][3]) {
	// Build Horn's symmetric, zero-trace 4x4 N matrix from the
	// cross-covariance. Its largest (most positive) eigenvalue's eigenvector is
	// the optimal rotation quaternion, ordered (w,x,y,z).
	float sxx = m[0][0], sxy = m[0][1], sxz = m[0][2];
	float syx = m[1][0], syy = m[1][1], syz = m[1][2];
	float szx = m[2][0], szy = m[2][1], szz = m[2][2];
	float n[4][4] = {
		{ sxx + syy + szz,         syz - szy,         szx - sxz,         sxy - syx },
		{       syz - szy,   sxx - syy - szz,         sxy + syx,         szx + sxz },
		{       szx - sxz,         sxy + syx,  -sxx + syy - szz,         syz + szy },
		{       sxy - syx,         szx + sxz,         syz + szy,  -sxx - syy + szz },
	};

	// N has both positive and negative eigenvalues (zero trace), but power
	// iteration converges to the largest *magnitude* one. Shifting by c*I (a
	// Gershgorin spectral-radius bound) makes N positive semi-definite without
	// changing eigenvectors, so the largest eigenvalue becomes the dominant one.
	float c = 0;
	for (int32_t r = 0; r < 4; r++) {
		float row = fabsf(n[r][0]) + fabsf(n[r][1]) + fabsf(n[r][2]) + fabsf(n[r][3]);
		if (row > c) c = row;
	}

	// Seeded with the identity quaternion. The per-frame deltas this is used for
	// are always near identity, so this converges in just a few iterations.
	float v[4] = { 1, 0, 0, 0 };
	for (int32_t it = 0; it < 16; it++) {
		float o[4];
		for (int32_t r = 0; r < 4; r++)
			o[r] = (n[r][0] + (r==0?c:0))*v[0] + (n[r][1] + (r==1?c:0))*v[1] + (n[r][2] + (r==2?c:0))*v[2] + (n[r][3] + (r==3?c:0))*v[3];
		float len = sqrtf(o[0]*o[0] + o[1]*o[1] + o[2]*o[2] + o[3]*o[3]);
		if (len < 1e-10f) { v[0]=1; v[1]=v[2]=v[3]=0; break; }
		float inv = 1.0f / len;
		v[0]=o[0]*inv; v[1]=o[1]*inv; v[2]=o[2]*inv; v[3]=o[3]*inv;
	}
	return quat{ v[1], v[2], v[3], v[0] };
}

///////////////////////////////////////////

// Orientation for a ui_move_face_user handle: faces the user's head from
// `look_from_world`, which should be ~the bounds center. Callers must build it
// from a point that does NOT depend on the handle's own orientation, or the
// facing feeds back into the pose and spins.
static quat ui_face_user_rotation(vec3 look_from_world) {
	pose_t head_world = input_head();
	// On a flat screen, facing the window beats facing the 'user'.
	if (device_display_get_type() == display_type_flatscreen)
		return quat_from_angles(0, 180, 0) * head_world.orientation;

	// The head pose sits at the eyes, so nudge back and down to the head center.
	const float head_center_dist = 5    * cm2m;
	const float head_height      = 7.5f * cm2m;
	vec3 head_center_world = head_world.position + head_world.orientation * vec3{0, 0, head_center_dist};
	vec3 face_point_world  = head_center_world + vec3{0, -head_height, 0};
	return quat_lookat_up(look_from_world, face_point_world, vec3_up);
}

///////////////////////////////////////////

bool32_t interaction_handle(id_hash_t id, int32_t priority, pose_t* ref_handle_pose, bounds_t handle_bounds, ui_move_ move_type, ui_gesture_ allowed_gestures, float* opt_ref_scale) {
	bool result = false;

	local.last_element = id;
	if (!ui_is_enabled() || move_type == ui_move_none) {
		hierarchy_push_pose(*ref_handle_pose);
		interaction_block(handle_bounds, priority);
		hierarchy_pop();
		return false;
	}

	// Scaling (only with multiple interactors) is on whenever a scale pointer is
	// given; ui_move_exact_noscale and ui_move_pos_only opt out.
	bool32_t allow_scaling = opt_ref_scale != nullptr && move_type != ui_move_exact_noscale && move_type != ui_move_pos_only;

	matrix to_handle_parent_local = *hierarchy_to_local();
	matrix handle_parent_to_world = *hierarchy_to_world();
	hierarchy_push_pose(*ref_handle_pose);

	interactor_event_ event_mask = (interactor_event_)0;
	if (allowed_gestures & ui_gesture_pinch) event_mask = (interactor_event_)(event_mask | interactor_event_pinch);
	if (allowed_gestures & ui_gesture_grip ) event_mask = (interactor_event_)(event_mask | interactor_event_grip );

	// Collect the interactors grabbing this handle so we can combine their motion.
	// prev_active_count flags a shrink back to one (which needs a re-baseline).
	const int32_t  UI_MULTI_MAX_INTERACTORS = 16;
	_interactor_t* active_actors[UI_MULTI_MAX_INTERACTORS];
	int32_t        active_count      = 0;
	int32_t        prev_active_count = 0;

	for (int32_t i = 0; i < local.interactors.count; i++) {
		_interactor_t* actor_world = &local.interactors[i];
		if (gen_is_alive(actor_world->generation) && actor_world->active_prev == id)
			prev_active_count += 1;
		// Skip this if something else has some focus!
		if (interactor_is_preoccupied(actor_world, id, event_mask, false))
			continue;

		// Check to see if the handle has focus
		float hand_attention_dist = 0;
		vec3  at_local;
		bool  intersects = interactor_check_box(actor_world, handle_bounds, &at_local, &hand_attention_dist);
		button_state_ focused = interactor_set_focus (actor_world, id, intersects, actor_world->active_prev == id, priority, hand_attention_dist, pose_identity, handle_bounds, at_local);
		button_state_ active  = interactor_set_active(actor_world, id,
			(actor_world->pinch_state & button_state_just_active && actor_world->focused_prev == id) ||
			(actor_world->pinch_state & button_state_active      && actor_world->active_prev  == id));

		if (active & button_state_just_active) {
			vec3 grab_world = hierarchy_to_world_point(at_local);
			actor_world->interaction_start_motion           = actor_world->motion;
			actor_world->interaction_start_motion_anchor    = actor_world->motion_anchor;
			actor_world->interaction_start_el               = *ref_handle_pose;
			actor_world->interaction_start_el_pivot         = at_local;
			actor_world->interaction_secondary_motion_total = vec3_zero;
			actor_world->interaction_intersection_local     = matrix_transform_pt(pose_matrix_inv(actor_world->motion), grab_world);
			actor_world->interaction_start_flat_depth       = vec3_dot(grab_world - actor_world->capsule_start_world, input_head().orientation * vec3_forward);
		}

		if (active & button_state_active) {
			if (active_count < UI_MULTI_MAX_INTERACTORS)
				active_actors[active_count++] = actor_world;
		}
	}

	result = active_count > 0;

	// Shrinking back to one interactor: its grab snapshot is stale (the others
	// moved the handle since), so re-baseline it to the current pose to avoid a snap.
	if (active_count == 1 && prev_active_count >= 2) {
		_interactor_t* actor_world = active_actors[0];
		vec3 world_grab = matrix_transform_pt(pose_matrix(actor_world->motion), actor_world->interaction_intersection_local);
		actor_world->interaction_start_motion           = actor_world->motion;
		actor_world->interaction_start_motion_anchor    = actor_world->motion_anchor;
		actor_world->interaction_start_el               = *ref_handle_pose;
		actor_world->interaction_start_el_pivot         = hierarchy_to_local_point(world_grab);
		actor_world->interaction_secondary_motion_total = vec3_zero;
		actor_world->interaction_start_flat_depth       = vec3_dot(world_grab - actor_world->capsule_start_world, input_head().orientation * vec3_forward);
	}

	// Both branches below produce a world-space target pose in these.
	vec3 new_pos_world = vec3_zero;
	quat new_rot_world = quat_identity;
	if (active_count == 1) {
		// A single interactor: classic one-handed 6DOF manipulation.
		_interactor_t* actor_world = active_actors[0];

		// Amplify the movement in and out, so distant objects are easier to move.
		const float amplify_push = 1.5f;
		const float amplify_pull = 2;
		float       amplify_factor =
			fmaxf(0.01f, vec3_distance(actor_world->motion.position,                   actor_world->motion_anchor)) /
			fmaxf(0.01f, vec3_distance(actor_world->interaction_start_motion.position, actor_world->interaction_start_motion_anchor));
		amplify_factor = powf(amplify_factor, amplify_factor > 1 ? amplify_push : amplify_pull);

		// Secondary motion from scroll wheels/analog sticks, etc.
		vec3 secondary_motion = vec3_zero;
		if      (actor_world->secondary_motion_dimensions == 1) { secondary_motion = actor_world->motion.orientation * vec3{ 0,0, actor_world->interaction_secondary_motion_total.x }; }
		else if (actor_world->secondary_motion_dimensions == 2) { secondary_motion = actor_world->motion.orientation * vec3{ 0,0,-actor_world->interaction_secondary_motion_total.y }; }
		else if (actor_world->secondary_motion_dimensions == 3) { secondary_motion = actor_world->motion.orientation * actor_world->interaction_secondary_motion_total; }

		vec3 pivot_base = matrix_transform_pt(matrix_trs(actor_world->motion.position, actor_world->motion.orientation, vec3_one * amplify_factor), actor_world->interaction_intersection_local);

		// Keep secondary motion from pulling the grab point back through the
		// interactor origin; rescale the running total so reversing has no dead zone.
		if (actor_world->secondary_motion_dimensions != 0) {
			vec3  origin    = actor_world->capsule_start_world;
			vec3  ray_dir   = vec3_normalize(actor_world->capsule_end_world - origin);
			float base_dist = vec3_dot(pivot_base - origin, ray_dir);
			float sec_along = vec3_dot(secondary_motion, ray_dir);
			const float min_dist = 0.0f;
			if (base_dist > min_dist && base_dist + sec_along < min_dist) {
				float clamped = min_dist - base_dist; // allowed along-ray displacement (negative)
				actor_world->interaction_secondary_motion_total *= clamped / sec_along;
				secondary_motion = ray_dir * clamped;
			}
		}

		// Where the grabbed point lands this frame, from the interactor's input.
		vec3 pivot_new_position_world = pivot_base + secondary_motion;

		// A flat-screen cursor ray would arc the grab point as the mouse moves; pin it
		// to a camera-parallel plane at the grab-time depth so windows slide flat.
		if (move_type == ui_move_face_user && device_display_get_type() == display_type_flatscreen) {
			vec3  camera       = actor_world->capsule_start_world;
			vec3  forward      = input_head().orientation * vec3_forward;
			float target_depth = actor_world->interaction_start_flat_depth + vec3_dot(secondary_motion, forward);
			vec3  cursor_dir   = vec3_normalize(pivot_new_position_world - camera);
			float cursor_dot   = vec3_dot(cursor_dir, forward);
			if (cursor_dot > 0.001f)
				pivot_new_position_world = camera + cursor_dir * (target_depth / cursor_dot);
		}

		switch (move_type) {
		case ui_move_exact:
		case ui_move_exact_noscale: {
			new_rot_world = matrix_transform_quat(handle_parent_to_world, actor_world->interaction_start_el.orientation) * quat_difference(actor_world->interaction_start_motion.orientation, actor_world->motion.orientation);
		} break;
		case ui_move_face_user: {
			// Face from the bounds center, but build that look-from from the
			// grab-time orientation and the (input-only) grab target so it can't
			// feed back and spin. The offset below still uses the facing, which
			// keeps the grabbed point pinned exactly under the hand.
			quat grab_rot      = matrix_transform_quat(handle_parent_to_world, actor_world->interaction_start_el.orientation);
			vec3 center_offset = grab_rot * (matrix_extract_scale(handle_parent_to_world) * (handle_bounds.center - actor_world->interaction_start_el_pivot));
			new_rot_world = ui_face_user_rotation(pivot_new_position_world + center_offset);
		} break;
		case ui_move_pos_only: { new_rot_world = matrix_transform_quat(handle_parent_to_world, actor_world->interaction_start_el.orientation); } break;
		default:               { new_rot_world = matrix_transform_quat(handle_parent_to_world, actor_world->interaction_start_el.orientation); log_err("Unimplemented move type!"); } break;
		}

		// Offset uses the facing (new_rot_world), so the grabbed point lands
		// exactly at pivot_new_position_world - pinned under the hand.
		vec3 handle_offset_world = new_rot_world * (matrix_extract_scale(handle_parent_to_world) * -actor_world->interaction_start_el_pivot);
		new_pos_world            = pivot_new_position_world + handle_offset_world;
	} else if (active_count >= 2) {
		// Multiple interactors: solve one incremental translate/rotate/scale that
		// maps each grab point from its previous- to current-frame world position.
		// Being a one-frame delta, interactors can join/leave without a snap.
		vec3 prev_pts[UI_MULTI_MAX_INTERACTORS];
		vec3 cur_pts [UI_MULTI_MAX_INTERACTORS];
		vec3 prev_centroid = vec3_zero;
		vec3 cur_centroid  = vec3_zero;
		for (int32_t a = 0; a < active_count; a++) {
			_interactor_t* act = active_actors[a];
			prev_pts[a]    = matrix_transform_pt(pose_matrix(act->motion_prev), act->interaction_intersection_local);
			cur_pts [a]    = matrix_transform_pt(pose_matrix(act->motion),      act->interaction_intersection_local);
			prev_centroid += prev_pts[a];
			cur_centroid  += cur_pts [a];
		}
		prev_centroid = prev_centroid / (float)active_count;
		cur_centroid  = cur_centroid  / (float)active_count;

		// Rotation comes purely from how the centered grab points move, never the
		// interactors' own orientations: so a hand circle rotates the handle by
		// exactly that angle, and incidental hand tilt can't leak into a roll.
		float m[3][3] = { {0,0,0}, {0,0,0}, {0,0,0} };
		float spread_num = 0, spread_den = 0;
		for (int32_t a = 0; a < active_count; a++) {
			// `from` = previous-frame point, `to` = current-frame point. The
			// cross-covariance follows Horn's S[j][k] = sum(from_j * to_k)
			// convention that ui_multi_solve_rotation expects.
			vec3 from = prev_pts[a] - prev_centroid;
			vec3 to   = cur_pts [a] - cur_centroid;
			m[0][0] += from.x*to.x; m[0][1] += from.x*to.y; m[0][2] += from.x*to.z;
			m[1][0] += from.y*to.x; m[1][1] += from.y*to.y; m[1][2] += from.y*to.z;
			m[2][0] += from.z*to.x; m[2][1] += from.z*to.y; m[2][2] += from.z*to.z;
			spread_num += vec3_dot(to,   to);
			spread_den += vec3_dot(from, from);
		}
		quat delta_rot = ui_multi_solve_rotation(m);

		// Uniform scale is the change in how spread out the grab points are
		// relative to their centroid. Clamped to a sane per-frame range.
		float delta_scale = 1;
		if (allow_scaling && spread_den > 1e-8f) {
			delta_scale = sqrtf(spread_num / spread_den);
			if (delta_scale < 0.5f) delta_scale = 0.5f;
			if (delta_scale > 2.0f) delta_scale = 2.0f;
		}

		// Resolve the applied orientation per move type; swing_rot rotates the
		// handle's offset about the grab centroid.
		pose_t handle_world  = matrix_transform_pose(handle_parent_to_world, *ref_handle_pose);
		quat   swing_rot     = delta_rot;
		// delta_rot is world-space, so the handle orientation goes on the LEFT;
		// reversing applies it in the handle's local frame, which inverts axes for
		// any non-identity rest pose (a 180-turned handle would invert its roll).
		new_rot_world = quat_mul(handle_world.orientation, delta_rot);
		if (move_type == ui_move_pos_only) {
			swing_rot     = quat_identity;
			new_rot_world = handle_world.orientation;
		} else if (move_type == ui_move_face_user) {
			swing_rot = quat_identity;
			new_rot_world = ui_face_user_rotation(hierarchy_to_world_point(handle_bounds.center));
		}

		// Apply the combined transform: scale & rotate the handle about the grab
		// centroid, then carry it along with the centroid's motion.
		new_pos_world = cur_centroid + delta_scale * (swing_rot * (handle_world.position - prev_centroid));

		if (allow_scaling)
			*opt_ref_scale *= delta_scale;
	}

	// Both paths produced a world-space target pose; write it back into the
	// handle's parent space.
	if (active_count > 0) {
		ref_handle_pose->position    = matrix_transform_pt  (to_handle_parent_local, new_pos_world);
		ref_handle_pose->orientation = quat_normalize(matrix_transform_quat(to_handle_parent_local, new_rot_world));
	}

	// Whichever path ran, keep each active interactor's focus tracking in sync
	// with the moved handle.
	for (int32_t i = 0; i < active_count; i++) {
		_interactor_t* act = active_actors[i];
		act->focus_pose_world = matrix_transform_pose(handle_parent_to_world, *ref_handle_pose);
		matrix to_local_update = pose_matrix_inv(act->focus_pose_world);
		vec3   update_at;
		if (bounds_capsule_intersect(handle_bounds, matrix_transform_pt(to_local_update, act->capsule_start_world), matrix_transform_pt(to_local_update, act->capsule_end_world), act->capsule_radius, &update_at))
			act->focus_intersection_local = update_at - act->focus_bounds_local.center;
	}
	hierarchy_pop();
	return result;
}

///////////////////////////////////////////

interactor_t interactor_create(interactor_type_ shape_type, interactor_event_ events, interactor_activation_ activation_type, interactor_source_ source, float capsule_radius, int32_t secondary_motion_dimensions) {
	local.interactors_live += 1;

	_interactor_t result = {};
	result.shape_type      = shape_type;
	result.events          = events;
	result.activation_type = activation_type;
	result.source          = source;
	result.capsule_radius  = capsule_radius;
	result.secondary_motion_dimensions = secondary_motion_dimensions;
	result.min_distance    = -1000000;

	for (int32_t i = 0; i < local.interactors.count; i++) {
		if (gen_is_dead(local.interactors[i].generation)) {
			result.generation = gen_next_gen(local.interactors[i].generation);
			local.interactors[i] = result;
			return gen_id_make(i, result.generation);
		}
	}
	result.generation = 1;
	int32_t idx = local.interactors.add(result);
	return gen_id_make(idx, result.generation);
}

///////////////////////////////////////////

void interactor_destroy(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	if (actor) {
		actor->generation = -actor->generation;
		local.interactors_live -= 1;
	}
}

///////////////////////////////////////////

int32_t interactor_count() {
	return local.interactors_live;
}

///////////////////////////////////////////

interactor_t interactor_get(int32_t index) {
	int32_t curr = 0;
	for (int32_t i=0; i<local.interactors.count; i+=1) {
		int32_t gen = local.interactors[i].generation;
		if (gen_is_alive(gen)) {
			if (curr == index) return gen_id_make(i, gen);
			curr++;
		}
	}
	return 0;
}

///////////////////////////////////////////

_interactor_t* _interactor_get(interactor_t interactor) {
	int32_t idx = gen_id_index(interactor);
	if (idx >= local.interactors.count) return nullptr;

	_interactor_t* actor = &local.interactors[idx];
	return gen_id_valid_match(interactor, actor->generation)
		? actor
		: nullptr;
}

///////////////////////////////////////////

void interactor_update(interactor_t interactor, vec3 capsule_start, vec3 capsule_end, pose_t motion, vec3 motion_anchor, vec3 secondary_motion, button_state_ active, button_state_ tracked) {
	_interactor_t* actor = _interactor_get(interactor);
	if (actor == nullptr) return;

	actor->tracked     = tracked;
	actor->pinch_state = active;

	if (tracked & button_state_active) {
		actor->capsule_start_world = capsule_start;
		actor->capsule_end_world   = capsule_end;
		actor->motion              = motion;
		actor->motion_anchor       = motion_anchor;
		actor->secondary_motion    = secondary_motion;
		actor->interaction_secondary_motion_total += secondary_motion;
	}

	// Don't let the hand trigger things while popping in and out of
	// tracking
	if (actor->tracked & button_state_just_active) {
		actor->motion_prev = actor->motion;
	}
}

///////////////////////////////////////////

void interactor_set_min_distance(interactor_t interactor, float min_distance) {
	_interactor_t* actor = _interactor_get(interactor);
	if (actor) actor->min_distance = min_distance;
}

///////////////////////////////////////////

float interactor_get_min_distance(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->min_distance : 0;
}

///////////////////////////////////////////

vec3 interactor_get_capsule_start(const interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->capsule_start_world : vec3{};
}

///////////////////////////////////////////

vec3 interactor_get_capsule_end(const interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->capsule_end_world : vec3{};
}

///////////////////////////////////////////

void interactor_set_radius(interactor_t interactor, float radius) {
	_interactor_t* actor = _interactor_get(interactor);
	if (actor) actor->capsule_radius = radius;
}

///////////////////////////////////////////

float interactor_get_radius(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->capsule_radius : 0;
}

///////////////////////////////////////////

button_state_ interactor_get_tracked(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->tracked : button_state_inactive;
}

///////////////////////////////////////////

id_hash_t interactor_get_focused(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->focused_prev : 0;
}

///////////////////////////////////////////

id_hash_t interactor_get_active(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->active_prev : 0;
}

///////////////////////////////////////////

bool32_t interactor_get_focus_bounds(interactor_t interactor, pose_t* out_pose_world, bounds_t* out_bounds_local, vec3* out_at_local) {
	_interactor_t* actor = _interactor_get(interactor);
	if (actor == nullptr || actor->focused_prev == 0) {
		if (out_pose_world  ) *out_pose_world   = pose_identity;
		if (out_bounds_local) *out_bounds_local = {};
		if (out_bounds_local) *out_at_local     = {};
		return false;
	}
	if (out_pose_world  ) *out_pose_world   = actor->focus_pose_world;
	if (out_bounds_local) *out_bounds_local = actor->focus_bounds_local;
	if (out_at_local    ) *out_at_local     = actor->focus_intersection_local;
	return true;
}

///////////////////////////////////////////

pose_t interactor_get_motion(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->motion : pose_identity;
}

///////////////////////////////////////////

interactor_type_ interactor_get_type(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->shape_type : interactor_type_point;
}

///////////////////////////////////////////

interactor_event_ interactor_get_events(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->events : (interactor_event_)0;
}

///////////////////////////////////////////

interactor_activation_ interactor_get_activation(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->activation_type : interactor_activation_state;
}

///////////////////////////////////////////

interactor_source_ interactor_get_source(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->source : interactor_source_unique;
}

///////////////////////////////////////////

bool32_t interactor_is_interacting(interactor_source_ source) {
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation) || (actor->source & source) == 0) continue;
		// "Interacting" means the source has an element either actively pressed
		// or focused (hovering / about to interact).
		if (actor->active_prev != 0 || actor->focused_prev != 0)
			return true;
	}
	return false;
}

///////////////////////////////////////////

int32_t interactor_get_secondary_dims(interactor_t interactor) {
	_interactor_t* actor = _interactor_get(interactor);
	return actor ? actor->secondary_motion_dimensions : 0;
}

///////////////////////////////////////////

bool32_t interactor_check_box(const _interactor_t* actor, bounds_t box, vec3* out_at, float* out_distance) {
	*out_distance = FLT_MAX;
	*out_at       = vec3_zero;

	if (actor == nullptr || !(actor->tracked & button_state_active))
		return false;

	if (local.show_volumes)
		render_add_mesh(local.show_volume_mesh, local.show_volume_mat, matrix_trs(box.center, quat_identity, box.dimensions), {1,1,1,1}, skui_render_layer);

	vec3     start_local = hierarchy_to_local_point(actor->capsule_start_world);
	vec3     end_local   = hierarchy_to_local_point(actor->capsule_end_world  );
	bool32_t result      = bounds_capsule_intersect(box, start_local, end_local, actor->capsule_radius, out_at);
	if (result) {
		*out_distance = bounds_sdf(box, *out_at);

		// Line interactors need to choose the closest element they point at,
		// since they're long lines that can intersect with a lot of different
		// elements.
		if (actor->shape_type == interactor_type_line)
			*out_distance += vec3_distance(*out_at, start_local);
	}

	// Point interactors should always be intersecting from their position,
	// even if they're just passing through. Some elements rely on this
	// position for animation and activation.
	if (actor->shape_type == interactor_type_point) {
		*out_at = hierarchy_to_local_point(actor->motion.position);
	}
	return result;
}

///////////////////////////////////////////

button_state_ interactor_set_focus(_interactor_t* interactor, id_hash_t for_el_id, bool32_t physical_focused, bool32_t soft_focused, int32_t priority, float distance, pose_t element_pose_local, bounds_t element_bounds_local, vec3 element_intersection_local) {
	if (interactor == nullptr) return button_state_inactive;
	bool was_focused = interactor->focused_prev == for_el_id;
	bool is_focused  = false;

	bool focused = physical_focused || soft_focused;
	if (focused && (distance <= interactor->focus_distance || (distance <= interactor->capsule_radius && priority >= interactor->focus_priority))) {
		if (distance >= interactor->min_distance || interactor->active_prev == for_el_id) {
			is_focused = focused;
			interactor->focused = for_el_id;
		} else {
			is_focused = false;
			interactor->focused = 0;
		}
		interactor->focus_priority     = priority;
		interactor->focus_distance     = distance;
		interactor->focus_bounds_local = element_bounds_local;
		interactor->focus_pose_world   = hierarchy_to_world_pose( element_pose_local );
		if (physical_focused)
			interactor->focus_intersection_local = element_intersection_local - element_bounds_local.center;
	}

	button_state_ result = button_state_inactive;
	if ( is_focused                ) result  = button_state_active;
	if ( is_focused && !was_focused) result |= button_state_just_active;
	if (!is_focused &&  was_focused) result |= button_state_just_inactive;
	return result;
}

///////////////////////////////////////////

button_state_ interactor_set_active(_interactor_t* interactor, id_hash_t for_el_id, bool32_t active) {
	if (interactor == nullptr) return button_state_inactive;

	bool was_active = interactor->active_prev == for_el_id;
	bool is_active  = false;

	// Focus settles at the end of the frame, a claim made this frame can still
	// lose to something closer. A finger already inside the element is a sure
	// thing though, and a fast poke can pass all the way through in one frame.
	bool focus_ok = was_active || interactor->focused_prev == for_el_id ||
		(interactor->focused == for_el_id && interactor->activation_type == interactor_activation_position);
	if (active && focus_ok) {
		is_active = active;
		interactor->active = for_el_id;

		// Mark an interaction for the keyboard focus system.
		if (!local.preserve_keyboard_stack.last()) {
			local.keyboard_focus_lost_write = for_el_id;
		}
	}

	button_state_ result = button_state_inactive;
	if ( is_active               ) result  = button_state_active;
	if ( is_active && !was_active) result |= button_state_just_active;
	if (!is_active &&  was_active) result |= button_state_just_inactive;
	return result;
}

///////////////////////////////////////////

bool32_t ui_id_focused(id_hash_t id) {
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation)) continue;

		if (actor->focused_prev == id) return true;
	}
	return false;
}

///////////////////////////////////////////

button_state_ ui_id_focus_state(id_hash_t id) {
	bool was_focused = false;
	bool is_focused  = false;

	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation)) continue;

		if (actor->focused_prev      == id) is_focused  = true;
		if (actor->focused_prev_prev == id) was_focused = true;
	}
	return button_make_state(was_focused, is_focused);
}

///////////////////////////////////////////

bool32_t ui_id_active(id_hash_t id) {
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_alive(actor->generation) && actor->active_prev == id)
			return true;
	}
	return false;
}

///////////////////////////////////////////

button_state_ ui_id_active_state(id_hash_t id) {
	bool was_active = false;
	bool is_active  = false;

	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation)) continue;

		if (actor->active_prev      == id) is_active  = true;
		if (actor->active_prev_prev == id) was_active = true;
	}
	return button_make_state(was_active, is_active);
}

///////////////////////////////////////////

interactor_t ui_id_active_interactor(id_hash_t id) {
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation)) continue;

		if (actor->active_prev == id) return gen_id_make(i, actor->generation);
	}
	return GEN_EMPTY_ID;
}

///////////////////////////////////////////

id_hash_t ui_id_last_element() {
	return local.last_element;
}

///////////////////////////////////////////

void ui_show_volumes(bool32_t show) {
	local.show_volumes = show;
}

///////////////////////////////////////////

bool32_t interactor_is_preoccupied(const _interactor_t* interactor, id_hash_t for_el_id, interactor_event_ event_mask, bool32_t include_focused) {
	if (interactor == nullptr || gen_is_dead(interactor->generation) || interactor->tracked == button_state_inactive) return true;

	// Check if this actor can interact, or if it's already busy with something
	// else.
	if ((interactor->events & event_mask) == 0 ||
		(include_focused && interactor->focused_prev != 0 && interactor->focused_prev != for_el_id) ||
		(interactor->active_prev != 0 && interactor->active_prev != for_el_id) ||
		(interactor->active      != 0 && interactor->active      != for_el_id))
		return true;

	// Check if another interactor sharing this source is already busy. A
	// 'unique' source (0) shares with nothing, so it skips this entirely.
	if (interactor->source != interactor_source_unique) {
		for (int32_t i = 0; i < local.interactors.count; i++) {
			const _interactor_t* curr = &local.interactors[i];

			if ((curr                       != interactor)          &&
				(gen_is_alive(curr->generation))                    &&
				((curr->source & interactor->source) != 0)          &&
				(curr->active_prev     != 0 || curr->active != 0))
				return true;
		}
	}
	return false;
}

///////////////////////////////////////////

button_state_ ui_last_element_active() {
	bool was_active = false;
	bool is_active  = false;
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation)) continue;

		was_active = was_active || (actor->active_prev == local.last_element && local.last_element != 0);
		is_active  = is_active  || (actor->active      == local.last_element && local.last_element != 0);
	}
	return button_make_state(was_active, is_active);
}

///////////////////////////////////////////

button_state_ ui_last_element_focused() {
	bool was_focused = false;
	bool is_focused  = false;
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation)) continue;

		// Because focus can change at any point during the frame, we'll check
		// against the last two frame's focus ids, which are set in stone after the
		// frame ends.
		was_focused = was_focused || (actor->focused_prev_prev == local.last_element && local.last_element != 0);
		is_focused  = is_focused  || (actor->focused_prev      == local.last_element && local.last_element != 0);
	}
	return button_make_state(was_focused, is_focused);
}

///////////////////////////////////////////

button_state_ ui_last_element_source_active(interactor_source_ source) {
	bool was_active = false;
	bool is_active  = false;
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation) || (actor->source & source) == 0) continue;

		was_active = was_active || (actor->active_prev == local.last_element && local.last_element != 0);
		is_active  = is_active  || (actor->active      == local.last_element && local.last_element != 0);
	}
	return button_make_state(was_active, is_active);
}

///////////////////////////////////////////

button_state_ ui_last_element_source_focused(interactor_source_ source) {
	bool was_focused = false;
	bool is_focused  = false;
	for (int32_t i = 0; i < local.interactors.count; i++) {
		const _interactor_t* actor = &local.interactors[i];
		if (gen_is_dead(actor->generation) || (actor->source & source) == 0) continue;

		// Focus can change at any point during the frame, so we check against
		// the last two frames' focus ids, which are set in stone once the
		// frame ends.
		was_focused = was_focused || (actor->focused_prev_prev == local.last_element && local.last_element != 0);
		is_focused  = is_focused  || (actor->focused_prev      == local.last_element && local.last_element != 0);
	}
	return button_make_state(was_focused, is_focused);
}

///////////////////////////////////////////

id_hash_t hash_fnv64_string_16(const char16_t* string, id_hash_t start_hash = default_hash_root) {
	id_hash_t hash = start_hash;
	while (*string != '\0') {
		hash = (hash ^ ((*string & 0xFF00) >> 2)) * 1099511628211;
		hash = (hash ^ ( *string & 0x00FF      )) * 1099511628211;
		string++;
	}
	return hash;
}

///////////////////////////////////////////

id_hash_t ui_stack_hash(const char *string) {
	return local.id_stack.count > 0
		? hash_string_with(string, local.id_stack.last())
		: hash_string     (string);
}

///////////////////////////////////////////

id_hash_t ui_stack_hash_16(const char16_t *string) {
	return local.id_stack.count > 0
		? hash_fnv64_string_16(string, local.id_stack.last())
		: hash_fnv64_string_16(string);
}

///////////////////////////////////////////

id_hash_t ui_stack_hashi(int32_t id) {
	return local.id_stack.count > 0
		? hash_int_with(id, local.id_stack.last())
		: hash_int     (id);
}

///////////////////////////////////////////

id_hash_t ui_push_id(const char *id) {
	id_hash_t result = ui_stack_hash(id);
	local.id_stack.add({ result });
	return result;
}

///////////////////////////////////////////

id_hash_t ui_push_id_16(const char16_t *id) {
	id_hash_t result = ui_stack_hash_16(id);
	local.id_stack.add({ result });
	return result;
}

///////////////////////////////////////////

id_hash_t ui_push_idi(int32_t id) {
	id_hash_t result = ui_stack_hashi(id);
	local.id_stack.add({ result });
	return result;
}

///////////////////////////////////////////

void interaction_frame_end() {
	ui_stack_settle(&local.id_stack,                1, "UI ids");
	ui_stack_settle(&local.enabled_stack,           1, "UI enabled states");
	ui_stack_settle(&local.preserve_keyboard_stack, 1, "UI preserve keyboards");
}

///////////////////////////////////////////

void ui_pop_id() {
	if (local.id_stack.count <= 1) {
		log_errf("Tried to pop too many %s! Do you have a push/pop mismatch?", "ui ids");
		return;
	}
	local.id_stack.pop();
}

///////////////////////////////////////////

void ui_push_enabled(bool32_t enabled, hierarchy_parent_ parent_behavior) {
	local.enabled_stack.add(parent_behavior == hierarchy_parent_ignore
		? enabled
		: ((bool)enabled == true) && ((bool)ui_is_enabled() == true));
}

///////////////////////////////////////////

void ui_pop_enabled() {
	if (local.enabled_stack.count <= 1) {
		log_errf("Tried to pop too many %s! Do you have a push/pop mismatch?", "'enabled'");
		return;
	}
	local.enabled_stack.pop();
}

///////////////////////////////////////////

bool32_t ui_is_enabled() {
	return local.enabled_stack.count == 0
		? true
		: local.enabled_stack.last();
}

///////////////////////////////////////////

void ui_push_preserve_keyboard(bool32_t preserve_keyboard){
	local.preserve_keyboard_stack.add(preserve_keyboard);
}

///////////////////////////////////////////

void ui_pop_preserve_keyboard(){
	if (local.preserve_keyboard_stack.count <= 1) {
		log_errf("Tried to pop too many %s! Do you have a push/pop mismatch?", "preserve keyboards");
		return;
	}
	local.preserve_keyboard_stack.pop();
}

///////////////////////////////////////////

bool32_t ui_keyboard_focus_lost(id_hash_t focused_id) {
	return
		local.keyboard_focus_lost != 0 &&
		local.keyboard_focus_lost != focused_id;
}

}