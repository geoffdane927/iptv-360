# Xbox 360 target

This directory contains the native console application and adapters. The portable core remains independent of XDK headers so it can be built and tested separately.

## Target requirements

- Produce a native PowerPC Xbox 360 `.xex`; no managed runtime or desktop compatibility layer.
- Use the controller as the primary input device.
- Keep UI rendering, HTTP transport, storage, and media playback behind interfaces.
- Use XenosWorks xsdk and its `powerpc-xsdk-elf` GCC toolchain for the current native target. Do not mix it with the official Microsoft XDK toolchain.

## Toolchain and build

The root `IPTV-360.sln` is a Visual Studio 2010-compatible Makefile-project wrapper. It invokes CMake and Ninja, which in turn use the XenosWorks PowerPC cross-compiler. VS2010's own MSVC compiler is not used to compile the Xbox binary. See [BUILD.md](BUILD.md) for the VS2010 and Linux build procedures.

The Linux cross-build is the recommended path. A Windows VS2010 build is possible only if a Windows-hosted xsdk checkout, compatible PowerPC toolchain, CMake 3.25+, Ninja and dependencies are installed and available on PATH. If the toolchain is Linux-only, build on Linux; VS2010 cannot execute it natively.

## Playback feasibility gate

Playlist parsing is not video playback. Before choosing a decoder, test legal sample streams on both real hardware and Xenia Canary:

- MPEG-TS with H.264/AAC
- HLS with a simple master/media playlist
- HTTP and HTTPS delivery
- Provider redirects and user-agent requirements

Record container, video profile/level, audio codec, resolution, and observed behavior. Modern codecs and TLS configurations may be unsupported; the UI must explain unsupported streams instead of hanging.

## Native renderer target

The native dashboard in `main.cpp` uses XenosWorks xsdk GPU/presentation APIs and ImGui-XSDK at 720p. It uses ImGui's built-in font. The Sources screen stores multiple profiles; Live TV downloads and parses M3U over HTTP/HTTPS, supports search and group filtering, and displays XMLTV now/next; Favorites persist per profile; Settings supports theme presets and custom appearance. Actual video playback and a full multi-day EPG grid are not implemented. The adaptive quality controller is policy code only until a native decoder/demuxer supplies telemetry and rendition switching.
