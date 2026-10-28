using StereoKit;
using StereoKit.Framework;

class DocAssets : ITest
{
	/// :CodeSample: Assets.CurrentTask Assets.TotalTasks AssetState Model.OnLoaded Model.AssetState
	/// ### Showing loading progress
	/// Assets load in the background, so `Model.FromFile` hands you a Model
	/// right away, before it has any content! `OnLoaded` tells you when it's
	/// ready, and `AssetState` goes negative if loading failed. The asset
	/// system counts its tasks, so grabbing `Assets.CurrentTask` before you
	/// start loading gives you a progress bar for everything after it.
	Model helmet;
	bool  helmetReady;
	int   startTask;

	void InitLoading()
	{
		startTask = Assets.CurrentTask;
		helmet    = Model.FromFile("DamagedHelmet.gltf");
		helmet.OnLoaded += model => helmetReady = true;
	}

	void StepLoading()
	{
		Matrix at = Matrix.TR(0, 0, -0.5f, Quat.LookDir(-Vec3.Forward));

		if (helmet.AssetState < 0)
		{
			Text.Add("Couldn't load the helmet!", at);
		}
		else if (!helmetReady)
		{
			int   total    = Assets.TotalTasks - startTask;
			float progress = total > 0 ? (Assets.CurrentTask - startTask) / (float)total : 0;
			Text.Add($"Loading... {progress * 100:0}%", at);
		}
		else
		{
			helmet.Draw(Matrix.TS(0, 0, -0.5f, 0.1f));
		}
	}
	/// :End:

	/// :CodeSample: Future Future.IsDone Future.State FutureState Renderer.GPUFuture
	/// ### Checking on GPU work without waiting
	/// A Future tracks work that finishes later. `Renderer.GPUFuture` gives
	/// you one for all the GPU work submitted so far, and checking `IsDone`
	/// each step lets you react once it's finished without stalling a
	/// frame. `IsDone` is also true for failed work, so check `State` when
	/// the outcome matters.
	Future gpuWork;
	bool   gpuWorkChecked;

	void StepGpuWork()
	{
		if (gpuWorkChecked || !gpuWork.IsDone) return;
		gpuWorkChecked = true;

		if (gpuWork.State == FutureState.Failed) Log.Warn("The GPU work failed!");
		else                                     Log.Info("The GPU has caught up!");
	}
	/// :End:

	/// :CodeSample: StepperPriorityAttribute IStepper SK.AddStepper
	/// ### Stepping after the app's own code
	/// `IStepper`s normally update before your app's `Step` callback. A
	/// positive `StepperPriority` moves one after it instead, which is handy
	/// for things like a debug overlay that wants to see everything your app
	/// did this frame. Lower values step first.
	[StepperPriority(10)]
	class DebugOverlay : IStepper
	{
		public bool Enabled => true;
		public bool Initialize() => true;
		public void Shutdown() { }
		public void Step()
		{
			Text.Add($"{Assets.TotalTasks - Assets.CurrentTask} loading tasks left", Matrix.TR(0, -0.1f, -0.5f, Quat.LookDir(-Vec3.Forward)));
		}
	}
	// And to add it, usually at startup:
	// SK.AddStepper<DebugOverlay>();
	/// :End:

	public void Initialize()
	{
		InitLoading();
		gpuWork = Renderer.GPUFuture();
		SK.AddStepper<DebugOverlay>();
	}

	public void Shutdown()
	{
		SK.RemoveStepper<DebugOverlay>();
	}

	public void Step()
	{
		StepLoading();
		StepGpuWork();
	}
}
