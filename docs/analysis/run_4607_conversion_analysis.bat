REM SPDX-License-Identifier: Apache-2.0
@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem ============================================================================
rem run_4607_conversion_analysis.bat
rem
rem Full forward-analysis pipeline.
rem
rem Component exit-code policy:
rem   0 = stage completed cleanly
rem   1 = stage completed with one or more per-file exceptions
rem   2+ = fatal setup/infrastructure error
rem
rem Per-file exceptions do NOT stop the corpus run. They remain recorded in the
rem stage status CSV/log files and incomplete sets are skipped later.
rem ============================================================================

set "SOURCE=..\bulk"
set "TOOLKIT=..\4607"
set "RESULTS=.\results"
set "XML=.\sample_4774.xml"
set "LOG=conversion_analysis.out"

set /a PARTIAL_STAGES=0

> "%LOG%" echo STANAG 4607 conversion-analysis pipeline
>> "%LOG%" echo Started: %DATE% %TIME%
>> "%LOG%" echo Source : "%SOURCE%"
>> "%LOG%" echo Toolkit: "%TOOLKIT%"
>> "%LOG%" echo Results: "%RESULTS%"
>> "%LOG%" echo.

echo.
echo ============================================================================
echo Source summaries
echo ============================================================================
>> "%LOG%" echo.
>> "%LOG%" echo ============================================================================
>> "%LOG%" echo Source summaries
>> "%LOG%" echo ============================================================================

call .\dump_all_4607_summaries.bat "%SOURCE%" "%TOOLKIT%" "%RESULTS%\summaries" >> "%LOG%" 2>&1
set "RC=!ERRORLEVEL!"
call :HANDLE_STAGE_RESULT "Source summaries" !RC!
if errorlevel 2 goto :FAIL

echo.
echo ============================================================================
echo Populate V40
echo ============================================================================
>> "%LOG%" echo.
>> "%LOG%" echo ============================================================================
>> "%LOG%" echo Populate V40
>> "%LOG%" echo ============================================================================

call .\populate_4607_v40.bat "%SOURCE%" "%RESULTS%\summaries" "%TOOLKIT%" "%RESULTS%\40" >> "%LOG%" 2>&1
set "RC=!ERRORLEVEL!"
call :HANDLE_STAGE_RESULT "Populate V40" !RC!
if errorlevel 2 goto :FAIL

echo.
echo ============================================================================
echo Build V50 variants
echo ============================================================================
>> "%LOG%" echo.
>> "%LOG%" echo ============================================================================
>> "%LOG%" echo Build V50 variants
>> "%LOG%" echo ============================================================================

call .\build_v50_variants.bat "%SOURCE%" "%RESULTS%\40" "%TOOLKIT%" "%RESULTS%" "%XML%" >> "%LOG%" 2>&1
set "RC=!ERRORLEVEL!"
call :HANDLE_STAGE_RESULT "Build V50 variants" !RC!
if errorlevel 2 goto :FAIL

echo.
echo ============================================================================
echo Five-representation comparison
echo ============================================================================
>> "%LOG%" echo.
>> "%LOG%" echo ============================================================================
>> "%LOG%" echo Five-representation comparison
>> "%LOG%" echo ============================================================================

call .\compare_4607_v40_v50_variants.bat ^
  "%SOURCE%" ^
  "%RESULTS%\40" ^
  "%RESULTS%\50" ^
  "%RESULTS%\50-HR" ^
  "%RESULTS%\50-4774" ^
  "%TOOLKIT%" ^
  "%RESULTS%\comparison" >> "%LOG%" 2>&1
set "RC=!ERRORLEVEL!"
call :HANDLE_STAGE_RESULT "Five-representation comparison" !RC!
if errorlevel 2 goto :FAIL

>> "%LOG%" echo.
>> "%LOG%" echo Completed: %DATE% %TIME%
>> "%LOG%" echo Partial stages: !PARTIAL_STAGES!
>> "%LOG%" echo Master CSV: "%RESULTS%\comparison\v40_v50_variants_comparison.csv"

echo.
if !PARTIAL_STAGES! GTR 0 (
    echo Pipeline completed with per-file exceptions.
    echo See "%LOG%" and the stage status CSV/log files.
) else (
    echo Pipeline completed successfully.
)
echo Master CSV: "%RESULTS%\comparison\v40_v50_variants_comparison.csv"
exit /b 0

:HANDLE_STAGE_RESULT
set "STAGE_NAME=%~1"
set "STAGE_RC=%~2"

if "%STAGE_RC%"=="0" (
    echo   completed
    >> "%LOG%" echo Stage result: OK ^(exit 0^)
    exit /b 0
)

if "%STAGE_RC%"=="1" (
    set /a PARTIAL_STAGES+=1
    echo   completed with per-file exceptions; continuing
    >> "%LOG%" echo Stage result: PARTIAL ^(exit 1^) - continuing
    exit /b 1
)

echo   FATAL: %STAGE_NAME% returned exit %STAGE_RC%
>> "%LOG%" echo Stage result: FATAL ^(exit %STAGE_RC%^)
exit /b %STAGE_RC%

:FAIL
set "RC=%ERRORLEVEL%"
>> "%LOG%" echo.
>> "%LOG%" echo PIPELINE FAILED with fatal exit code %RC% at %DATE% %TIME%
echo ERROR: pipeline failed with fatal exit code %RC%. See "%LOG%".
exit /b %RC%
