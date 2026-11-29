# Xbox 360 platform

The default Windows solution now targets the **official Microsoft Xbox 360 XDK** using the VS2010 Xbox 360 platform and `2010-01` toolset.

- `IPTV-360.sln`: VS2010 solution configured for `Debug|Xbox 360` and `Release|Xbox 360`.
- `IPTV-360.vcxproj`: native XDK application project.
- `xdk_main.cpp`: minimal Direct3D 9 boot/graphics smoke test.
- `iptv360.xex.xml`: XEX image metadata and title ID.

Build steps are in [BUILD.md](BUILD.md).

## Port status

This is the initial official-XDK target, **not yet the complete IPTV app**. The previous dashboard in `main.cpp` depends on XenosWorks `xsdk/*` APIs and the XenosWorks ImGui backend, so it is deliberately not compiled by the official project. The XDK bootstrap initializes the console graphics device and presents a blank frame. The existing portable core also uses C++17 features that need a VS2010-compatible backport.

The next porting tasks are the Direct3D 9 renderer/UI, controller input, XNet HTTP(S) transport, Xbox file storage, and finally a real media demux/decode/audio backend. No video playback is implemented.
