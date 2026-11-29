# Xbox 360 target

This directory will contain the native console application and adapters. The portable parser in `iptv360_core` must remain independent of XDK headers so it can be tested on desktop and emulator-hosted builds.

## Target requirements

- Produce a native `default.xex`; no managed runtime or desktop compatibility layer.
- Use the controller as the primary input device.
- Store profiles and cache data under a user-writable HDD/USB title data directory. Never write into the executable directory as the only persistence mechanism.
- Keep UI rendering, HTTP transport, storage, and media playback behind interfaces so XDK and Xenia behavior can be tested independently.

## Toolchain integration

The exact build target is intentionally not guessed yet. The repository owner has both an Xbox 360 XDK installation and an xsdk-gcc/XenosWorks toolchain available in their development environment. Those are different build environments and must not be mixed accidentally.

The next platform spike must establish:
1. Which toolchain is the selected release target (official XDK or homebrew xsdk-gcc).
2. A minimal entry point and linker configuration that produce a bootable `.xex`.
3. Controller input and a simple 2D screen.
4. File read/write on the intended storage device.
5. A desktop/Xenia smoke test before networking is introduced.

No claim of XDK or Xenia compatibility should be made until a real `.xex` has been built and launched.

## Playback feasibility gate

Playlist parsing is not video playback. Before choosing a decoder, test a small set of legal sample streams on both real hardware and Xenia Canary:

- MPEG-TS with H.264/AAC
- HLS with a simple master/media playlist
- HTTP and HTTPS delivery
- Provider redirects and user-agent requirements

Record container, video profile/level, audio codec, resolution, and observed behavior. Modern codecs and TLS configurations may be unsupported; the UI must explain unsupported streams instead of hanging.


## Native renderer target

The native dashboard in `main.cpp` uses the XenosWorks xsdk GPU/presentation APIs and ImGui-XSDK renderer at 720p. It uses ImGui's built-in font, so no font upload is needed. The Sources screen stores multiple profiles; Live TV downloads and parses M3U over HTTP/HTTPS, supports search and displays XMLTV now/next; Favorites persist per profile; Settings supports palette presets and custom appearance. Playback and the full EPG schedule grid are not implemented. Video settings now persist Automatic or Manual mode and a 240p–1080p maximum; the portable adaptive policy consumes throughput, buffer, decoder-FPS and dropped-frame telemetry and exposes rendition-cap changes to future playback backends. It is not active until a native decoder/demuxer implements telemetry and rendition switching. Build and deployment instructions are in [BUILD.md](BUILD.md).

The target is built separately from the portable desktop core. Use the XenosWorks xsdk toolchain file, not the old official XDK project templates. The native target also builds XenosWorks curl and Mbed TLS from their `xenon` branches for HTTP/HTTPS playlist and XMLTV downloads.
