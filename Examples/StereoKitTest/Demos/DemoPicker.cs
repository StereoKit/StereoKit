// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2019-2023 Nick Klingensmith
// Copyright (c) 2023 Qualcomm Technologies, Inc.

using StereoKit;
using StereoKit.Framework;
using System;
using System.IO;

class DemoPicker : ITest
{
	string title       = "File Picker";
	string description = "Applications need to save and load files at runtime! StereoKit has a cross-platform, MR compatible file picker built in, Platform.FilePicker.\n\nOn systems/conditions where a native file picker is available, that's what you'll get! Otherwise, StereoKit will fall back to a custom picker built with StereoKit's UI.\n\nGrab the model to move it, or grab it with two hands to scale it.";

	const  float FitSize   = 0.5f; // Diagonal of a freshly loaded model, in meters
	const  float Smoothing = 15;   // Higher catches up to the hand faster
	static readonly float SnapCos = MathF.Cos(10 * Units.deg2rad); // Tilt within 10 degrees snaps upright

	static readonly Pose ModelHome = (Matrix.T(-0.4f,-0.3f,0) * Demo.contentPose).Pose;

	Model       model       = null;
	Pose        modelPose   = ModelHome;
	float       modelScale  = 1;
	Pose        shownPose   = ModelHome;
	float       shownScale  = 1;
	Vec3        modelCenter = Vec3.Zero;
	bool        autoFit     = false;
	int         modelTask   = 0;
	bool        showNodes   = false;
	bool        editNodes   = false;
	bool        showModel   = true;
	Pose        menuPose    = Demo.contentPose.Pose;
	Material    jointMaterial;
	ViewMode    viewMode;
	LinePoint[] spinner     = new LinePoint[24];

	public enum ViewMode
	{
		Visuals,
		Tools,
		Anim,
	}

	public void Initialize()
	{
		jointMaterial = Material.Default.Copy();
		jointMaterial.DepthTest   = DepthTest.Always;
		jointMaterial.QueueOffset = 1;
	}
	public void Shutdown() => Platform.FilePickerClose();

	public void Step() {
		UI.WindowBegin("Settings", ref menuPose);

		/// :CodeSample: Platform.FilePicker Platform.FilePickerVisible
		/// ### Opening a Model
		/// This is a simple button that will open a 3D model selection
		/// file picker, and make a call to OnLoadModel after a file has
		/// been successfully picked!
		if (UI.Button("Open Model") && !Platform.FilePickerVisible) {
			Platform.FilePicker(PickerMode.Open, OnLoadModel, null, Assets.ModelFormats);
		}
		/// :End:

		if (model != null)
		{
			UI.SameLine();
			UI.Label(ShortName(model.Id));
			StepInspector();
		}

		UI.WindowEnd();

		if (model != null)
			StepModel();

		Demo.ShowSummary(title, description, new Bounds(V.XY0(0,-0.1f), V.XYZ(.34f, .34f, .1f)));
	}

	/// :CodeSample: Platform.FilePicker Platform.FilePickerVisible
	/// Once you have the filename, it's simply a matter of loading it
	/// from file. Models load asynchronously, so this also waits for the
	/// load to finish before playing the Model's first animation.
	private void OnLoadModel(string filename)
	{
		model = Model.FromFile(filename);
		model.OnLoaded += (m) => {
			if (m.Anims.Count > 0)
				m.PlayAnim(m.Anims[0], AnimMode.Loop);
		};
		ResetView();
	}
	/// :End:

	void ResetView()
	{
		modelTask   = Assets.CurrentTask;
		modelPose   = ModelHome;
		modelScale  = 1;
		shownPose   = ModelHome;
		shownScale  = 1;
		modelCenter = Vec3.Zero;
		autoFit     = true;
		if (viewMode == ViewMode.Anim)
			viewMode = ViewMode.Visuals;
	}

	void Fit()
	{
		Bounds bounds = model.Bounds;
		float  mag    = bounds.dimensions.Magnitude;
		if (mag <= 0) return;
		modelScale  = FitSize / mag;
		modelCenter = bounds.center;
	}

	void StepInspector()
	{
		AssetState state     = model.AssetState;
		bool       metaReady = state >= AssetState.LoadedMeta;
		bool       fullReady = state >= AssetState.Loaded;

		if (state < 0)
		{
			UI.Label($"Failed to load ({state})");
			return;
		}
		if (!fullReady)
		{
			int total = Assets.TotalTasks - modelTask;
			UI.HProgressBar(total > 0 ? (Assets.CurrentTask - modelTask) / (float)total : 0);
		}

		UI.PanelAt(UI.LayoutAt, new Vec2(UI.LayoutRemaining.x, UI.LineHeight));
		if (UI.Radio("Visuals",   viewMode == ViewMode.Visuals)) viewMode = ViewMode.Visuals;
		UI.SameLine();
		if (UI.Radio("Tools",     viewMode == ViewMode.Tools  )) viewMode = ViewMode.Tools;
		UI.SameLine();
		UI.PushEnabled(fullReady && model.Anims.Count > 0);
		if (UI.Radio("Animation", viewMode == ViewMode.Anim   )) viewMode = ViewMode.Anim;
		UI.PopEnabled();

		if (!metaReady)
		{
			UI.Label("Loading...");
		}
		else if (viewMode == ViewMode.Tools)
		{
			UI.Toggle("Show Nodes", ref showNodes);
			UI.Toggle("Edit Nodes", ref editNodes);
			UI.Toggle("Show Model", ref showModel);
			if (UI.Button("Reset Pose"))
			{
				modelPose = ModelHome;
				Fit();
			}
		}
		else if (viewMode == ViewMode.Visuals)
		{
			foreach (var node in model.Visuals)
			{
				bool vis = node.Visible;
				if (UI.Toggle(node.Name, ref vis, Sprite.RadioOff, Sprite.RadioOn, UIBtnLayout.CenterNoText, V.XY(UI.LineHeight, UI.LineHeight)))
					node.Visible = vis;

				UI.SameLine();
				Bounds b = UI.LayoutReserve(new Vec2(UI.LineHeight, 0));
				b.center.z -= b.dimensions.x * 0.5f;
				if (node.Material != null)
					Mesh.Sphere.Draw(node.Material, Matrix.TS(b.center, b.dimensions.x * 0.5f));

				UI.SameLine();
				UI.PushEnabled(node.Material != null);
				if (UI.ButtonImg("mat_" + node.Name, Sprite.ArrowRight, UIBtnLayout.CenterNoText, V.XY(UI.LineHeight, UI.LineHeight)))
					MaterialInspector.Show(node.Material);
				UI.PopEnabled();

				UI.SameLine();
				b = UI.LayoutReserve(new Vec2(UI.LineHeight, 0));
				b.center.z -= b.dimensions.x * 0.5f;
				Mesh m = node.Mesh;
				if (m != null && m.AssetState >= AssetState.Loaded)
					m.Draw(Material.Default, Matrix.TS(b.center, b.dimensions.x * 0.5f * (1.0f /m.Bounds.dimensions.Magnitude)));

				UI.SameLine();
				UI.Label(node.Name);
			}
		}
		else if (viewMode == ViewMode.Anim && fullReady)
		{
			foreach (Anim anim in model.Anims)
			{
				if (UI.ButtonImg(anim.Name, Sprite.ArrowRight))
					model.PlayAnim(anim, AnimMode.Loop);
			}
			float animScrub = model.AnimCompletion;
			if (UI.HSlider("Scrub", ref animScrub, 0, 1, 0))
			{
				if (model.AnimMode != AnimMode.Manual)
					model.PlayAnim(model.ActiveAnim, AnimMode.Manual);
				model.AnimCompletion = animScrub;
			}

			if (UI.ButtonImg("Play", Sprite.ArrowRight, UIBtnLayout.CenterNoText))
			{
				model.PlayAnim(model.ActiveAnim, AnimMode.Loop);
				model.AnimCompletion = animScrub;
			}
			UI.SameLine();
			if (UI.ButtonImg("Stop", Sprite.Close, UIBtnLayout.CenterNoText))
			{
				model.PlayAnim(model.ActiveAnim, AnimMode.Manual);
				model.AnimCompletion = animScrub;
			}
			UI.SameLine();
			if (UI.ButtonImg("Reset", Sprite.Backspace, UIBtnLayout.CenterNoText))
			{
				model.AnimCompletion = 0;
			}
		}
	}

	void StepModel()
	{
		AssetState state     = model.AssetState;
		bool       metaReady = state >= AssetState.LoadedMeta;
		bool       fullReady = state >= AssetState.Loaded;
		if (state < 0) return;

		// Bounds can still change between LoadedMeta and Loaded
		if (autoFit && metaReady)
		{
			Fit();
			shownScale = modelScale;
		}
		if (fullReady) autoFit = false;

		Bounds bounds = model.Bounds;
		bounds.center -= modelCenter;

		// Node handles would fight with the model handle for the grab
		bool focused = false;
		if (!editNodes)
		{
			UI.Handle("PickerModel", ref modelPose, bounds, ref modelScale);
			bool active = UI.LastElementActive.IsActive();
			focused = active || UI.LastElementFocused.IsActive();
			if (metaReady && active) autoFit = false;

			// Grabs work from the pose at grab start, so commit the snap on release
			if (!active) modelPose.orientation = SnapUpright(modelPose.orientation);
		}

		float t = 1 - MathF.Exp(-Time.Stepf * Smoothing);
		shownPose   = Pose.Lerp(shownPose, new Pose(modelPose.position, SnapUpright(modelPose.orientation)), t);
		shownScale += (modelScale - shownScale) * t;

		UI.PushSurface(shownPose);
		Bounds scaled = bounds * shownScale;
		if (focused)    Mesh.Cube.Draw(Material.UIBox, Matrix.TS(scaled.center, scaled.dimensions));
		if (!fullReady) DrawSpinner(scaled, 0.04f);

		Hierarchy.Push(Matrix.T(-modelCenter) * Matrix.S(shownScale));
		// Step Animation manually in case showModel is false, and the
		// call to Draw gets skipped.
		if (fullReady) model.StepAnim();
		if (showModel) model.Draw(Matrix.Identity);
		if (metaReady && showNodes) ShowNodes(model, jointMaterial);
		if (metaReady && editNodes) EditNodes(model, Material.UIBox);
		Hierarchy.Pop();
		UI.PopSurface();
	}

	static Quat SnapUpright(Quat rotation)
	{
		if (Vec3.Dot(rotation * Vec3.Up, Vec3.Up) < SnapCos) return rotation;
		return Quat.LookDir((rotation * Vec3.Forward).X0Z.Normalized);
	}

	// Sits on the user's side of the bounds, so partially loaded meshes don't hide it
	void DrawSpinner(Bounds bounds, float radius)
	{
		Vec3    head  = Hierarchy.ToLocal(Input.Head.position);
		Vec3    at    = bounds.center + (head - bounds.center).Normalized * (bounds.dimensions.Magnitude * 0.5f);
		Quat    face  = Quat.LookAt(at, head);
		Color32 color = UI.GetThemeColor(UIColor.Primary).ToColor32Sat();
		float   start = Time.Totalf * -6;
		for (int i = 0; i < spinner.Length; i++)
		{
			float pct   = i / (float)(spinner.Length - 1);
			float angle = start + pct * MathF.PI * 1.5f;
			color.a = (byte)(pct * 255);
			spinner[i] = new LinePoint(at + face * V.XYZ(MathF.Cos(angle), MathF.Sin(angle), 0) * radius, color, 0.006f * pct);
		}
		Lines.Add(spinner);
	}

	static string ShortName(string id)
	{
		const int maxLen = 24;
		string name = Path.GetFileName(id);
		return name.Length <= maxLen ? name : "..." + name.Substring(name.Length - maxLen);
	}

	private static void ShowNodes(Model model, Material jointMaterial)
	{
		Vec3 headLocal = Hierarchy.ToLocal(Input.Head.position);
		Vec3 downLocal = Hierarchy.ToLocalDirection(-Vec3.UnitY).Normalized;
		float scale = Hierarchy.ToLocalDirection(Vec3.UnitX).Magnitude;
		for (int n = 0; n < model.Nodes.Count; n++)
		{
			var node = model.Nodes[n];
			Matrix nodeTransform = Matrix.S(0.025f * scale) * node.ModelTransform;
			Mesh.Sphere.Draw(jointMaterial, nodeTransform);

			Vec3 textPos = nodeTransform.Translation + downLocal * (0.025f * scale);
			Text.Add(node.Name, Matrix.TRS(textPos,Quat.LookAt(textPos, headLocal), scale), Pivot.TopCenter, Align.TopCenter);
		}
	}

	private static void EditNodes(Model model, Material jointMaterial)
	{
		float scale = Hierarchy.ToLocalDirection(Vec3.UnitX).Magnitude;

		for (int n = 0; n < model.Nodes.Count; n++)
		{
			ModelNode node = model.Nodes[n];
			Bounds    b    = node.Mesh?.Bounds * node.ModelTransform.Scale ?? new Bounds(Vec3.One * 0.1f * scale);
			Pose      pose = node.ModelTransform.Pose;
			if (UI.HandleBegin(node.Name, ref pose, b))
				node.ModelTransform = pose.ToMatrix(node.ModelTransform.Scale);
			if (UI.LastElementFocused.IsActive())
				Mesh.Cube.Draw(jointMaterial, Matrix.TS(b.center, b.dimensions));
			UI.HandleEnd();
		}
	}
}
