@echo off
rem Builds an nmake target of the Makefile with the repository's own toolchain.
rem
rem   build.cmd                 the libraries ("nmake all")
rem   build.cmd gameserver      SR_GameServer.exe
rem   build.cmd servers         every server exe
rem   build.cmd clean client    a clean sro_client.exe
rem
rem Needs toolchain\msvc8sp1 (50-Tools\setup.ps1 fetches it) and, for the client, DXSDK_LIB -
rem toolchain\local.cmd sets that, and 50-Tools\setup.ps1 writes it.
rem
rem setlocal restores the current directory as well, so no pushd/popd is needed: cmd keeps
rem reading this file from the directory it was started in.
setlocal
cd /d "%~dp0"
if not exist "toolchain\msvc8sp1\VC\bin\cl.exe" (
    echo [build.cmd] The VC++ 2005 SP1 toolchain is missing.
    echo [build.cmd] Run: powershell -ExecutionPolicy Bypass -File 50-Tools\setup.ps1
    exit /b 1
)
call "toolchain\env.cmd"
if "%~1"=="" (nmake all) else (nmake %*)
exit /b %ERRORLEVEL%
