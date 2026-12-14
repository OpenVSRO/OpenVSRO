@echo off
python -I -B "%~dp0project\deploy_runtime.py" --destination "%~dp0..\ServerFiles" %*
exit /b %ERRORLEVEL%
