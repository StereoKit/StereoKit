using StereoKit;
using System;
using System.Runtime.InteropServices;

class DocRenderer : ITest
{
	RenderLayer oldFilter;
	public Tex  thumbnail;

	public void Initialize()
	{
		oldFilter = Renderer.LayerFilter;

		/// :CodeSample: Renderer.CameraRoot
		/// ### Teleporting the user
		/// The user's head is tracked relative to `CameraRoot`, so moving
		/// the root moves the user! This is how teleportation works, and
		/// this one also turns the user 90 degrees. Note that this moves the
		/// origin of the user's play space, so if they've walked away from
		/// it, they'll land that same distance away from the destination.
		Vec3 destination = new Vec3(2, 0, -3);
		Renderer.CameraRoot = Matrix.TR(destination, Quat.FromAngles(0, 90, 0));
		/// :End:
		Renderer.CameraRoot = Matrix.Identity;

		/// :CodeSample: Renderer.Screenshot ScreenshotCallback
		/// ### Grabbing a screenshot's pixels
		/// Instead of saving to a file, this version of `Screenshot` hands
		/// you the raw pixels, which is great for thumbnails! The callback
		/// runs a few frames later on the main thread, once the GPU is done,
		/// and the pixel pointer is only valid during the callback, so copy
		/// out what you need.
		Renderer.Screenshot((IntPtr data, TexFormat format, int width, int height) => {
			// Rgba32 is the default format, 4 bytes per pixel.
			byte[] pixels = new byte[width * height * 4];
			Marshal.Copy(data, pixels, 0, pixels.Length);
			thumbnail = new Tex(pixels, width, height, format);
		}, new Vec3(0, 0, 0.5f), Vec3.Zero, 256, 256);
		/// :End:
	}

	public void Shutdown()
	{
		Renderer.LayerFilter = oldFilter;
	}

	public void Step()
	{
		/// :CodeSample: Renderer.LayerFilter RenderLayer
		/// ### Hiding a layer from the user
		/// Every draw goes to a `RenderLayer`, and `Layer0` is the default.
		/// `LayerFilter` picks which layers the user's own view shows, so
		/// here the cube on `Layer1` is invisible to the user. It can still
		/// show up in a `Renderer.RenderTo` that includes `Layer1`, which is
		/// handy for mirrors or a third person camera. The default filter is
		/// `RenderLayer.AllFirstPerson`.
		Renderer.LayerFilter = RenderLayer.AllFirstPerson & ~RenderLayer.Layer1;
		Mesh.Cube.Draw(Material.Default, Matrix.TS(0, 0, -0.5f, 0.1f), Color.White, RenderLayer.Layer1);
		/// :End:
	}
}
