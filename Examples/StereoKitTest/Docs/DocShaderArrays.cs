using StereoKit;
using System.Runtime.InteropServices;

class DocShaderArrays : ITest
{
	/// :CodeSample: Material.SetData Material
	/// ### Assigning an array in a Shader
	/// With a little C# marshalling, `Material.SetData` can fill a whole
	/// shader array in one call! StereoKit copies your bytes as-is, without
	/// adding cbuffer padding, so stick to 16 byte elements like `float4`.
	/// A `float2` or `float3` array gets padded out to 16 bytes per element
	/// in the shader, so it won't line up with a tightly packed C# array.
	// This struct matches a shader parameter of `float4 offsets[10];`
	[StructLayout(LayoutKind.Sequential)]
	struct ShaderData
	{
		[MarshalAs(UnmanagedType.ByValArray, SizeConst = 10)]
		public Vec4[] offsets;
	}
	
	Material arrayMaterial = null;
	public void Initialize()
	{
		ShaderData shaderData = new ShaderData();
		shaderData.offsets = new Vec4[10] {
			V.XYZW(0,0,0,0),
			V.XYZW(0.2f,0,0,0),
			V.XYZW(0.4f,0,0,0),
			V.XYZW(0.4f,0.2f,0,0),
			V.XYZW(0.4f,0.4f,0,0),
			V.XYZW(0.4f,0.6f,0,0),
			V.XYZW(0.2f,0.6f,0,0),
			V.XYZW(0,0.6f,0,0),
			V.XYZW(0,0.4f,0,0),
			V.XYZW(0,0.2f,0,0)};
		
		arrayMaterial = new Material(Shader.FromFile("shader_arrays.hlsl"));
		arrayMaterial[MatParamName.DiffuseTex] = Tex.FromFile("test.png");
		arrayMaterial.SetData<ShaderData>("offsets", shaderData);
	}
	/// :End:

	public void Shutdown() { }
	public void Step()
		=> Mesh.Cube.Draw(arrayMaterial, Matrix.TS(0, 0, -0.5f, 0.1f));
}