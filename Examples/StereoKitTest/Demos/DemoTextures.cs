// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2019-2023 Nick Klingensmith
// Copyright (c) 2023 Qualcomm Technologies, Inc.

using StereoKit;

class DemoTextures : ITest
{
	string title       = "Procedural Textures";
	string description = "Here's a quick sample of procedurally assembling a texture!";

	Material exampleMaterial = Material.Default.Copy();
	Mesh     quad            = Mesh.GeneratePlane(new Vec2(.4f,.4f), -Vec3.Forward, Vec3.Up);

	public void Initialize()
	{
		/// :CodeSample: Tex.FromColors Tex.SetColors
		/// ### Creating a texture procedurally
		/// It's pretty easy to create an array of colors, and
		/// just turn that into a texture! Here, we're
		/// building a simple grid texture, like so:
		/// 
		/// ![Procedural Texture]({{site.url}}/img/screenshots/ProceduralTexture.jpg)
		/// 
		/// For a texture you update over time, create it once with
		/// `new Tex(TexType.ImageNomips | TexType.Dynamic, TexFormat.Rgba32)`
		/// and call `SetColors` with new pixels each time. Dynamic
		/// textures are never compressed, and `ImageNomips` skips
		/// generating mip-maps, both of which can be costly when done
		/// often.
		// Allocate memory for the pixels we'll fill in, powers
		// of two are always best for textures, since this makes
		// things like generating mip-maps easier.
		int width  = 128;
		int height = 128;
		Color32[] colors = new Color32[width*height];

		// Create a color for the base of the grid, and the
		// lines of the grid
		Color32 baseColor    = Color.HSV(0.6f,0.1f,0.25f);
		Color32 lineColor    = Color.HSV(0.6f,0.05f,1);
		Color32 subLineColor = Color.HSV(0.6f,0.05f,.6f);

		// Loop through each pixel
		for (int y = 0; y < height; y++) {
		for (int x = 0; x < width;  x++) {
			// If the pixel's x or y value is a multiple of 64, or 
			// if it's adjacent to a multiple of 128, then we 
			// choose the line color! Otherwise, we use the base.
			if (x % 128 == 0 || (x+1)%128 == 0 || (x-1)%128 == 0 ||
				y % 128 == 0 || (y+1)%128 == 0 || (y-1)%128 == 0)
				colors[x+y*width] = lineColor;
			else if (x % 64 == 0 || y % 64 == 0)
				colors[x+y*width] = subLineColor;
			else
				colors[x+y*width] = baseColor;
		} }

		// Turn the pixels into a texture! Compression would blur
		// thin grid lines like these, so this one opts out.
		Tex gridTex = Tex.FromColors(colors, width, height, TexData.Srgb | TexData.CompressNone);

		// Use point sampling to ensure that the grid lines are
		// crisp and sharp, not blended with the pixels around it.
		gridTex.SampleMode = TexSample.Point;
		/// :End:

		/// :CodeSample: Material MatParamName
		/// ### Material parameter access
		/// Material does have an array operator overload for setting 
		/// shader parameters really quickly! You can do this with strings
		/// representing shader parameter names, or use the MatParamName
		/// enum for compile safety.
		exampleMaterial[MatParamName.DiffuseTex  ] = gridTex;
		exampleMaterial[MatParamName.TexTransform] = new Vec4(0,0,2,2);
		/// :End:
	}

	public void Shutdown() { }

	public void Step()
	{
		Tests.Screenshot("ProceduralTexture.jpg", 600, 600, Demo.contentPose.Translation + new Vec3(0, 0, 0.24f), Demo.contentPose.Translation );

		quad.Draw(exampleMaterial,  Matrix.R(0,180,0) * Demo.contentPose);

		Demo.ShowSummary(title, description, new Bounds(.44f, .44f, 0.1f));
	}
}
