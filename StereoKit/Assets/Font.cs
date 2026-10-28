using System;
using System.Runtime.InteropServices;

namespace StereoKit {
	/// <summary>This class represents a text font asset! On the back-end, this asset
	/// is composed of a texture with font characters rendered to it, and a list of
	/// data about where, and how large those characters are on the texture.
	/// 
	/// This asset is used anywhere that text shows up, like in the UI or Text classes!
	/// </summary>
	public class Font : IAsset
	{
		internal IntPtr _inst;

		/// <summary>Gets or sets the unique identifier of this asset resource!
		/// This can be helpful for debugging, managing your assets, or finding
		/// them later on!</summary>
		public string Id
		{
			get => Marshal.PtrToStringAnsi(NativeAPI.font_get_id(_inst));
			set => NativeAPI.font_set_id(_inst, value);
		}

		internal Font(IntPtr font)
		{
			_inst = font;
			if (_inst == IntPtr.Zero)
				Log.Err("Received an empty font!");
		}
		/// <summary>Release reference to the StereoKit asset.</summary>
		~Font()
		{
			if (_inst != IntPtr.Zero)
				NativeAPI.assets_releaseref_threadsafe(_inst);
		}

		/// <summary>Searches the asset list for a font with the given Id, returning null if
		/// none is found.</summary>
		/// <param name="fontId">Id of the font you're looking for.</param>
		/// <returns>An existing font asset, or null if none is found.</returns>
		public static Font Find(string fontId)
		{
			IntPtr fontInst = NativeAPI.font_find(fontId);
			if (fontInst == IntPtr.Zero)
			{
				Log.Warn($"Couldn't find a font named {fontId}");
				return null;
			}
			return new Font(fontInst);
		}

		/// <summary>Loads a font and creates a font asset from it. Only .ttf,
		/// .otf and .ttc files work, and for a .ttc only the first font in
		/// the collection is used. Relative paths look in the Assets folder,
		/// like other assets.
		///
		/// Loading the same list of files again returns the same font asset,
		/// so changes to the files on disk won't be picked up. The font's Id
		/// is a hash of the list rather than a filename, so Font.Find won't
		/// find it by filename.</summary>
		/// <param name="fontFiles">A list of file addresses for the font! For
		/// example: 'C:/Windows/Fonts/segoeui.ttf'. If a glyph is not found,
		/// StereoKit will look in the next font file in the list.</param>
		/// <returns>A font from the given files, or null if all of the files
		/// failed to load properly! If any of the given files loads, this
		/// font will be a valid asset, and the failed files are skipped.
		/// </returns>
		public static Font FromFile(params string[] fontFiles)
		{
			IntPtr inst = NativeAPI.font_create_files(fontFiles, fontFiles.Length);
			return inst == IntPtr.Zero ? null : new Font(inst);
		}

		/// <summary>Loads a font from a CSS-like list of font family names,
		/// like "Segoe UI, Arial, sans-serif". Family names are looked up in
		/// the operating system's fonts, names that aren't found are skipped,
		/// and later fonts fill in glyphs the earlier ones are missing.
		/// Asking for the same list again returns the same font asset.
		///
		/// The list can also hold `builtin` (case-sensitive) for StereoKit's
		/// bundled Aileron font, and font files. Any entry with a '/' or '\'
		/// in it, or ending in .ttf, .otf or .ttc, is treated as a file path.
		/// Builtin and file entries at the start of the list come before the
		/// family names, and any that come after the first family name are
		/// used after them.</summary>
		/// <param name="fontFamily">List of font family names separated by
		/// commas (,), similar to a list of names CSS allows. This can mix in
		/// `builtin` and font file paths too.</param>
		/// <returns>A font from the given font family names. If none of them
		/// match a usable font, this falls back to StereoKit's builtin font.
		/// This is only null if fontFamily is null or empty.</returns>
		public static Font FromFamily(string fontFamily)
		{
			IntPtr inst = NativeAPI.font_create_family(fontFamily);
			return inst == IntPtr.Zero ? null : new Font(inst);
		}

		/// <inheritdoc cref="StereoKit.Default.Font" />
		public static Font Default => StereoKit.Default.Font;
	}
}