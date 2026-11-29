# IPTV-360

A controller-first IPTV client project targeting the Xbox 360.

> **Status:** early development. Playlist/profile/EPG parsing, settings models and adaptive-quality policy exist in the portable core. The official Microsoft XDK target now has a native Direct3D dashboard shell, but playlist loading, networking and media playback are not yet connected to that interface.

## Official Xbox 360 build (Windows)

Requirements:

- Microsoft Xbox 360 XDK (VS2010-era platform toolset)
- Visual Studio 2010 SP1
- XDK's **Xbox 360** Visual Studio platform integration

Open IPTV-360.sln in Visual Studio 2010, select **Release** and **Xbox 360**, then choose **Build Solution**. Do not select Win32. See platform/xbox360/BUILD.md for details.

The official target compiles platform/xbox360/xdk_main.cpp. It renders Home, Live TV, Guide, Favorites and Settings, with D-pad navigation and basic A/B actions. It currently has no playlist-loading, guide-data, network or playback backend. The previous XenosWorks UI source remains in platform/xbox360/main.cpp and is not part of the official XDK build.

## Project layout

- include/iptv360/ — portable core interfaces
- src/ — portable core implementation
- tests/ — desktop tests
- platform/xbox360/ — official XDK dashboard shell plus the earlier XenosWorks implementation
- web/ — browser dashboard preview
- docs/ — development roadmap

## Planned official-XDK work

1. Backport the portable C++17 core to the VS2010 compiler and standard library.
2. Connect M3U playlist loading and source configuration to the native UI.
3. Port HTTP(S) networking to XNet and add Xbox storage/persistence.
4. Connect XMLTV guide data and favorites.
5. Implement media demuxing, decoding and audio output.
6. Verify on Xenia and physical RGH/JTAG hardware.

IPTV-360 is a player, not a source of channels. Use only playlists and streams you are authorized to access. Do not commit provider credentials or playlists.
