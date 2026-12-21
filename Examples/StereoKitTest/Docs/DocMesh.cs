using StereoKit;

class DocMesh : ITest
{
	/// :CodeSample: Mesh Mesh.FromFile
	/// ### Loading an SVG as a Mesh
	/// `Mesh.FromFile` loads in the background and returns right away, so
	/// the Mesh just draws nothing until it's ready. SVG art lands in the
	/// vertex colors, so draw it with a Material that reads them, like
	/// `Material.Unlit`. The Mesh faces -Z, so point that at the viewer.
	Mesh logo = Mesh.FromFile("StereoKitWideLight.svg");

	void StepLogo()
	{
		Vec3 at = new Vec3(0, 0.2f, -0.5f);
		logo.Draw(Material.Unlit, Matrix.TRS(at, Quat.LookAt(at, Input.Head.position), 0.1f));
	}
	/// :End:

	/// :CodeSample: Mesh.SetSkin Mesh.Copy Mesh.UpdateSkin
	/// ### CPU skinning a Mesh
	/// Here's a strip that bends in the middle, driven by two bones. Skin
	/// data goes on a source Mesh once, then each animated copy gets its
	/// own `Copy`, since `UpdateSkin` changes the vertex buffer in place.
	/// Both bones rest at the origin here, so bone 1's palette transform
	/// is just the bend around that point.
	Mesh strip0;
	Mesh strip1;

	void InitSkin()
	{
		Mesh     source = Mesh.GeneratePlane(new Vec2(0.05f, 0.3f), Vec3.Forward, Vec3.Up, 8, true);
		Vertex[] verts  = source.GetVerts();

		// The bottom of the strip follows bone 0, the top follows bone 1,
		// with a blend between them across the middle.
		ushort[] boneIds = new ushort[verts.Length * 4];
		Vec4[]   weights = new Vec4  [verts.Length];
		for (int i = 0; i < verts.Length; i++)
		{
			float top = System.Math.Clamp(verts[i].pos.y / 0.1f + 0.5f, 0, 1);
			boneIds[i * 4 + 0] = 0;
			boneIds[i * 4 + 1] = 1;
			weights[i] = new Vec4(1 - top, top, 0, 0);
		}
		Matrix[] restPose = { Matrix.Identity, Matrix.Identity };
		source.SetSkin(boneIds, weights, restPose);

		strip0 = source.Copy();
		strip1 = source.Copy();
	}

	void StepSkin()
	{
		float bend = SKMath.Sin(Time.Totalf) * 60;
		strip0.UpdateSkin(new Matrix[] { Matrix.Identity, Matrix.R(0, 0,  bend) });
		strip1.UpdateSkin(new Matrix[] { Matrix.Identity, Matrix.R(0, 0, -bend) });

		strip0.Draw(Material.Default, Matrix.T(-0.1f, 0, -0.5f));
		strip1.Draw(Material.Default, Matrix.T( 0.1f, 0, -0.5f));
	}
	/// :End:

	bool tested;
	public void Initialize() => InitSkin();
	public void Shutdown  () { }
	public void Step()
	{
		StepLogo();
		StepSkin();

		// The test harness blocks on all assets after Initialize, so the
		// logo has finished loading by now.
		if (tested) return;
		tested = true;
		Tests.Test(() => logo  .AssetState == AssetState.Loaded && logo.VertCount > 0);
		Tests.Test(() => strip0.HasSkin && strip1.HasSkin && strip0.VertCount == strip1.VertCount);
	}
}
