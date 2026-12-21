using StereoKit;
using System.Runtime.InteropServices;

class DocMaterialBuffer : ITest
{
	/// :CodeSample: MaterialBuffer MaterialBuffer.Set Renderer.SetGlobalBuffer Material.SetConstant
	/// ### Sharing data with every shader
	/// A `MaterialBuffer` sends a struct of your own to a shader's
	/// `cbuffer`. Binding it with `Renderer.SetGlobalBuffer` makes it
	/// visible to every shader with a `cbuffer` of the same name, which is
	/// great for things like wind or fog. The C# struct needs a sequential
	/// layout that matches the HLSL one, and no `register()` is needed on
	/// the HLSL side, the name is what connects them:
	/// ```hlsl
	/// cbuffer wind_data {
	/// 	float3 wind_direction;
	/// 	float  wind_strength;
	/// };
	/// ```
	/// To give one Material its own data instead of the global one, use
	/// `material.SetConstant("wind_data", buffer)`.
	[StructLayout(LayoutKind.Sequential)]
	struct WindData
	{
		public Vec3  windDirection;
		public float windStrength;
	}

	MaterialBuffer<WindData> windBuffer;

	public void Initialize()
	{
		windBuffer = new MaterialBuffer<WindData>();
		Renderer.SetGlobalBuffer("wind_data", windBuffer);
	}

	public void Step()
	{
		// Data can change every frame, and shaders see it when the frame
		// renders.
		windBuffer.Set(new WindData {
			windDirection = V.XYZ(1, 0, 0),
			windStrength  = 0.5f + 0.5f * SKMath.Sin(Time.Totalf) });
	}

	public void Shutdown()
	{
		Renderer.SetGlobalBuffer("wind_data", null);
	}
	/// :End:
}
