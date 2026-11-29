# Native Xbox 360 dashboard

The native dashboard uses [XenosWorks xsdk](https://github.com/xenosworks/xsdk) for Xenos GPU/presentation and controller input, plus [imgui-xenon](https://github.com/xenosworks/imgui-xenon). ImGui's built-in font is compiled into the XEX. The supported native compiler is the **powerpc-xsdk-elf GCC toolchain**, not Microsoft's Visual C++ compiler.

## Requirements

- An RGH/JTAG Xbox 360 that can launch unsigned XEX files, or Xenia Canary for an initial smoke test.
- XenosWorks xsdk source checkout and its powerpc-xsdk-elf toolchain, installed as described in [xsdk Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md).
- Build xsdk once; `make` in the xsdk checkout must produce `build/libxsdk.a`.
- CMake 3.25+, Ninja, Git, and network access. CMake fetches the pinned ImGui backend, XenosWorks curl and Mbed TLS sources.

## Build on Linux (recommended)

From the repository root, set paths to your local xsdk checkout and cross-compiler:

```bash
export XSDK_ROOT="$HOME/xsdk"
export XSDK_TOOLCHAIN="$HOME/xsdk-gcc"
make -C "$XSDK_ROOT"
cmake -S platform/xbox360 -B build-xbox360 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$XSDK_ROOT/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$XSDK_TOOLCHAIN" \
  -DXSDK_ROOT="$XSDK_ROOT" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-xbox360 --parallel
```

Expected outputs are `build-xbox360/iptv360_xbox360.xex` and `build-xbox360/cacert.pem`. Copy the certificate beside the XEX for verified HTTPS requests. No font file is needed.

## Visual Studio 2010 solution

Open **`IPTV-360.sln`** at the repository root. It is a VS2010-compatible Makefile-project solution that invokes the CMake/Ninja build wrapper at `platform/xbox360/build-vs2010.cmd`. It is an IDE/build entry point; **VS2010's MSVC compiler does not compile the Xbox source**. The actual target is PowerPC and must be compiled by XenosWorks' `powerpc-xsdk-elf` GCC toolchain.

Before launching Visual Studio, open a command prompt and set the environment variables to real Windows-accessible installations:

```bat
set XSDK_ROOT=C:\xsdk
set XSDK_TOOLCHAIN=C:\xsdk-gcc
```

The paths above are examples. Ensure CMake 3.25+, Ninja, Git, and the cross-compiler executables are on `PATH`. Build xsdk first so `%XSDK_ROOT%\build\libxsdk.a` exists. Launch Visual Studio from that same command prompt, open `IPTV-360.sln`, select **Release | Win32**, and choose **Build Solution**. The Win32 label is required by the VS2010 Makefile-project format; the output is still a PowerPC Xbox 360 XEX.

A Windows build is only possible if the xsdk checkout, its static library, and the cross-compiler are usable from Windows. If your existing xsdk toolchain is installed only on Linux/WSL, build using the Linux commands above; VS2010 cannot directly execute a Linux compiler. Do not substitute the official Microsoft XDK compiler: this project currently targets XenosWorks xsdk APIs.

The VS2010 wrapper uses the separate `build-xbox360-vs2010` directory and does not overwrite the Linux `build-xbox360` directory. Debug/Release are forwarded as CMake build types.

## Run

Copy `iptv360_xbox360.xex` and `cacert.pem` into the same folder on the console, then launch the XEX from Aurora, XeXMenu or another homebrew file browser. HTTP playlist URLs do not require the certificate file; HTTPS validation uses it. xsdk writes `iptv360_xbox360.log` beside the XEX.

- D-pad / left stick: move through the navigation.
- A: activate the selected item.
- B: return to the dashboard overview.
- Back: exit to the Xbox dashboard.

## Current native features and limitations

- Native Xenos GPU frame loop targeting 720p with double buffering.
- Controller navigation and TV-friendly UI screens: Overview, Sources, Live TV, Guide, Favorites and Settings.
- HTTP/HTTPS M3U and XMLTV downloads, channel filtering/search, now/next guide and profile-scoped favorites.
- Theme presets and custom appearance settings.
- Manual/Automatic video-quality preference and a portable adaptive-quality policy. Actual quality switching requires a real media backend.
- Downloads are currently synchronous and can pause the UI.
- Actual video demuxing, decoding and audio output are **not implemented**. The native target and runtime have not yet been verified on physical hardware or Xenia.

A successful build only confirms that the toolchain produced an XEX. It does not establish that the executable boots or that IPTV streams play.
