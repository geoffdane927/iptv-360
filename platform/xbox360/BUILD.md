# Native Xbox 360 dashboard

The native dashboard uses [XenosWorks xsdk](https://github.com/xenosworks/xsdk) for the console's Xenos GPU, 720p presentation and controller input, plus [imgui-xenon](https://github.com/xenosworks/imgui-xenon) for widgets, gradients and gamepad navigation. It uses ImGui's compiled-in default font, so the XEX is self-contained and no separate font file is needed. No Microsoft XDK headers or binaries are required.

## Requirements

- An RGH/JTAG Xbox 360 that can launch unsigned XEX files, or Xenia Canary for an initial smoke test.
- The XenosWorks xsdk checkout and its powerpc-xsdk-elf toolchain installed as described in [xsdk Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md).
- xsdk built once: run `make` in the xsdk checkout. The build must produce `build/libxsdk.a`.
- CMake 3.25+, Ninja, and network access for CMake to fetch the pinned ImGui backend source.

## Build

From the root of this repository:

```bash
cmake -S platform/xbox360 -B build-xbox360 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/xsdk/cmake/xsdk.cmake \
  -DXSDK_TOOLCHAIN=$HOME/xsdk-gcc \
  -DXSDK_ROOT=$HOME/xsdk \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-xbox360
```

The output is `build-xbox360/iptv360_xbox360.xex`. The build also places `Roboto-Medium.ttf` beside the executable; keep that font file beside the XEX when copying it to the console. The dependency is pinned to ImGui backend commit `66f7e0330c9ad5bf252592f0b2c7c462becd1690` so a future upstream change cannot silently alter the renderer.

## Run

Copy both `iptv360_xbox360.xex` and `Roboto-Medium.ttf` into the same folder on the console, then launch the XEX from Aurora, XeXMenu or another homebrew file browser. xsdk writes `iptv360_xbox360.log` beside the XEX.

- D-pad / left stick: move through the navigation.
- A: activate the selected item.
- B: return to the dashboard overview.
- Back: exit to the Xbox dashboard.

## What the native renderer currently implements

- Native Xenos GPU frame loop at 720p, with vblank-paced double buffering.
- Roboto TrueType font rasterized into ImGui's anti-aliased font atlas.
- Gamepad navigation, focus highlighting, and large TV-friendly targets.
- A modern dark theme with gradient hero panel, rounded cards, sidebar and status bar.
- Overview plus Live TV, Guide, Sources, Favorites and Settings navigation destinations.

This is a native dashboard shell, not a completed IPTV application yet. The source manager, M3U loading, current-programme EPG, persistent device profiles and stream playback still need to be connected to the existing portable core and platform services. Direct MP4 decoding is not claimed. This change has not yet been built with the user's local cross-toolchain or launched in Xenia / on a console; do that next and inspect the XEX log if it fails.
