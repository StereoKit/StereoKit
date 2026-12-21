using StereoKit;

class DocAppWindow : ITest
{
	/// :CodeSample: AppWindow AppWindow.Main AppWindow.RequestFullscreen AppWindow.Fullscreen
	/// ### Toggling fullscreen
	/// Only the Simulator and Window app modes have a window, so
	/// `AppWindow.Main` is null everywhere else! Going fullscreen is only
	/// ever a request that the OS may ignore or delay, so read
	/// `AppWindow.Fullscreen` to see what actually happened.
	static void FullscreenToggle()
	{
		AppWindow window = AppWindow.Main;
		if (window == null) return;

		if (Input.Key(Key.F11).IsJustActive())
			window.RequestFullscreen(!window.Fullscreen);
	}
	/// :End:

	public void Initialize() { }
	public void Shutdown  () { }
	public void Step      () => FullscreenToggle();
}
