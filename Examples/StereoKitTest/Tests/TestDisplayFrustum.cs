// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

using StereoKit;
using System;

class TestDisplayFrustum : ITest
{
	const float tolerance = 0.001f;

	static readonly Color colorBoth   = new Color(0.3f, 0.9f, 0.4f);
	static readonly Color colorOne    = new Color(1.0f, 0.6f, 0.2f);
	static readonly Color colorCulled = new Color(0.4f, 0.4f, 0.4f);
	static readonly Color colorLeft   = new Color(0.4f, 0.6f, 1.0f);
	static readonly Color colorRight  = new Color(1.0f, 0.5f, 0.8f);

	Pose    windowPose = Demo.contentPose.Pose;
	Vec3[]  markers;
	bool    frozen;
	Frustum frozenTotal;
	Frustum frozenOverlap;
	Pose    frozenHead;

	static bool Near(float a, float b) => Math.Abs(a - b) < tolerance;

	bool TestFlatscreenFOV()
	{
		if (Backend.XRType == BackendXRType.OpenXR) return true;

		float    top     = Renderer.FOV / 2;
		FOVInfo  total   = Device.DisplayFOV;
		FOVInfo  overlap = Device.DisplayFOVOverlap;
		ViewInfo view    = Device.GetDisplayView(0);
		Pose     head    = Input.Head;
		return Device.DisplayViewCount == 1
			&& Near(total.top, top) && Near(total.bottom, -top)
			&& total.right > 0 && total.right < 90 && Near(total.left, -total.right)
			&& Near(overlap.left, total.left) && Near(overlap.right, total.right)
			&& Near(overlap.top, total.top) && Near(overlap.bottom, total.bottom)
			&& Vec3.Distance(view.pose.position, head.position) < tolerance
			&& MathF.Abs(Quat.Delta(view.pose.orientation, head.orientation).w) > 0.9999f;
	}

	bool TestOverlapInsideTotal()
	{
		FOVInfo total   = Device.DisplayFOV;
		FOVInfo overlap = Device.DisplayFOVOverlap;
		return total.left  <= overlap.left  + tolerance && total.right  >= overlap.right  - tolerance
			&& total.top   >= overlap.top   - tolerance && total.bottom <= overlap.bottom + tolerance
			&& overlap.left <= overlap.right && overlap.bottom <= overlap.top;
	}

	// Anything an eye sees must be in the total volume, and anything in the
	// overlap volume must be seen by every eye.
	bool TestFrustumsAgainstEyes()
	{
		Renderer.GetClip(out float nearPlane, out float farPlane);
		int       eyes        = Math.Min(Device.DisplayViewCount, 2);
		Frustum[] eyeFrustums = new Frustum[eyes];
		for (int i = 0; i < eyes; i++)
			eyeFrustums[i] = Frustum.FromView(Device.GetDisplayView(i), nearPlane, farPlane);

		Frustum total   = Device.DisplayFrustum;
		Frustum overlap = Device.DisplayFrustumOverlap;
		Pose    head    = Input.Head;
		Random  rand    = new Random(1);
		int     seen    = 0;
		for (int i = 0; i < 20000; i++)
		{
			Vec3 local = V.XYZ(
				(float)rand.NextDouble() * 6 - 3,
				(float)rand.NextDouble() * 6 - 3,
				(float)rand.NextDouble() * -4 + 0.5f);
			Vec3 pt = head.ToMatrix() * local;

			bool inAll = true;
			bool inAny = false;
			for (int e = 0; e < eyes; e++)
			{
				bool inEye = eyeFrustums[e].Contains(pt);
				inAll &= inEye;
				inAny |= inEye;
			}
			if (inAny) seen++;
			if (inAny && !total.Contains(pt))
			{
				Log.Err($"Point {local} is seen by an eye, but not in DisplayFrustum.");
				return false;
			}
			if (overlap.Contains(pt) && !inAll)
			{
				Log.Err($"Point {local} is in DisplayFrustumOverlap, but not seen by every eye.");
				return false;
			}
		}
		return seen > 1000;
	}

	bool TestContains()
	{
		Pose    head    = Input.Head;
		Frustum frustum = Device.DisplayFrustum;
		Vec3    ahead   = head.position + head.Forward * 2;
		Vec3    behind  = head.position - head.Forward * 2;
		return frustum.Contains(ahead)
			&& !frustum.Contains(behind)
			&& frustum.Contains(new Sphere(behind, 6))
			&& !frustum.Contains(new Sphere(behind, 1))
			&& frustum.Contains(new Bounds(behind, Vec3.One * 6))
			&& !frustum.Contains(new Bounds(behind, Vec3.One))
			&& new Frustum().Contains(behind);
	}

	bool TestOrtho()
	{
		if (Backend.XRType == BackendXRType.OpenXR) return true;

		Projection oldProjection = Renderer.Projection;
		Renderer.Projection = Projection.Ortho;
		FOVInfo fov       = Device.DisplayFOV;
		Frustum frustum   = Device.DisplayFrustum;
		Pose    head      = Input.Head;
		float   halfSize  = Renderer.OrthoSize / 2;
		Renderer.Projection = oldProjection;

		Vec3 inside  = head.position + head.Forward * 2 + head.Up * halfSize * 0.9f;
		Vec3 outside = head.position + head.Forward * 2 + head.Up * halfSize * 1.1f;
		return fov.left == 0 && fov.right == 0 && fov.top == 0 && fov.bottom == 0
			&& frustum.Contains(inside)
			&& !frustum.Contains(outside);
	}

	bool TestOrientedBoundsAndTransforms()
	{
		// Build a 90-degree perspective frustum looking down -Z from the origin.
		FOVInfo  fov      = new FOVInfo(-45, 45, 45, -45);
		ViewInfo view     = new ViewInfo(Pose.Identity, fov);
		Frustum  fromView = Frustum.FromView(view, 0.1f, 50);
		Frustum  fromMat  = Frustum.FromMatrix(Matrix.Perspective(90, 1, 0.1f, 50));

		if (!Near(fov.Horizontal, 90) || !Near(fov.Vertical, 90))
			return false;

		// FromMatrix should match FromView for the same symmetric perspective camera.
		Vec3[] probes = {
			V.XYZ(0, 0, -5), V.XYZ(4.5f, 0, -5), V.XYZ(5.5f, 0, -5),
			V.XYZ(0, 4.5f, -5), V.XYZ(0, 5.5f, -5), V.XYZ(0, 0, -0.05f), V.XYZ(0, 0, -55)
		};
		foreach (Vec3 p in probes)
		{
			if (fromView.Contains(p) != fromMat.Contains(p))
				return false;
		}

		// Long thin box parallel to the right frustum plane (at 45 deg), sitting just
		// outside it. A world AABB (bounds.Transformed) inflates across the plane and
		// falsely passes, while Contains(bounds, matrix) keeps the tight OBB and culls it.
		Bounds thinBar     = new Bounds(Vec3.Zero, V.XYZ(0.1f, 0.1f, 4.0f));
		Matrix outsideMat  = Matrix.TR(V.XYZ(5.4f, 0, -5.0f), Quat.FromAngles(0, -45, 0));
		Matrix insideMat   = Matrix.TR(V.XYZ(4.6f, 0, -5.0f), Quat.FromAngles(0, -45, 0));
		if (fromView.Contains(thinBar, outsideMat) || !fromView.Contains(thinBar, insideMat))
			return false;
		// Verify our test case really would have been bloated by Bounds.Transformed.
		if (!fromView.Contains(thinBar.Transformed(outsideMat)))
			return false;

		// Frustum.Transformed(Matrix) with inverse parent transform matches Contains(bounds, matrix).
		Frustum localFrustum = fromView.Transformed(outsideMat.Inverse);
		if (localFrustum.Contains(thinBar))
			return false;
		if (!fromView.Transformed(insideMat.Inverse).Contains(thinBar))
			return false;

		// Frustum.Transformed(Pose) matches Transformed(Matrix) for rigid poses.
		Pose    shift       = new Pose(V.XYZ(2, -1, 3), Quat.FromAngles(10, 35, -5));
		Frustum byPose      = fromView.Transformed(shift);
		Frustum byMat       = fromView.Transformed(shift.ToMatrix());
		Vec3    worldAhead  = shift.position + shift.Forward * 5;
		Vec3    worldBehind = shift.position - shift.Forward * 5;
		if (!(byPose.Contains(worldAhead)  && byMat.Contains(worldAhead)
		  && !byPose.Contains(worldBehind) && !byMat.Contains(worldBehind)))
			return false;

		// Pose.Inverse goes the other way, matching the inverse Matrix.
		Frustum intoPose    = fromView.Transformed(shift.Inverse);
		Frustum intoMat     = fromView.Transformed(shift.ToMatrixInv());
		Vec3    localAhead  = shift.ToMatrixInv().Transform(V.XYZ(0, 0, -5));
		Vec3    localBehind = shift.ToMatrixInv().Transform(V.XYZ(0, 0,  5));
		return intoPose.Contains(localAhead)  && intoMat.Contains(localAhead)
			&& !intoPose.Contains(localBehind) && !intoMat.Contains(localBehind);
	}

	public void Initialize()
	{
		// The test app toggles orthographic with the P key, so don't inherit it.
		Projection oldProjection = Renderer.Projection;
		Renderer.Projection = Projection.Perspective;
		Tests.Test(TestFlatscreenFOV);
		Tests.Test(TestOverlapInsideTotal);
		Tests.Test(TestFrustumsAgainstEyes);
		Tests.Test(TestContains);
		Tests.Test(TestOrtho);
		Tests.Test(TestOrientedBoundsAndTransforms);
		Renderer.Projection = oldProjection;

		// A ring of markers around the user, for showing what gets culled.
		Vec3 center = Input.Head.position;
		markers = new Vec3[48 * 9];
		for (int y = 0; y < 9; y++)
		for (int x = 0; x < 48; x++)
		{
			float azimuth   = x * 7.5f * Units.deg2rad;
			float elevation = (y - 4) * 10 * Units.deg2rad;
			markers[x + y * 48] = center + 1.2f * V.XYZ(
				MathF.Cos(elevation) * MathF.Sin(azimuth),
				MathF.Sin(elevation),
				MathF.Cos(elevation) * -MathF.Cos(azimuth));
		}
	}

	public void Shutdown() { }

	public void Step()
	{
		// Screen locked outlines of each eye, everything either eye can see,
		// and what both eyes can see.
		DrawFOV(Input.Head, Device.DisplayFOV, colorOne, 0.008f);
		DrawFOV(Input.Head, Device.DisplayFOVOverlap, colorBoth, 0.008f);
		for (int i = 0; i < Device.DisplayViewCount && i < 2; i++)
		{
			ViewInfo view = Device.GetDisplayView(i);
			DrawFOV(view.pose, view.fov, i == 0 ? colorLeft : colorRight, 0.003f);
		}

		// Screen locked text, top center and a third of the way toward the middle of what both eyes see.
		FOVInfo overlapFov = Device.DisplayFOVOverlap;
		if (overlapFov.right > overlapFov.left)
		{
			const float dist = 1;
			float centerX = (overlapFov.left   + overlapFov.right) * 0.5f;
			float centerY = (overlapFov.bottom + overlapFov.top  ) * 0.5f;
			float topY    = overlapFov.top - (overlapFov.top - centerY) / 3f;
			Vec3  spot    = V.XYZ(
				MathF.Tan(centerX * Units.deg2rad) * dist,
				MathF.Tan(topY    * Units.deg2rad) * dist,
				-dist);
			Matrix at = Matrix.TRS(spot, Quat.FromAngles(0, 180, 0), 2.5f) * Input.Head.ToMatrix();
			Text.Add("Both eyes see this", at, colorBoth.ToLinear(), Pivot.TopCenter, Align.TopCenter);
		}

		Frustum total   = frozen ? frozenTotal   : Device.DisplayFrustum;
		Frustum overlap = frozen ? frozenOverlap : Device.DisplayFrustumOverlap;
		int     drawn   = 0;
		foreach (Vec3 pt in markers)
		{
			Sphere marker = new Sphere(pt, 0.05f);
			bool   visible = total.Contains(marker);
			if (visible) drawn++;
			else if (!frozen) continue;

			Color color = !visible ? colorCulled : overlap.Contains(marker) ? colorBoth : colorOne;
			Mesh.Sphere.Draw(Material.Unlit, Matrix.TS(pt, 0.05f), color);
		}
		if (frozen)
		{
			DrawFrustum(frozenTotal,   frozenHead, colorOne);
			DrawFrustum(frozenOverlap, frozenHead, colorBoth);
		}

		UI.WindowBegin("Display FOV", ref windowPose);
		FOVInfo fovTotal   = Device.DisplayFOV;
		FOVInfo fovOverlap = Device.DisplayFOVOverlap;
		UI.Label($"Views {Device.DisplayViewCount}");
		UI.Label($"Total    L {fovTotal  .left:F1}  R {fovTotal  .right:F1}  T {fovTotal  .top:F1}  B {fovTotal  .bottom:F1}");
		UI.Label($"Overlap  L {fovOverlap.left:F1}  R {fovOverlap.right:F1}  T {fovOverlap.top:F1}  B {fovOverlap.bottom:F1}");
		UI.Label($"Drawing {drawn} of {markers.Length} markers");
		if (UI.Toggle("Freeze culling", ref frozen) && frozen)
		{
			frozenTotal   = Device.DisplayFrustum;
			frozenOverlap = Device.DisplayFrustumOverlap;
			frozenHead    = Input.Head;
		}
		UI.WindowEnd();
	}

	static void DrawFOV(Pose pose, FOVInfo fov, Color color, float thickness)
	{
		if (fov.right <= fov.left) return;

		const float dist = 1;
		float  l  = MathF.Tan(fov.left   * Units.deg2rad) * dist;
		float  r  = MathF.Tan(fov.right  * Units.deg2rad) * dist;
		float  t  = MathF.Tan(fov.top    * Units.deg2rad) * dist;
		float  b  = MathF.Tan(fov.bottom * Units.deg2rad) * dist;
		Matrix at = pose.ToMatrix();
		Vec3   tl = at * V.XYZ(l, t, -dist);
		Vec3   tr = at * V.XYZ(r, t, -dist);
		Vec3   bl = at * V.XYZ(l, b, -dist);
		Vec3   br = at * V.XYZ(r, b, -dist);
		Lines.Add(tl, tr, color, thickness);
		Lines.Add(tr, br, color, thickness);
		Lines.Add(br, bl, color, thickness);
		Lines.Add(bl, tl, color, thickness);
	}

	// Draws the frustum's edges from 0.3m to 2m in front of where it was
	// taken, since its real near plane is right in front of the eyes.
	static void DrawFrustum(Frustum frustum, Pose head, Color color)
	{
		Plane near = frustum.near;
		Plane far  = frustum.far;
		near.d = -Vec3.Dot(near.normal, head.position + head.Forward * 0.3f);
		far .d = -Vec3.Dot(far .normal, head.position + head.Forward * 2);

		Plane[] sides  = { frustum.left, frustum.right };
		Plane[] levels = { frustum.top,  frustum.bottom };
		Plane[] caps   = { near, far };
		Vec3[]  pts    = new Vec3[8];
		for (int i = 0; i < 8; i++)
			pts[i] = Intersect(sides[i & 1], levels[(i >> 1) & 1], caps[i >> 2]);

		for (int c = 0; c < 2; c++)
		{
			int o = c * 4;
			Lines.Add(pts[o + 0], pts[o + 1], color, 0.004f);
			Lines.Add(pts[o + 1], pts[o + 3], color, 0.004f);
			Lines.Add(pts[o + 3], pts[o + 2], color, 0.004f);
			Lines.Add(pts[o + 2], pts[o + 0], color, 0.004f);
		}
		for (int i = 0; i < 4; i++)
			Lines.Add(pts[i], pts[i + 4], color, 0.004f);
	}

	static Vec3 Intersect(Plane a, Plane b, Plane c)
	{
		Vec3  bc  = Vec3.Cross(b.normal, c.normal);
		float det = Vec3.Dot(a.normal, bc);
		return -(bc * a.d + Vec3.Cross(c.normal, a.normal) * b.d + Vec3.Cross(a.normal, b.normal) * c.d) / det;
	}
}
