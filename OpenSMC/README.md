# OpenSMC

Clean-room C++ rewrite of `SMC.exe`, its shared DLLs (`MailSender.dll`, `VerData.dll`, `CommonGuiControl.dll`), and `SMPlugins\*.dll` from `D:\Workplace\Silkroad\OpenVSRO\DecompileDLLs\SMC`.

## Targets
1. `MailSender.dll` (1 export: `SendMail`)
2. `VerData.dll` (5 exports: `VDDLL_GetFileExtList`, `VDDLL_GetFileExtVersion`, `VDDLL_GetFileVersion`, `VDDLL_GetPakName`, `VDDLL_GetPathName`)
3. `CommonGuiControl.dll`
4. `SMC.exe`
5. `SMPlugins\*.dll` (17 plugins: `CAS.dll`, `ServerControl.dll`, `ModulePatch.dll`, `Notice.dll`, `SR_Notice.dll`, `SR_UserBlock.dll`, etc.)
