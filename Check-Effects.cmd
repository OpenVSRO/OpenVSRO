@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\check_effects.ps1" %*
exit /b %errorlevel%
