@echo off
rem Puts the C++ toolchain of the build (Visual Studio 2026, MSVC v145, x64) on PATH/INCLUDE/LIB for
rem this shell.
rem
rem It is the portable copy in toolchain\msvc145 (toolchain\fetch_msvc145.py, nothing is installed)
rem when that is there. Otherwise an installed Visual Studio 2026:
rem cl, link, lib, rc and mt of the newest MSVC 14.5x toolset and the Windows SDK, through
rem the official vcvarsall.bat. Any edition works (Build Tools, Community, Professional,
rem Enterprise) with the "MSVC v145 - VS 2026 C++ x64/x86 build tools" component; the launcher
rem also needs "C++ MFC for latest v145 build tools (x86 & x64)" (docs\INSTALL.md).
rem OPENVSRO_VS=<install folder> picks an installation instead of the newest one.
rem
rem Calling this file again in a shell only reloads toolchain\local.cmd.
if defined OPENVSRO_ENV goto local
rem The portable toolchain of toolchain\fetch_msvc145.py, unless OPENVSRO_VS names an installation.
if defined OPENVSRO_VS goto installed
if not exist "%~dp0msvc145\version.txt" goto installed
set "OPENVSRO_VCVER="
set /p OPENVSRO_VCVER=<"%~dp0msvc145\version.txt"
set "VCToolsInstallDir=%~dp0msvc145\VC\Tools\MSVC\%OPENVSRO_VCVER%\"
set "OPENVSRO_SDK=%~dp0msvc145\Windows Kits\10"
set "OPENVSRO_SDKVER=10.0.26100.0"
if not exist "%VCToolsInstallDir%bin\Hostx64\x64\cl.exe" (
    echo [env.cmd] toolchain\msvc145 is not complete: run python -I toolchain\fetch_msvc145.py again.
    exit /b 1
)
set "PATH=%VCToolsInstallDir%bin\Hostx64\x64;%OPENVSRO_SDK%\bin\%OPENVSRO_SDKVER%\x64;%PATH%"
set "INCLUDE=%VCToolsInstallDir%include;%VCToolsInstallDir%atlmfc\include;%OPENVSRO_SDK%\Include\%OPENVSRO_SDKVER%\ucrt;%OPENVSRO_SDK%\Include\%OPENVSRO_SDKVER%\um;%OPENVSRO_SDK%\Include\%OPENVSRO_SDKVER%\shared;%OPENVSRO_SDK%\Include\%OPENVSRO_SDKVER%\winrt"
set "LIB=%VCToolsInstallDir%lib\x64;%VCToolsInstallDir%atlmfc\lib\x64;%OPENVSRO_SDK%\Lib\%OPENVSRO_SDKVER%\ucrt\x64;%OPENVSRO_SDK%\Lib\%OPENVSRO_SDKVER%\um\x64"
goto done
:installed
set "OPENVSRO_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if defined OPENVSRO_VS goto have_vs
if not exist "%OPENVSRO_VSWHERE%" (
    echo [env.cmd] vswhere.exe is missing: Visual Studio 2026 is not installed ^(docs\INSTALL.md^).
    exit /b 1
)
for /f "usebackq delims=" %%i in (`"%OPENVSRO_VSWHERE%" -latest -products * -version [18.0^,19.0^) -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "OPENVSRO_VS=%%i"
if not defined OPENVSRO_VS (
    echo [env.cmd] No Visual Studio 2026 with the MSVC v145 x64/x86 build tools found ^(docs\INSTALL.md^).
    exit /b 1
)
:have_vs
if not exist "%OPENVSRO_VS%\VC\Auxiliary\Build\vcvarsall.bat" (
    echo [env.cmd] "%OPENVSRO_VS%" has no VC\Auxiliary\Build\vcvarsall.bat ^(C++ build tools missing^).
    exit /b 1
)
set "OPENVSRO_VCVARS=amd64"
if /i "%PROCESSOR_ARCHITECTURE%"=="ARM64" set "OPENVSRO_VCVARS=arm64_amd64"
rem vcvarsall.bat runs vswhere.exe itself and expects it on PATH.
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%OPENVSRO_VS%\VC\Auxiliary\Build\vcvarsall.bat" %OPENVSRO_VCVARS% >nul
where cl >nul 2>nul || (
    echo [env.cmd] vcvarsall.bat %OPENVSRO_VCVARS% of "%OPENVSRO_VS%" did not put cl.exe on PATH.
    exit /b 1
)
rem MFC (the launcher): when the newest toolset has none, the one of an older v14x toolset of the
rem same installation is used (its libraries link with a newer compiler); better is the component
rem named above.
if exist "%VCToolsInstallDir%atlmfc\lib\x64\nafxcw.lib" goto done
set "OPENVSRO_MFC="
for /d %%d in ("%VCToolsInstallDir%..\14.*") do if exist "%%~fd\atlmfc\lib\x64\nafxcw.lib" set "OPENVSRO_MFC=%%~fd\atlmfc"
if not defined OPENVSRO_MFC goto done
set "INCLUDE=%INCLUDE%;%OPENVSRO_MFC%\include"
set "LIB=%LIB%;%OPENVSRO_MFC%\lib\x64"

:done
set "OPENVSRO_ENV=v145-x64"

:local
rem Machine specific paths written by tools\setup.ps1 (CLIENT_RES /
rem LAUNCHER_RES for the original resources).
if exist "%~dp0local.cmd" call "%~dp0local.cmd"
exit /b 0
