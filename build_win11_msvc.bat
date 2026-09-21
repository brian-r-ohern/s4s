@echo off
rem SPDX-License-Identifier: Apache-2.0
call "%~dp0build_win11_msvc.cmd" %*
exit /b %ERRORLEVEL%
