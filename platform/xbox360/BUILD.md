# Official Microsoft Xbox 360 XDK build

The root Visual Studio solution now targets the **Microsoft Xbox 360 XDK** platform directly. It is no longer a Win32 Makefile wrapper for XenosWorks xsdk.

## Your Windows setup

The project is intended for the installation you already have:

- Microsoft Xbox 360 XDK 2.0.21256.3
- Visual Studio 2010 with SP1
- XDK's Visual Studio Xbox 360 platform integration
- The XDK installation path is normally exposed as `%XEDK%`, e.g. `C:\Program Files (x86)\Microsoft Xbox 360 SDK`

The project uses the XDK's `2010-01` platform toolset. That is the Xbox 360-specific toolset registered with the VS2010 project system.

## Build in Visual Studio 2010

1. Open `IPTV-360.sln` from the repository root in **Visual Studio 2010**.
2. In the configuration selector, choose **Release**.
3. In the platform selector, choose **Xbox 360** (not Win32).
4. Select **Build → Build Solution** or press `Ctrl+Shift+B`.
5. The current XDK bootstrap target is configured to produce `bin\Release\IPTV-360-XDK.xex`. The debug configuration writes to `bin\Debug\`.

If **Xbox 360** is missing from the platform selector, the VS2010 XDK integration is not registered correctly. Confirm the XDK's VS2010 integration is installed and that VS2010 SP1 is installed; restarting Visual Studio after installing the integration may be necessary.

## What this first XDK target currently does

The official-XDK project currently compiles `xdk_main.cpp`, a small native Direct3D 9 bootstrap that creates the Xbox 360 graphics device, clears the screen and presents frames. It is intentionally a minimal toolchain/boot smoke test, not the complete IPTV application yet.

The existing `main.cpp` and `CMakeLists.txt` are the earlier XenosWorks implementation. They use `xsdk/*` headers and `imgui_impl_xsdk`; they are **not** included in the Microsoft XDK project because those APIs do not exist in the official SDK. The full interface, controller navigation, XNet networking, persistence and media pipeline still need to be ported to official XDK APIs.

The portable core also currently uses C++17 constructs. VS2010's Xbox 360 compiler is an older compiler and cannot build that code unchanged. The core must be backported to the language/library features supported by the XDK compiler before it can be linked into the native project.

## Output and testing

The project uses title ID `0x49503630` and requests the insecure-sockets privilege for later network integration. The XEX can be copied to an RGH/JTAG console and launched from Aurora or XeXMenu once the XDK image build succeeds. The current bootstrap only clears the screen; it does not download playlists or play video.

A successful compile is not yet evidence that the full IPTV client works. This commit establishes the official XDK project structure and a minimal native graphics target. The full app port and physical-console test remain outstanding.

## Legacy XenosWorks build

`platform/xbox360/CMakeLists.txt` is retained as a separate experimental XenosWorks xsdk build description. It is not used by `IPTV-360.sln`. Do not select its GCC toolchain when building the official XDK target.
