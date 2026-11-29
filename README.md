# IPTV-360

A controller-first IPTV client project targeting the Xbox 360.

> **Status:** early development. Portable playlist/profile/EPG parsing, settings models and adaptive-quality policy exist. The previous XenosWorks dashboard source includes playlist and guide UI, but the default Visual Studio solution is now being moved to the official Microsoft Xbox 360 XDK. The current official-XDK target is only a Direct3D boot/graphics smoke test; the complete dashboard, networking and playback have not yet been ported to that SDK.

## Official Xbox 360 build (Windows)

Requirements:

- Microsoft Xbox 360 XDK (the project is configured for the VS2010-era XDK platform toolset)
- Visual Studio 2010 SP1
- The XDK's **Xbox 360** Visual Studio platform integration

Open `IPTV-360.sln` in Visual Studio 2010, select **Release** and **Xbox 360**, then choose **Build Solution**. Do not select Win32. See [platform/xbox360/BUILD.md](platform/xbox360/BUILD.md) for details and current port limitations.

The project currently builds only `platform/xbox360/xdk_main.cpp`, a minimal official-XDK Direct3D initialization/present loop. The former XenosWorks UI source remains in `platform/xbox360/main.cpp` but is not part of this official XDK build. Its XenosWorks APIs cannot be used with Microsoft's XDK.

## Project layout

- `include/iptv360/` — portable core interfaces
- `src/` — portable core implementation
- `tests/` — desktop tests
- `platform/xbox360/` — official XDK bootstrap plus the earlier XenosWorks implementation
- `web/` — browser dashboard preview
- `docs/` — development roadmap

## Planned official-XDK work

1. Backport the portable C++17 core to the VS2010 compiler and standard library.
2. Port rendering and UI to the Xbox 360 Direct3D 9 API.
3. Port controller navigation to the XDK input APIs.
4. Replace curl/XenosWorks networking with XNet-compatible HTTP(S) transport.
5. Implement console storage, then media demuxing, decoding and audio output.
6. Verify on Xenia and physical RGH/JTAG hardware.

IPTV-360 is a player, not a source of channels. Use only playlists and streams you are authorized to access. Do not commit provider credentials or playlists.
