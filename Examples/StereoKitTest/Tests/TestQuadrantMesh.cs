using StereoKit;

class TestQuadrantMesh : ITest
{
	// A corner resolution of 1 used to divide by zero (DOCS-007), now it
	// means sharp corners.
	bool TestResolutionOne()
	{
		Mesh mesh = UI.GenQuadrantMesh(UICorner.All, 0.01f, 1, false,
			new UILathePt { pt = V.XY(0, -0.5f), color = Color32.White, normal = V.XY(0, 1), connectNext = true },
			new UILathePt { pt = V.XY(1, -0.5f), color = Color32.White, normal = V.XY(0, 1), connectNext = false });

		Vec3 dims = mesh.Bounds.dimensions;
		return mesh.VertCount > 0
			&& float.IsFinite(dims.x) && float.IsFinite(dims.y) && float.IsFinite(dims.z)
			&& dims.x > 0;
	}

	public void Initialize() => Tests.Test(TestResolutionOne);
	public void Shutdown  () { }
	public void Step      () { }
}
