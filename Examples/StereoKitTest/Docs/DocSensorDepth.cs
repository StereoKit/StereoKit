using StereoKit;

class DocSensorDepth : ITest
{
	/// :CodeSample: Sensor.Depth Sensor.Depth.Start Sensor.Depth.IsAvailable Sensor.Depth.TryGetLatestFrame Sensor.Depth.TryGetLatestData Sensor.Depth.Texture SensorDepthFrame
	/// ### Starting the depth sensor
	/// Depth sensing needs `PermissionType.DepthSensing`, and
	/// `Sensor.Depth.Start` won't ask for it, so request it yourself and
	/// wait until it's granted. Once it's running, `Texture` holds the
	/// depth image on the GPU, and `TryGetLatestData` reads it back to the
	/// CPU a frame or two later. On devices without depth sensing,
	/// including the Simulator, `IsAvailable` is false and this does
	/// nothing.
	ushort[] depthData;
	bool     requested;
	bool     started;

	void StepDepth()
	{
		if (!Sensor.Depth.IsAvailable) return;

		if (!Sensor.Depth.IsRunning)
		{
			PermissionState permission = Permission.State(PermissionType.DepthSensing);
			if (permission == PermissionState.Capable && !requested)
			{
				requested = true;
				Permission.Request(PermissionType.DepthSensing);
			}
			// Unknown means StereoKit can't tell, so it's worth one try.
			else if ((permission == PermissionState.Granted || permission == PermissionState.Unknown) && !started)
			{
				started = true;
				Sensor.Depth.Start();
			}
			return;
		}

		Matrix textAt = Matrix.TR(0, 0, -0.5f, Quat.LookDir(-Vec3.Forward));

		// The GPU texture and its metadata, great for shaders.
		if (Sensor.Depth.TryGetLatestFrame(out SensorDepthFrame frame))
			Text.Add($"Depth is {frame.width}x{frame.height}, covering {frame.nearZ}m to {frame.farZ}m", textAt);

		// A CPU copy, for when you need the depth values yourself. Depth16
		// data reads as ushort, and this is the left eye's view.
		if (Sensor.Depth.TryGetLatestData(out SensorDepthFrame dataFrame, ref depthData, 0))
			Text.Add($"Read back {depthData.Length} depth values", textAt * Matrix.T(0, -0.05f, 0));
	}
	/// :End:

	public void Initialize() { }
	public void Step      () => StepDepth();
	public void Shutdown  ()
	{
		if (Sensor.Depth.IsRunning)
			Sensor.Depth.Stop();
	}
}
