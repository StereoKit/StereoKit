using System;
using System.Runtime.InteropServices;
using System.Text;

namespace StereoKit
{
	/// <summary>A shader is a piece of code that runs on the GPU, and 
	/// determines how model data gets transformed into pixels on screen! 
	/// It's more likely that you'll work more directly with Materials, which 
	/// shaders are a subset of.
	/// 
	/// In StereoKit, a Shader is precompiled shader code (a .sks file) that
	/// gets loaded once, and then shared by any Materials and Computes that
	/// use it. You'll mostly just load one and hand it to a Material, there
	/// isn't much else to do with this class directly.</summary>
	public class Shader : IAsset
	{
		internal IntPtr _inst;

		/// <summary>Gets or sets the unique identifier of this asset resource!
		/// This can be helpful for debugging, managing your assets, or finding
		/// them later on!</summary>
		public string Id
		{
			get => Marshal.PtrToStringAnsi(NativeAPI.shader_get_id(_inst));
			set => NativeAPI.shader_set_id(_inst, value);
		}

		/// <summary>The name of the shader, provided in the shader file 
		/// itself. Not the filename or id.</summary>
		public string Name => Marshal.PtrToStringAnsi(NativeAPI.shader_get_name(_inst));

		internal Shader(IntPtr shader)
		{
			_inst = shader;
			if (_inst == IntPtr.Zero)
				Log.Err("Received an empty shader!");
		}
		/// <summary>Release reference to the StereoKit asset.</summary>
		~Shader()
		{
			if (_inst != IntPtr.Zero)
				NativeAPI.assets_releaseref_threadsafe(_inst);
		}

		/// <summary>Creates a shader asset from a precompiled StereoKit
		/// Shader file stored as bytes!</summary>
		/// <param name="data">A precompiled StereoKit Shader file as bytes.
		/// </param>
		/// <returns>A shader from the given data, or null if it failed to 
		/// load/compile.</returns>
		public static Shader FromMemory(in byte[] data)
		{
			IntPtr inst = NativeAPI.shader_create_mem(data, (UIntPtr)data.Length);
			return inst == IntPtr.Zero ? null : new Shader(inst);
		}

		/// <summary>Loads a shader from a precompiled StereoKit Shader 
		/// (.sks) file! HLSL files can be compiled using the skshaderc tool
		/// included in the NuGet package. This should be taken care of by
		/// MsBuild automatically, but you may need to ensure your HLSL file
		/// is a &lt;SKShader /&gt; item type in the .csproj for this to 
		/// work. You can also compile with the command line app manually if
		/// you're compiling/distributing a shader some other way! </summary>
		/// <param name="file">Path to a precompiled StereoKit Shader file!
		/// If this doesn't end with .sks, StereoKit adds it for you, so
		/// "shader.hlsl" loads "shader.hlsl.sks". This path is also the
		/// Shader's id, and loading the same path again returns the Shader
		/// that's already loaded, so this can't reload an edited file.
		/// </param>
		/// <returns>A shader from the given file, or null if it failed to 
		/// load/compile.</returns>
		public static Shader FromFile(string file)
		{
			IntPtr inst = NativeAPI.shader_create_file(file);
			return inst == IntPtr.Zero ? null : new Shader(inst);
		}
		/// <summary>Looks for a Shader asset that's already loaded, matching 
		/// the given id! Shaders loaded with `FromFile` use the filename you
		/// passed as their id, and `FromMemory` gives them an auto-generated
		/// one, unless you set the id yourself.</summary>
		/// <param name="shaderId">For shaders loaded from file, this'll be 
		/// the filename passed to `FromFile`.</param>
		/// <returns>The Shader with a matching id, or null if none is
		/// found.</returns>
		public static Shader Find(string shaderId)
		{
			IntPtr inst = NativeAPI.shader_find(shaderId);
			return inst == IntPtr.Zero ? null : new Shader(inst);
		}

		/// <inheritdoc cref="StereoKit.Default.Shader" />
		public static Shader Default => StereoKit.Default.Shader;
		/// <inheritdoc cref="StereoKit.Default.ShaderPbr" />
		public static Shader PBR => StereoKit.Default.ShaderPbr;
		/// <inheritdoc cref="StereoKit.Default.ShaderPbrClip" />
		public static Shader PBRClip => StereoKit.Default.ShaderPbrClip;
		/// <inheritdoc cref="StereoKit.Default.ShaderUI" />
		public static Shader UI => StereoKit.Default.ShaderUI;
		/// <inheritdoc cref="StereoKit.Default.ShaderUIBox" />
		public static Shader UIBox => StereoKit.Default.ShaderUIBox;
		/// <inheritdoc cref="StereoKit.Default.ShaderUnlit" />
		public static Shader Unlit => StereoKit.Default.ShaderUnlit;
		/// <inheritdoc cref="StereoKit.Default.ShaderUnlitClip" />
		public static Shader UnlitClip => StereoKit.Default.ShaderUnlitClip;
	}
}
