#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ShardInfo.h"

class CMsg;

// The character create request of the 0x7007 lobby (0x34 bytes, CUser + 4 while the name is
// checked).
struct sCharCreateData
{
    // sCharCreateData_ctor (0x41b4e0): the name and every value cleared.
    sCharCreateData()
    {
        dwRefObjID = 0;
        byScale = 0;
        adwItem[0] = 0;
        adwItem[1] = 0;
        adwItem[2] = 0;
        adwItem[3] = 0;
    }

    // sCharCreateData_Read (0x41a470): name, model, scale and the four start items.
    void Read(CMsg* pMsg);

    std::string strName;        // +00
    DWORD       dwRefObjID;     // +1C
    BYTE        byScale;        // +20
    DWORD       adwItem[4];     // +24 chest, legs, shoes, weapon
};

C_ASSERT(FIELD_OFFSET(sCharCreateData, dwRefObjID) == 0x1C);
C_ASSERT(FIELD_OFFSET(sCharCreateData, adwItem) == 0x24);
C_ASSERT(sizeof(sCharCreateData) == 0x34);

// sCharCreateData_New / _Delete / _Read and the two fields the lobby checks (the name, the
// DWORD at +0x30: the fourth start item).
sCharCreateData* sCharCreateData_New();
void sCharCreateData_Delete(sCharCreateData* pData);
void sCharCreateData_Read(sCharCreateData* pData, CMsg* pMsg);
const std::string& sCharCreateData_GetName(const sCharCreateData* pData);
DWORD sCharCreateData_GetField30(const sCharCreateData* pData);

// ServerConfig_GetValue (0x41ba10): the value of a key of the shard section of Server.cfg,
// NULL when missing.
const char* ServerConfig_GetValue(const char* pszKey);
// Util_StrCmpNoCase (0x41c0b0): 0 when equal (CompareStringA ignoring case).
int Util_StrCmpNoCase(const char* psz1, const char* psz2);
// sUserLoginInfo_Write (0x41c520).
struct sUserLoginInfo;
void sUserLoginInfo_Write(const sUserLoginInfo* pInfo, CMsg* pMsg);
