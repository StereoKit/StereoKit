# Building StereoKit

If you're here because you want to use StereoKit to create something, then you might be a lot more interested in the [Getting Started Guide](https://stereokit.net/Pages/Guides/Getting-Started.html)! Most developers do _not_ need to build StereoKit from the repository.

However, here's a few guidelines for people who do need to build this repository!

StereoKit's native code builds with [CMake](https://cmake.org/) 3.21+ using the presets in [CMakePresets.json](CMakePresets.json). Preset names follow `[Platform]_[Arch]_[Debug|Release]`, like `Win32_x64_Release`, `Linux_Arm64_Debug` or `MacOS_Arm64_Release`. Most also have a `_Fast` variant that skips the test projects and uses ThinLTO, which makes for much quicker iteration. There's no Visual Studio solution, CMake and the `.csproj` files are the whole build.

## I just want to run the test project!

The test project is pretty spiffy, and it can be nice to see it in action! Once you have the prerequisites for your platform (see below) and the [.NET 10 SDK](https://dotnet.microsoft.com/download), this is all it takes:

```shell
### From StereoKit's root directory ###
dotnet run --project Examples/StereoKitTest/StereoKitTest.csproj
```

`StereoKitTest.csproj` builds StereoKit's native code for you before it compiles any C#, using the matching CMake preset (`[Platform]_[Arch]_Debug_Fast` for Debug, `[Platform]_[Arch]_Release` for Release). The first build fetches and builds the dependencies, so it'll take a little while.

## I want to modify code (Windows)

**Requisites:**
- Visual Studio 2022
    - VS Workload: Desktop development with C++
    - For ARM64 builds, the "MSVC ARM64 build tools" component
- [CMake](https://cmake.org/) 3.21+ (Visual Studio's bundled CMake works too)
- The [.NET 10 SDK](https://dotnet.microsoft.com/download) for the C# side

```shell
### From StereoKit's root directory ###

# Build the native library with the presets
cmake --preset Win32_x64_Release
cmake --build --preset Win32_x64_Release

# Run the native test app
./bin/intermediate/Win32_x64/Release/StereoKitCTest.exe

# Run the C# test app
dotnet run --configuration Release --project Examples/StereoKitTest/StereoKitTest.csproj
```

For ARM64, swap in the `Win32_Arm64_*` presets. Final binaries are copied to `bin/distribute`.

## I want to modify code (Linux)

Here's the pre-reqs you'll need first!
```shell
# here's the commands for installing Linux build pre-reqs:
sudo apt-get update
sudo apt-get install cmake ninja-build clang llvm lld pkg-config \
                     libx11-dev libxrandr-dev libxcursor-dev libxi-dev libfontconfig-dev \
                     libwayland-dev libxkbcommon-dev libdecor-0-dev
```

The last three are sk_app's Wayland backend. sk_app loads libwayland and
libxkbcommon at runtime, so these are only needed for their headers, and one
binary runs on both X11 and Wayland. They're found through pkg-config, and if
one is missing you'll quietly get an X11/XWayland-only build instead of an
error. Check the `Wayland backend:` line in the cmake configure output if you
expect native Wayland.

To build with cmake:
```shell
### From StereoKit's root directory ###

# Build using the presets
cmake --preset Linux_x64_Release
cmake --build --preset Linux_x64_Release

# Run the native test app
./bin/intermediate/Linux_x64_Release/StereoKitCTest

# To run the C# test app, you will need the .NET 10 SDK installed
dotnet run --configuration Release --project Examples/StereoKitTest/StereoKitTest.csproj

# check /bin/distribute for final binary files
```

## I want to cross-compile for Linux ARM64

You can build Linux ARM64 binaries right from an x64 Linux machine! The `Linux_Arm64_*` presets can find ARM64 headers and libraries in two ways. On an ARM64 Linux machine you don't need any of this, the regular Linux steps above build natively.

**Ubuntu or Debian multiarch.** This is what CI uses. Once arm64 is enabled as a multiarch architecture, install the cross compiler and the `:arm64` versions of the pre-reqs.
```shell
sudo apt-get install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu \
                     libx11-dev:arm64 libxrandr-dev:arm64 libxcursor-dev:arm64 libxi-dev:arm64 \
                     libwayland-dev:arm64 libxkbcommon-dev:arm64 libdecor-0-dev:arm64
```

**Any distro, with a sysroot.** Point `SK_SYSROOT` at an ARM64 sysroot, and the presets switch over to clang and lld from the Linux pre-reqs above. Valve's Steam Runtime 4 SDK makes a great sysroot, since it has every header StereoKit needs, and matches what the Steam Frame runs. It's a ~740MB download that unpacks to ~2.5GB.
```shell
mkdir -p ~/sysroots/steamrt4-arm64
curl -L https://repo.steampowered.com/steamrt4/images/latest-public-beta/com.valvesoftware.SteamRuntime.Sdk-arm64-steamrt4-sysroot.tar.gz \
  | tar -xz -C ~/sysroots/steamrt4-arm64

# Only needed the first time a build folder is configured
export SK_SYSROOT=~/sysroots/steamrt4-arm64
```

Then build away!
```shell
# Just the native binaries
cmake --preset Linux_Arm64_Release
cmake --build --preset Linux_Arm64_Release

# The C# test app, self-contained so the device doesn't need .NET installed.
# This lands in bin/arm64_Release/StereoKitTest/linux-arm64/publish/
dotnet publish Examples/StereoKitTest/StereoKitTest.csproj -c Release -r linux-arm64 --self-contained -p:SKSDKBuildMode=ARM64
```

`dotnet run` won't work here, since it tries to launch the ARM64 app on your x64 machine. Copy the publish folder over to the device and run it there instead.

## I want to modify code (macOS)

macOS builds for ARM64 (Apple Silicon). You'll need Xcode's command line tools for the compiler, plus CMake and Ninja.

```shell
xcode-select --install
brew install cmake ninja
```

Rendering on macOS goes through Vulkan via [MoltenVK](https://github.com/KhronosGroup/MoltenVK), which CMake downloads for you on the first configure, so there's nothing extra to install.

```shell
### From StereoKit's root directory ###
cmake --preset MacOS_Arm64_Release
cmake --build --preset MacOS_Arm64_Release

# Run the C# test app, with the .NET 10 SDK installed
dotnet run --configuration Release --project Examples/StereoKitTest/StereoKitTest.csproj
```

## I want to modify code (Android)

- Install [cmake](https://cmake.org/) 3.21+.
- Install [ninja](https://ninja-build.org/): `winget install Ninja-build.Ninja` on Windows. The Android presets use it.
- Install the Android NDK r25c, either via Android's SDK Manager in Android Studio, or [here](https://developer.android.com/ndk/downloads/revision_history).
- Add `NDK` with your NDK path to your environment variables.

```shell
# For Windows GUI, see: `Edit the system environment variables` in the Control
# Panel.

# Windows Command Line, '/' seems more reliable for something in cmake
setx NDK C:/Users/[user]/AppData/Local/Android/Sdk/ndk/25.2.9519653

# Powershell
[Environment]::SetEnvironmentVariable('NDK', 'C:/Users/[user]/AppData/Local/Android/Sdk/ndk/25.2.9519653', 'User')

# Linux
echo 'export NDK=$HOME/Android/Sdk/ndk/25.2.9519653' >> ~/.profile
```

Then build with the `Android_Arm64_*` presets for devices like Quest, or `Android_x64_*` for the emulator.

```shell
cmake --preset Android_Arm64_Release
cmake --build --preset Android_Arm64_Release
```

The Android C# test project, `Examples/StereoKitTest/StereoKitTest_NetAndroid/StereoKitTest_NetAndroid.csproj`, runs the Android cmake build for you before compiling its C# code, just like the desktop test project does. It needs the .NET Android workload, which you can get with `dotnet workload install android`.

## Running the tests

`tools/Run-Tests.ps1` is the broadest check for a change. It runs the C# tests on every platform the current machine can reach: the host platform natively, in both the Simulator and XR, plus the _other_ desktop platform through WSL on Windows, or Wine on Linux. XR legs need `monado-service` on your PATH, and legs the machine can't run are skipped instead of failed.

```shell
pwsh tools/Run-Tests.ps1                # every leg this machine can run
pwsh tools/Run-Tests.ps1 -noCross -noXR # just the host, in the Simulator
```

The switches are `-noNative`, `-noCross`, `-noXR`, and `-configuration Release|Debug`.

To run the C# tests yourself, pass `-test` to the test app. This runs every test in the Simulator, and saves the documentation screenshots to `tools/screenshots`. Add `-headless` to skip the window, or `-noscreens` to skip the screenshots.

```shell
dotnet run --project Examples/StereoKitTest/StereoKitTest.csproj -- -test
```

The native C API has its own headless test suites in `tools/tests`, which build as `SKTests` with the `Linux_x64_Tests` preset.

```shell
cmake --preset Linux_x64_Tests
cmake --build --preset Linux_x64_Tests
./bin/intermediate/Linux_x64_Tests/SKTests
```

## I want to build the whole NuGet package

The NuGet package build pipeline requires all the setup steps from above first! After that, you just need to run the [build powershell script](tools/Build-Nuget.ps1). This script builds the Windows x64, Linux x64, and Android binaries, runs tests, tracks some statistics, and packs whatever binaries are present. It runs on Windows (building Linux through WSL) or on Linux (building Windows through the `MinGW_*` presets). It doesn't build Linux ARM64 or macOS, so a package with every platform comes from CI.
