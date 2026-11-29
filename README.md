# IPTV-360

A controller-first IPTV client for the Xbox 360, targeting a native `default.xex` and Xenia Canary for initial smoke testing.

> **Project status: early development.** The portable playlist/profile/EPG parsers, UI model, theme/favorites persistence models, and adaptive quality policy are implemented with desktop tests. The native dashboard source includes Xenos GPU presentation, controller navigation, HTTP(S) playlist/EPG downloads, and settings. Native build/runtime verification is still outstanding, and actual video demuxing/decoding/audio playback is not implemented.

## Goals

- Native Xbox 360 application; no Android/Linux/Windows runtime on the console.
- Controller-first 720p-friendly interface.
- Multiple saved playlist/server profiles.
- M3U/M3U8 channel playlists and XMLTV EPG.
- Search, categories and favourites.
- Live stream playback with clear codec/container compatibility reporting.
- Configuration stored locally on the console's writable storage device.

## Development principles

1. Build and test the parsing/data layer on a desktop before bringing it to the console.
2. Keep networking, storage, UI, and playback behind small platform interfaces.
3. Do not assume every IPTV URL is playable. HLS, MPEG-TS, codecs, TLS, and provider authentication must be tested independently on Xbox 360 and Xenia.
4. Never bundle or publish channel lists, credentials, or copyrighted streams. Users supply their own authorized provider URLs.
5. Verify final behavior on real hardware as well as Xenia.

## Build

### Desktop portable core

```sh
cmake -S . -B build -DIPTV360_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Native Xbox 360

The native target uses XenosWorks xsdk and its `powerpc-xsdk-elf` GCC toolchain, not the official Microsoft XDK or Visual Studio's MSVC compiler. See [platform/xbox360/BUILD.md](platform/xbox360/BUILD.md) for the full Linux build guide and the Visual Studio 2010 solution wrapper.

Open [IPTV-360.sln](IPTV-360.sln) in Visual Studio 2010 if you want the IDE entry point. It is a VS2010-compatible Makefile project that calls CMake/Ninja; it does not compile the PowerPC target with `cl.exe`. A Windows-hosted xsdk toolchain is required for Build Solution to work on Windows. If your toolchain is Linux-only, use the Linux build commands in the guide.

A successful native build only means an XEX was produced. It does not prove the XEX boots or that video playback works.

## Repository layout

- `include/iptv360/` — portable core interfaces
- `src/` — portable implementation
- `tests/` — desktop tests
- `platform/xbox360/` — native dashboard, platform adapters and build files
- `web/` — desktop/browser dashboard preview
- `docs/` — development roadmap

## Xbox 360 status

The native dashboard source contains Overview, Sources, Live TV, Guide, Favorites and Settings screens. The Sources page manages M3U/EPG profiles; Live TV downloads playlists and displays channels; XMLTV now/next and favorites are supported in the UI; appearance and video-quality preferences are persisted. Downloads are synchronous and can temporarily pause the UI. Adaptive quality is not active until a native media backend supplies measurements and can switch renditions.

Actual video demuxing, decoding and audio output are not implemented. The native cross-build and runtime remain unverified on physical hardware and Xenia. The browser preview's playback capability is separate and does not imply Xbox playback support.

## Legal and privacy

IPTV-360 is a player, not a source of channels. Use only playlists and streams you are authorized to access. Server credentials should remain on the device and must not be committed to this repository.
