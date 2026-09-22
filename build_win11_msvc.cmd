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
call :require cmake.exe || exit /b 2
call :require ctest.exe || exit /b 2

if defined S4S_VS_GENERATOR goto generator_selected
cmake --help | findstr /c:"Visual Studio 18 2026" >nul && set "S4S_VS_GENERATOR=Visual Studio 18 2026"
if not defined S4S_VS_GENERATOR cmake --help | findstr /c:"Visual Studio 17 2022" >nul && set "S4S_VS_GENERATOR=Visual Studio 17 2022"
:generator_selected
if not defined S4S_VS_GENERATOR (
  echo ERROR: No supported Visual Studio CMake generator was found. Install the x64 C++ build tools, Windows SDK, and CMake integration. 1>&2
  exit /b 2
)

if defined S4S_BUILD_DIR (
  set "BUILD=%S4S_BUILD_DIR%"
) else (
  set "BUILD=%ROOT%build\cpp-msvc-x64"
)
rem MSBuild FileTracker still uses paths that can fail near the legacy MAX_PATH
rem limit. Detect this before CMake emits a misleading broken-compiler error.
set "TRACKING_PATH=!BUILD!\CMakeFiles\CMakeScratch\TryCompile-123456\cmTC_12345.dir\!BUILD_TYPE!\cmTC_12345.tlog\link-cvtres.write.1.tlog"
call :strlen TRACKING_PATH TRACKING_LENGTH
if !TRACKING_LENGTH! GEQ 240 (
  echo ERROR: The MSVC build path is too long for reliable MSBuild FileTracker operation. 1>&2
  echo Move the extracted toolkit closer to the drive root, or set a short external build path; i.e.: 1>&2
  echo   set "S4S_BUILD_DIR=C:\s4s-build-msvc-v0173" 1>&2
  echo   call build_win11_msvc.bat 1>&2
  exit /b 2
)
echo Generator: %S4S_VS_GENERATOR%
echo Build directory: %BUILD%
cmake --version | findstr /b /c:"cmake version"
cmake -S "%ROOT%cpp" -B "%BUILD%" -G "%S4S_VS_GENERATOR%" -A x64
if errorlevel 1 exit /b 1
cmake --build "%BUILD%" --config %BUILD_TYPE%
if errorlevel 1 exit /b 1
ctest --test-dir "%BUILD%" -C %BUILD_TYPE% --output-on-failure
if errorlevel 1 exit /b 1
"%BUILD%\%BUILD_TYPE%\stanag4607-filter.exe" --version
if errorlevel 1 exit /b 1
if "%MAKE_GOLD%"=="1" (
  cmake -DROOT="%ROOT:~0,-1%" -DBIN_DIR="%BUILD%\%BUILD_TYPE%" -DEXE_SUFFIX=.exe ^
    -DEXPECTED_VERSION=1.0.1 -P "%ROOT%cmake\make_distro_gold.cmake"
  if errorlevel 1 exit /b 1
)
if "%DISTRO%"=="1" (
  cmake -DROOT="%ROOT:~0,-1%" -DBUILD_DIR="%BUILD%" -DBIN_DIR="%BUILD%\%BUILD_TYPE%" ^
    -DPLATFORM=win11-msvc-x86_64 -DARCHITECTURE=x86_64 -DEXE_SUFFIX=.exe ^
    -DEXPECTED_VERSION=1.0.1 -DUNIX_PERMISSIONS=OFF -P "%ROOT%cmake\distro.cmake"
  if errorlevel 1 exit /b 1
)
exit /b 0

:usage
echo Usage: %~nx0 [--distro^|--make-gold] 1>&2
exit /b 2

:strlen
setlocal EnableDelayedExpansion
set "STR=!%~1!"
set /a LENGTH=0
:strlen_loop
if defined STR (
  set "STR=!STR:~1!"
  set /a LENGTH+=1
  goto strlen_loop
)
endlocal & set "%~2=%LENGTH%"
exit /b 0

:require
where %1 >nul 2>nul
if errorlevel 1 (
  echo ERROR: %1 was not found on PATH. 1>&2
  exit /b 1
)
exit /b 0
