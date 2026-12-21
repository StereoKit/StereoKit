using StereoKit;

class TestMesh : ITest
{
	Mesh meshEmpty;
	Mesh meshSync;
	Mesh meshAsync;
	Mesh meshAsyncBounds;
	Mesh meshGenerated;
	Mesh meshSyncLater;
	bool onLoadedFired   = false;
	bool syncLaterFired  = false;
	bool asyncChecked    = false;
	int  framesSinceRequest = 0;
	int  frameToLoaded      = -1;
	int  frameToCallback    = -1;

	static Vertex[] MakeQuadVerts() => new Vertex[] {
		new Vertex(new Vec3(-0.5f, -0.5f, 0), new Vec3(0, 0, -1)),
		new Vertex(new Vec3( 0.5f, -0.5f, 0), new Vec3(0, 0, -1)),
		new Vertex(new Vec3( 0.5f,  0.5f, 0), new Vec3(0, 0, -1)),
		new Vertex(new Vec3(-0.5f,  0.5f, 0), new Vec3(0, 0, -1)),
	};
	static uint[] MakeQuadInds() => new uint[] { 2, 1, 0, 3, 2, 0 };

	public void Initialize()
	{
		meshEmpty = new Mesh();

		meshSync = new Mesh(MakeQuadVerts(), MakeQuadInds());

		// Async upload — no BlockForPriority so we can measure real
		// frame timing in Step.
		meshAsync = new Mesh(MakeQuadVerts(), MakeQuadInds(), MeshData.Async);
		meshAsync.OnLoaded += m => onLoadedFired = true;

		meshAsyncBounds = new Mesh(MakeQuadVerts(), MakeQuadInds(), MeshData.CalcBounds | MeshData.Async);

		meshGenerated = Mesh.GenerateSphere(0.5f);

		// Filled synchronously after subscribing, OnLoaded should still fire.
		meshSyncLater = new Mesh();
		meshSyncLater.OnLoaded += m => syncLaterFired = true;
		meshSyncLater.SetData(MakeQuadVerts(), MakeQuadInds());

		// Synchronous tests can run immediately
		Tests.Test(TestEmptyMeshState);
		Tests.Test(TestSyncUpload);
		Tests.Test(TestGeneratedMeshState);
		Tests.Test(TestCollisionAfterEdit);
		Tests.Test(TestMemoryId);
	}

	// FromMemory's id is the cache key, like Model.FromMemory.
	bool TestMemoryId()
	{
		byte[] svg   = System.Text.Encoding.UTF8.GetBytes("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 10 10'><rect width='10' height='10'/></svg>");
		Mesh   first = Mesh.FromMemory("test/mem_id.svg",  svg);
		Mesh   again = Mesh.FromMemory("test/mem_id.svg",  svg);
		Mesh   other = Mesh.FromMemory("test/mem_id2.svg", svg);
		return first.Id == "test/mem_id.svg" && again.Id == first.Id && other.Id != first.Id;
	}

	bool TestCollisionAfterEdit()
	{
		Mesh mesh = new Mesh(MakeQuadVerts(), MakeQuadInds());
		Ray  ray  = new Ray(V.XYZ(0, 0, -1), V.XYZ(0, 0, 1));
		if (!mesh.Intersect(ray, out Vec3 at) || Vec3.Distance(at, V.XYZ(0, 0, 0)) > 0.001f)
			return false;

		// Collision data was built by the first intersect, moving the verts
		// has to rebuild it.
		Vertex[] moved = MakeQuadVerts();
		for (int i = 0; i < moved.Length; i++) moved[i].pos.z = -0.5f;
		mesh.SetVerts(moved);
		if (!mesh.Intersect(ray, out at) || Vec3.Distance(at, V.XYZ(0, 0, -0.5f)) > 0.001f)
			return false;
		return true;
	}

	bool TestEmptyMeshState()
	{
		if (meshEmpty.AssetState != AssetState.None)
			return false;
		if (meshEmpty.IndCount != 0)
			return false;
		return true;
	}

	bool TestSyncUpload()
	{
		if (meshSync.AssetState != AssetState.Loaded)
			return false;
		if (meshSync.VertCount != 4)
			return false;
		if (meshSync.IndCount != 6)
			return false;
		if (meshSync.Bounds.dimensions.x <= 0)
			return false;
		return true;
	}

	bool TestGeneratedMeshState()
	{
		if (meshGenerated.AssetState != AssetState.Loaded)
			return false;
		if (meshGenerated.VertCount <= 0)
			return false;
		return true;
	}

	bool TestAsyncUpload()
	{
		if (meshAsync.AssetState != AssetState.Loaded)
			return false;
		if (meshAsync.VertCount != 4)
			return false;
		if (meshAsync.IndCount != 6)
			return false;
		return true;
	}

	bool TestAsyncBounds()
	{
		if (meshAsyncBounds.AssetState != AssetState.Loaded)
			return false;
		if (meshAsyncBounds.Bounds.dimensions.x <= 0)
			return false;
		return true;
	}

	bool TestOnLoadedCallback() => onLoadedFired;

	public void Step()
	{
		framesSinceRequest++;
		if (frameToLoaded < 0 && meshAsync.AssetState == AssetState.Loaded)
			frameToLoaded = framesSinceRequest;
		if (frameToCallback < 0 && onLoadedFired)
			frameToCallback = framesSinceRequest;

		// Keep the test alive until async loads complete
		if (!asyncChecked)
			Tests.RunContinue();

		// Once the callback has fired, run all async tests and log timing
		if (!asyncChecked && frameToCallback >= 0) {
			asyncChecked = true;
			Log.Info($"Async mesh upload: AssetState.Loaded at frame {frameToLoaded}, OnLoaded callback at frame {frameToCallback}");
			Tests.Test(TestAsyncUpload);
			Tests.Test(TestAsyncBounds);
			Tests.Test(TestOnLoadedCallback);
			Tests.Test(() => syncLaterFired);
		}

		float spacing = 0.15f;
		Quat facing = Quat.LookDir(0, 0, 1);
		meshEmpty       .Draw(Default.Material, Matrix.TR(-spacing*2, 0, -0.5f, facing));
		meshSync        .Draw(Default.Material, Matrix.TRS(V.XYZ(-spacing, 0, -0.5f), facing, 0.1f));
		meshAsync       .Draw(Default.Material, Matrix.TRS(V.XYZ(0, 0, -0.5f), facing, 0.1f));
		meshAsyncBounds .Draw(Default.Material, Matrix.TRS(V.XYZ(spacing, 0, -0.5f), facing, 0.1f));
		meshGenerated   .Draw(Default.Material, Matrix.TRS(V.XYZ(spacing*2, 0, -0.5f), facing, 0.1f));
	}

	public void Shutdown()
	{
		if (!asyncChecked)
			Tests.Fail("TestMesh: async tests never ran! Mesh may not have finished loading in time.");
	}
}
