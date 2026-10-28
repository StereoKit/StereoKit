using StereoKit;

class DocPermission : ITest
{
	/// :CodeSample: Permission Permission.State Permission.Request Permission.IsInteractive PermissionType PermissionState
	/// ### Asking for the microphone
	/// On desktop, most permissions are just `Granted`, but Android wants
	/// you to ask first! `Permission.State` is a fast check, so it's fine to
	/// call every frame. Request once while it's `Capable`, then wait while
	/// it's `Requesting`. The permission also needs to be in your
	/// AndroidManifest.xml, otherwise it'll show up as `Unavailable` no
	/// matter what you do.
	bool micRequested = false;
	bool micAllowed   = false;

	void StepMicPermission()
	{
		PermissionState state = Permission.State(PermissionType.Microphone);
		switch (state)
		{
			case PermissionState.Granted:
				micAllowed = true;
				break;
			case PermissionState.Unknown:
				// StereoKit can't tell on this runtime, so just try the
				// feature and see if it works.
				micAllowed = true;
				break;
			case PermissionState.Capable:
				if (micRequested) break;
				// IsInteractive says whether this may pop up a system
				// dialog, which is a good moment to explain why you need it.
				if (Permission.IsInteractive(PermissionType.Microphone))
					Log.Info("We'd like the microphone for voice notes!");
				Permission.Request(PermissionType.Microphone);
				micRequested = true;
				break;
			case PermissionState.Requesting:
				// A dialog may be up, check back next frame.
				break;
			case PermissionState.Denied:
				// The user said no, but you may ask again later, ideally
				// when they understand why you need it.
				micAllowed = false;
				break;
			case PermissionState.Blocked:
			case PermissionState.Unavailable:
				// Asking won't help here, so work without the microphone.
				micAllowed = false;
				break;
		}

		Text.Add(micAllowed ? "Mic ready!" : "No mic", Matrix.TR(0, 0, -0.5f, Quat.LookDir(-Vec3.Forward)));
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown  () { }
	public void Step  () => StepMicPermission();
}
