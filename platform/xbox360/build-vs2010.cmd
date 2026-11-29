@echo off
setlocal
if "%~1"=="" (
  echo Usage: build-vs2010.cmd ^<solution-root^> ^<Debug^|Release^> [--clean]
  exit /b 2
)
set "ROOT=%~1"
set "CONFIG=%~2"
if "%CONFIG%"=="" set "CONFIG=Release"
if not defined XSDK_ROOT (
  echo ERROR: Set XSDK_ROOT to the XenosWorks xsdk source directory.
  echo Example: set XSDK_ROOT=C:\xsdk
  exit /b 2
)
if not defined XSDK_TOOLCHAIN (
  echo ERROR: Set XSDK_TOOLCHAIN to the directory containing the powerpc-xsdk-elf tools.
  echo Example: set XSDK_TOOLCHAIN=C:\xsdk-gcc
  exit /b 2
)
where cmake >nul 2>nul || (echo ERROR: CMake 3.25 or newer is required.& exit /b 2)
where ninja >nul 2>nul || (echo ERROR: Ninja is required and must be on PATH.& exit /b 2)
if not exist "%XSDK_ROOT%\cmake\xsdk.cmake" (
  echo ERROR: "%XSDK_ROOT%\cmake\xsdk.cmake" was not found.
  exit /b 2
)
if not exist "%XSDK_ROOT%\build\libxsdk.a" (
  echo ERROR: xsdk is not built. Run make in XSDK_ROOT using the xsdk toolchain environment first.
  exit /b 2
)
set "BUILD=%ROOT%build-xbox360-vs2010"
if /I "%~3"=="--clean" cmake -E rm -rf "%BUILD%"
cmake -S "%ROOT%platform\xbox360" -B "%BUILD%" -G Ninja -DCMAKE_TOOLCHAIN_FILE="%XSDK_ROOT%\cmake\xsdk.cmake" -DXSDK_ROOT="%XSDK_ROOT%" -DXSDK_TOOLCHAIN="%XSDK_TOOLCHAIN%" -DCMAKE_BUILD_TYPE=%CONFIG%
if errorlevel 1 exit /b %errorlevel%
cmake --build "%BUILD%" --parallel
if errorlevel 1 exit /b %errorlevel%
echo.
echo Build complete: %BUILD%\iptv360_xbox360.xex
echo Copy cacert.pem beside the XEX if you use HTTPS sources.
exit /b 0
