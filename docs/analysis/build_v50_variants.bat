REM SPDX-License-Identifier: Apache-2.0
@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem ============================================================================
rem build_v50_variants.bat
rem
rem Starting from Version 40 baselines, create:
rem   OUTPUT_DIR\50\       plain Version 50; no Packet Security Segment
rem   OUTPUT_DIR\50-HR\    Version 50 + human-readable Packet Security
rem   OUTPUT_DIR\50-4774\  Version 50 + STANAG 4774 Packet Security
rem
rem This script performs conversion only. Analysis/collation is intentionally
rem handled by compare_4607_v40_v50_variants.bat.
rem
rem Usage:
rem   build_v50_variants.bat SOURCE_DIR V40_DIR TOOLKIT_DIR OUTPUT_DIR STANAG4774_XML
rem Example:
rem   build_v50_variants.bat .\bulk .\results\40 .\4607 .\results .\sample_4774.xml
rem ============================================================================

set "SOURCE_DIR=%~1"
if not defined SOURCE_DIR set "SOURCE_DIR=.\bulk"
set "V40_DIR=%~2"
if not defined V40_DIR set "V40_DIR=.\results\40"
set "TOOLKIT_DIR=%~3"
if not defined TOOLKIT_DIR set "TOOLKIT_DIR=.\4607"
set "OUTPUT_DIR=%~4"
if not defined OUTPUT_DIR set "OUTPUT_DIR=.\results"
set "XML_FILE=%~5"
if not defined XML_FILE set "XML_FILE=.\sample_4774.xml"

set "FILTER=%TOOLKIT_DIR%\build\cpp\stanag4607-filter.exe"
set "DIR_PLAIN=%OUTPUT_DIR%\50"
set "DIR_HR=%OUTPUT_DIR%\50-HR"
set "DIR_4774=%OUTPUT_DIR%\50-4774"
set "LOGDIR=%OUTPUT_DIR%\conversion-logs"
set "STATUS=%OUTPUT_DIR%\v50_build_status.csv"
set "HR_TEXT=NATO UNCLASSIFIED//REL TO NATO, USA"

if not exist "%FILTER%" (
    echo ERROR: filter tool not found:
    echo   "%FILTER%"
    exit /b 2
)
if not exist "%XML_FILE%" (
    echo ERROR: STANAG 4774 XML file not found:
    echo   "%XML_FILE%"
    exit /b 2
)
if not exist "%V40_DIR%\*.4607" (
    echo ERROR: no Version 40 files found in:
    echo   "%V40_DIR%"
    exit /b 2
)

for %%D in ("%DIR_PLAIN%" "%DIR_HR%" "%DIR_4774%" "%LOGDIR%") do (
    if not exist "%%~D" mkdir "%%~D" >nul 2>&1
)

> "%STATUS%" echo "file","source_exists","v40_exists","v50_plain","v50_hr","v50_4774","complete","status"

echo.
echo STANAG 4607 V50 variant build
echo Source legacy : "%SOURCE_DIR%"
echo Version 40    : "%V40_DIR%"
echo Toolkit       : "%TOOLKIT_DIR%"
echo Plain V50     : "%DIR_PLAIN%"
echo Human-readable: "%HR_TEXT%"
echo STANAG 4774   : "%XML_FILE%"
echo.

set /a COUNT=0
set /a OK=0
set /a FAILED=0

for %%F in ("%V40_DIR%\*.4607") do (
    set /a COUNT+=1
    call :PROCESS_FILE "%%~fF"
)

echo.
echo ============================================================================
echo Completed
echo Version 40 files : !COUNT!
echo Complete V50 sets: !OK!
echo Failed sets      : !FAILED!
echo Status report    : "%STATUS%"
echo ============================================================================
rem Exit 1 means one or more per-file V50 sets failed; exit 2 is fatal setup.
if !FAILED! GTR 0 exit /b 1
exit /b 0

:PROCESS_FILE
set "V40=%~1"
set "BASE=%~n1"
set "NAME=%~nx1"
set "SRC=%SOURCE_DIR%\%NAME%"
set "PLAIN=%DIR_PLAIN%\%NAME%"
set "HR=%DIR_HR%\%NAME%"
set "XML=%DIR_4774%\%NAME%"

set "SRC_EXISTS=NO"
if exist "%SRC%" set "SRC_EXISTS=YES"

echo ============================================================================
echo [!COUNT!] %NAME%
echo ============================================================================

set "PLAIN_OK=NO"
set "HR_OK=NO"
set "XML_OK=NO"

if exist "%PLAIN%" del /q "%PLAIN%" >nul 2>&1
echo   Building plain Version 50 ...
"%FILTER%" "%V40%" -o "%PLAIN%" --set-version 50 > "%LOGDIR%\%BASE%.50.convert.txt" 2>&1
if not errorlevel 1 call :CHECK_FILE "%PLAIN%" PLAIN_OK
if "!PLAIN_OK!"=="NO" echo   ERROR: plain Version 50 conversion failed.

if exist "%HR%" del /q "%HR%" >nul 2>&1
echo   Building Version 50 HR ...
"%FILTER%" "%V40%" -o "%HR%" --set-version 50 --set-security-syntax human-readable --set-packet-security-text "%HR_TEXT%" > "%LOGDIR%\%BASE%.50-HR.convert.txt" 2>&1
if not errorlevel 1 call :CHECK_FILE "%HR%" HR_OK
if "!HR_OK!"=="NO" echo   ERROR: human-readable Version 50 conversion failed.

if exist "%XML%" del /q "%XML%" >nul 2>&1
echo   Building Version 50 STANAG 4774 ...
"%FILTER%" "%V40%" -o "%XML%" --set-version 50 --set-security-syntax stanag-4774 --set-packet-security-file "%XML_FILE%" > "%LOGDIR%\%BASE%.50-4774.convert.txt" 2>&1
if not errorlevel 1 call :CHECK_FILE "%XML%" XML_OK
if "!XML_OK!"=="NO" echo   ERROR: STANAG 4774 Version 50 conversion failed.

if "!PLAIN_OK!"=="YES" if "!HR_OK!"=="YES" if "!XML_OK!"=="YES" (
    echo   OK: all three Version 50 variants created.
    >> "%STATUS%" echo "%NAME%","!SRC_EXISTS!","YES","YES","YES","YES","YES","OK"
    set /a OK+=1
    goto :eof
)

>> "%STATUS%" echo "%NAME%","!SRC_EXISTS!","YES","!PLAIN_OK!","!HR_OK!","!XML_OK!","NO","one or more V50 conversions failed"
set /a FAILED+=1
goto :eof

:CHECK_FILE
set "%~2=NO"
if not exist "%~1" goto :eof
for %%Z in ("%~1") do if %%~zZ GTR 0 set "%~2=YES"
goto :eof
