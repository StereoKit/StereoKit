using StereoKit;

class DocMaterialVariant : ITest
{
	public void Initialize()
	{
		/// :CodeSample: Material.SetVariant Material.GetVariant Material.ResetParam
		/// ### Sharing a variant between Materials
		/// A variant is a shared Material that says how to draw a pass.
		/// Whatever it leaves unset is filled in by the Material being drawn.
		/// These draw when a pass asks for them, like `Renderer.RenderTo` with
		/// a `RenderSettings.materialVariant` of `VariantOutline`.
		const int VariantOutline = 1;

		Material outline = new Material(Shader.Unlit);
		outline.FaceCull = Cull.Front;

		Material apple = Material.PBR.Copy();
		Material lemon = Material.PBR.Copy();
		apple[MatParamName.ColorTint] = new Color(1, 0, 0);
		lemon[MatParamName.ColorTint] = new Color(1, 1, 0);

		// Both use the same variant. It has no color set, so the outlines
		// are red and yellow, from the apple and lemon.
		apple.SetVariant(VariantOutline, outline);
		lemon.SetVariant(VariantOutline, outline);

		// Values set on the variant win, so now both outlines are white.
		outline[MatParamName.ColorTint] = Color.White;

		// To change just one, give it a variant of its own. The lemon's
		// outline is now green, and the apple's is still white.
		Material lemonOutline = lemon.GetVariant(VariantOutline).Copy();
		lemonOutline[MatParamName.ColorTint] = new Color(0, 1, 0);
		lemon.SetVariant(VariantOutline, lemonOutline);

		// Un-setting the color lets the apple's red show through again.
		outline.ResetParam("color");
		/// :End:

		Tests.Test(() => outline     .GetVector4("color").x == 1
		              && lemonOutline.GetVector4("color").x == 0);
	}

	public void Shutdown() { }
	public void Step() { }
}
