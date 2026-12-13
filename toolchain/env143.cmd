@echo off
rem Puts the portable Visual C++ 14.43 toolchain (toolchain\msvc143, fetched by fetch_msvc143.py)
rem on PATH/INCLUDE/LIB for this shell only: the compiler of the 2026 sro_client.exe, for
rem build.cmd DIFF=1. The x64-hosted compiler for x86, the Windows 10.0.26100 SDK.
set "VC143=%~dp0msvc143\VC\Tools\MSVC\14.43.34808"
set "WSDK=%~dp0msvc143\Windows Kits\10"
set "WSDKV=10.0.26100.0"
set "PATH=%VC143%\bin\Hostx64\x86;%VC143%\bin\Hostx64\x64;%WSDK%\bin\%WSDKV%\x64;%PATH%"
set "INCLUDE=%VC143%\include;%WSDK%\Include\%WSDKV%\ucrt;%WSDK%\Include\%WSDKV%\shared;%WSDK%\Include\%WSDKV%\um"
set "LIB=%VC143%\lib\x86;%WSDK%\Lib\%WSDKV%\ucrt\x86;%WSDK%\Lib\%WSDKV%\um\x86"
if exist "%~dp0local.cmd" call "%~dp0local.cmd"
