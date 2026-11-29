# Xbox 360 platform

The default Windows solution targets the **official Microsoft Xbox 360 XDK** using the VS2010 Xbox 360 platform and 2010-01 toolset.

- IPTV-360.sln: VS2010 solution configured for Debug|Xbox 360 and Release|Xbox 360.
- IPTV-360.vcxproj: native XDK application project.
- xdk_main.cpp: native Direct3D 9 IPTV dashboard shell with controller navigation.
- iptv360.xex.xml: XEX image metadata and title ID.

Build steps are in BUILD.md.

## Port status

The XDK build now displays a native interface with Home, Live TV, Guide, Favorites and Settings sections. It supports D-pad section/row navigation and A/B menu actions. It is an interface prototype, not yet a functional player: no playlist can be loaded, and there is no guide feed, networking, persistence or media playback.

The previous dashboard in main.cpp depends on XenosWorks xsdk/* APIs and its ImGui backend, so it is not compiled by the official project. The portable core also uses C++17 features that need a VS2010-compatible backport.

Remaining work includes connecting the playlist/profile/EPG core, XNet HTTP(S), Xbox file storage and a real media demux/decode/audio backend.
