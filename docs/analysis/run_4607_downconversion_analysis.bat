REM SPDX-License-Identifier: Apache-2.0
@echo off
setlocal EnableExtensions

rem ============================================================================
rem run_4607_downconversion_analysis.bat
rem
rem Build and summarize three Edition-B -> V40 down-conversion data sets:
rem   plain V50   -> V40
rem   V50-HR      -> V40 + Packet Security companion
rem   V50-4774    -> V40 + Packet Security companion
rem
rem Usage:
rem   run_4607_downconversion_analysis.bat ^
rem     V40_BASELINE_DIR V50_DIR V50_HR_DIR V50_4774_DIR TOOLKIT_DIR OUTPUT_DIR
rem
rem Example, from docs\analysis:
rem   .\run_4607_downconversion_analysis.bat ^
rem     .\results\40 ^
rem     .\results\50 ^
rem     .\results\50-HR ^
rem     .\results\50-4774 ^
rem     ..\..\4607 ^
rem     .\results\downconversion
rem
rem Defaults are chosen to match the existing forward-analysis tree.
rem ============================================================================

set "V40_DIR=%~1"
if not defined V40_DIR set "V40_DIR=.\results\40"

set "V50_DIR=%~2"
if not defined V50_DIR set "V50_DIR=.\results\50"

set "V50_HR_DIR=%~3"
if not defined V50_HR_DIR set "V50_HR_DIR=.\results\50-HR"

set "V50_4774_DIR=%~4"
if not defined V50_4774_DIR set "V50_4774_DIR=.\results\50-4774"

set "TOOLKIT_DIR=%~5"
if not defined TOOLKIT_DIR set "TOOLKIT_DIR=..\4607"

set "OUTPUT_DIR=%~6"
if not defined OUTPUT_DIR set "OUTPUT_DIR=.\results\downconversion"

set "PS1=%~dp0run_4607_downconversion_analysis.ps1"

if not exist "%PS1%" (
  echo ERROR: PowerShell helper not found:
  echo   "%PS1%"
  exit /b 2
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%PS1%" ^
  -V40Dir "%V40_DIR%" ^
  -V50Dir "%V50_DIR%" ^
  -V50HRDir "%V50_HR_DIR%" ^
  -V504774Dir "%V50_4774_DIR%" ^
  -ToolkitDir "%TOOLKIT_DIR%" ^
  -OutputDir "%OUTPUT_DIR%"

exit /b %ERRORLEVEL%
