REM SPDX-License-Identifier: Apache-2.0
@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Usage:
rem   dump_all_4607_summaries.bat [INPUT_DIR] [TOOLKIT_DIR] [OUTPUT_DIR]
rem Example:
rem   dump_all_4607_summaries.bat .\bulk .\4607 .\results\summaries

set "INPUT_DIR=%~1"
if not defined INPUT_DIR set "INPUT_DIR=."

set "TOOLKIT_DIR=%~2"
if not defined TOOLKIT_DIR set "TOOLKIT_DIR=."

set "OUTPUT_DIR=%~3"
if not defined OUTPUT_DIR set "OUTPUT_DIR=.\results\summaries"

set "DUMP=%TOOLKIT_DIR%\build\cpp\stanag4607-dump.exe"
set "STATUS=%OUTPUT_DIR%\summary_status.csv"

if not exist "%DUMP%" (
    echo ERROR: dump tool not found:
    echo   "%DUMP%"
    exit /b 2
)

if not exist "%INPUT_DIR%\*.4607" (
    echo ERROR: no .4607 files found in:
    echo   "%INPUT_DIR%"
    exit /b 2
)

if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%" >nul 2>&1
if errorlevel 1 (
    echo ERROR: could not create output directory:
    echo   "%OUTPUT_DIR%"
    exit /b 2
)

set /a COUNT=0
set /a OK=0
set /a FAILED=0

> "%STATUS%" echo "file","summary_file","status","exit_code"

echo.
echo STANAG 4607 source summary inventory
echo Input : "%INPUT_DIR%"
echo Tool  : "%DUMP%"
echo Output: "%OUTPUT_DIR%"
echo.

for %%F in ("%INPUT_DIR%\*.4607") do (
    set /a COUNT+=1
    echo [!COUNT!] %%~nxF

    "%DUMP%" --summary "%%~fF" > "%OUTPUT_DIR%\%%~nF.summary.txt" 2>&1
    set "DUMP_RC=!ERRORLEVEL!"

    if not "!DUMP_RC!"=="0" (
        echo     FAILED ^(exit !DUMP_RC!^)
        >> "%STATUS%" echo "%%~nxF","%%~nF.summary.txt","FAILED","!DUMP_RC!"
        set /a FAILED+=1
    ) else (
        echo     OK
        >> "%STATUS%" echo "%%~nxF","%%~nF.summary.txt","OK","0"
        set /a OK+=1
    )
)

echo.
echo ========================================
echo Files processed: !COUNT!
echo Successful     : !OK!
echo Failed         : !FAILED!
echo Summaries      : "%OUTPUT_DIR%"
echo Status report  : "%STATUS%"
echo ========================================

rem Exit 1 means partial per-file failures; exit 2 is reserved for fatal setup errors.
if !FAILED! GTR 0 exit /b 1
exit /b 0
