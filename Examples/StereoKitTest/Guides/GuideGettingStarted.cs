/// :CodeDoc: Guides 0 Getting Started
/// # Getting Started with StereoKit
/// 
/// The minimum prerequisite for StereoKit is the .NET 10 SDK! You can use `dotnet --version` to check if this is already present.
/// 
/// If it is not, on Windows, open up your Terminal, and run the following:
/// ```bash
/// winget install Microsoft.DotNet.SDK.10
/// # Restart the Terminal to refresh your Path variable
/// ```
/// 
/// On Linux, please do NOT install the .NET package via the OS package manager (apt-get, etc.)! These packages do NOT connect to the Android workloads necessary for Android builds! Please instead use [Microsoft's install script](https://learn.microsoft.com/en-us/dotnet/core/install/linux-scripted-manual).
/// 
/// ```bash
/// # From the install script docs
/// wget https://dot.net/v1/dotnet-install.sh -O dotnet-install.sh
/// chmod +x ./dotnet-install.sh
/// 
/// ./dotnet-install.sh --channel 10.0
/// ```
/// 
/// On macOS, grab the .NET 10 SDK installer from [Microsoft's download page](https://dotnet.microsoft.com/download).
/// 
/// With the .NET SDK installed, setting up a StereoKit project is quite simple!
/// 
/// ```bash
/// # Install the StereoKit templates!
/// dotnet new install StereoKit.Templates
/// 
/// # Create a multiplatform StereoKit project, and run it
/// mkdir SKProjectName
/// cd    SKProjectName
/// 
/// dotnet new sk-multi
/// dotnet run
/// 
/// # For hot-reloading code, try this instead of `run`
/// dotnet watch
/// ```
/// 
/// > **Native code developers** can check out [this guide]({{site.url}}/Pages/Guides/Getting-Started-Native.html) for using StereoKit from C/C++.
/// 
/// ## Supported Platforms
/// 
/// StereoKit runs on these platforms and architectures, and the NuGet
/// package ships binaries for all of them:
/// 
/// | Platform | x64 | ARM64 |
/// |----------|-----|-------|
/// | Windows  | X   | X     |
/// | Linux    | X   | X     |
/// | Android  | X   | X     |
/// | macOS    |     | X     |
/// 
/// The StereoKit library itself targets .NET 8 (`net8.0`), so you can use it
/// from any .NET 8 or newer project. The templates use .NET 10, which is why
/// that's the SDK to install.
/// 
/// ## Tools and IDEs
/// 
/// Once you've installed the templates via `dotnet new install StereoKit.Templates`,
/// you have your choice of tools! Visual Studio will recognize the
/// StereoKit templates when creating a new project, and the Command Line
/// workflow works well with VS Code and other editors.
/// 
/// - Get [**Visual Studio** here](https://visualstudio.microsoft.com/vs/).
/// - _Or_ get [VS Code here](https://code.visualstudio.com/).
/// 
/// StereoKit is OpenXR based, so will work in any environment that supports
/// OpenXR! On PC, this means you'll want a desktop runtime such as SteamVR,
/// Quest + Link, or Monado. If no OpenXR
/// runtime is found, StereoKit will provide a [nice Simulator]({{site.url}}/Pages/Guides/Using-The-Simulator.html)
/// that's great for development! Some runtimes also provide a simulator for
/// their platform, such as the [Meta XR Simulator](https://developers.meta.com/horizon/documentation/native/xrsim-getting-started),
/// so you can test their runtime without a headset.
/// 
/// ## Android
/// 
/// When using StereoKit's sk-multi (multiplatform) template, deploying to an
/// Android device is pretty straightforward! From Visual Studio, you'll
/// need to set the `SKProjectName.Android` sub-project as your Startup Project
/// (Solution Explorer->Right click on SKProjectName.Android->Set as Startup
/// Project), and then you'll have the option to deploy to any Android device
/// connected to your machine.
/// 
/// From the command line, or VS Code, you have to run the Android flavored
/// .csproj explicitly. You'll also need .NET's Android workload installed,
/// which only has to happen once.
/// 
/// ```bash
/// # Once, to get Android support for .NET
/// dotnet workload install android
/// 
/// # From the same folder as above
/// dotnet run --project ./Projects/Android/SKProjectName.Android.csproj
/// ```
/// 
/// ## Minimum "Hello Cube" Application
/// 
/// The template does provide some code to help provide new developers a base
/// to work from, but what parts of the code are really necessary? We can boil
/// "Hello Cube" down to something far simpler if we want to! This is the
/// simplest possible StereoKit application:
/// 
using StereoKit;

SK.Initialize();
SK.Run(() => {
	Mesh.Cube.Draw(Material.Default, Matrix.S(0.1f));
});
/// 
/// ## Next Steps
/// 
/// Awesome! That's pretty great, but what next? [Why don't we build some UI]({{site.url}}/Pages/Guides/User-Interface.html)?
/// Alternatively, you can check out the [StereoKit Ink](https://github.com/StereoKit/StereoKit-PaintTutorial)
/// repository, which contains an XR ink-painting application written in about
/// 220 lines of code! It's well commented, and is a good example to pick
/// through.
/// 
/// For additional learning resources, you can check out the SDK source, which
/// does contain a [number of small demo scenes]({{site.url}}/Pages/Guides/Sample-Code.html) 
/// that are excellent reference for a variety of different StereoKit features!
/// You can also check out the [Learning Resources]({{site.url}}/Pages/Guides/Learning-Resources.html)
/// page for a couple of repositories and links that may help you out.
/// 
/// And don't forget to peek in the API docs here! Most pages contain sample
/// code that illustrates how a particular function or property is used
/// in-context. The ultimate goal is to have a sample for 100% of the docs,
/// so if you're looking for one and it isn't there, use the 'Create an Issue'
/// link at the bottom of the web page to get it prioritized!
/// :End:
