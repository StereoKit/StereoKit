using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace StereoKit
{
	/// <summary>Copies a struct to native memory in its marshalled layout,
	/// like `Marshal.StructureToPtr`, but without allocating garbage for
	/// structs that don't need any conversion.</summary>
	internal static unsafe class StructCopy<T> where T : struct
	{
		// StructureToPtr boxes on every call, but bool and char need its conversions.
		private static readonly bool _direct = CanCopyDirect();

		private static bool CanCopyDirect()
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

		/// <param name="destination">Needs room for `Marshal.SizeOf` T.</param>
		public static void Write(in T data, IntPtr destination)
		{
			if (_direct) Unsafe.Write((void*)destination, data);
			else         Marshal.StructureToPtr(data, destination, false);
		}
	}
}
