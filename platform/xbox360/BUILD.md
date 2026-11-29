# Native Xbox 360 dashboard

The native dashboard uses [XenosWorks xsdk](https://github.com/xenosworks/xsdk) for the console's Xenos GPU, 720p presentation and controller input, plus [imgui-xenon](https://github.com/xenosworks/imgui-xenon) for widgets, gradients and gamepad navigation. It uses ImGui's compiled-in default font, so the XEX is self-contained and no separate font file is needed. No Microsoft XDK headers or binaries are required.

## Requirements

- An RGH/JTAG Xbox 360 that can launch unsigned XEX files, or Xenia Canary for an initial smoke test.
- The XenosWorks xsdk checkout and its powerpc-xsdk-elf toolchain installed as described in [xsdk Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md).
- xsdk built once: run `make` in the xsdk checkout. The build must produce `build/libxsdk.a`.
- CMake 3.25+, Ninja, and network access for CMake to fetch the pinned ImGui backend, XenosWorks curl and Mbed TLS sources.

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

The build produces `build-xbox360/iptv360_xbox360.xex` and `build-xbox360/cacert.pem`. Copy both beside each other for verified HTTPS requests. There is no font file to copy: ImGui's default font is compiled into the XEX. The ImGui backend is pinned to commit `66f7e0330c9ad5bf252592f0b2c7c462becd1690`; the curl and Mbed TLS dependencies currently follow their XenosWorks branches.

## Run

Copy `iptv360_xbox360.xex` and `cacert.pem` into the same folder on the console, then launch the XEX from Aurora, XeXMenu or another homebrew file browser. HTTP playlist URLs do not require the certificate file; HTTPS validation uses it. xsdk writes `iptv360_xbox360.log` beside the XEX.

- D-pad / left stick: move through the navigation.
- A: activate the selected item.
- B: return to the dashboard overview.
- Back: exit to the Xbox dashboard.

## What the native renderer currently implements

- Native Xenos GPU frame loop at 720p, with vblank-paced double buffering.
- Gamepad navigation, focus highlighting, and large TV-friendly targets.
- A modern dark theme with gradient hero panel, rounded cards, sidebar and status bar.
- Overview, Sources, Live TV, Favorites and Settings screens; Guide still needs a native schedule layout.
- HTTP/HTTPS playlist download with redirects, timeouts and a 12 MiB response cap.
- Live TV channel list with search and XMLTV now/next details.
- Persistent favorites scoped to their source profile.
- Theme presets: Midnight, Ocean, AMOLED, Light, Sunset and Custom; adjustable accent color, corner rounding, interface scale and compact spacing. Appearance settings save to `game:\\iptv360-theme.cfg`.

The Sources page has a native multi-profile editor for named M3U/EPG URLs, stored in `game:\\iptv360-profiles.txt`. The active source is stored in `game:\\iptv360-active.txt`; favorites are in `game:\\iptv360-favorites.txt`; appearance is in `game:\\iptv360-theme.cfg`. All of these `game:` file paths still need read/write verification on Xenia and hardware. Playlist and EPG downloads are synchronous and can temporarily freeze the UI while waiting for the server. The Guide schedule grid and actual video playback are not implemented; Live TV currently browses channels and shows XMLTV now/next metadata only. Direct MP4 decoding is not claimed. The native build and runtime are still unverified.
