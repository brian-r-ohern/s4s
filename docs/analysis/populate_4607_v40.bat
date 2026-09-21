REM SPDX-License-Identifier: Apache-2.0
@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem ============================================================================
rem populate_4607_v40.bat
rem
rem Phase 2: populate a Version 40 baseline directory from an existing summary
rem inventory.
rem
rem Assumptions for this corpus:
rem   Summary files contain a line like:
rem       Versions: 30=45528
rem   Known source Version IDs are:
rem       10 11 20 21 30
rem
rem For each summary:
rem   - derive the corresponding source filename
rem   - extract the Version ID before "="
rem   - convert the source to Version 40
rem   - keep the output only if the converter succeeds and the output exists
rem     and is non-empty
rem
rem Usage:
rem   populate_4607_v40.bat [INPUT_DIR] [SUMMARY_DIR] [TOOLKIT_DIR] [OUTPUT40_DIR]
rem
rem Example:
rem   populate_4607_v40.bat .\bulk .\results\summaries .\4607 .\results\40
rem
rem Output:
rem   OUTPUT40_DIR\<original filename>.4607
rem   OUTPUT40_DIR\populate_v40.csv
rem   OUTPUT40_DIR\logs\<basename>.convert.txt
rem ============================================================================

set "INPUT_DIR=%~1"
if not defined INPUT_DIR set "INPUT_DIR=."

set "SUMMARY_DIR=%~2"
if not defined SUMMARY_DIR set "SUMMARY_DIR=.\results\summaries"

set "TOOLKIT_DIR=%~3"
if not defined TOOLKIT_DIR set "TOOLKIT_DIR=."

set "OUTPUT40_DIR=%~4"
if not defined OUTPUT40_DIR set "OUTPUT40_DIR=.\results\40"

set "FILTER=%TOOLKIT_DIR%\build\cpp\stanag4607-filter.exe"
set "LOGDIR=%OUTPUT40_DIR%\logs"
set "CSV=%OUTPUT40_DIR%\populate_v40.csv"

if not exist "%FILTER%" (
    echo ERROR: filter tool not found:
    echo   "%FILTER%"
    exit /b 2
)

if not exist "%SUMMARY_DIR%\*.summary.txt" (
    echo ERROR: no summary files found in:
    echo   "%SUMMARY_DIR%"
    exit /b 2
)

if not exist "%OUTPUT40_DIR%" mkdir "%OUTPUT40_DIR%" >nul 2>&1
if not exist "%LOGDIR%" mkdir "%LOGDIR%" >nul 2>&1

> "%CSV%" echo "source_file","source_version","output_file","status"

echo.
echo STANAG 4607 Version 40 population
echo Input files : "%INPUT_DIR%"
echo Summaries   : "%SUMMARY_DIR%"
echo Toolkit     : "%TOOLKIT_DIR%"
echo V40 output  : "%OUTPUT40_DIR%"
echo.

set /a SUMMARY_COUNT=0
set /a CONVERTED_COUNT=0
set /a SKIPPED_COUNT=0
set /a ERROR_COUNT=0

for %%S in ("%SUMMARY_DIR%\*.summary.txt") do (
    set /a SUMMARY_COUNT+=1
    call :PROCESS_SUMMARY "%%~fS"
)

echo.
echo ============================================================================
echo Completed
echo Summaries processed : %SUMMARY_COUNT%
echo Converted to 40     : %CONVERTED_COUNT%
echo Skipped             : %SKIPPED_COUNT%
echo Errors              : %ERROR_COUNT%
echo Report              : "%CSV%"
echo ============================================================================
rem Exit 1 means one or more per-file conversion errors; exit 2 is fatal setup.
if %ERROR_COUNT% GTR 0 exit /b 1
exit /b 0


:PROCESS_SUMMARY
set "SUMFILE=%~1"
set "SUMNAME=%~n1"

rem Summary filename is <source basename>.summary.txt
set "BASE=!SUMNAME!"
if /i "!BASE:~-8!"==".summary" set "BASE=!BASE:~0,-8!"

set "SRC=%INPUT_DIR%\!BASE!.4607"
set "OUT=%OUTPUT40_DIR%\!BASE!.4607"
set "LOG=%LOGDIR%\!BASE!.convert.txt"

echo [!SUMMARY_COUNT!] !BASE!.4607

if not exist "!SRC!" (
    echo     ERROR: source file not found.
    call :WRITE_ROW "!BASE!.4607" "" "" "source file not found"
    set /a ERROR_COUNT+=1
    goto :eof
)

rem Extract Versions: line.
set "VERSIONS="
for /f "tokens=1,* delims=:" %%A in ('findstr /b /l /c:"Versions:" "!SUMFILE!"') do (
    set "VERSIONS=%%B"
)

if defined VERSIONS (
    for /f "tokens=* delims= " %%A in ("!VERSIONS!") do set "VERSIONS=%%A"
)

if not defined VERSIONS (
    echo     SKIP: no Versions: line.
    call :WRITE_ROW "!BASE!.4607" "" "" "summary has no Versions line"
    set /a SKIPPED_COUNT+=1
    goto :eof
)

rem Extract the Version ID from the first token before "=".
set "VERSION="
for /f "tokens=1 delims==" %%V in ("!VERSIONS!") do set "VERSION=%%V"

if not defined VERSION (
    echo     SKIP: could not extract Version ID from "!VERSIONS!".
    call :WRITE_ROW "!BASE!.4607" "" "" "could not parse Version ID"
    set /a SKIPPED_COUNT+=1
    goto :eof
)

rem This corpus is expected to contain only 10,11,20,21,30.
set "SUPPORTED=0"
if "!VERSION!"=="10" set "SUPPORTED=1"
if "!VERSION!"=="11" set "SUPPORTED=1"
if "!VERSION!"=="20" set "SUPPORTED=1"
if "!VERSION!"=="21" set "SUPPORTED=1"
if "!VERSION!"=="30" set "SUPPORTED=1"

if "!SUPPORTED!"=="0" (
    echo     SKIP: unsupported Version !VERSION! ^(Versions: !VERSIONS!^).
    call :WRITE_ROW "!BASE!.4607" "!VERSION!" "" "unsupported source version"
    set /a SKIPPED_COUNT+=1
    goto :eof
)

echo     CONVERT: Version !VERSION! -^> 40

rem Remove stale output before conversion so success is never inferred from an old file.
if exist "!OUT!" del /q "!OUT!" >nul 2>&1

"%FILTER%" "!SRC!" -o "!OUT!" --set-version 40 > "!LOG!" 2>&1

if errorlevel 1 (
    echo     ERROR: conversion failed.
    call :WRITE_ROW "!BASE!.4607" "!VERSION!" "!OUT!" "conversion failed"
    set /a ERROR_COUNT+=1
    goto :eof
)

call :CHECK_FILE "!OUT!"
if "!FILE_OK!"=="0" (
    echo     ERROR: converted output missing or empty.
    call :WRITE_ROW "!BASE!.4607" "!VERSION!" "!OUT!" "output missing or empty"
    set /a ERROR_COUNT+=1
    goto :eof
)

call :WRITE_ROW "!BASE!.4607" "!VERSION!" "!OUT!" "OK"
set /a CONVERTED_COUNT+=1
goto :eof


:CHECK_FILE
set "FILE_OK=0"
if not exist "%~1" goto :eof
for %%Z in ("%~1") do (
    if %%~zZ GTR 0 set "FILE_OK=1"
)
goto :eof


:WRITE_ROW
>> "%CSV%" echo "%~1","%~2","%~3","%~4"
goto :eof
