// UserMsgDumpMgr.cpp: the message dumps of suspected users and message abusers (part 44).

#include "UserMsgDumpMgr.h"

#include <stdio.h>
#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"          // GS_FormatTimestamp
#include "SR_GameServer/Item/InstanceItem.h"         // CGObjPC::GetRecord
#include "SR_GameServer/Item/GItem.h"
#include "SR_GameServer/Object/GObjCOS.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"

CUserMsgDumpMgr g_UserMsgDumpMgr;                                           // 0xCD7D08

namespace
{

// The messages of one file of a dumped user.
const DWORD USER_MSG_DUMP_PER_FILE  = 3000;
// The counted messages of a user before the one that is logged, and the count after it.
const DWORD MSG_ABUSE_LIMIT         = 500;
const DWORD MSG_ABUSE_LOGGED        = 10000;

// sub_527470 (bytes in ebx, string in edi): "%02X " per byte, "\r\n" before every nWidth-th.
void AppendHex(const BYTE* pData, std::string* pstrOut, unsigned int nLen, unsigned int nWidth)
{
    for (unsigned int i = 0; i < nLen; ++i)
    {
        char szHex[0x20] = { 0 };
        sprintf_s(szHex, 0x20, "%02X ", pData[i]);
        if (!(i % nWidth) && i)
            pstrOut->append("\r\n", 2);
        pstrOut->append(szHex, strlen(szHex));
    }
}

// The bytes of the header and the payload.
unsigned int MsgDumpLength(CMsg* pMsg)
{
    return (WORD)((*pMsg->m_pSize & 0x7FFF) + 6);
}

const BYTE* MsgDumpData(CMsg* pMsg)
{
    if (pMsg->m_nCapacity <= 0)
        BSAssertFail();
    return pMsg->m_pData;
}

// sub_527540 (item in ecx; index, string pushed)
void AppendItem(CGItem* pItem, int nIndex, std::string* pstrOut)
{
    char szItem[0x400] = { 0 };
    if (!pItem)
        return;
    CInstanceItem* pRecord = pItem->GetRecord();
    const char* pszCodeName = pRecord->m_pRefObj ? pRecord->m_pRefObj->CodeName128.c_str()
                                                 : "Unknown Obj";
    sprintf_s(szItem, 0x400, "[%d]%s (%I64d,%I64d,%d,%d) ", nIndex, pszCodeName,
              pItem->GetID64(), pItem->GetSerial(), pRecord->Data,
              pItem->GetOptLevel(1, 0));
    pstrOut->append(szItem, strlen(szItem));
}

// sub_527630 (player in edi, string pushed)
void AppendInventory(CGObjPC* pPC, std::string* pstrOut)
{
    unsigned int nCapacity = pPC->m_Inventory.m_nCapacity;
    for (unsigned int i = 0; i < nCapacity; ++i)
    {
        CGItem* pItem = pPC->GetInventoryItem(i);
        if (pItem)
            AppendItem(pItem, i, pstrOut);
    }
}

// sub_527670 (player in eax, string pushed): the inventory of the silk pet.
void AppendSilkPet(CGObjPC* pPC, std::string* pstrOut)
{
    CGObjCOS* pPet = pPC->m_COSManager.FindSilkPet();
    if (!pPet)
        return;
    unsigned int nCapacity = pPet->m_Inventory.m_nCapacity;
    for (unsigned int i = 0; i < nCapacity; ++i)
    {
        CGItem* pItem = pPet->GetInventoryItem(i);
        if (pItem)
            AppendItem(pItem, i, pstrOut);
    }
}

// sub_5276C0 (player in eax, string pushed)
void AppendChest(CGObjPC* pPC, std::string* pstrOut)
{
    unsigned int nCapacity = pPC->m_Chest.m_nCapacity;
    for (unsigned int i = 0; i < nCapacity; ++i)
    {
        CGItem* pItem = pPC->m_Chest.GetItem(i);
        if (pItem)
            AppendItem(pItem, i, pstrOut);
    }
}

// sub_527B90 (name in esi; manager, JID, line pushed): the file is chosen by the count.
int WriteDumpFile(const char* pszName, CUserMsgDumpMgr* pMgr, DWORD dwJID, const char* pszLine)
{
    DWORD dwCount = pMgr->m_mapDumpUser[dwJID];
    char szFileName[0x100];
    memset(szFileName, 0, sizeof(szFileName));
    sprintf_s(szFileName, 0x100, "UserMsgDump_%s_%04u.log", pszName,
              dwCount / USER_MSG_DUMP_PER_FILE);
    FILE* pFile = NULL;
    if (!fopen_s(&pFile, szFileName, "a"))
    {
        fwrite(pszLine, strlen(pszLine), 1, pFile);
        fclose(pFile);
    }
    return 1;
}

}   // namespace

CUserMsgDumpMgr::CUserMsgDumpMgr()
{
}

CUserMsgDumpMgr::~CUserMsgDumpMgr()
{
}

void SuspectUserManager_Register(CUserMsgDumpMgr* pMgr, DWORD dwJID)
{
    if (pMgr->m_mapDumpUser.find(dwJID) == pMgr->m_mapDumpUser.end())
        pMgr->m_mapDumpUser.insert(CUserMsgDumpMgr::CountMap::value_type(dwJID, 1));
}

void SuspectUserManager_Unregister(CUserMsgDumpMgr* pMgr, DWORD dwJID)
{
    CUserMsgDumpMgr::CountMap::iterator it = pMgr->m_mapDumpUser.find(dwJID);
    if (it != pMgr->m_mapDumpUser.end())
        pMgr->m_mapDumpUser.erase(it);
}

void SuspectUserManager_LogMsg(CUserMsgDumpMgr* pMgr, CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC)
        BSAssertFail();
    DWORD dwJID = pPC->GetJID();
    if (pMgr->m_mapDumpUser.find(dwJID) == pMgr->m_mapDumpUser.end())
        return;

    DWORD& rdwCount = pMgr->m_mapDumpUser[dwJID];
    std::string strTime;
    TIMESTAMP_STRUCT time;
    GM_GetLocalTimestamp(&time);
    GS_FormatTimestamp(&strTime, &time);
    std::string strHex;
    unsigned int nLen = MsgDumpLength(pMsg);
    AppendHex(MsgDumpData(pMsg), &strHex, nLen, nLen);
    std::string strInventory;
    AppendInventory(pPC, &strInventory);
    std::string strSilkPet;
    AppendSilkPet(pPC, &strSilkPet);
    std::string strChest;
    AppendChest(pPC, &strChest);

    char szLine[0x2000] = { 0 };
    // The low DWORD of the ID64 only; byte 6 of the state block +0x30.
    sprintf_s(szLine, 0x2000,
              "%d\t%s\t%d\t%04X\t%d\t%I64d\t%I64d\t%I64d\t%s\t%s\t%s\t%s\r\n",
              rdwCount, strTime.c_str(), (int)pPC->GetID64(), *pMsg->m_pOpcode,
              pPC->m_pLifeState[6], pPC->GetRecord()->RemainGold, pPC->m_nChestGold,
              pPC->m_nGuildChestGold, strHex.c_str(), strInventory.c_str(), strSilkPet.c_str(),
              strChest.c_str());
    WriteDumpFile(pPC->GetCharName(), pMgr, dwJID, szLine);
    ++rdwCount;
}

BYTE SuspectUserManager_IsLogged(CUserMsgDumpMgr* pMgr, DWORD dwJID)
{
    CUserMsgDumpMgr::CountMap::iterator it = pMgr->m_mapMsgCount.find(dwJID);
    if (it == pMgr->m_mapMsgCount.end())
    {
        pMgr->m_mapMsgCount.insert(CUserMsgDumpMgr::CountMap::value_type(dwJID, 1));
        return 1;
    }
    if (it->second >= MSG_ABUSE_LOGGED)
        return 2;
    ++it->second;
    if (it->second > MSG_ABUSE_LIMIT)
    {
        it->second = MSG_ABUSE_LOGGED;
        return 0;
    }
    return 1;
}

void SuspectUserManager_LogPacket(CUserMsgDumpMgr* /*pMgr*/, DWORD dwJID, CMsg* pMsg)
{
    std::string strTime;
    TIMESTAMP_STRUCT time;
    GM_GetLocalTimestamp(&time);
    GS_FormatTimestamp(&strTime, &time);
    std::string strHex;
    AppendHex(MsgDumpData(pMsg), &strHex, MsgDumpLength(pMsg), 0x50);

    char szLine[0x2000];
    memset(szLine, 0, sizeof(szLine));
    sprintf_s(szLine, 0x2000, "%s\t%d User\tMsg : %04X\tRemain : %d\tHex : %s", strTime.c_str(),
              dwJID, *pMsg->m_pOpcode, (WORD)(pMsg->m_wWritePos - pMsg->m_wReadPos),
              strHex.c_str());
    char szFileName[0x100];
    memset(szFileName, 0, sizeof(szFileName));
    sprintf_s(szFileName, 0x100, "MsgAbuserDump_%04d_%02d_%02d.txt", time.year, time.month,
              time.day);
    FILE* pFile = NULL;
    if (!fopen_s(&pFile, szFileName, "a"))
    {
        fwrite(szLine, strlen(szLine), 1, pFile);
        fclose(pFile);
    }
}
