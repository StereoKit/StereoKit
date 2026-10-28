using StereoKit;
using System;

class DocTime : ITest
{
	/// :CodeSample: Time Time.Stepf Time.Totalf
	/// ### Frame-rate independent motion
	/// Multiply speeds by `Time.Stepf`, and things move just as fast on a
	/// 72Hz headset as they do on a 144Hz monitor! The first step after the
	/// app wakes up from standby can contain the whole pause, so this clamps
	/// it to keep the cube from jumping when that happens. For motion that
	/// just loops, `Time.Totalf` is often all you need.
	static float cubeAngle = 0;
	static void AnimateWithTime()
	{
		// 90 degrees per second, no matter the frame rate
		float step = Math.Min(Time.Stepf, 0.1f);
		cubeAngle += 90 * step;
		Mesh.Cube.Draw(Material.Default, Matrix.TRS(V.XYZ(-0.1f, 0, -0.5f), Quat.FromAngles(0, cubeAngle, 0), 0.1f));

		// Bob up and down 5cm, about once every 3 seconds
		float bob = MathF.Sin(Time.Totalf * 2) * 0.05f;
		Mesh.Sphere.Draw(Material.Default, Matrix.TS(V.XYZ(0.1f, bob, -0.5f), 0.1f));
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown  () { }
	public void Step      () => AnimateWithTime();
}
