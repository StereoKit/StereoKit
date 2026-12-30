using StereoKit;
using System;
using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential)]
struct MaterialBufferStruct
{
	public Vec3  point;
	public float scale;
}

class TestMaterialBuffer : ITest
{
	MaterialBuffer<MaterialBufferStruct> testBuffer;

	bool MaterialBufferTest()
	{
		MaterialBufferStruct data = new MaterialBufferStruct {
			point = Vec3.One,
			scale = 2
		};

		try
		{ 
			testBuffer = new MaterialBuffer<MaterialBufferStruct>();
			testBuffer.Set(data);
			Renderer.SetGlobalBuffer("material_buffer_test", testBuffer);
		} 
		catch (Exception e)
		{
			Log.Err(e.ToString());
			return false;
		}
		return true;
	}

	bool SetDoesNotAllocate()
	{
		MaterialBuffer<MaterialBufferStruct> buffer = new MaterialBuffer<MaterialBufferStruct>();
		MaterialBufferStruct                 data   = new MaterialBufferStruct { point = Vec3.One, scale = 2 };
		buffer.Set(data); // The first call does some one-time setup

		long before = GC.GetAllocatedBytesForCurrentThread();
		for (int i = 0; i < 10; i++) buffer.Set(data);
		return GC.GetAllocatedBytesForCurrentThread() == before;
	}

	public void Initialize()
	{
		Tests.Test(MaterialBufferTest);
		Tests.Test(SetDoesNotAllocate);
	}

	public void Shutdown() {
		Renderer.SetGlobalBuffer("material_buffer_test", null);
	}
	public void Step() { }
}