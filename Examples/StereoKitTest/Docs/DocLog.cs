using StereoKit;
using System;
using System.Collections.Concurrent;
using System.Collections.Generic;

class DocLog : ITest
{
	/// :CodeSample: Log.Subscribe Log.Unsubscribe Log
	/// ### An in-application log window
	/// Here's an example of using `Log.Subscribe` to build a simple logging
	/// window. This can be pretty handy to have around somewhere in your
	/// application!
	/// 
	/// Log callbacks run on whichever thread wrote the log, which is often
	/// an asset loading thread. So `OnLog` only queues the text up, and the
	/// window picks it up on the main thread.
	static Pose                    logPose   = new Pose(0, -0.1f, 0.5f, Quat.LookDir(Vec3.Forward));
	static ConcurrentQueue<string> logQueue  = new ConcurrentQueue<string>();
	static List<string>            logList   = new List<string>();
	static float                   logIndex  = 0;
	static string                  logString = "";
	static void OnLog(LogLevel level, string text)
		=> logQueue.Enqueue(text.Length < 100 ? text + "\n" : text.Substring(0, 100) + "...\n");

	static void UpdateLogStr(int index)
	{
		logIndex = Math.Max(Math.Min(index, logList.Count - 1), 0);
		logString = "";
		for (int i = index; i < index + 15 && i < logList.Count; i++)
			logString += logList[i];
	}

	static void LogWindow()
	{
		bool changed = false;
		while (logQueue.TryDequeue(out string line)) {
			logList.Insert(0, line);
			changed = true;
		}
		if (changed) UpdateLogStr((int)logIndex);

		UI.WindowBegin("Log", ref logPose, new Vec2(40, 0) * U.cm);

		UI.LayoutPushCut(UICut.Right, UI.LineHeight);
		if (UI.VSlider("scroll", ref logIndex, 0, Math.Max(logList.Count - 3, 0), 1))
			UpdateLogStr((int)logIndex);
		UI.LayoutPop();

		UI.Text(logString);
		UI.WindowEnd();
	}
	/// :End:

	public void Initialize()
	{
		/// :CodeSample: Log.Subscribe Log.Unsubscribe Log
		/// Then you add the OnLog method into the log events like this in
		/// your initialization code!
		Log.Subscribe(OnLog);
		/// :End:
	}

	public void Step()
	{
		/// :CodeSample: Log.Subscribe Log.Unsubscribe Log
		/// And in your Update loop, you can draw the window.
		LogWindow();
		/// :End:
	}

	public void Shutdown()
	{
		/// :CodeSample: Log.Subscribe Log.Unsubscribe Log
		/// When you're done with the window, unsubscribe so the callback
		/// doesn't outlive it. And that's it!
		Log.Unsubscribe(OnLog);
		/// :End:
	}
}
