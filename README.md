# IPTV-360

A new, controller-first IPTV client for the Xbox 360, designed to run as a native `default.xex` and to be testable in Xenia Canary.

> **Project status: early development.** The portable M3U parser, multi-server profile serialization, and desktop regression tests are implemented. The portable playback lifecycle and controller-driven main-menu model are now implemented and covered by desktop tests. This is not yet a playable IPTV client: the Xbox renderer/input adapter, network transport, XMLTV EPG, and a real Xbox decoder backend remain in development.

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
| 5 | XMLTV EPG and “On now / Next” | Planned |
| 6 | Portable playback engine lifecycle | Implemented; platform decoder/backend pending |
| 7 | Real-console and Xenia Canary test pass | Planned |

## Repository layout

- `include/iptv360/` — portable core interfaces
- `src/` — implementation
- `tests/` — desktop tests
- `platform/xbox360/` — Xbox 360 target integration notes and, later, platform source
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
