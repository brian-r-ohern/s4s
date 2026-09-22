@echo off
rem SPDX-License-Identifier: Apache-2.0
setlocal EnableExtensions EnableDelayedExpansion

set "ROOT=%~dp0"
set "DISTRO=0"
set "MAKE_GOLD=0"
if not "%~2"=="" goto usage
if not "%~1"=="" (
  if /I "%~1"=="--distro" set "DISTRO=1"
  if /I "%~1"=="--make-gold" set "MAKE_GOLD=1"
  if "!DISTRO!!MAKE_GOLD!"=="00" goto usage
)
if "%DISTRO%%MAKE_GOLD%"=="00" (set "BUILD_TYPE=RelWithDebInfo") else (set "BUILD_TYPE=Release")
if defined S4S_BUILD_DIR (set "BUILD=%S4S_BUILD_DIR%") else (set "BUILD=%ROOT%build\cpp-gcc")
if not defined MSYS2_UCRT64 set "MSYS2_UCRT64=C:\msys64\ucrt64\bin"
set "PATH=%MSYS2_UCRT64%;%PATH%"

call :require cmake.exe || exit /b 2
call :require ninja.exe || exit /b 2
call :require g++.exe || exit /b 2

echo Build environment:
echo Build directory: %BUILD%
cmake --version | findstr /b /c:"cmake version"
g++ --version | findstr /n "." | findstr "^1:"
echo Target architecture:
g++ -dumpmachine

cmake -S "%ROOT%cpp" -B "%BUILD%" -G Ninja ^
  -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if errorlevel 1 exit /b 1
cmake --build "%BUILD%"
if errorlevel 1 exit /b 1
ctest --test-dir "%BUILD%" --output-on-failure
if errorlevel 1 exit /b 1
"%BUILD%\stanag4607-filter.exe" --version
if errorlevel 1 exit /b 1
if "%MAKE_GOLD%"=="1" (
  cmake -DROOT="%ROOT:~0,-1%" -DBIN_DIR="%BUILD%" -DEXE_SUFFIX=.exe ^
    -DEXPECTED_VERSION=1.0.1 -P "%ROOT%cmake\make_distro_gold.cmake"
  if errorlevel 1 exit /b 1
)
if "%DISTRO%"=="1" (
  cmake -DROOT="%ROOT:~0,-1%" -DBUILD_DIR="%BUILD%" -DBIN_DIR="%BUILD%" ^
    -DPLATFORM=win11-gcc-x86_64 -DARCHITECTURE=x86_64 -DEXE_SUFFIX=.exe ^
    -DEXPECTED_VERSION=1.0.1 -DUNIX_PERMISSIONS=OFF -P "%ROOT%cmake\distro.cmake"
  if errorlevel 1 exit /b 1
)
exit /b 0

:usage
echo Usage: %~nx0 [--distro^|--make-gold] 1>&2
exit /b 2

:require
where %1 >nul 2>nul
if errorlevel 1 (
  echo ERROR: %1 was not found. Install the MSYS2 UCRT64 GCC, CMake, and Ninja packages or set MSYS2_UCRT64. 1>&2
  exit /b 1
)
exit /b 0
