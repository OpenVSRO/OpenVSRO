@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\cluster.ps1" -Action Deploy %*
exit /b %ERRORLEVEL%
