# Official Microsoft Xbox 360 XDK build

The root Visual Studio solution targets the **Microsoft Xbox 360 XDK** directly.

## Windows requirements

- Microsoft Xbox 360 XDK 2.0.21256.3
- Visual Studio 2010 with SP1
- XDK's Visual Studio Xbox 360 platform integration
- %XEDK% normally points to C:\Program Files (x86)\Microsoft Xbox 360 SDK

The project uses the XDK's 2010-01 platform toolset.

## Build

1. Open IPTV-360.sln in **Visual Studio 2010**.
2. Select **Release** and **Xbox 360** in the configuration selectors.
3. Choose **Build → Build Solution** (or press Ctrl+Shift+B).
4. The output is configured as bin\Release\IPTV-360-XDK.xex; Debug writes to bin\Debug\.

Do not select Win32. If Xbox 360 is missing from the platform list, repair the XDK's VS2010 integration and restart Visual Studio.

## What is in the current XDK build

The native target now renders an IPTV dashboard shell using Xbox 360 Direct3D 9. It has Home, Live TV, Guide, Favorites and Settings sections, bitmap-rendered text, highlighted menu rows and controller navigation:

- D-pad left/right changes sections.
- D-pad up/down moves the highlighted row.
- A opens a section from Home (Live TV, Guide, Favorites or Settings).
- B resets the current row selection.

The shell is real native XDK rendering, but it is **not yet a working IPTV player**. The Live TV page explicitly shows that no playlist is loaded. Playlist loading, source editing, XMLTV data, HTTP(S), persistence, stream decoding and audio/video output are not connected to this XDK UI yet.

## Port status and architecture

The official project compiles xdk_main.cpp. The older main.cpp and CMake target are the XenosWorks implementation; they depend on xsdk/* and imgui_impl_xsdk, which are not Microsoft XDK APIs. The portable core also uses C++17 constructs that VS2010 cannot compile unchanged.

Next work is to connect the existing playlist/profile/EPG core through a VS2010-compatible backport, add XNet networking and Xbox storage, and then integrate an actual demux/decode/audio pipeline. No video playback is implemented yet.

## XEX metadata

The project uses title ID 0x49503630 and requests the insecure-sockets privilege for planned network integration. The generated XEX can be copied to an RGH/JTAG console and launched from Aurora or XeXMenu after a successful build.

## Legacy XenosWorks build

platform/xbox360/CMakeLists.txt remains as a separate experimental XenosWorks build description. It is not used by IPTV-360.sln.
