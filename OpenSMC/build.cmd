@echo off
setlocal
cd /d "%~dp0\.."

call "toolchain\env.cmd"
if not exist "OpenSMC\bin" mkdir "OpenSMC\bin"
if not exist "OpenSMC\bin\SMPlugins" mkdir "OpenSMC\bin\SMPlugins"
if not exist "OpenSMC\obj" mkdir "OpenSMC\obj"

echo [OpenSMC] Building MailSender.dll...
cl /nologo /EHsc /W3 /O2 /MT /LD /FoOpenSMC\obj\ /FeOpenSMC\bin\MailSender.dll OpenSMC\MailSender\MailSender.cpp user32.lib ole32.lib oleaut32.lib
if errorlevel 1 exit /b 1

echo [OpenSMC] Building VerData.dll...
cl /nologo /EHsc /W3 /O2 /MT /LD /FoOpenSMC\obj\ /FeOpenSMC\bin\VerData.dll OpenSMC\VerData\VerData.cpp
if errorlevel 1 exit /b 1

echo [OpenSMC] Building CommonGuiControl.dll...
cl /nologo /EHsc /W3 /O2 /MT /LD /FoOpenSMC\obj\ /FeOpenSMC\bin\CommonGuiControl.dll OpenSMC\CommonGuiControl\AlarmWindow.cpp OpenSMC\res\CommonGuiControl.res user32.lib comctl32.lib
if errorlevel 1 exit /b 1

echo [OpenSMC] Building OpenSMC.exe...
cl /nologo /EHsc /W3 /O2 /Zi /MT /I . /I JMX_Library /I JMX_ServerFramework /I Common /FoOpenSMC\obj\ /FeOpenSMC\bin\OpenSMC.exe OpenSMC\SMC\main.cpp OpenSMC\SMC\SMCConfig.cpp OpenSMC\SMC\SMCNet.cpp OpenSMC\SMC\LoginDlg.cpp OpenSMC\SMC\PluginLoader.cpp OpenSMC\SMC\SMArchStore.cpp OpenSMC\res\SMC.res build\fast\lib\ServerFramework.lib build\fast\lib\BSLib.lib build\fast\lib\BSNet.lib user32.lib comctl32.lib ws2_32.lib winmm.lib iphlpapi.lib ole32.lib advapi32.lib gdi32.lib
if errorlevel 1 exit /b 1

echo [OpenSMC] Building SMPlugins\ServerControl.dll...
cl /nologo /EHsc /W3 /O2 /MT /LD /I . /I JMX_Library /I JMX_ServerFramework /I Common /FoOpenSMC\obj\ /FeOpenSMC\bin\SMPlugins\ServerControl.dll OpenSMC\SMPlugins\ServerControl\ServerControl.cpp OpenSMC\res\ServerControl.res user32.lib comctl32.lib gdi32.lib winmm.lib
if errorlevel 1 exit /b 1

echo [OpenSMC] Build succeeded!
exit /b 0
