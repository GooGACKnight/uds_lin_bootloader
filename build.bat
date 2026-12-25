@echo off
setlocal
rem Build uds_lin_bootloader with the toolchain bundled in YT Config Tool (Windows VM)
set "TC=%APPDATA%\yt_config_tool"
set "GCC=%TC%\gcc-arm-none-eabi-10.3-2021.10\bin"
set "NINJA=%TC%\ninja-win"
set "CMAKE=%TC%\cmake-3.26.4-windows-x86_64\bin"
if not exist "%GCC%\arm-none-eabi-gcc.exe" (
  echo [ERROR] arm-none-eabi-gcc not found in "%GCC%"
  exit /b 1
)
if not exist "%NINJA%\ninja.exe" (
  echo [ERROR] ninja.exe not found in "%NINJA%"
  exit /b 1
)
if not exist "%CMAKE%\cmake.exe" (
  echo [ERROR] cmake.exe not found in "%CMAKE%"
  exit /b 1
)
set "PATH=%GCC%;%NINJA%;%CMAKE%;%PATH%"

rem pushd maps the UNC path (\\Mac\Home\...) to a temporary drive letter so CMake/Ninja work
pushd "%~dp0" || exit /b 1
if not exist build mkdir build

echo === [1/2] CMake configure ===
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE="%CD%\cmake\gcc.cmake" -DARM_CPU=cortex-m33+nodsp -DDEVICE_NAME=YTM32B1MC0 -DTOOLCHAIN=GCC
if errorlevel 1 goto fail

echo === [2/2] Build ===
cmake --build build
if errorlevel 1 goto fail

echo.
echo === BUILD OK ===
dir /b build\uds_lin_bootloader.elf build\uds_lin_bootloader.hex build\uds_lin_bootloader.s19 build\uds_lin_bootloader.map 2>nul
popd
exit /b 0

:fail
echo.
echo === BUILD FAILED ===
popd
exit /b 1
