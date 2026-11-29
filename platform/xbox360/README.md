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

The first native dashboard shell is implemented in `main.cpp`, using the XenosWorks xsdk GPU/presentation APIs and the ImGui-XSDK renderer. It draws at 720p with gamepad navigation, a built-in font TrueType font, rounded panels, gradients and TV-sized controls. Build and copy instructions are in [BUILD.md](BUILD.md).

This target is built separately from the portable desktop core. Use the XenosWorks xsdk toolchain file; do not try to compile this source with the old official XDK project templates. The shell does not yet load playlists, show programme data or play media.
