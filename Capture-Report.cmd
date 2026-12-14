@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\capture_server_report.ps1" %*
exit /b %ERRORLEVEL%
