@echo off
rem Builds targets of targets.py (the build description) with Ninja and the compiler
rem of toolchain\env.cmd: Visual Studio 2026 (MSVC v145), x64.
rem
rem   build.cmd                       the libraries ("all")
rem   build.cmd gameserver            SR_GameServer.exe
rem   build.cmd servers               every server exe
rem   build.cmd client                sro_client.exe (needs toolchain\d3dx, docs\INSTALL.md)
rem   build.cmd NO_UI=1 servers gameserver    servers without any window code, below build\noui
rem   build.cmd tests                 the tests (tests\*.cpp), run with it
rem   build.cmd clean                 deletes the output folder of the configuration
rem
rem Options are NAME=VALUE arguments (targets.py OPTIONS). tools\gen_ninja.py writes
rem <output folder>\build.ninja from targets.py when it is missing or the options changed, and
rem runs toolchain\ninja\ninja.exe on it; the build file writes itself again when targets.py
rem changes.
rem
rem Needs the toolchain, toolchain\ninja (tools\setup.ps1 fetches it), Python on PATH and, for the
rem client, toolchain\d3dx (tools\setup.ps1 fetches both).
rem
rem setlocal restores the current directory and the environment as well, so no pushd/popd is
rem needed: cmd keeps reading this file from the directory it was started in.
setlocal
cd /d "%~dp0"
call "%~dp0toolchain\env.cmd" || (
    echo [build.cmd] The toolchain is not ready ^(docs\INSTALL.md^).
    exit /b 1
)
rem vcvarsall.bat may change the directory (VSCMD_START_DIR).
cd /d "%~dp0"
where python >nul 2>nul || (
    echo [build.cmd] Python is not on PATH as "python" ^(docs\INSTALL.md^).
    exit /b 1
)
python -I tools\gen_ninja.py --build %*
exit /b %ERRORLEVEL%
