<p align="center"><img src="/tools/img/StereoKitWideBackground.svg" alt="StereoKit Logo" height="160"></p>
<p align="center">
    <a href="https://github.com/StereoKit/StereoKit/branches"><img src="https://img.shields.io/github/last-commit/StereoKit/StereoKit/develop" /></a>
    <a href="https://tldrlegal.com/license/mit-license"><img src="https://img.shields.io/github/license/StereoKit/StereoKit" /></a>
    <a href="https://www.nuget.org/packages/StereoKit/"><img src="https://img.shields.io/nuget/v/StereoKit" /></a>
    <a href="https://www.nuget.org/packages/StereoKit/"><img src="https://img.shields.io/nuget/dt/StereoKit" /></a>
</p>

StereoKit is an easy-to-use open source mixed reality library for building VR and MR applications with C# and OpenXR! It runs on Quest, Android XR, PC VR, and desktop, with a flatscreen simulator for development, and it has a C API for C/C++ developers too. Inspired by libraries like XNA and Processing, StereoKit is meant to be fun to use and easy to develop with, yet still quite capable of creating professional and business ready software.

The getting started guide [can be found here](https://stereokit.net/Pages/Guides/Getting-Started.html)!

Interested in news and updates about StereoKit? Maybe just looking for some extra help?

- Submit bugs on the [Issues tab](https://github.com/StereoKit/StereoKit/issues), and ask questions in the [Discussions tab](https://github.com/StereoKit/StereoKit/discussions)!
- Follow [koujaku](https://twitter.com/koujaku/) on Twitter for development news.
- Drop into the [Discord channel](https://discord.gg/jtZpfS7nyK) for discussion, help and updates.

![Screenshot](/tools/screenshots/FeatureImage.jpg)

## StereoKit Features

- Mixed Reality inputs like hands and eyes are trivial to access
- Easy and powerful UI and interactions
- Model formats: .gltf, .glb, .obj, .stl, .ply, .svg
- Texture formats: .jpg, .png, .tga, .bmp, .psd, .gif, .hdr, .pic, .qoi, ktx2, cubemaps
- Flexible shader/material system with built-in PBR
- Performance-by-default instanced render pipeline
- Skeletal/skinned animation
- Flat screen MR simulator with input emulation for easy development
- Builds your application to device in seconds, not minutes
- Runtime asset loading and cross-platform file picking
- [Documentation](https://stereokit.net/) generated directly from the source code, including screenshots

## Platform Support

StereoKit supports Meta Quest (standalone or over Link), Android XR, SteamVR, Varjo, Monado, and essentially everywhere OpenXR is! When there's no OpenXR runtime around, it falls back to a flatscreen simulator.

These are the binaries that ship in the NuGet package. The C# library targets .NET 8 (`net8.0`), so it works in any .NET 8 or newer project. StereoKit developers working from C/C++ should be fine to build any architecture from this list of platforms.

| Platform | x64 | ARM64 |
|----------|-----|-------|
| Windows | X | X |
| Linux   | X | X |
| Android | X | X |
| MacOS   |   | X |

If you require an additional architecture in the NuGet, please propose it as an Issue!

## Getting started

Follow [this guide](https://stereokit.net/Pages/Guides/Getting-Started.html) for a detailed introduction! This repository is the raw source for those who wish to build StereoKit themselves, the project templates and the NuGet packages referenced in the guide are how most people should build their applications!

StereoKit focuses on getting you productive with the least amount of code possible. You can actually do most tasks with a single line of code, including UI! Here's hello world with StereoKit, this is all you need to get up and running!

```CSharp
using StereoKit;

SK.Initialize();

Model helmet = Model.FromFile("DamagedHelmet.gltf");

SK.Run(() => {
    helmet.Draw(Matrix.TS(Vec3.Zero, 0.1f));
});
```

![Hello World](/tools/img/StereoKitMin.gif)

## FAQ

- **How do I get started using StereoKit?**
  
  For the majority of users, [go here](https://stereokit.net/Pages/Guides/Getting-Started.html), this introduction works from the command line or Visual Studio, and contains the most resources for getting started! For VS Code users, [go here](https://stereokit.net/Pages/Guides/Getting-Started-VS-Code.html), and for C/C++ users, [see here](https://stereokit.net/Pages/Guides/Getting-Started-Native.html)!

- **How do I use this repository?**
  
  This is where StereoKit's core SDK code resides, and the majority of users will not need to use it directly. C# developers will rely on [prebuilt packages from NuGet](https://www.nuget.org/packages/StereoKit/) and should refer to the getting started guides for instructions. If you wish to build StereoKit or the samples from scratch, see [the build guide](BUILDING.md)!

- **I would like to contribute to StereoKit! How do I start?**
  
  First off, thank you! :) Get comfortable with [building StereoKit from source](/BUILDING.md), and then check out [our contributor's guide](/CONTRIBUTING.md). Our maintainers are easily available on the StereoKit Discord, as well as GitHub Issues/Discussions! We'll be happy to help you out with whatever's on your mind!

- **Why is the MIT License appropriate for this project?**
  
  The MIT License is a copyright license that is easy to read and has a long history in open source. The MIT License is considered to be a low-friction choice for multiple downstream licensing models, including incorporation into commercial code.

## Dependencies

Just like all software, StereoKit is built on the shoulders of incredible people! Here's a list of the libraries StereoKit uses to get things done.

- [OpenXR](https://www.khronos.org/openxr/) - The standard for talking to XR runtimes.
- [openxr_loader_nano](https://github.com/maluoi/openxr_loader_nano) - A small drop-in replacement for the Khronos OpenXR loader.
- [sk_renderer](https://github.com/StereoKit/sk_renderer) - StereoKit's Vulkan renderer, texture compression, and the skshaderc shader compiler.
- [sk_app](https://github.com/StereoKit/sk_app) - Cross platform windowing and input.
- [SVSL](https://github.com/maluoi/SVSL) - Shader compilation, inside skshaderc.
- [volk](https://github.com/zeux/volk) - Vulkan function loading.
- [MoltenVK](https://github.com/KhronosGroup/MoltenVK) - Vulkan on MacOS.
- [astc-encoder](https://github.com/ARM-software/astc-encoder) - ASTC texture compression.
- [cgltf](https://github.com/jkuhlmann/cgltf) - Gltf format support.
- [meshoptimizer](https://github.com/zeux/meshoptimizer) - Gltf decompression and mesh optimization.
- [zstd](https://github.com/facebook/zstd) - Zstd decompression for supercompressed KTX2 textures.
- [Sean Barrett's stb libraries](https://github.com/nothings/stb) - Image and font format support.
- [QOI](https://github.com/phoboslab/qoi) - Image format support.
- [nanosvg](https://github.com/memononen/nanosvg) - SVG parsing.
- [miniaudio](https://github.com/mackron/miniaudio) - Audio playback.
- [sokol_time](https://github.com/floooh/sokol) - Cross platform high performance time.
