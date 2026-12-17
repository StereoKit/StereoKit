using StereoKit;
using System;

class TestMaterialConstant : ITest
{
	// Matches basic_shadow.hlsl's shadow_buffer.
	struct ShadowData
	{
		public Matrix shadowMapTransform;
		public Vec3   lightDirection;
		public float  shadowMapBias;
		public Vec3   lightColor;
		public float  shadowMapPixelSize;
	}
	struct TooSmall { public Vec4 value; }

	bool TestSetConstant()
	{
		Material                   mat   = new Material("Shaders/basic_shadow.hlsl");
		MaterialBuffer<ShadowData> data  = new MaterialBuffer<ShadowData>();
		MaterialBuffer<TooSmall>   small = new MaterialBuffer<TooSmall>();
		data .Set(new ShadowData { shadowMapTransform = Matrix.Identity, lightDirection = V.XYZ(0,-1,0), shadowMapBias = 0.01f, lightColor = V.XYZ(1,1,1), shadowMapPixelSize = 1/1024.0f });
		small.Set(new TooSmall   { value = new Vec4(1,1,1,1) });

		bool bound          =  mat.SetConstant("shadow_buffer", data);
		bool refusedSmall   = !mat.SetConstant("shadow_buffer", small);
		bool refusedGlobals = !mat.SetConstant("$Global",       data);
		data  = null;
		small = null;
		Log.Info($"SetConstant: bound {bound}, refused small {refusedSmall}, refused $Global {refusedGlobals}");

		// The material holds the buffer, so losing the last C# reference is fine.
		GC.Collect();
		GC.WaitForPendingFinalizers();

		return bound && refusedSmall && refusedGlobals;
	}

	public void Initialize() => Tests.Test(TestSetConstant);
	public void Shutdown  () { }
	public void Step      () { }
}
