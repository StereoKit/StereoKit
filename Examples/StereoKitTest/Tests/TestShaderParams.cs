using StereoKit;
using System;
using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential)]
struct ShaderParamsData
{
	public uint a_x;
	public uint a_y;
	public int b_x;
	public int b_y;
};

[StructLayout(LayoutKind.Sequential)]
struct ShaderParamsBools
{
	public bool x, y, z, w;
}

class TestShaderParams : ITest
{
	Material _material;

	bool SetDataRoundTrips()
	{
		Vec4 value = new Vec4(1, 2, 3, 4);
		_material.SetData("color", value);
		return _material.GetVector4("color").Equals(value);
	}

	// A C# bool is 1 byte, but shaders need 4.
	bool SetDataConvertsBools()
	{
		_material.SetData("color", new ShaderParamsBools { x = true, z = true, w = true });
		Vec4 result = _material.GetVector4("color");
		return BitConverter.SingleToInt32Bits(result.x) == 1
			&& BitConverter.SingleToInt32Bits(result.y) == 0
			&& BitConverter.SingleToInt32Bits(result.z) == 1
			&& BitConverter.SingleToInt32Bits(result.w) == 1;
	}

	bool SetDataDoesNotAllocate()
	{
		Vec4 value = new Vec4(1, 2, 3, 4);
		_material.SetData("color", value); // The first call does some one-time setup

		long before = GC.GetAllocatedBytesForCurrentThread();
		for (int i = 0; i < 10; i++) _material.SetData("color", value);
		return GC.GetAllocatedBytesForCurrentThread() == before;
	}

	public void Initialize()
	{
		_material = new Material(Shader.FromFile("shader_param_types.hlsl"));
		_material[MatParamName.DiffuseTex] = Tex.FromFile("test.png");
		_material["on_off"] = true;

		Tests.Test(SetDataRoundTrips);
		Tests.Test(SetDataConvertsBools);
		Tests.Test(SetDataDoesNotAllocate);
		_material["color"] = Color.White*0.5f;

		ShaderParamsData data = new ShaderParamsData{ a_x=1, a_y=2, b_x=3, b_y=4 };
		_material.SetData("data", data);

		_material.SetInt("id_set", 1,2,3,4);
		_material.SetUInt("id_set2", 1,2,3,4);
	}

	public void Shutdown() { }

	public void Step()
	{
		Mesh.Cube.Draw(_material, Matrix.Identity);
	}
}