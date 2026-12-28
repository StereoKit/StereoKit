using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>This is a chunk of memory that you can bind to a shader
	/// cbuffer by name. Bind it to every shader at once with
	/// `Renderer.SetGlobalBuffer`, or to a single Material with
	/// `Material.SetConstant`. StereoKit uses this to provide engine values
	/// to the shader, and you can also use this to drive graphical shader
	/// systems of your own!
	/// 
	/// For example, if your application has a custom lighting system, fog,
	/// wind, or some other system that multiple shaders might need to refer
	/// to, this is the perfect tool to use.
	/// 
	/// The type 'T' for this buffer must be a struct that uses the 
	/// `[StructLayout(LayoutKind.Sequential)]` attribute for proper copying.
	/// It should also match the layout of your equivalent cbuffer in the 
	/// shader file. Note that shaders often have [specific byte alignment](https://docs.microsoft.com/en-us/windows/win32/direct3dhlsl/dx-graphics-hlsl-packing-rules) 
	/// requirements! Example:
	/// 
	/// C#
	/// ```csharp
	///[StructLayout(LayoutKind.Sequential)]
	///struct WindData {
	///	   public Vec3  windDirection;
	///	   public float windStrength;
	///}
	///
	///MaterialBuffer&lt;WindData&gt; windBuffer = new MaterialBuffer&lt;WindData&gt;();
	///Renderer.SetGlobalBuffer("wind_data", windBuffer);
	///windBuffer.Set(new WindData { windDirection = V.XYZ(1,0,0), windStrength = 0.5f });
	/// ```
	/// 
	/// HLSL
	/// ```c
	///cbuffer wind_data {
	///	   float3 wind_direction;
	///	   float  wind_strength;
	///}
	/// ```
	/// </summary>
	/// <typeparam name="T">a struct that uses the 
	/// `[StructLayout(LayoutKind.Sequential)]` attribute for proper copying
	/// </typeparam>
	public class MaterialBuffer<T> : IAsset where T : struct
	{
		internal IntPtr _inst;
		private  IntPtr _localMemory;

		// StructureToPtr boxes on every call, but bool and char need its conversions.
		private static readonly bool _directCopy = CanCopyDirect();

		private static unsafe bool CanCopyDirect()
		{
			int size = Unsafe.SizeOf<T>();
			if (RuntimeHelpers.IsReferenceOrContainsReferences<T>() || size != Marshal.SizeOf(typeof(T)))
				return false;

			// Filled in while boxed, since copying a T can drop its padding bytes.
			object     pattern = default(T);
			Span<byte> src     = MemoryMarshal.AsBytes(MemoryMarshal.CreateSpan(ref Unsafe.Unbox<T>(pattern), 1));
			// No 0s or 1s, those would survive as a bool.
			for (int i = 0; i < size; i++) src[i] = (byte)(2 + i % 251);

			byte* dst = stackalloc byte[size];
			new Span<byte>(dst, size).Clear();
			Marshal.StructureToPtr<object>(pattern, (IntPtr)dst, false);
			return src.SequenceEqual(new Span<byte>(dst, size));
		}

		/// <summary>Gets or sets the unique identifier of this asset resource!
		/// This can be helpful for debugging, managing your assets, or finding
		/// them later on!</summary>
		public string Id
		{
			get => Marshal.PtrToStringUTF8(NativeAPI.asset_get_id(_inst));
			set => NativeAPI.asset_set_id(_inst, value);
		}

		/// <summary>Create a new global MaterialBuffer bound to the register
		/// slot id. All shaders will have access to the data provided via
		/// this instance's `Set`.</summary>
		/// <param name="registerSlot">Valid values are 3-16. This is the
		/// register id that this data will be bound to. In HLSL, you'll see
		/// the slot id for '3' indicated like this `: register(b3)`</param>
		[Obsolete("Use empty constructor, and call Renderer.SetGlobalBuffer instead! This will be removed in a future version.")]
		public MaterialBuffer(int registerSlot) {
			if (!(typeof(T).IsLayoutSequential || typeof(T).IsExplicitLayout))
				throw new NotSupportedException("MaterialBuffer's data type must have a '[StructLayout(LayoutKind.Sequential)]' attribute for proper copying! Explicit would work too.");

			int size     = Marshal.SizeOf(typeof(T));
			_localMemory = Marshal.AllocHGlobal(size);
			_inst        = NativeAPI.material_buffer_create(size);
			if (_inst == IntPtr.Zero)
				throw new ArgumentException("Bad slot id, see log.");
			else
				Renderer.SetGlobalBuffer(registerSlot, this);
		}

		/// <summary>Creates a new MaterialBuffer sized to fit `T`. It isn't
		/// bound to anything yet, so pass it to `Renderer.SetGlobalBuffer`
		/// to share it with every shader by cbuffer name, or to
		/// `Material.SetConstant` for a single Material.</summary>
		public MaterialBuffer()
		{
			if (!(typeof(T).IsLayoutSequential || typeof(T).IsExplicitLayout))
				throw new NotSupportedException("MaterialBuffer's data type must have a '[StructLayout(LayoutKind.Sequential)]' attribute for proper copying! Explicit would work too.");

			int size     = Marshal.SizeOf(typeof(T));
			_localMemory = Marshal.AllocHGlobal(size);
			_inst        = NativeAPI.material_buffer_create(size);
		}

		/// <summary>Release reference to the StereoKit asset.</summary>
		~MaterialBuffer()
		{
			Marshal.FreeHGlobal(_localMemory);
			if (_inst != IntPtr.Zero)
				NativeAPI.assets_releaseref_threadsafe(_inst);
		}

		/// <summary>This will upload your data to the GPU for shaders to use.
		/// </summary>
		/// <param name="data">The data you wish to upload to the GPU.</param>
		public unsafe void Set(in T data)
		{
			if (_directCopy) Unsafe.Write((void*)_localMemory, data);
			else             Marshal.StructureToPtr(data, _localMemory, false);
			NativeAPI.material_buffer_set_data(_inst, _localMemory);
		}
	}
}
