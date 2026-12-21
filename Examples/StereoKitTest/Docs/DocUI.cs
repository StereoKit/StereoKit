using StereoKit;

class DocUI : ITest
{
	public void Initialize()
	{
		Tests.RunForFrames(2);
	}

	public void Shutdown()
	{
	}

	public void Step()
	{
		ShowWindowButton    ();
		ShowWindowToggle    ();
		ShowWindowSeparator ();
		ShowWindowSlider    ();
		ShowWindowInput     ();
		ShowWindowRadio     ();
		ShowWindowEnabled   ();
		ShowWindowTextScroll();
		ShowWindowIds       ();
		ShowWindowSized     ();
		ShowWindowImg       ();

		Tests.Screenshot("UI/ButtonWindow.jpg",    1, 500, 400, 50, V.XYZ(.0f,-0.02f,-.2f), V.XYZ(.0f,-0.02f,0));
		Tests.Screenshot("UI/ToggleWindow.jpg",    1, 500, 400, 50, V.XYZ(.3f,-0.04f,-.2f), V.XYZ(.3f,-0.04f,0));
		Tests.Screenshot("UI/SeparatorWindow.jpg", 1, 500, 400, 50, V.XYZ(.6f,-0.07f,-.2f), V.XYZ(.6f,-0.07f,0));
		Tests.Screenshot("UI/SliderWindow.jpg",    1, 500, 400, 45, V.XYZ(.9f,-0.02f,-.2f), V.XYZ(.9f,-0.02f,0));
		Tests.Screenshot("UI/InputWindow.jpg",     1, 500, 400, 45, V.XYZ(1.2f,-0.02f,-.2f), V.XYZ(1.2f,-0.02f,0));
		Tests.Screenshot("UI/RadioWindow.jpg",     1, 500, 500, 55, V.XYZ(1.5f,-0.06f,-.2f), V.XYZ(1.5f,-0.06f,0));
		Tests.Screenshot("UI/EnabledWindow.jpg",   1, 500, 500, 55, V.XYZ(1.8f,-0.07f,-.2f), V.XYZ(1.8f,-0.07f,0));
		Tests.Screenshot("UI/TextScroll.jpg",      1, 500, 500, 55, V.XYZ(2.1f,-0.05f,-.2f), V.XYZ(2.1f,-0.05f,0));
		Tests.Screenshot("UI/PushIdWindow.jpg",    1, 500, 400, 50, V.XYZ(2.4f,-0.05f,-.2f), V.XYZ(2.4f,-0.05f,0));
		Tests.Screenshot("UI/SizedWindow.jpg",     1, 500, 400, 50, V.XYZ(2.7f,-0.04f,-.2f), V.XYZ(2.7f,-0.04f,0));
		Tests.Screenshot("UI/ButtonImgWindow.jpg", 1, 500, 400, 50, V.XYZ(3.0f,-0.02f,-.2f), V.XYZ(3.0f,-0.02f,0));
	}

	/// :CodeSample: UI UI.Button UI.WindowBegin UI.WindowEnd
	/// ### A simple button
	/// 
	/// ![A window with a button]({{site.screen_url}}/UI/ButtonWindow.jpg)
	/// 
	/// This is a complete window with a simple button on it! `UI.Button`
	/// returns true only on the frame the button is released after a press,
	/// so using the `if(UI.Button())` pattern works very well for executing
	/// code on button press!
	/// 
	Pose windowPoseButton = new Pose(0, 0, 0, Quat.Identity);
	void ShowWindowButton()
	{
		UI.WindowBegin("Window Button", ref windowPoseButton);

		if (UI.Button("Press me!"))
			Log.Info("Button was pressed.");

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.Toggle
	/// ### A toggle button
	/// 
	/// ![A window with a toggle]({{site.screen_url}}/UI/ToggleWindow.jpg)
	/// 
	/// Toggle buttons swap between true and false when you press them! The
	/// function requires a reference to a bool variable where the toggle's
	/// state is stored. This allows you to manage the state yourself, and
	/// it's completely valid for you to change the toggle state separately,
	/// the UI element will update to match.
	/// 
	/// Note that `UI.Toggle` returns true _only_ when the toggle state has
	/// changed, and does _not_ return the current state.
	/// 
	Pose windowPoseToggle = new Pose(.3f, 0, 0, Quat.Identity);
	bool toggleState      = true;
	void ShowWindowToggle()
	{
		UI.WindowBegin("Window Toggle", ref windowPoseToggle);

		if (UI.Toggle("Toggle me!", ref toggleState))
			Log.Info("Toggle just changed.");
		if (toggleState) UI.Label("Toggled On");
		else             UI.Label("Toggled Off");

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.HSeparator UI.Label UI.Text UIWin
	/// ### Separating UI Visually
	/// 
	/// ![A window with text and a separator]({{site.screen_url}}/UI/SeparatorWindow.jpg)
	/// 
	/// A separator is a simple visual element that fills the window
	/// horizontally. It's nothing complicated, but can help create visual
	/// association between groups of UI elements.
	/// 
	Pose windowPoseSeparator = new Pose(.6f, 0, 0, Quat.Identity);
	void ShowWindowSeparator()
	{
		UI.WindowBegin("Window Separator", ref windowPoseSeparator, UIWin.Body);

		UI.Label("Content Header");
		UI.HSeparator();
		UI.Text("A separator can go a long way towards making your content "
		      + "easier to look at!", Align.TopCenter);

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.HSlider
	/// ### Horizontal Sliders
	/// 
	/// ![A window with a slider]({{site.screen_url}}/UI/SliderWindow.jpg)
	/// 
	/// A slider will slide between two values at increments. The function
	/// requires a reference to a float variable where the slider's state is
	/// stored. This allows you to manage the state yourself, and it's
	/// completely valid for you to change the slider state separately, the
	/// UI element will update to match.
	/// 
	/// Note that `UI.HSlider` returns true _only_ when the slider state has
	/// changed, and does _not_ return the current state.
	/// 
	Pose  windowPoseSlider = new Pose(.9f, 0, 0, Quat.Identity);
	float sliderState      = 0.5f;
	void ShowWindowSlider()
	{
		UI.WindowBegin("Window Slider", ref windowPoseSlider);

		if (UI.HSlider("Slider", ref sliderState, 0, 1, 0.1f))
			Log.Info($"Slider value just changed: {sliderState}");

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.Input UI.SameLine
	/// ### Text Input
	/// 
	/// ![A window with a text input]({{site.screen_url}}/UI/InputWindow.jpg)
	/// 
	/// The `UI.Input` element allows users to enter text. Upon selecting the
	/// element, a virtual keyboard will appear on platforms that provide
	/// one.  The function requires a reference to a string variable where
	/// the input's state is stored. This allows you to manage the state
	/// yourself, and it's completely valid for you to change the input state
	/// separately, the UI element will update to match.
	/// 
	/// `UI.Input` will return true on frames where the text has _just_
	/// changed, and also when the user submits it with Enter.
	/// 
	Pose   windowPoseInput = new Pose(1.2f, 0, 0, Quat.Identity);
	string inputState      = "Initial text";
	void ShowWindowInput()
	{
		UI.WindowBegin("Window Input", ref windowPoseInput);

		// Add a small label in front of it on the same line
		UI.Label("Text:");
		UI.SameLine();
		if (UI.Input("Text", ref inputState))
			Log.Info($"Input text just changed");

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.Radio
	/// ### Radio button group
	/// 
	/// ![A window with radio buttons]({{site.screen_url}}/UI/RadioWindow.jpg)
	/// 
	/// Radio buttons are a variety of Toggle button that behaves in a manner
	/// more conducive to radio group style behavior. This is an example of
	/// how to implement a small radio button group.
	/// 
	Pose windowPoseRadio = new Pose(1.5f, 0, 0, Quat.Identity);
	int  radioState      = 1;
	void ShowWindowRadio()
	{
		UI.WindowBegin("Window Radio", ref windowPoseRadio);

		if (UI.Radio("Option 1", radioState == 1)) radioState = 1;
		if (UI.Radio("Option 2", radioState == 2)) radioState = 2;
		if (UI.Radio("Option 3", radioState == 3)) radioState = 3;

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.PushEnabled UI.PopEnabled UI.Enabled
	/// ### Enabling and Disabling UI Elements
	/// 
	/// ![A window with labels in various states of enablement]({{site.screen_url}}/UI/EnabledWindow.jpg)
	/// 
	/// UI.Push/PopEnabled allows you to enable and disable groups of UI
	/// elements! This is a hierarchical stack, so by default, all PushEnabled
	/// calls inherit the stack's state.
	/// 
	Pose windowPoseEnabled = new Pose(1.8f, 0, 0, Quat.Identity);
	void ShowWindowEnabled()
	{
		UI.WindowBegin("Window Enabled", ref windowPoseEnabled);

		// Default state of the enabled stack is true
		UI.Label(UI.Enabled ? "Enabled" : "Disabled");

		UI.PushEnabled(false);
		{
			// This label will be disabled
			UI.Label(UI.Enabled?"Enabled":"Disabled");

			UI.PushEnabled(true);
			{
				// This label inherits the state of the parent, so is therefore
				// disabled
				UI.Label(UI.Enabled?"Enabled":"Disabled");
			}
			UI.PopEnabled();

			UI.PushEnabled(true, HierarchyParent.Ignore);
			{
				// This label was enabled, overriding the parent, and so is
				// enabled.
				UI.Label(UI.Enabled ? "Enabled" : "Disabled");
			}
			UI.PopEnabled();
		}
		UI.PopEnabled();

		UI.WindowEnd();
	}
	/// :End:

	string loremIpsum = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Curabitur sollicitudin lectus at fringilla blandit. Morbi at leo pulvinar, consequat nisi sed, eleifend dui. Donec efficitur eros libero, sed euismod velit lobortis at. Aliquam erat volutpat. Etiam pellentesque quis nisl vitae mattis. Proin tortor nisl, sollicitudin at suscipit id, tincidunt pellentesque justo. Praesent ut justo quis neque pulvinar sagittis mattis vel magna. Aenean placerat, felis in pretium viverra, felis neque volutpat nibh, quis molestie tellus diam sed augue. Nulla ac cursus nunc. Proin viverra tincidunt lacus, aliquet pretium dui. Suspendisse aliquam ligula a mauris commodo varius. Nam hendrerit tincidunt consectetur. Phasellus efficitur diam arcu, in ultricies nunc rhoncus ut. Donec mollis mattis aliquam. Lorem ipsum dolor sit amet, consectetur adipiscing elit. Donec consectetur purus ac finibus pulvinar.\n\nCurabitur ipsum tellus, pharetra eget erat ac, hendrerit tincidunt neque. Fusce varius pretium ligula, nec ultrices sem consequat in. Nulla finibus ipsum vel augue dapibus convallis. In quis lectus non massa malesuada gravida nec eget massa. Praesent at rhoncus turpis. Duis porta magna eu ligula sodales imperdiet. Vivamus convallis rutrum diam, ac tempor lectus iaculis pharetra. Ut pulvinar placerat felis, vel scelerisque nisi. Duis non lobortis arcu.";
	/// :CodeSample: UI.Text
	/// ### Scrolling Text
	/// 
	/// `UI.Text` has an optional overload that allows you to scroll long
	/// chunks of text! Here's a simple example that allows you to scroll some
	/// Lorem Ipsum text vertically.
	/// 
	/// ![A window with a scrolling text box]({{site.screen_url}}/UI/TextScroll.jpg)
	Pose windowPoseScroll = new Pose(2.1f, 0, 0, Quat.Identity);
	Vec2 scroll           = V.XY(0,0.1f);
	void ShowWindowTextScroll()
	{
		UI.WindowBegin("Window Text Scroll", ref windowPoseScroll);

		UI.Text(loremIpsum, ref scroll, UIScroll.Vertical, 0.1f);

		UI.WindowEnd();
	}
	/// :End:
	/// :CodeSample: UI.PushId UI.PopId
	/// ### Ids for repeated elements
	/// A button's text is also its id, so a list where every item has a
	/// "Delete" button would have them all share one id! Wrapping each item
	/// in `UI.PushId` and `UI.PopId` mixes the item's index into the ids
	/// inside it, so every button gets its own, even with the same label.
	/// 
	/// ![A window with a list of items, each with a Delete button]({{site.screen_url}}/UI/PushIdWindow.jpg)
	/// 
	Pose     windowPoseIds = new Pose(2.4f, 0, 0, Quat.Identity);
	string[] fruits        = { "Apple", "Banana", "Cherry" };
	void ShowWindowIds()
	{
		UI.WindowBegin("Window Ids", ref windowPoseIds);

		for (int i = 0; i < fruits.Length; i++)
		{
			UI.PushId(i);
			if (UI.Button("Delete"))
				Log.Info($"Delete {fruits[i]}");
			UI.SameLine();
			UI.Label(fruits[i]);
			UI.PopId();
		}

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.WindowBegin UIWin
	/// ### Window size and style
	/// Windows size themselves to fit their content by default, but you can
	/// also give them a size in meters! A zero on either axis still
	/// auto-sizes, so this window is 20cm wide with a height that fits its
	/// content. `UIWin.Body` drops the header, so the title is just an id.
	/// 
	/// ![A window with a fixed width and no header]({{site.screen_url}}/UI/SizedWindow.jpg)
	/// 
	Pose windowPoseSized = new Pose(2.7f, 0, 0, Quat.Identity);
	void ShowWindowSized()
	{
		UI.WindowBegin("Window Sized", ref windowPoseSized, new Vec2(0.2f, 0), UIWin.Body);

		UI.Label("A 20cm wide window");
		UI.HSeparator();
		UI.Text("Long text wraps to fit the window's width, rather than making it wider.");

		UI.WindowEnd();
	}
	/// :End:

	/// :CodeSample: UI.ButtonImg UIBtnLayout
	/// ### Buttons with images
	/// `UI.ButtonImg` pairs an image with the button's text, and
	/// `UIBtnLayout` picks where the image goes. `UIBtnLayout.CenterNoText`
	/// makes an image-only button, but the text is still its id, so keep it
	/// unique!
	/// 
	/// ![A window with image buttons]({{site.screen_url}}/UI/ButtonImgWindow.jpg)
	/// 
	Pose windowPoseImg = new Pose(3.0f, 0, 0, Quat.Identity);
	int  page          = 1;
	void ShowWindowImg()
	{
		UI.WindowBegin("Window Image Buttons", ref windowPoseImg);

		if (UI.ButtonImg("Back", Sprite.ArrowLeft, UIBtnLayout.CenterNoText))
			page -= 1;
		UI.SameLine();
		UI.Label($"Page {page}");
		UI.SameLine();
		if (UI.ButtonImg("Next", Sprite.ArrowRight, UIBtnLayout.Right))
			page += 1;

		UI.WindowEnd();
	}
	/// :End:
}

class DocUITheme : ITest
{
	Pose       windowPose = new Pose(0, 0, -0.5f, Quat.LookDir(0, 0, 1));
	UISettings oldSettings;
	Color[]    oldColors  = new Color[(int)UIColor.Max * 3];

	public void Initialize()
	{
		// Theming is global, so keep what's there to restore afterwards.
		oldSettings = UI.Settings;
		for (int c = 0; c < (int)UIColor.Max; c++)
			for (int s = 0; s < 3; s++)
				oldColors[c * 3 + s] = UI.GetThemeColor((UIColor)c, (UIColorState)s);

		ApplyTheme();
		Tests.RunForFrames(2);
	}

	public void Shutdown()
	{
		UI.Settings = oldSettings;
		for (int c = 0; c < (int)UIColor.Max; c++)
			for (int s = 0; s < 3; s++)
				UI.SetThemeColor((UIColor)c, (UIColorState)s, oldColors[c * 3 + s]);
	}

	public void Step()
	{
		UI.WindowBegin("Themed Window", ref windowPose);
		UI.Button("Button");
		bool toggle = true;
		UI.Toggle("Toggle", ref toggle);
		UI.WindowEnd();

		Tests.Screenshot("UI/ThemeWindow.jpg", 1, 500, 400, 50, V.XYZ(0, -0.04f, -0.3f), V.XYZ(0, -0.04f, -0.5f));
	}

	/// :CodeSample: UI.ColorScheme UI.SetThemeColor UI.Settings UISettings UIColor
	/// ### Theming the UI
	/// `UI.ColorScheme` builds a whole palette from one color, and
	/// `UI.SetThemeColor` lets you adjust individual categories after
	/// that. Sizes live in `UI.Settings`, so it's best to change a copy of
	/// the current settings rather than starting from a blank UISettings.
	/// These are global, so set them up once rather than every frame!
	/// 
	/// ![A window with a custom theme]({{site.screen_url}}/UI/ThemeWindow.jpg)
	/// 
	static void ApplyTheme()
	{
		UI.ColorScheme = Color.HSV(0.55f, 0.5f, 0.75f);
		UI.SetThemeColor(UIColor.Text, new Color(1, 0.95f, 0.8f));

		UISettings settings = UI.Settings;
		settings.padding  = 0.015f; // meters
		settings.rounding = 0.004f;
		UI.Settings = settings;
	}
	/// :End:
}
