using StereoKit;

class DocMatrix : ITest
{
	static bool TestMatrixOrder()
	{
		/// :CodeSample: Matrix Matrix.S Matrix.R Matrix.T Matrix.TRS Matrix.Transform Matrix.Inverse
		/// ### Building and combining transforms
		/// StereoKit's Matrix multiplication applies the left side first, so
		/// `S * R * T` scales, then rotates, then moves. That's the reverse of
		/// many math references, which write it as T*R*S! The same rule means
		/// `childLocal * parent` puts a child into its parent's space.
		Matrix scale     = Matrix.S(0.5f);
		Matrix rotate    = Matrix.R(0, 90, 0);
		Matrix translate = Matrix.T(0, 1, -0.5f);

		// These two are the same transform, TRS is just a handy shortcut.
		Matrix transform = scale * rotate * translate;
		Matrix trs       = Matrix.TRS(new Vec3(0, 1, -0.5f), Quat.FromAngles(0, 90, 0), 0.5f);

		// A point 1m along the object's +X axis, moved into world space.
		// The scale halves it, and the 90 degree yaw turns +X into -Z, so
		// this lands at (0, 1, -1).
		Vec3 worldPt = transform.Transform(new Vec3(1, 0, 0));

		// The inverse goes the other way, from world space back into the
		// object's space, so this is (1, 0, 0) again.
		Vec3 localPt = transform.Inverse.Transform(worldPt);

		// Parent and child, where the child sits 0.2m above its parent.
		Matrix parent     = Matrix.T(1, 0, 0);
		Matrix childLocal = Matrix.T(0, 0.2f, 0);
		Matrix childWorld = childLocal * parent; // Translation is (1, 0.2, 0)
		/// :End:

		Vec3 trsPt = trs.Transform(new Vec3(1, 0, 0));
		Log.Info($"Matrix order: world {worldPt} (expected 0,1,-1), local {localPt} (expected 1,0,0), trs {trsPt}, child {childWorld.Translation} (expected 1,0.2,0)");
		return Vec3.InRadius(worldPt,                new Vec3(0, 1,    -1), 0.001f)
			&& Vec3.InRadius(localPt,                new Vec3(1, 0,     0), 0.001f)
			&& Vec3.InRadius(trsPt,                  worldPt,               0.001f)
			&& Vec3.InRadius(childWorld.Translation, new Vec3(1, 0.2f,  0), 0.001f);
	}

	public void Initialize() => Tests.Test(TestMatrixOrder);
	public void Shutdown  () { }
	public void Step      () { }
}
