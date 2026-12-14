@echo off
setlocal
cd /d "%~dp0"
 echo Publishing OpenVSRO development...
 powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\publish.ps1" %*
set "RC=%ERRORLEVEL%"
echo.
if "%RC%"=="0" (echo Publish completed successfully.) else (echo Publish failed. Exit code: %RC%. See error above.)
echo.
pause
exit /b %RC%
