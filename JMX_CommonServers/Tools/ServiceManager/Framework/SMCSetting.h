#pragma once

#include <windows.h>
#include <map>
#include <string>

// Settings of the service manager console (the global at 0x4ED1C0, 0x530 bytes): the paths and
// the login of the console and the key/value blocks of ServiceManager.cfg. The console passes it
// to every plugin as sPluginCreateInfo::pSetting; the plugins read szCurrentDir (ServerControl:
// "%s\SMC_ServerControl.cfg", ModulePatch), bApplyAutoStartService (ServerControl) and szUserID
// (CAS), so the offsets are part of the plugin contract.

// The values of one block of ServiceManager.cfg (key -> value).
typedef std::map<std::string, std::string> SMCSettingValueMap;
// Block name -> its owned value map.
typedef std::map<std::string, SMCSettingValueMap*> SMCSettingSectionMap;

struct sSMCSetting
{
    ~sSMCSetting();

    // sub_45F1C0: stores the value under the block and key (an existing key keeps its value).
    void SetValue(const char* pszSection, const char* pszKey, const char* pszValue);

    char                    szCurrentDir[MAX_PATH];         // +0    folder of smc.exe, without the last '\'
    char                    szDivisionManagerIP[MAX_PATH];  // +104  "DivisionManager" of the
                                                            //       "SMC" block
    WORD                    wDivisionManagerPort;           // +208
    DWORD                   bApplyAutoStartService;         // +20C  "ApplyAutoStartService" 1
    char                    szUserID[MAX_PATH];             // +210  login
    char                    szPasswordMD5[MAX_PATH];        // +314  MD5 (hex) of the password
    char                    szSSNumber2MD5[MAX_PATH];       // +418  MD5 (hex) of "SSNumber2"
    BYTE                    bySecurityGroup;                // +51C  of the login answer (0xB001)
    DWORD                   bLoggedIn;                      // +520  the login answer arrived
    SMCSettingSectionMap    mapSection;                     // +524  the other blocks
};

C_ASSERT(FIELD_OFFSET(sSMCSetting, szDivisionManagerIP) == 0x104);
C_ASSERT(FIELD_OFFSET(sSMCSetting, wDivisionManagerPort) == 0x208);
C_ASSERT(FIELD_OFFSET(sSMCSetting, bApplyAutoStartService) == 0x20C);
C_ASSERT(FIELD_OFFSET(sSMCSetting, szUserID) == 0x210);
C_ASSERT(FIELD_OFFSET(sSMCSetting, szPasswordMD5) == 0x314);
C_ASSERT(FIELD_OFFSET(sSMCSetting, szSSNumber2MD5) == 0x418);
C_ASSERT(FIELD_OFFSET(sSMCSetting, bySecurityGroup) == 0x51C);
C_ASSERT(FIELD_OFFSET(sSMCSetting, bLoggedIn) == 0x520);
C_ASSERT(FIELD_OFFSET(sSMCSetting, mapSection) == 0x524);
C_ASSERT(sizeof(sSMCSetting) == 0x530);
