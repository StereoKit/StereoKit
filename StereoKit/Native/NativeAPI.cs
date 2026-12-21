// This is a generated file based on stereokit.h! Please don't modify it
// directly :) Instead, modify the header file, and run the StereoKitAPIGen
// project.

using System;
using System.Runtime.InteropServices;

namespace StereoKit
{
	internal static unsafe partial class NativeAPI
	{
		const string            dll  = "StereoKitC";
		const CharSet           cSet = CharSet.Ansi;
		const CallingConvention call = CallingConvention.Cdecl;

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sk_init(SKSettings settings);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_set_window(IntPtr window);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_set_window_xam(IntPtr window);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_shutdown();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_shutdown_unsafe();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_quit(QuitReason quitReason);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sk_step([MarshalAs(UnmanagedType.FunctionPtr)] Action app_step);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_run([MarshalAs(UnmanagedType.FunctionPtr)] Action app_step, [MarshalAs(UnmanagedType.FunctionPtr)] Action app_shutdown);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sk_run_data([MarshalAs(UnmanagedType.FunctionPtr)] AppStep app_step, IntPtr step_data, [MarshalAs(UnmanagedType.FunctionPtr)] AppShutdown app_shutdown, IntPtr shutdown_data);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sk_is_stepping();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern DisplayMode  sk_active_display_mode();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SKSettings   sk_get_settings();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SystemInfo   sk_system_info();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sk_version_name();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        sk_version_id();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AppFocus     sk_app_focus();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern QuitReason   sk_get_quit_reason();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       window_get_main();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         window_get_fullscreen(IntPtr window);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         window_request_fullscreen(IntPtr window, [MarshalAs(UnmanagedType.Bool)] bool fullscreen);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         window_get_size(IntPtr window, int* out_width_px, int* out_height_px);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern DisplayType  device_display_get_type();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern DisplayBlend device_display_get_blend();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         device_display_set_blend(DisplayBlend blend);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         device_display_valid_blend(DisplayBlend blend);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        device_display_get_refresh_rate();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          device_display_get_width();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          device_display_get_height();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern FOVInfo      device_display_get_fov();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern FOVInfo      device_display_get_fov_overlap();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          device_display_view_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ViewInfo     device_display_get_view(int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Frustum      device_display_get_frustum();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Frustum      device_display_get_frustum_overlap();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern DeviceTracking device_get_tracking();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       device_get_name();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       device_get_runtime();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        device_get_runtime_version();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       device_get_gpu();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         device_has_eye_gaze();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         device_has_hand_tracking();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern PermissionState permission_state(PermissionType permission);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         permission_is_interactive(PermissionType permission);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         permission_request([In] PermissionType[] in_arr_permissions, int permission_count);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern double       time_total_raw();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        time_totalf_unscaled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern double       time_total_unscaled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        time_totalf();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern double       time_total();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        time_stepf_unscaled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern double       time_step_unscaled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        time_stepf();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern double       time_step();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         time_scale(double scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         time_set_time(double total_seconds, double frame_elapsed_seconds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        time_frame();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        time_perf_cpu_us();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        time_perf_gpu_us();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern PresentStats time_perf_present();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       hash_string([MarshalAs(UnmanagedType.LPUTF8Str)] string str_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       hash_string_with([MarshalAs(UnmanagedType.LPUTF8Str)] string str_utf8, IdHash root);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       hash_int(int value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       hash_int_with(int value, IdHash root);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         vec3_cross(Vec3 a, Vec3 b);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_difference(Quat a, Quat b);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_lookat(Vec3 from, Vec3 at);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_lookat_up(Vec3 from, Vec3 at, Vec3 up);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_from_angles(float pitch_x_deg, float yaw_y_deg, float roll_z_deg);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_slerp(Quat a, Quat b, float t);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_normalize(Quat a);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_inverse(Quat a);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         quat_mul(Quat a, Quat b);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         quat_mul_vec(Quat a, Vec3 b);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         quat_to_axis_angle(Quat a, Vec3* out_axis, float* out_rotation_deg);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       pose_matrix(Pose* pose, Vec3 scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       pose_matrix_inv(Pose pose, Vec3 scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         pose_matrix_out(Pose* pose, Matrix* out_result, Vec3 scale);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         matrix_inverse(Matrix* a, Matrix* out_matrix);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_invert(Matrix* a);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         matrix_mul(Matrix* a, Matrix* b, Matrix* out_matrix);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         matrix_transform_pt(Matrix transform, Vec3 point);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec4         matrix_transform_pt4(Matrix transform, Vec4 point);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         matrix_transform_dir(Matrix transform, Vec3 direction);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Ray          matrix_transform_ray(Matrix transform, Ray ray);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         matrix_transform_quat(Matrix transform, Quat rotation);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         matrix_transform_pose(Matrix transform, Pose pose);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_transpose(Matrix transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         matrix_to_angles(Matrix* transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_trs(Vec3 position, Quat orientation, Vec3 scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_t(Vec3 position);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_r(Quat orientation);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_s(Vec3 scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_ts(Vec3 position, Vec3 scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         matrix_trs_out(Matrix* out_result, Vec3 position, Quat orientation, Vec3 scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_perspective(float fov_degrees, float aspect_ratio, float near_clip, float far_clip);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       matrix_orthographic(float width, float height, float near_clip, float far_clip);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         matrix_decompose(Matrix* transform, Vec3* out_position, Vec3* out_scale, Quat* out_orientation);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         matrix_extract_translation(Matrix* transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         matrix_extract_scale(Matrix* transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         matrix_extract_rotation(Matrix* transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         matrix_extract_pose(Matrix* transform);

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ray_intersect_plane(Ray ray, Vec3 plane_pt, Vec3 plane_normal, float* out_t);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ray_from_mouse(Vec2 screen_pixel_pos, Ray* out_ray);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         ray_point_closest(Ray ray, Vec3 pt);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Plane        plane_from_points(Vec3 p1, Vec3 p2, Vec3 p3);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Plane        plane_from_ray(Ray ray);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         plane_ray_intersect(Plane plane, Ray ray, Vec3* out_pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         plane_line_intersect(Plane plane, Vec3 p1, Vec3 p2, Vec3* out_pt);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         plane_point_closest(Plane plane, Vec3 pt);

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sphere_ray_intersect(Sphere sphere, Ray ray, Vec3* out_pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sphere_point_contains(Sphere sphere, Vec3 pt);

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         bounds_ray_intersect(Bounds bounds, Ray ray, Vec3* out_pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         bounds_point_contains(Bounds bounds, Vec3 pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         bounds_line_contains(Bounds bounds, Vec3 pt1, Vec3 pt2);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         bounds_capsule_contains(Bounds bounds, Vec3 pt1, Vec3 pt2, float radius);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       bounds_grow_to_fit_pt(Bounds bounds, Vec3 pt);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       bounds_grow_to_fit_box(Bounds bounds, Bounds box, Matrix* opt_box_transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       bounds_transform(Bounds bounds, Matrix transform);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Frustum      frustum_from_view(ViewInfo view, float near_plane, float far_plane);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Frustum      frustum_from_matrix(Matrix* view_projection);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Frustum      frustum_transform(Frustum* frustum, Matrix* transform);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Frustum      frustum_transform_pose(Frustum* frustum, Pose* pose);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         frustum_point_contains(Frustum* frustum, Vec3 pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         frustum_bounds_contains(Frustum* frustum, Bounds bounds);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         frustum_bounds_matrix_contains(Frustum* frustum, Bounds bounds, Matrix* transform);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         frustum_sphere_contains(Frustum* frustum, Sphere sphere);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        color_hsv(float hue, float saturation, float value, float transparency);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         color_to_hsv(Color color);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        color_lab(float l, float a, float b, float transparency);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         color_to_lab(Color color);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        color_to_linear(Color srgb_gamma_correct);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        color_to_gamma(Color srgb_linear);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       gradient_create();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       gradient_create_keys([In] GradientKey[] in_arr_keys, int count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         gradient_add(IntPtr gradient, Color color_linear, float position);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         gradient_set(IntPtr gradient, int index, Color color_linear, float position);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         gradient_remove(IntPtr gradient, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          gradient_count(IntPtr gradient);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        gradient_get(IntPtr gradient, float at);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color32      gradient_get32(IntPtr gradient, float at);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         gradient_destroy(IntPtr gradient);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SphericalHarmonics sh_create([In] SHLight[] in_arr_lights, int light_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sh_brightness(SphericalHarmonics* ref_harmonics, float scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sh_add(SphericalHarmonics* ref_harmonics, Vec3 light_dir, Vec3 light_color);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        sh_lookup(SphericalHarmonics* harmonics, Vec3 normal);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         sh_dominant_dir_to(SphericalHarmonics* harmonics);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SHLight      sh_dominant_light(SphericalHarmonics* harmonics);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SHLight      sh_subtract_light(SphericalHarmonics* ref_harmonics, SHLight light);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_find([MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_create();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_copy(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_id(IntPtr mesh, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_get_id(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_addref(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_release(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AssetState   mesh_asset_state(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_on_load(IntPtr mesh, [MarshalAs(UnmanagedType.FunctionPtr)] AssetOnLoadCallback asset_on_load_callback, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_on_load_remove(IntPtr mesh, [MarshalAs(UnmanagedType.FunctionPtr)] AssetOnLoadCallback asset_on_load_callback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_draw(IntPtr mesh, IntPtr material, Matrix transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_keep_data(IntPtr mesh, [MarshalAs(UnmanagedType.Bool)] bool keep_data);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_get_keep_data(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_data(IntPtr mesh, [In] Vertex[] in_arr_vertices, int vertex_count, [In] uint[] in_arr_indices, int index_count, MeshData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_data_as(IntPtr mesh, [In] VertComponent[] in_arr_type, int component_count, IntPtr vertex_data, int vertex_count, VertFmt index_type, IntPtr index_data, int index_count, MeshData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_verts(IntPtr mesh, [In] Vertex[] in_arr_vertices, int vertex_count, [MarshalAs(UnmanagedType.Bool)] bool calculate_bounds);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_get_verts(IntPtr mesh, [Out] Vertex[] out_arr_vertices, int vertex_capacity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_verts_as(IntPtr mesh, [In] VertComponent[] in_arr_type, int component_count, IntPtr vertex_data, int vertex_count, [MarshalAs(UnmanagedType.Bool)] bool calculate_bounds);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_get_verts_as(IntPtr mesh, [In] VertComponent[] in_arr_type, int component_count, IntPtr out_vertex_data, int vertex_capacity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_get_verts_raw(IntPtr mesh, IntPtr* out_arr_type, int* out_component_count, IntPtr* out_vertex_data, int* out_vertex_count, Memory reference_mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          mesh_get_vert_type(IntPtr mesh, [Out] VertComponent[] out_arr_type, int component_capacity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern VertFmt      mesh_get_ind_type(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          mesh_get_vert_count(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_inds(IntPtr mesh, [In] uint[] in_arr_indices, int index_count);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_get_inds(IntPtr mesh, [Out] uint[] out_arr_indices, int index_capacity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_inds_as(IntPtr mesh, VertFmt index_type, IntPtr index_data, int index_count);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_get_inds_as(IntPtr mesh, VertFmt index_type, IntPtr out_index_data, int index_capacity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_get_inds_raw(IntPtr mesh, VertFmt* out_index_type, IntPtr* out_index_data, int* out_index_count, Memory reference_mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          mesh_get_ind_count(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_draw_inds(IntPtr mesh, int index_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_bounds(IntPtr mesh, Bounds* bounds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       mesh_get_bounds(IntPtr mesh);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_has_skin(IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_set_skin(IntPtr mesh, [In] ushort[] in_arr_bone_ids_4, int bone_id_4_count, [In] Vec4[] in_arr_bone_weights, int bone_weight_count, [In] Matrix[] in_arr_bone_resting_transforms, int bone_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mesh_update_skin(IntPtr mesh, [In] Matrix[] in_arr_bone_transforms, int bone_count);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_ray_intersect(IntPtr mesh, Ray model_space_ray, Cull cull_mode, Ray* out_pt, uint* opt_out_start_inds);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_ray_intersect_bvh(IntPtr mesh, Ray model_space_ray, Cull cull_mode, Ray* out_pt, uint* out_start_inds);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mesh_get_triangle(IntPtr mesh, uint triangle_index, Vertex* out_a, Vertex* out_b, Vertex* out_c);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_plane(Vec2 dimensions, Vec3 plane_normal, Vec3 plane_top_direction, int subdivisions, [MarshalAs(UnmanagedType.Bool)] bool double_sided);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_circle(float diameter, Vec3 plane_normal, Vec3 plane_top_direction, int spokes, [MarshalAs(UnmanagedType.Bool)] bool double_sided);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_cube(Vec3 dimensions, int subdivisions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_sphere(float diameter, int subdivisions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_rounded_cube(Vec3 dimensions, float edge_radius, int subdivisions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_cylinder(float diameter, float depth, Vec3 direction, int subdivisions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_gen_cone(float diameter, float depth, Vec3 direction, int subdivisions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_create_file([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mesh_create_mem([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, IntPtr data, UIntPtr data_size, int priority);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          vert_type_stride([In] VertComponent[] in_arr_type, int component_count);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create(TexType type, TexFormat format);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_rendertarget(int width, int height, int msaa, TexFormat color_format, TexFormat depth_format);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_color32([In] Color32[] in_arr_data, int width, int height, TexData flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_color128([In] Color[] in_arr_data, int width, int height, TexData flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_mem(IntPtr data, UIntPtr data_size, TexData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_file([MarshalAs(UnmanagedType.LPUTF8Str)] string file_utf8, TexData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_file_arr([In] string[] in_arr_files, int file_count, TexData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_cubemap_file([MarshalAs(UnmanagedType.LPUTF8Str)] string cubemap_file_utf8, TexData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_cubemap_files([In] string[] in_arr_cube_face_file_xxyyzz, TexData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_copy(IntPtr texture, TexType type, TexFormat format, TexData flags, IntPtr into);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         tex_gen_mips(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_id(IntPtr texture, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_get_id(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_fallback(IntPtr texture, IntPtr fallback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_surface(IntPtr texture, IntPtr native_surface, TexType type, long native_fmt, int width, int height, int surface_count, int multisample);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_get_surface(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_create_from_hardware_buffer(IntPtr hardware_buffer, [MarshalAs(UnmanagedType.Bool)] bool owns_buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_get_hardware_buffer(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_addref(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_release(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AssetState   tex_asset_state(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_on_load(IntPtr texture, [MarshalAs(UnmanagedType.FunctionPtr)] AssetOnLoadCallback asset_on_load_callback, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_on_load_remove(IntPtr texture, [MarshalAs(UnmanagedType.FunctionPtr)] AssetOnLoadCallback asset_on_load_callback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_colors(IntPtr texture, int width, int height, IntPtr data, TexData flags, TexFormat data_format, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_color_arr(IntPtr texture, int width, int height, IntPtr* array_data, int array_count, int multisample, TexData flags, TexFormat data_format, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_color_arr_mips(IntPtr texture, int width, int height, IntPtr* array_data, int array_count, int mip_count, int multisample, TexData flags, TexFormat data_format, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_size(IntPtr texture, int width, int height, int depth, int array_count, int multisample);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_colors_3d(IntPtr texture, int width, int height, int depth, IntPtr data, TexData flags, TexFormat data_format, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_mem(IntPtr texture, IntPtr data, UIntPtr data_size, TexData flags, int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_add_zbuffer(IntPtr texture, TexFormat format);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_zbuffer(IntPtr texture, IntPtr depth_texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_get_zbuffer(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_get_data(IntPtr texture, IntPtr out_data, UIntPtr data_size, int mip_level);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_gen_color(Color color, int width, int height, TexType type, TexFormat format);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_gen_particle(int width, int height, float roundness, IntPtr gradient_linear);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_gen_cubemap(IntPtr gradient, Vec3 gradient_dir, int resolution);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_gen_cubemap_sh(SphericalHarmonics* lookup, int face_size, float light_spot_size_pct, float light_spot_intensity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       tex_gen_cubemap_reflection(IntPtr source_cubemap, IntPtr into, int max_resolution, TexData flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexFormat    tex_get_format(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexFormat    tex_get_input_format(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          tex_get_width(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          tex_get_height(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          tex_get_depth(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          tex_get_array_count(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexType      tex_get_type(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_sample(IntPtr texture, TexSample sample);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexSample    tex_get_sample(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_sample_comp(IntPtr texture, TexSampleComp compare);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexSampleComp tex_get_sample_comp(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_address(IntPtr texture, TexAddress address_mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexAddress   tex_get_address(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_anisotropy(IntPtr texture, int anisotropy_level);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          tex_get_anisotropy(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          tex_get_mips(IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_loading_fallback(IntPtr loading_texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_error_fallback(IntPtr error_texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_compression_default(TexData compression);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TexData      tex_get_compression_default();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern UIntPtr      tex_format_size(TexFormat format, int width, int height);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SphericalHarmonics tex_get_cubemap_lighting(IntPtr cubemap_texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         tex_set_cubemap_lighting(IntPtr cubemap_texture, SphericalHarmonics* lighting_info);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       font_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       font_create([MarshalAs(UnmanagedType.LPUTF8Str)] string file_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       font_create_files([In] string[] in_arr_files, int file_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         font_set_id(IntPtr font, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       font_get_id(IntPtr font);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         font_addref(IntPtr font);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         font_release(IntPtr font);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       font_get_tex(IntPtr font);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       font_create_family([MarshalAs(UnmanagedType.LPUTF8Str)] string font_family);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       shader_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       shader_create_file([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       shader_create_mem(IntPtr data, UIntPtr data_size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         shader_set_id(IntPtr shader, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       shader_get_id(IntPtr shader);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       shader_get_name(IntPtr shader);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         shader_addref(IntPtr shader);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         shader_release(IntPtr shader);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_create(IntPtr shader);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_copy(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_copy_id([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_id(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_get_id(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_addref(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_release(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_transparency(IntPtr material, Transparency mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_cull(IntPtr material, Cull mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_wireframe(IntPtr material, [MarshalAs(UnmanagedType.Bool)] bool wireframe);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_depth_test(IntPtr material, DepthTest depth_test_mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_depth_write(IntPtr material, [MarshalAs(UnmanagedType.Bool)] bool write_enabled);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_depth_clamp(IntPtr material, [MarshalAs(UnmanagedType.Bool)] bool clamp_enabled);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_queue_offset(IntPtr material, int offset);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_chain(IntPtr material, IntPtr chain_material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_variant(IntPtr material, int variant_idx, IntPtr variant_material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Transparency material_get_transparency(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Cull         material_get_cull(IntPtr material);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_get_wireframe(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern DepthTest    material_get_depth_test(IntPtr material);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_get_depth_write(IntPtr material);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_get_depth_clamp(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          material_get_queue_offset(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_get_chain(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_get_variant(IntPtr material, int variant_idx);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_float(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, float value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_vector2(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Vec2 value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_vector3(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Vec3 value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_color(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_vector4(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Vec4 value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_int(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, int value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_int2(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, int value1, int value2);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_int3(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, int value1, int value2, int value3);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_int4(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, int value1, int value2, int value3, int value4);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_bool(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, [MarshalAs(UnmanagedType.Bool)] bool value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_uint(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, uint value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_uint2(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, uint value1, uint value2);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_uint3(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, uint value1, uint value2, uint value3);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_uint4(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, uint value1, uint value2, uint value3, uint value4);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_matrix(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Matrix value);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_set_texture(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr value);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_set_texture_id(IntPtr material, IdHash id, IntPtr value);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_set_storage(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr buffer);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_set_constant(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        material_get_float(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         material_get_vector2(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         material_get_vector3(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        material_get_color(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec4         material_get_vector4(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          material_get_int(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_get_bool(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern uint         material_get_uint(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       material_get_matrix(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_get_texture(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_has_param(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, MaterialParam type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_param(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, MaterialParam type, IntPtr value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_param_id(IntPtr material, IdHash id, MaterialParam type, IntPtr value);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_get_param(IntPtr material, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, MaterialParam type, IntPtr out_value);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         material_get_param_id(IntPtr material, IdHash id, MaterialParam type, IntPtr out_value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_get_param_info(IntPtr material, int index, IntPtr* out_name, MaterialParam* out_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          material_get_param_count(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_set_shader(IntPtr material, IntPtr shader);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_get_shader(IntPtr material);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       material_buffer_create(int size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_buffer_addref(IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_buffer_release(IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         material_buffer_set_data(IntPtr buffer, IntPtr buffer_data);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       compute_buffer_create(ComputeBufferType type, int element_count, int element_size, IntPtr opt_initial_data);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_buffer_set_id(IntPtr buffer, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       compute_buffer_get_id(IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_buffer_set_data(IntPtr buffer, IntPtr data, int element_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_buffer_get_data(IntPtr buffer, IntPtr out_data, int element_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          compute_buffer_get_count(IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          compute_buffer_get_stride(IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_buffer_addref(IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_buffer_release(IntPtr buffer);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       compute_create(IntPtr shader);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       compute_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_id(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       compute_get_id(IntPtr compute);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       compute_get_shader(IntPtr compute);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_float(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, float value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_int(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, int value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_uint(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, uint value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_vector2(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Vec2 value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_vector3(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Vec3 value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_vector4(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Vec4 value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_color(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_bool(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, [MarshalAs(UnmanagedType.Bool)] bool value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_set_matrix(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Matrix value);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        compute_get_float(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          compute_get_int(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern uint         compute_get_uint(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         compute_get_vector2(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         compute_get_vector3(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec4         compute_get_vector4(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         compute_get_bool(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        compute_get_color(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       compute_get_matrix(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         compute_set_texture(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr texture);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         compute_set_storage(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr buffer);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         compute_set_constant(IntPtr compute, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_dispatch(IntPtr compute, uint group_count_x, uint group_count_y, uint group_count_z);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_dispatch_now(IntPtr compute, uint group_count_x, uint group_count_y, uint group_count_z);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          compute_get_param_count(IntPtr compute);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_get_param_info(IntPtr compute, int index, IntPtr* out_name, MaterialParam* out_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_addref(IntPtr compute);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         compute_release(IntPtr compute);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TextStyle    text_make_style(IntPtr font, float layout_height, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TextStyle    text_make_style_shader(IntPtr font, float layout_height, IntPtr shader, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TextStyle    text_make_style_mat(IntPtr font, float layout_height, IntPtr material, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         text_add_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8, Matrix* transform, TextStyle style, Pivot position, Align align, float off_x, float off_y, float off_z, Color vertex_tint_linear);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern void         text_add_at_16([MarshalAs(UnmanagedType.LPWStr)] string text_utf16, Matrix* transform, TextStyle style, Pivot position, Align align, float off_x, float off_y, float off_z, Color vertex_tint_linear);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_add_in([MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8, Matrix* transform, Vec2 size, TextFit fit, TextStyle style, Pivot position, Align align, float off_x, float off_y, float off_z, Color vertex_tint_linear);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern float        text_add_in_16([MarshalAs(UnmanagedType.LPWStr)] string text_utf16, Matrix* transform, Vec2 size, TextFit fit, TextStyle style, Pivot position, Align align, float off_x, float off_y, float off_z, Color vertex_tint_linear);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         text_size_layout([MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8, TextStyle style);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern Vec2         text_size_layout_16([MarshalAs(UnmanagedType.LPWStr)] string text_utf16, TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         text_size_layout_constrained([MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8, TextStyle style, float max_width);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern Vec2         text_size_layout_constrained_16([MarshalAs(UnmanagedType.LPWStr)] string text_utf16, TextStyle style, float max_width);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         text_size_render(Vec2 layout_size, TextStyle style, float* out_y_offset);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         text_char_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8, TextStyle style, int char_index, Vec2* opt_size, TextFit fit, Pivot position, Align align);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern Vec2         text_char_at_16([MarshalAs(UnmanagedType.LPWStr)] string text_utf16, TextStyle style, int char_index, Vec2* opt_size, TextFit fit, Pivot position, Align align);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_line_height_pct(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         text_style_set_line_height_pct(TextStyle style, float height_percentage);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_layout_height(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         text_style_set_layout_height(TextStyle style, float height_meters);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_total_height(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         text_style_set_total_height(TextStyle style, float height_meters);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       text_style_get_material(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern RenderLayer  text_style_get_render_layer(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         text_style_set_render_layer(TextStyle style, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_ascender(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_descender(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_cap_height(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        text_style_get_baseline(TextStyle style);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_copy(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_create();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_create_mesh(IntPtr mesh, IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_create_mem([MarshalAs(UnmanagedType.LPUTF8Str)] string unique_id_utf8, IntPtr data, UIntPtr data_size, IntPtr shader, int priority, TexData tex_flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_create_file([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, IntPtr shader, int priority, TexData tex_flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_set_id(IntPtr model, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_get_id(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_addref(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_release(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AssetState   model_asset_state(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_on_load(IntPtr model, [MarshalAs(UnmanagedType.FunctionPtr)] AssetOnLoadCallback asset_on_load_callback, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_on_load_remove(IntPtr model, [MarshalAs(UnmanagedType.FunctionPtr)] AssetOnLoadCallback asset_on_load_callback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_draw(IntPtr model, Matrix transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_draw_mat(IntPtr model, IntPtr material_override, Matrix transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_recalculate_bounds(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_recalculate_bounds_exact(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_set_bounds(IntPtr model, Bounds* bounds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       model_get_bounds(IntPtr model);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_ray_intersect(IntPtr model, Ray model_space_ray, Cull cull_mode, Ray* out_pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_ray_intersect_bvh(IntPtr model, Ray model_space_ray, Cull cull_mode, Ray* out_pt);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_ray_intersect_bvh_detailed(IntPtr model, Ray model_space_ray, Cull cull_mode, Ray* out_pt, IntPtr* opt_out_mesh, Matrix* opt_out_matrix, uint* opt_out_start_inds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_step_anim(IntPtr model);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_play_anim(IntPtr model, [MarshalAs(UnmanagedType.LPUTF8Str)] string animation_name, AnimMode mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_play_anim_idx(IntPtr model, int index, AnimMode mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_set_anim_time(IntPtr model, float time);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_set_anim_completion(IntPtr model, float percent);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_anim_find(IntPtr model, [MarshalAs(UnmanagedType.LPUTF8Str)] string animation_name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_anim_count(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_anim_active(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AnimMode     model_anim_active_mode(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        model_anim_active_time(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        model_anim_active_completion(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_anim_get_name(IntPtr model, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        model_anim_get_duration(IntPtr model, int index);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_add(IntPtr model, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Matrix model_transform, IntPtr mesh, IntPtr material, [MarshalAs(UnmanagedType.Bool)] bool solid);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_add_child(IntPtr model, int parent, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, Matrix local_transform, IntPtr mesh, IntPtr material, [MarshalAs(UnmanagedType.Bool)] bool solid);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_find(IntPtr model, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_sibling(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_parent(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_child(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_count(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_index(IntPtr model, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_visual_count(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_visual_index(IntPtr model, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_iterate(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_get_root(IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_node_get_name(IntPtr model, int node);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_node_get_solid(IntPtr model, int node);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_node_get_visible(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_node_get_material(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_node_get_mesh(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       model_node_get_transform_model(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       model_node_get_transform_local(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_name(IntPtr model, int node, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_solid(IntPtr model, int node, [MarshalAs(UnmanagedType.Bool)] bool solid);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_visible(IntPtr model, int node, [MarshalAs(UnmanagedType.Bool)] bool visible);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_material(IntPtr model, int node, IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_mesh(IntPtr model, int node, IntPtr mesh);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_transform_model(IntPtr model, int node, Matrix transform_model_space);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_set_transform_local(IntPtr model, int node, Matrix transform_local_space);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       model_node_info_get(IntPtr model, int node, [MarshalAs(UnmanagedType.LPUTF8Str)] string info_key_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_info_set(IntPtr model, int node, [MarshalAs(UnmanagedType.LPUTF8Str)] string info_key_utf8, [MarshalAs(UnmanagedType.LPUTF8Str)] string info_value_utf8);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_node_info_remove(IntPtr model, int node, [MarshalAs(UnmanagedType.LPUTF8Str)] string info_key_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         model_node_info_clear(IntPtr model, int node);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          model_node_info_count(IntPtr model, int node);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         model_node_info_iterate(IntPtr model, int node, int* ref_iterator, IntPtr* out_key_utf8, IntPtr* out_value_utf8);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sprite_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sprite_create(IntPtr sprite, SpriteType type, [MarshalAs(UnmanagedType.LPUTF8Str)] string atlas_id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sprite_create_file([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, SpriteType type, [MarshalAs(UnmanagedType.LPUTF8Str)] string atlas_id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sprite_set_id(IntPtr sprite, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sprite_get_id(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sprite_addref(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sprite_release(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sprite_get_aspect(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          sprite_get_width(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          sprite_get_height(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         sprite_get_dimensions_normalized(IntPtr sprite);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sprite_draw(IntPtr sprite, Matrix transform, Pivot pivot_position, Color32 color, RenderLayer layer);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         line_add(Vec3 start, Vec3 end, Color32 color_start, Color32 color_end, float thickness);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         line_addv(LinePoint start, LinePoint end);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         line_add_axis(Pose pose, float size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         line_add_list(Vec3* points, int count, Color32 color, float thickness);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         line_add_listv([In] LinePoint[] in_arr_points, int count);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern FutureState  future_check(Future future);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern FutureState  future_wait(Future future);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_clip(float near_plane, float far_plane);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_get_clip(float* out_near_plane, float* out_far_plane);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_fov(float vertical_field_of_view_degrees);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        render_get_fov();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_ortho_clip(float near_plane, float far_plane);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_ortho_size(float viewport_height_meters);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        render_get_ortho_size();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_projection(Projection proj);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Projection   render_get_projection();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Matrix       render_get_cam_root();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_cam_root(Matrix* cam_root);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_skybox_tex(IntPtr skybox_texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_get_skybox_tex();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_skybox_visible([MarshalAs(UnmanagedType.Bool)] bool visible);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         render_get_skybox_visible();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_skybox_material(IntPtr skybox_material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_get_skybox_material();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_filter(RenderLayer layer_filter);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern RenderLayer  render_get_filter();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_scaling(float display_tex_scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        render_get_scaling();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_viewport_scaling(float viewport_rect_scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        render_get_viewport_scaling();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_multisample(int display_tex_multisample);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          render_get_multisample();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_override_capture_filter([MarshalAs(UnmanagedType.Bool)] bool use_override_filter, RenderLayer layer_filter);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern GPUMemory    render_get_gpu_memory();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Future       render_gpu_future();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern RenderLayer  render_get_capture_filter();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         render_has_capture_filter();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_clear_color(Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        render_get_clear_color();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_global_tex([MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_get_global_tex([MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_global_buffer([MarshalAs(UnmanagedType.LPUTF8Str)] string name, IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_global_texture(int register_slot, IntPtr texture);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_get_global_texture(int register_slot);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_global_buffer(int register_slot, IntPtr buffer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_add_mesh(IntPtr mesh, IntPtr material, Matrix* transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_add_model(IntPtr model, Matrix* transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_add_model_mat(IntPtr model, IntPtr material_override, Matrix* transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_blit(IntPtr to_rendertarget, IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_set_post_process([In] IntPtr[] in_arr_materials, int material_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_screenshot([MarshalAs(UnmanagedType.LPUTF8Str)] string file_utf8, int file_quality_100, Pose viewpoint, int width, int height, float field_of_view_degrees);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_screenshot_capture([MarshalAs(UnmanagedType.FunctionPtr)] RenderOnScreenshotCallback render_on_screenshot_callback, Pose viewpoint, int width, int height, float field_of_view_degrees, TexFormat tex_format, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_screenshot_viewpoint([MarshalAs(UnmanagedType.FunctionPtr)] RenderOnScreenshotCallback render_on_screenshot_callback, Matrix camera, Matrix projection, int width, int height, RenderLayer layer_filter, RenderClear clear, Rect viewport, TexFormat tex_format, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_get_primary_list();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_list_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_list_create(RenderListRefs refs);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_set_id(IntPtr list, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       render_list_get_id(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_addref(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_release(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_clear(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          render_list_item_count(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          render_list_prev_count(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_add_mesh(IntPtr list, IntPtr mesh, IntPtr material, Matrix world_transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_add_model(IntPtr list, IntPtr model, Matrix world_transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_add_model_mat(IntPtr list, IntPtr model, IntPtr material_override, Matrix world_transform, Color color_linear, RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_push(IntPtr list);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         render_list_pop();

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         lighting_source_available(LightingSource source);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         lighting_request_source(LightingSource source);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern LightingSource lighting_get_source();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         lighting_source_pending();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         lighting_set_mode(LightingMode mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern LightingMode lighting_get_mode();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         lighting_set_main_light(SHLight* light);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SHLight      lighting_get_main_light();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         lighting_set_environment(IntPtr sky_cubemap, IntPtr* out_reflection);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         lighting_set_ambient(SphericalHarmonics* ambient_lighting);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SphericalHarmonics lighting_get_ambient();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         lighting_set_reflection(IntPtr ibl_cubemap);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       lighting_get_reflection();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         hierarchy_push(Matrix* transform, HierarchyParent parent_behavior);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         hierarchy_push_pose(Pose transform, HierarchyParent parent_behavior);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         hierarchy_pop();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         hierarchy_set_enabled([MarshalAs(UnmanagedType.Bool)] bool enabled);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         hierarchy_is_enabled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       hierarchy_to_world();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       hierarchy_to_local();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         hierarchy_to_local_point(Vec3 world_pt);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         hierarchy_to_local_direction(Vec3 world_dir);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         hierarchy_to_local_rotation(Quat world_orientation);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         hierarchy_to_local_pose(Pose* world_pose);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Ray          hierarchy_to_local_ray(Ray world_ray);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         hierarchy_to_world_point(Vec3 local_pt);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         hierarchy_to_world_direction(Vec3 local_dir);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Quat         hierarchy_to_world_rotation(Quat local_orientation);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         hierarchy_to_world_pose(Pose* local_pose);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Ray          hierarchy_to_world_ray(Ray local_ray);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sound_find([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_set_id(IntPtr sound, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sound_get_id(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sound_create([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sound_create_stream(float buffer_duration, SoundChannels channels, SoundSampleRate sample_rate);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sound_create_samples([In] float[] in_arr_samples_at_48000s, ulong sample_count, SoundChannels channels);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SoundChannels sound_get_channels(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AssetState   sound_asset_state(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_write_samples(IntPtr sound, [In] float[] in_arr_samples, ulong sample_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        sound_read_samples(IntPtr sound, [Out] float[] out_arr_samples, ulong sample_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        sound_unread_samples(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        sound_total_samples(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        sound_cursor_samples(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sound_get_decibels(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_set_decibels(IntPtr sound, float decibels);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sound_duration(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_addref(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_release(IntPtr sound);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_stop(SoundInst sound_inst);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sound_inst_is_playing(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_pos(SoundInst sound_inst, Vec3 pos);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         sound_inst_get_pos(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_volume(SoundInst sound_inst, float volume_pct);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sound_inst_get_volume(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_pitch(SoundInst sound_inst, float pitch_mult);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sound_inst_get_pitch(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_spread(SoundInst sound_inst, float spread_pct);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sound_inst_get_spread(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_cutoff(SoundInst sound_inst, float cutoff_hz);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_paused(SoundInst sound_inst, [MarshalAs(UnmanagedType.Bool)] bool paused);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sound_inst_get_paused(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_seek(SoundInst sound_inst, ulong sample);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        sound_inst_get_cursor(SoundInst sound_inst);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sound_inst_set_shape(SoundInst sound_inst, [In] Vec3[] in_arr_points, int point_count, float radius);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        sound_inst_get_intensity(SoundInst sound_inst);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         audio_set_volume(float volume);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        audio_get_volume();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         audio_set_bus_volume(SoundBus bus, float volume);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        audio_get_bus_volume(SoundBus bus);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         audio_set_listener(Pose* opt_pose);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        audio_get_output_decibels();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         audio_set_env(AudioEnvironment environment);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AudioEnvironment audio_get_env();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          mic_device_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mic_device_name(int index);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mic_start([MarshalAs(UnmanagedType.LPUTF8Str)] string device_name, SoundSampleRate sample_rate, IntPtr* opt_out_stream);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         mic_stop();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       mic_get_stream();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         mic_is_recording();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         platform_file_picker(PickerMode mode, IntPtr callback_data, [MarshalAs(UnmanagedType.FunctionPtr)] PickerCallback picker_callback, in FileFilter filters, int filter_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         platform_file_picker_sz(PickerMode mode, IntPtr callback_data, [MarshalAs(UnmanagedType.FunctionPtr)] PickerCallbackSz picker_callback_sz, [In] FileFilter[] in_arr_filters, int filter_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         platform_file_picker_close();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_file_picker_visible();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_read_file([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, IntPtr* out_data, UIntPtr* out_size);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_write_file([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, IntPtr data, UIntPtr size);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_write_file_text([MarshalAs(UnmanagedType.LPUTF8Str)] string filename_utf8, [MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_keyboard_get_force_fallback();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         platform_keyboard_set_force_fallback([MarshalAs(UnmanagedType.Bool)] bool force_fallback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         platform_keyboard_show([MarshalAs(UnmanagedType.Bool)] bool visible, TextContext type);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_keyboard_visible();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         platform_keyboard_set_layout(TextContext type, [In] string[] keyboard_layout, int layouts_num);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Interactor   interactor_create(InteractorType shape_type, InteractorEvent events, InteractorActivation activation_type, InteractorSource source, float capsule_radius, int secondary_motion_dimensions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         interactor_destroy(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         interactor_update(Interactor interactor, Vec3 capsule_start, Vec3 capsule_end, Pose motion, Vec3 motion_anchor, Vec3 secondary_motion, BtnState active, BtnState tracked);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         interactor_set_min_distance(Interactor interactor, float min_distance);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        interactor_get_min_distance(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         interactor_get_capsule_start(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         interactor_get_capsule_end(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         interactor_set_radius(Interactor interactor, float radius);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        interactor_get_radius(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     interactor_get_tracked(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       interactor_get_focused(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       interactor_get_active(Interactor interactor);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         interactor_get_focus_bounds(Interactor interactor, Pose* out_pose_world, Bounds* out_bounds_local, Vec3* out_at_local);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         interactor_get_motion(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern InteractorType interactor_get_type(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern InteractorEvent interactor_get_events(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern InteractorActivation interactor_get_activation(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern InteractorSource interactor_get_source(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          interactor_get_secondary_dims(Interactor interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          interactor_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Interactor   interactor_get(int index);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         interactor_is_interacting(InteractorSource source);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         interaction_set_default_interactors(DefaultInteractors default_interactors);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern DefaultInteractors interaction_get_default_interactors();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         interaction_set_default_draw([MarshalAs(UnmanagedType.Bool)] bool draw_interactors);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         interaction_get_default_draw();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       input_hand(Handed hand);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_hand_override(Handed hand, [In] HandJoint[] in_arr_hand_joints);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern HandSource   input_hand_source(Handed hand);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       input_controller(Handed hand);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     input_controller_menu();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_controller_model_set(Handed hand, IntPtr model);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       input_controller_model_get(Handed hand);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         input_controller_detached(Handed hand);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         input_head();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         input_eyes();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     input_eyes_tracked();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       input_mouse();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_mouse_mode_set(MouseMode mode);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern MouseMode    input_mouse_mode_get();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_key_inject_press(Key key);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_key_inject_release(Key key);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern KeyboardEvent input_keyboard_consume();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          input_keyboard_event_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern KeyboardEvent input_keyboard_event_at(int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_text_inject([MarshalAs(UnmanagedType.LPUTF8Str)] string text_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_hand_visible(Handed hand, [MarshalAs(UnmanagedType.Bool)] bool visible);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         input_hand_get_visible(Handed hand);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_hand_material(Handed hand, IntPtr material);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         input_get_finger_glow();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_set_finger_glow([MarshalAs(UnmanagedType.Bool)] bool visible);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         input_pose(InputPose pose_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern PoseState    input_pose_state(InputPose pose_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        input_float(InputFloat float_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     input_button(InputButton button_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         input_xy(InputXY xy_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     input_key(Key key);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern InputHapticCaps input_haptic_caps(InputHaptic haptic_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        input_haptic_preferred_rate(InputHaptic haptic_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_haptic_pulse(InputHaptic haptic_type, float frequency, float amplitude, float duration_seconds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_haptic_waveform(InputHaptic haptic_type, [In] float[] in_arr_samples, int sample_count, float sample_rate_hz, [MarshalAs(UnmanagedType.Bool)] bool append, int* out_prev_samples_consumed);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_haptic_curve(InputHaptic haptic_type, [In] float[] in_arr_amplitudes, int sample_count, float sample_rate_hz);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_haptic_stop(InputHaptic haptic_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern HandSimId    input_hand_sim_pose_add([In] Pose[] in_arr_palm_relative_hand_joints_25, ControllerKey button1, ControllerKey and_button2, Key or_hotkey1, Key and_hotkey2);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_hand_sim_pose_remove(HandSimId id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_hand_sim_pose_clear();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern uint         input_text_consume();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_text_reset();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_text_inject_char(uint character);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          input_pointer_count(InputSource filter);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pointer      input_pointer(int index, InputSource filter);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_subscribe(InputSource source, BtnState input_event, [MarshalAs(UnmanagedType.FunctionPtr)] InputEventCallback input_event_callback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_unsubscribe(InputSource source, BtnState input_event, [MarshalAs(UnmanagedType.FunctionPtr)] InputEventCallback input_event_callback);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         input_fire_event(InputSource source, BtnState input_event, Pointer* pointer);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       anchor_find([MarshalAs(UnmanagedType.LPUTF8Str)] string asset_id_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       anchor_create(Pose pose);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         anchor_set_id(IntPtr anchor, [MarshalAs(UnmanagedType.LPUTF8Str)] string asset_id_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       anchor_get_id(IntPtr anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         anchor_addref(IntPtr anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         anchor_release(IntPtr anchor);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         anchor_try_set_persistent(IntPtr anchor, [MarshalAs(UnmanagedType.Bool)] bool persistent);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         anchor_get_persistent(IntPtr anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         anchor_get_pose(IntPtr anchor);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         anchor_get_changed(IntPtr anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       anchor_get_name(IntPtr anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     anchor_get_tracked(IntPtr anchor);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         anchor_get_perception_anchor(IntPtr anchor, IntPtr* out_perception_spatial_anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         anchor_delete(IntPtr anchor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         anchor_clear_stored();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AnchorCaps   anchor_get_capabilities();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          anchor_get_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       anchor_get_index(int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          anchor_get_new_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       anchor_get_new_index(int index);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialCapability spatial_capabilities();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialComponent spatial_capability_components(SpatialCapability capability);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         spatial_request(SpatialCapability capabilities);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         spatial_disable(SpatialCapability capabilities);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialCapability spatial_get_requested();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialCapability spatial_get_running();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         spatial_set_marker_size(MarkerType type, float size_meters);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        spatial_get_marker_size(MarkerType type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         spatial_set_marker_stationary(MarkerType type, [MarshalAs(UnmanagedType.Bool)] bool stationary);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_get_marker_stationary(MarkerType type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         spatial_set_aruco_dictionary(ArUcoDict dictionary);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ArUcoDict    spatial_get_aruco_dictionary();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         spatial_set_april_tag_dictionary(AprilTagDict dictionary);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AprilTagDict spatial_get_april_tag_dictionary();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          spatial_entity_get_count(SpatialComponent with_components);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_get_index(SpatialComponent with_components, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          spatial_entity_get_new_count(SpatialComponent with_components);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_get_new_index(SpatialComponent with_components, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          spatial_entity_get_removed_count(SpatialComponent with_components);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_get_removed_index(SpatialComponent with_components, int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_find_anchor([MarshalAs(UnmanagedType.LPUTF8Str)] string name_utf8);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_find_anchor_uuid(NativeUuid uuid);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_is_valid(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     spatial_entity_get_tracked(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialStatus spatial_entity_get_status(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialComponent spatial_entity_get_components(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SpatialComponent spatial_entity_get_changed(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_get_parent(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         spatial_entity_get_pose(ulong entity);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_bounds2d(ulong entity, Pose* out_center, Vec2* out_size);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_bounds3d(ulong entity, Pose* out_center, Vec3* out_size);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_plane_align(ulong entity, PlaneAlign* out_alignment);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_label(ulong entity, SpatialLabel* out_label);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_mesh(ulong entity, IntPtr mesh, Pose* out_origin);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_mesh2d(ulong entity, IntPtr mesh, Pose* out_origin);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_marker(ulong entity, MarkerType* out_type, uint* out_marker_id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       spatial_entity_get_marker_text(ulong entity);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       spatial_entity_get_marker_data(ulong entity, int* out_size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        spatial_entity_create_anchor(Pose pose, [MarshalAs(UnmanagedType.LPUTF8Str)] string opt_name_utf8, ulong parent);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_destroy(ulong entity);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_get_uuid(ulong entity, NativeUuid* out_uuid);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       spatial_entity_get_name(ulong entity);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_persist(ulong entity);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_unpersist(ulong entity);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         spatial_entity_unpersist_uuid(NativeUuid uuid);

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         world_has_bounds();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         world_get_bounds_size();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         world_get_bounds_pose();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         world_from_spatial_graph([MarshalAs(UnmanagedType.LPArray, SizeConst = 16)] byte[] spatial_graph_node_id, [MarshalAs(UnmanagedType.Bool)] bool dynamic, long qpc_time);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         world_from_perception_anchor(IntPtr perception_spatial_anchor);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         world_try_from_spatial_graph([MarshalAs(UnmanagedType.LPArray, SizeConst = 16)] byte[] spatial_graph_node_id, [MarshalAs(UnmanagedType.Bool)] bool dynamic, long qpc_time, Pose* out_pose);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         world_try_from_perception_anchor(IntPtr perception_spatial_anchor, Pose* out_pose);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         world_raycast(Ray ray, Ray* out_intersection);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_occlusion(OcclusionCaps flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern OcclusionCaps world_get_occlusion();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern OcclusionCaps world_occlusion_capabilities();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_occlusion_enabled([MarshalAs(UnmanagedType.Bool)] bool enabled);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         world_get_occlusion_enabled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_raycast_enabled([MarshalAs(UnmanagedType.Bool)] bool enabled);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         world_get_raycast_enabled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_occlusion_material(IntPtr material);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       world_get_occlusion_material();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_refresh_type(WorldRefresh refresh_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern WorldRefresh world_get_refresh_type();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_refresh_radius(float radius_meters);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        world_get_refresh_radius();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_refresh_interval(float every_seconds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        world_get_refresh_interval();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     world_get_tracked();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern OriginMode   world_get_origin_mode();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         world_get_origin_offset();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         world_set_origin_offset(Pose offset);

		///////////////////////////////////////////

		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sensor_depth_available();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sensor_depth_running();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern SensorDepthCaps sensor_depth_get_capabilities();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sensor_depth_start(SensorDepthCaps flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         sensor_depth_stop();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sensor_depth_set_capabilities(SensorDepthCaps flags);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       sensor_depth_get_texture();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sensor_depth_try_get_latest_frame(out SensorDepthFrame out_frame);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         sensor_depth_try_get_latest_data(out SensorDepthFrame out_frame, IntPtr out_data, UIntPtr* out_data_size, int view_index);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BackendXRType backend_xr_get_type();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BackendPlatform backend_platform_get();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BackendGraphics backend_graphics_get();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          backend_vulkan_get_frame_fence_fd();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_vulkan_get_instance();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_vulkan_get_physical_device();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_vulkan_get_device();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_vulkan_get_queue(BackendVulkanQueue queue);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern uint         backend_vulkan_get_queue_family_index(BackendVulkanQueue queue);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_vulkan_queue_lock(BackendVulkanQueue queue);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_vulkan_queue_unlock(BackendVulkanQueue queue);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         backend_vulkan_request_enabled([MarshalAs(UnmanagedType.LPUTF8Str)] string name);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         backend_vulkan_ext_enabled([MarshalAs(UnmanagedType.LPUTF8Str)] string extension_name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_vulkan_get_function([MarshalAs(UnmanagedType.LPUTF8Str)] string function_name);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        backend_openxr_get_instance();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        backend_openxr_get_session();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        backend_openxr_get_system_id();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        backend_openxr_get_space();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern ulong        backend_openxr_get_head_space();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern long         backend_openxr_get_time();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern long         backend_openxr_get_eyes_sample_time();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_openxr_get_function([MarshalAs(UnmanagedType.LPUTF8Str)] string function_name);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         backend_openxr_ext_enabled([MarshalAs(UnmanagedType.LPUTF8Str)] string extension_name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_ext_request([MarshalAs(UnmanagedType.LPUTF8Str)] string extension_name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_ext_exclude([MarshalAs(UnmanagedType.LPUTF8Str)] string extension_name);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_use_minimum_exts([MarshalAs(UnmanagedType.Bool)] bool use_minimum_exts);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_composition_layer(IntPtr XrCompositionLayerBaseHeader, int data_size, int sort_order);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_end_frame_chain(IntPtr XrBaseHeader, int data_size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_set_hand_joint_scale(float joint_scale_factor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_add_callback_pre_session_create([MarshalAs(UnmanagedType.FunctionPtr)] XRPreSessionCreateCallback xr_pre_session_create_callback, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_add_callback_poll_event([MarshalAs(UnmanagedType.FunctionPtr)] XRPollEventCallback xr_poll_event_callback, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         backend_openxr_remove_callback_poll_event([MarshalAs(UnmanagedType.FunctionPtr)] XRPollEventCallback xr_poll_event_callback);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_android_get_java_vm();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_android_get_activity();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       backend_android_get_jni_env();

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_diag([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_diagf([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_info([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_infof([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_warn([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_warnf([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_err([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_errf([MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_writef(LogLevel level, [MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_write(LogLevel level, [MarshalAs(UnmanagedType.LPUTF8Str)] string text);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_set_filter(LogLevel level);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_set_colors(LogColors colors);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_subscribe([MarshalAs(UnmanagedType.FunctionPtr)] LogCallback log_callback, IntPtr context);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         log_unsubscribe([MarshalAs(UnmanagedType.FunctionPtr)] LogCallback log_callback, IntPtr context);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         assets_releaseref_threadsafe(IntPtr asset);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          assets_current_task();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          assets_total_tasks();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          assets_current_task_priority();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         assets_block_for_priority(int priority);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         assets_block_until(IntPtr asset, AssetState state);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         assets_set_vert_type([In] VertComponent[] in_arr_type, int component_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern int          assets_count();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       assets_get_index(int index);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AssetType    assets_get_type(int index);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern AssetType    asset_get_type(IntPtr asset);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         asset_set_id(IntPtr asset, [MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       asset_get_id(IntPtr asset);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         asset_addref(IntPtr asset);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         asset_release(IntPtr asset);

		///////////////////////////////////////////

		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_quadrant_size_verts([In, Out] Vertex[] ref_arr_vertices, int vertex_count, float overflow_percent);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_quadrant_size_mesh(IntPtr mesh, float overflow_percent);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IntPtr       ui_gen_quadrant_mesh(UICorner rounded_corners, float corner_radius, uint corner_resolution, [MarshalAs(UnmanagedType.Bool)] bool delete_flat_sides, [MarshalAs(UnmanagedType.Bool)] bool quadrantify, [In] UILathePt[] in_arr_lathe_pts, int lathe_pt_count);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_show_volumes([MarshalAs(UnmanagedType.Bool)] bool show);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_enable_far_interact([MarshalAs(UnmanagedType.Bool)] bool enable);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_far_interact_enabled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern UIMove       ui_system_get_move_type();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_system_set_move_type(UIMove move_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern RenderLayer  ui_get_render_layer();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_render_layer(RenderLayer layer);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_settings(UISettings settings);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern UISettings   ui_get_settings();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        ui_get_margin();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        ui_get_padding();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        ui_get_gutter();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_color(Color color);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_theme_color(UIColor color_type, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        ui_get_theme_color(UIColor color_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_theme_color_state(UIColor color_type, UIColorState state, Color color_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        ui_get_theme_color_state(UIColor color_type, UIColorState state);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_element_visual(UIVisual element_visual, IntPtr mesh, IntPtr material, Vec2 min_size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_element_color(UIVisual element_visual, UIColor color_category);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_set_element_sound(UIVisual element_visual, IntPtr activate, IntPtr deactivate);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_has_keyboard_focus();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Pose         ui_popup_pose(Vec3 shift);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_draw_element(UIVisual element_visual, Vec3 start, Vec3 size, float focus);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_draw_element_color(UIVisual element_visual, UIVisual element_color, Vec3 start, Vec3 size, float focus);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Color        ui_get_element_color(UIVisual element_visual, float focus);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        ui_get_anim_focus(IdHash id, BtnState focus_state, BtnState activation_state);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_play_sound_on_off(UIVisual element_visual, IdHash element_id, Vec3 at_local);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_play_sound_on(UIVisual element_visual, Vec3 at_local);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_play_sound_off(UIVisual element_visual, Vec3 at_local);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_push_grab_aura([MarshalAs(UnmanagedType.Bool)] bool enabled);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_grab_aura();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_grab_aura_enabled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_push_text_style(TextStyle style);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_text_style();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern TextStyle    ui_get_text_style();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_push_tint(Color tint_gamma);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_tint();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_push_enabled([MarshalAs(UnmanagedType.Bool)] bool enabled, HierarchyParent parent_behavior);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_enabled();
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_is_enabled();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_push_preserve_keyboard([MarshalAs(UnmanagedType.Bool)] bool preserve_keyboard);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_preserve_keyboard();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_push_surface(Pose surface_pose, Vec3 layout_start, Vec2 layout_dimensions);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_surface();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       ui_push_id([MarshalAs(UnmanagedType.LPUTF8Str)] string id);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern IdHash       ui_push_id_16([MarshalAs(UnmanagedType.LPWStr)] string id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       ui_push_idi(int id);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_pop_id();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern IdHash       ui_stack_hash([MarshalAs(UnmanagedType.LPUTF8Str)] string string_utf8);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern IdHash       ui_stack_hash_16([MarshalAs(UnmanagedType.LPWStr)] string string_utf16);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_layout_area(Vec3 start, Vec2 dimensions, [MarshalAs(UnmanagedType.Bool)] bool add_margin);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec2         ui_layout_remaining();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Vec3         ui_layout_at();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       ui_layout_last();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern Bounds       ui_layout_reserve(Vec2 size, [MarshalAs(UnmanagedType.Bool)] bool add_padding, float depth);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_layout_push(Vec3 start, Vec2 dimensions, [MarshalAs(UnmanagedType.Bool)] bool add_margin);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_layout_push_cut(UICut cut_to, float size, [MarshalAs(UnmanagedType.Bool)] bool add_margin);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_layout_pop();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     ui_last_element_active();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     ui_last_element_focused();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     ui_last_element_source_active(InteractorSource source);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     ui_last_element_source_focused(InteractorSource source);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_nextline();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_sameline();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern float        ui_line_height();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_button_behavior(Vec3 window_relative_pos, Vec2 size, IdHash id, float button_depth, float button_activation_depth, UIBtnFlag flags, float* out_finger_offset, BtnState* out_button_state, BtnState* out_focus_state, Interactor* opt_out_interactor);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_slider_behavior(Vec3 window_relative_pos, Vec2 size, IdHash id, Vec2* ref_value, Vec2 min, Vec2 max, Vec2 button_size_visual, Vec2 button_size_interact, UIConfirm confirm_method, UISliderData* out_slider_data);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern BtnState     ui_volume_at([MarshalAs(UnmanagedType.LPUTF8Str)] string id, Bounds bounds, UIConfirm interact_type, Interactor* opt_out_interactor, BtnState* opt_out_focus_state);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern BtnState     ui_volume_at_16([MarshalAs(UnmanagedType.LPWStr)] string id, Bounds bounds, UIConfirm interact_type, Interactor* opt_out_interactor, BtnState* opt_out_focus_state);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_block_at(Bounds bounds);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_label([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Vec2 size, [MarshalAs(UnmanagedType.Bool)] bool use_padding, Align text_align);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern void         ui_label_16([MarshalAs(UnmanagedType.LPWStr)] string text, Vec2 size, [MarshalAs(UnmanagedType.Bool)] bool use_padding, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_text([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Vec2* opt_ref_scroll, UIScroll scroll_direction, Vec2 size, Align text_align, TextFit fit);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_text_16([MarshalAs(UnmanagedType.LPWStr)] string text, Vec2* opt_ref_scroll, UIScroll scroll_direction, Vec2 size, Align text_align, TextFit fit);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_text_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Vec2* opt_ref_scroll, UIScroll scroll_direction, Align text_align, TextFit fit, Vec3 window_relative_pos, Vec2 size);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_text_at_16([MarshalAs(UnmanagedType.LPWStr)] string text, Vec2* opt_ref_scroll, UIScroll scroll_direction, Align text_align, TextFit fit, Vec3 window_relative_pos, Vec2 size);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_button([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_button_16([MarshalAs(UnmanagedType.LPWStr)] string text, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_button_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Vec3 window_relative_pos, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_button_at_16([MarshalAs(UnmanagedType.LPWStr)] string text, Vec3 window_relative_pos, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_button_img([MarshalAs(UnmanagedType.LPUTF8Str)] string text, IntPtr image, UIBtnLayout image_layout, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_button_img_16([MarshalAs(UnmanagedType.LPWStr)] string text, IntPtr image, UIBtnLayout image_layout, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_button_img_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text, IntPtr image, UIBtnLayout image_layout, Vec3 window_relative_pos, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_button_img_at_16([MarshalAs(UnmanagedType.LPWStr)] string text, IntPtr image, UIBtnLayout image_layout, Vec3 window_relative_pos, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_button_round([MarshalAs(UnmanagedType.LPUTF8Str)] string id, IntPtr image, float diameter);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_button_round_16([MarshalAs(UnmanagedType.LPWStr)] string id, IntPtr image, float diameter);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_button_round_at([MarshalAs(UnmanagedType.LPUTF8Str)] string id, IntPtr image, Vec3 window_relative_pos, float diameter);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_button_round_at_16([MarshalAs(UnmanagedType.LPWStr)] string id, IntPtr image, Vec3 window_relative_pos, float diameter);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_toggle([MarshalAs(UnmanagedType.LPUTF8Str)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_toggle_16([MarshalAs(UnmanagedType.LPWStr)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_toggle_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, Vec3 window_relative_pos, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_toggle_at_16([MarshalAs(UnmanagedType.LPWStr)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, Vec3 window_relative_pos, Vec2 size, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_toggle_img([MarshalAs(UnmanagedType.LPUTF8Str)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, IntPtr toggle_off, IntPtr toggle_on, UIBtnLayout image_layout, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_toggle_img_16([MarshalAs(UnmanagedType.LPWStr)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, IntPtr toggle_off, IntPtr toggle_on, UIBtnLayout image_layout, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_toggle_img_at([MarshalAs(UnmanagedType.LPUTF8Str)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, IntPtr toggle_off, IntPtr toggle_on, UIBtnLayout image_layout, Vec3 window_relative_pos, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_toggle_img_at_16([MarshalAs(UnmanagedType.LPWStr)] string text, [MarshalAs(UnmanagedType.Bool)] ref bool ref_pressed, IntPtr toggle_off, IntPtr toggle_on, UIBtnLayout image_layout, Vec3 window_relative_pos, Vec2 size, Color image_tint, Align text_align);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_hslider([MarshalAs(UnmanagedType.LPUTF8Str)] string id, float* ref_value, float min, float max, float step, float width, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_hslider_16([MarshalAs(UnmanagedType.LPWStr)] string id, float* ref_value, float min, float max, float step, float width, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_hslider_at([MarshalAs(UnmanagedType.LPUTF8Str)] string id, float* ref_value, float min, float max, float step, Vec3 window_relative_pos, Vec2 size, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_hslider_at_16([MarshalAs(UnmanagedType.LPWStr)] string id, float* ref_value, float min, float max, float step, Vec3 window_relative_pos, Vec2 size, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_vslider([MarshalAs(UnmanagedType.LPUTF8Str)] string id, float* ref_value, float min, float max, float step, float height, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_vslider_16([MarshalAs(UnmanagedType.LPWStr)] string id, float* ref_value, float min, float max, float step, float height, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_vslider_at([MarshalAs(UnmanagedType.LPUTF8Str)] string id, float* ref_value, float min, float max, float step, Vec3 window_relative_pos, Vec2 size, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_vslider_at_16([MarshalAs(UnmanagedType.LPWStr)] string id, float* ref_value, float min, float max, float step, Vec3 window_relative_pos, Vec2 size, UIConfirm confirm_method, UINotify notify_on);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_input([MarshalAs(UnmanagedType.LPUTF8Str)] string id, byte* ref_buffer, int buffer_size, Vec2 size, TextContext type);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_input_16([MarshalAs(UnmanagedType.LPWStr)] string id, [MarshalAs(UnmanagedType.LPWStr)] System.Text.StringBuilder ref_buffer, int buffer_size, Vec2 size, TextContext type);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_input_at([MarshalAs(UnmanagedType.LPUTF8Str)] string id, byte* ref_buffer, int buffer_size, Vec3 window_relative_pos, Vec2 size, TextContext type);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_input_at_16([MarshalAs(UnmanagedType.LPWStr)] string id, [MarshalAs(UnmanagedType.LPWStr)] System.Text.StringBuilder ref_buffer, int buffer_size, Vec3 window_relative_pos, Vec2 size, TextContext type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_image(IntPtr image, Vec2 size);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_model(IntPtr model, Vec2 ui_size, float model_scale);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_model_at(IntPtr model, Vec3 start, Vec3 size, Color color);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_hprogress_bar(float percent, float width, [MarshalAs(UnmanagedType.Bool)] bool flip_fill_dir);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_vprogress_bar(float percent, float height, [MarshalAs(UnmanagedType.Bool)] bool flip_fill_dir);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_progress_bar_at(float percent, Vec3 window_relative_pos, Vec2 size, UIDir bar_direction, [MarshalAs(UnmanagedType.Bool)] bool flip_fill_dir);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_hseparator();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_hspace(float horizontal_space);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_vspace(float vertical_space);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern bool         ui_handle_begin([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Pose* ref_movement, float* opt_ref_scale, Bounds handle, [MarshalAs(UnmanagedType.Bool)] bool draw, UIMove move_type, UIGesture allowed_gestures);
		[return: MarshalAs(UnmanagedType.Bool)]
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern bool         ui_handle_begin_16([MarshalAs(UnmanagedType.LPWStr)] string text, Pose* ref_movement, float* opt_ref_scale, Bounds handle, [MarshalAs(UnmanagedType.Bool)] bool draw, UIMove move_type, UIGesture allowed_gestures);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_handle_end();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_window_begin([MarshalAs(UnmanagedType.LPUTF8Str)] string text, Pose* opt_ref_pose, Vec2 size, UIWin window_type, UIMove move_type);
		[DllImport(dll, CharSet = CharSet.Unicode, CallingConvention = call)] public static extern void         ui_window_begin_16([MarshalAs(UnmanagedType.LPWStr)] string text, Pose* opt_ref_pose, Vec2 size, UIWin window_type, UIMove move_type);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_window_end();
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_panel_at(Vec3 start, Vec2 size, UIPad padding);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_panel_begin(UIPad padding);
		[DllImport(dll, CharSet = cSet, CallingConvention = call)] public static extern void         ui_panel_end();
	}
}
