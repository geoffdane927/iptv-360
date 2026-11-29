# IPTV-360

A new, controller-first IPTV client for the Xbox 360, designed to run as a native `default.xex` and to be testable in Xenia Canary.

> **Project status: early development.** The portable M3U parser, multi-server profile serialization, XMLTV programme parser/now-next lookup, and desktop regression tests are implemented. The portable playback lifecycle and controller-driven main-menu model are now implemented and covered by desktop tests. This is not yet a playable IPTV client: the native screens are not connected to network playlist loading, XMLTV EPG, persistent profiles or a real Xbox decoder backend.

## Goals

- Native Xbox 360 application; no Android/Linux/Windows runtime on the console.
- Controller-first 720p/1080p-friendly interface.
- Multiple saved playlist/server profiles.
- M3U/M3U8 channel playlists, including common IPTV metadata such as `tvg-id`, `tvg-name`, `tvg-logo`, and `group-title`.
- XMLTV EPG: current programme, next programme, descriptions, and schedule grid.
- Xtream Codes-compatible account import (where supported by the provider).
- Search, categories, favourites, recently watched, and channel history.
- Live stream playback with clear codec/container compatibility reporting.
- Configuration stored locally on the console's writable storage device.

## Development principles

1. Build and test the parsing/data layer on a desktop before bringing it to the console.
2. Keep networking, storage, UI, and playback behind small platform interfaces.
3. Do not assume every IPTV URL is playable. HLS, MPEG-TS, codecs, TLS, and provider authentication must be tested independently on Xbox 360 and Xenia.
4. Never bundle or publish channel lists, credentials, or copyrighted streams. Users supply their own authorized provider URLs.
5. Keep Xenia compatibility a first-class test target, but verify all final behavior on real hardware too.

## Planned milestones

| Milestone | Scope | Status |
|---|---|---|
| 0 | Repository and portable-core foundation | Complete |
| 1 | M3U parser and automated tests | Implemented; desktop test passed |
| 2 | Multi-server profile data format and validation | Implemented; device storage adapter pending |
| 3 | Portable main-menu model and navigation | Implemented; Xbox rendering/input pending |
| 4 | HTTP(S) networking and playlist refresh | Planned |
| 5 | XMLTV EPG and “On now / Next” | Portable parser and lookup implemented; native download/UI pending |
| 6 | Portable playback engine lifecycle | Implemented; platform decoder/backend pending |
| 7 | Real-console and Xenia Canary test pass | Planned |

## Repository layout

- `include/iptv360/` — portable core interfaces
- `src/` — implementation
- `tests/` — desktop tests
- `platform/xbox360/` — Xbox 360 target integration notes and platform source
- `web/` — working desktop/browser dashboard preview and local video player
- `docs/` — development roadmap

## Desktop core build

```sh
cmake -S . -B build -DIPTV360_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

GitHub Actions runs the same portable-core build and test sequence. A successful desktop build does **not** imply an Xbox 360 `.xex` build. The Xbox target will be wired to the selected XDK or xsdk-gcc toolchain after the platform spike is established; see [platform/xbox360/README.md](platform/xbox360/README.md).

## Legal and privacy

IPTV-360 is a player, not a source of channels. Use only playlists and streams you are authorized to access. Server credentials should remain on the device and must not be committed to this repository.


## Modern dashboard preview (desktop/browser)

A working responsive dashboard prototype lives in [`web/`](web/). Open [`web/index.html`](web/index.html) in a modern browser to try the UI. It uses smooth web fonts, gradients, rounded cards, responsive layouts, and large navigation targets.

The preview currently supports:
- Saving multiple M3U/M3U8 source URLs in browser local storage.
- Importing M3U/M3U8 playlist files, parsing channel names/groups/TVG metadata, searching channels, and selecting a stream.
- Playing local MP4/video files directly through the browser's HTML5 video support. Files remain local and are not uploaded.
- A native XMLTV parser is present; the Xbox build now fetches XMLTV and displays now/next information when channel IDs match.

**Important:** this is a desktop/browser preview, not the Xbox 360 executable. Browser stream playback depends on browser codec support and provider CORS rules. See [`web/README.md`](web/README.md).

## Xbox 360 local video compatibility

The Xbox 360 native playback path is separate from browser MP4 playback. The current homebrew XMedia2 implementation documented in the platform notes plays WMV/ASF (WMV3/VC-1 + WMA), not arbitrary MP4. The native MP4 path therefore needs a conversion stage to a supported WMV/ASF profile before the console can play it. See [`platform/xbox360/PLAYBACK.md`](platform/xbox360/PLAYBACK.md). No native MP4 decoder or finished `.xex` is claimed yet.


## Native Xbox 360 dashboard renderer

A native Xenos GPU dashboard shell is now in `platform/xbox360/`. It uses the XenosWorks xsdk GPU/presentation APIs and the ImGui-XSDK backend for controller navigation, rounded panels and gradient surfaces. It uses ImGui's compiled-in default font, so the XEX needs no separately copied font file. Build instructions and controls are in [`platform/xbox360/BUILD.md`](platform/xbox360/BUILD.md).

This is a native source/build target, but it has not yet been compiled or launched with the local toolchain. The first native build should be treated as a bring-up test. The native Sources page supports multiple saved playlist/EPG URLs. Live TV downloads M3U over HTTP/HTTPS, parses channels, supports name search and group filtering, and displays XMLTV now/next data when an EPG URL is configured. The Guide screen lists current and next programmes for matched channels. Favorites are saved per source profile. Settings includes Midnight, Ocean, AMOLED, Light, Sunset and Custom themes, plus accent color, corner rounding, interface scale and compact spacing; these preferences persist locally. Video playback is still outstanding. Network downloads currently run synchronously and can pause the UI. The `game:` file paths and native cross-build remain unverified on Xenia and hardware.
