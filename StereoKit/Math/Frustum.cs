// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

using System;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>A convex volume bounded by six planes, like the region a
	/// camera can see. This is handy for culling, skipping work for things
	/// that are outside of view. Each plane's normal is unit length and points
	/// inward. A zeroed Frustum contains everything.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public unsafe struct Frustum
	{
		/// <summary>The plane on the left side of the volume.</summary>
		public Plane left;
		/// <summary>The plane on the right side of the volume.</summary>
		public Plane right;
		/// <summary>The plane on the top of the volume.</summary>
		public Plane top;
		/// <summary>The plane on the bottom of the volume.</summary>
		public Plane bottom;
		/// <summary>The plane closest to the viewer, anything nearer than
		/// this is outside.</summary>
		public Plane near;
		/// <summary>The plane farthest from the viewer, anything beyond this
		/// is outside.</summary>
		public Plane far;

		/// <summary>Creates a Frustum directly from its six inward-facing
		/// bounding planes.</summary>
		/// <param name="left">The left bounding plane.</param>
		/// <param name="right">The right bounding plane.</param>
		/// <param name="top">The top bounding plane.</param>
		/// <param name="bottom">The bottom bounding plane.</param>
		/// <param name="near">The near bounding plane.</param>
		/// <param name="far">The far bounding plane.</param>
		public Frustum(Plane left, Plane right, Plane top, Plane bottom, Plane near, Plane far)
		{
			this.left   = left;
			this.right  = right;
			this.top    = top;
			this.bottom = bottom;
			this.near   = near;
			this.far    = far;
		}

		/// <summary>Creates the volume a single view can see, clipped to a
		/// near and far distance.</summary>
		/// <param name="view">The viewpoint, such as one from
		/// `Device.GetDisplayView` or `SensorDepthFrame.views`.</param>
		/// <param name="nearPlane">Distance from the view where the volume
		/// starts, in meters.</param>
		/// <param name="farPlane">Distance from the view where the volume
		/// ends, in meters.</param>
		/// <returns>A Frustum in the same space as the view's pose.</returns>
		public static Frustum FromView(ViewInfo view, float nearPlane, float farPlane)
			=> NativeAPI.frustum_from_view(&view, nearPlane, farPlane);

		/// <summary>Builds a Frustum from a view-projection Matrix, like
		/// `view * Matrix.Perspective(...)` or `view * Matrix.Orthographic(...)`.
		/// This is handy when culling for a custom camera, such as one you
		/// pass to `RenderList.DrawNow`. Expects StereoKit's row-major [0, 1]
		/// depth projection.</summary>
		/// <param name="viewProjection">The combined view-projection Matrix,
		/// or just a projection Matrix for a view space Frustum.</param>
		/// <returns>A Frustum in the Matrix's input space, with unit-length
		/// inward normals.</returns>
		public static Frustum FromMatrix(Matrix viewProjection)
			=> NativeAPI.frustum_from_matrix(&viewProjection);

		/// <summary>Moves the Frustum by a rigid Pose, the same way the Pose
		/// moves a point from its local space into the space it's in. So a
		/// Frustum relative to the head goes into world space with
		/// `Transformed(Input.Head)`. To go the other way, like bringing a
		/// world space Frustum into the space of many objects that share one
		/// parent Pose, pass `parentPose.Inverse`, then test each object's
		/// local Bounds directly.</summary>
		/// <param name="pose">The position and orientation to apply to the
		/// Frustum's planes.</param>
		/// <returns>A new transformed Frustum.</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public Frustum Transformed(Pose pose) => new Frustum(
			TransformPlane(left,   pose),
			TransformPlane(right,  pose),
			TransformPlane(top,    pose),
			TransformPlane(bottom, pose),
			TransformPlane(near,   pose),
			TransformPlane(far,    pose));

		/// <summary>Moves the Frustum into another space using a Matrix!
		/// This has to invert the Matrix and renormalize the planes, so for
		/// individual objects prefer `Contains(Bounds, Matrix)` instead. Where
		/// this shines is when many objects share a single parent transform,
		/// so pass `parent.Inverse` once, then test each object's local
		/// `Bounds` directly. For a rigid parent without scale,
		/// `Transformed(parentPose.Inverse)` is cheaper.</summary>
		/// <param name="transform">The transform Matrix to apply to the
		/// Frustum's planes.</param>
		/// <returns>A new transformed Frustum with unit-length normals.</returns>
		public Frustum Transformed(Matrix transform)
		{
			Matrix4x4.Invert(transform.m, out Matrix4x4 inv);
			return new Frustum(
				TransformPlane(left,   in inv),
				TransformPlane(right,  in inv),
				TransformPlane(top,    in inv),
				TransformPlane(bottom, in inv),
				TransformPlane(near,   in inv),
				TransformPlane(far,    in inv));
		}

		/// <summary>Is this point inside the Frustum? Points on the surface
		/// count as inside.</summary>
		/// <param name="pt">A point in the same space as the Frustum.</param>
		/// <returns>True if the point is on, or in the Frustum.</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public bool Contains(Vec3 pt)
		{
			Vector3 v = pt.v;
			return Vector3.Dot(left  .p.Normal, v) + left  .p.D >= 0
				&& Vector3.Dot(right .p.Normal, v) + right .p.D >= 0
				&& Vector3.Dot(top   .p.Normal, v) + top   .p.D >= 0
				&& Vector3.Dot(bottom.p.Normal, v) + bottom.p.D >= 0
				&& Vector3.Dot(near  .p.Normal, v) + near  .p.D >= 0
				&& Vector3.Dot(far   .p.Normal, v) + far   .p.D >= 0;
		}

		/// <summary>Does the Frustum contain or intersect with these Bounds?
		/// This errs toward true, and a box just past one of the Frustum's
		/// corners can still pass, which is what culling wants.</summary>
		/// <param name="bounds">Bounds in the same space as the Frustum.
		/// </param>
		/// <returns>True if the Bounds may be in, or intersect with the
		/// Frustum.</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public bool Contains(Bounds bounds)
		{
			Vector3 c = bounds.center.v;
			Vector3 h = bounds.dimensions.v * 0.5f;
			return PlaneContainsAABB(left,   c, h)
				&& PlaneContainsAABB(right,  c, h)
				&& PlaneContainsAABB(top,    c, h)
				&& PlaneContainsAABB(bottom, c, h)
				&& PlaneContainsAABB(near,   c, h)
				&& PlaneContainsAABB(far,    c, h);
		}

		/// <summary>Does the Frustum contain or intersect with local space
		/// Bounds placed by a Matrix, like `model.Bounds` with the transform
		/// you pass to `model.Draw`? This tests the rotated, scaled box
		/// directly instead of wrapping it in a bigger world space box, and it
		/// doesn't need to invert the Matrix. Like the other overloads, a box
		/// just past a corner can still pass.</summary>
		/// <param name="bounds">Bounds in local space, like `Model.Bounds`
		/// or `Mesh.Bounds`.</param>
		/// <param name="transform">Matrix taking `bounds` into the Frustum's
		/// space, such as the object's world transform.</param>
		/// <returns>True if the transformed Bounds may be in, or intersect
		/// with the Frustum.</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public bool Contains(Bounds bounds, Matrix transform)
		{
			Vector3 h  = bounds.dimensions.v * 0.5f;
			Vector3 c  = Vector3.Transform(bounds.center.v, transform.m);
			Vector3 ex = new Vector3(transform.m.M11, transform.m.M12, transform.m.M13) * h.X;
			Vector3 ey = new Vector3(transform.m.M21, transform.m.M22, transform.m.M23) * h.Y;
			Vector3 ez = new Vector3(transform.m.M31, transform.m.M32, transform.m.M33) * h.Z;
			return PlaneContainsOBB(left,   c, ex, ey, ez)
				&& PlaneContainsOBB(right,  c, ex, ey, ez)
				&& PlaneContainsOBB(top,    c, ex, ey, ez)
				&& PlaneContainsOBB(bottom, c, ex, ey, ez)
				&& PlaneContainsOBB(near,   c, ex, ey, ez)
				&& PlaneContainsOBB(far,    c, ex, ey, ez);
		}

		/// <summary>Does the Frustum contain or intersect with this Sphere?
		/// This errs toward true, and a sphere just past one of the Frustum's
		/// corners can still pass, which is what culling wants.</summary>
		/// <param name="sphere">A Sphere in the same space as the Frustum.
		/// </param>
		/// <returns>True if the Sphere may be in, or intersect with the
		/// Frustum.</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public bool Contains(Sphere sphere)
		{
			Vector3 c = sphere.center.v;
			float   r = -sphere.radius;
			return Vector3.Dot(left  .p.Normal, c) + left  .p.D >= r
				&& Vector3.Dot(right .p.Normal, c) + right .p.D >= r
				&& Vector3.Dot(top   .p.Normal, c) + top   .p.D >= r
				&& Vector3.Dot(bottom.p.Normal, c) + bottom.p.D >= r
				&& Vector3.Dot(near  .p.Normal, c) + near  .p.D >= r
				&& Vector3.Dot(far   .p.Normal, c) + far   .p.D >= r;
		}

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		static bool PlaneContainsAABB(Plane pl, Vector3 center, Vector3 half)
		{
			Vector3 n     = pl.p.Normal;
			float   reach = MathF.Abs(n.X) * half.X + MathF.Abs(n.Y) * half.Y + MathF.Abs(n.Z) * half.Z;
			return Vector3.Dot(n, center) + pl.p.D >= -reach;
		}

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		static bool PlaneContainsOBB(Plane pl, Vector3 center, Vector3 ex, Vector3 ey, Vector3 ez)
		{
			Vector3 n     = pl.p.Normal;
			float   reach = MathF.Abs(Vector3.Dot(n, ex)) + MathF.Abs(Vector3.Dot(n, ey)) + MathF.Abs(Vector3.Dot(n, ez));
			return Vector3.Dot(n, center) + pl.p.D >= -reach;
		}

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		static Plane TransformPlane(Plane pl, Pose pose)
		{
			Vector3 normal = Vector3.Transform(pl.p.Normal, pose.orientation.q);
			return new Plane(normal, pl.p.D - Vector3.Dot(normal, pose.position.v));
		}

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		static Plane TransformPlane(Plane pl, in Matrix4x4 inv)
		{
			Vector3 pn = pl.p.Normal;
			float   pd = pl.p.D;
			Vector3 n  = new Vector3(
				inv.M11 * pn.X + inv.M12 * pn.Y + inv.M13 * pn.Z + inv.M14 * pd,
				inv.M21 * pn.X + inv.M22 * pn.Y + inv.M23 * pn.Z + inv.M24 * pd,
				inv.M31 * pn.X + inv.M32 * pn.Y + inv.M33 * pn.Z + inv.M34 * pd);
			float d = inv.M41 * pn.X + inv.M42 * pn.Y + inv.M43 * pn.Z + inv.M44 * pd;
			float len = n.Length();
			if (len <= 0.000001f) return default;
			float invLen = 1.0f / len;
			return new Plane(n * invLen, d * invLen);
		}
	}
}
