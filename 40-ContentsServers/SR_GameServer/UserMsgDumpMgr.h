#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include "BSLib/SingletonT.h"

class CGObjPC;
class CMsg;

// CUserMsgDumpMgr (vftable 0xAF74A8, global object 0xCD7D08, 0x28 bytes; the singleton pointer
// 0xD6A964 is g_pSuspectUserManager, GameWorldExtern.h) (part 44): the shard manager names
// suspected users (OnSuspectUsers, 0x4193D0); every message such a player sends is appended to
// "UserMsgDump_<name>_<n>.log" with a hex dump and the items the player holds. Separately the
// messages of each user that reach CGObjChar slot 385 are counted; the 500th goes to
// "MsgAbuserDump_<date>.txt".
class CUserMsgDumpMgr : public CSingletonT<CUserMsgDumpMgr>
{
public:
    typedef std::map<DWORD, DWORD> CountMap;

    // sub_527280 (the dynamic initializer of the global object): the singleton must not be set.
    CUserMsgDumpMgr();
    // sub_527340 (deleting form CUserMsgDumpMgr::vf00 0x527320): the singleton is reset.
    virtual ~CUserMsgDumpMgr();                                             // 0

public:
    CountMap    m_mapDumpUser;      // +04 JID -> messages dumped so far (starts at 1)
    CountMap    m_map10;            // +10 not used by this part
    CountMap    m_mapMsgCount;      // +1C JID -> messages counted (10000 once logged)
};

C_ASSERT(FIELD_OFFSET(CUserMsgDumpMgr, m_mapDumpUser) == 0x04);
C_ASSERT(FIELD_OFFSET(CUserMsgDumpMgr, m_map10) == 0x10);
C_ASSERT(FIELD_OFFSET(CUserMsgDumpMgr, m_mapMsgCount) == 0x1C);
C_ASSERT(sizeof(CUserMsgDumpMgr) == 0x28);

// sub_5273C0 (manager in eax, JID pushed): the JID is dumped from now on (count 1).
void SuspectUserManager_Register(CUserMsgDumpMgr* pMgr, DWORD dwJID);
// sub_527420 (manager in eax, JID pushed)
void SuspectUserManager_Unregister(CUserMsgDumpMgr* pMgr, DWORD dwJID);
// sub_527710 (manager in ecx, player in edx, message pushed; CGObjPC::DispatchMsg): the message
// of a registered player is dumped.
void SuspectUserManager_LogMsg(CUserMsgDumpMgr* pMgr, CGObjPC* pPC, CMsg* pMsg);
// sub_527C80 (manager in eax, JID pushed; CGObjChar slot 385): the message is counted. 1 below
// the limit, 0 when the count passes 500 (the caller logs the message once), 2 afterwards.
BYTE SuspectUserManager_IsLogged(CUserMsgDumpMgr* pMgr, DWORD dwJID);
// sub_527D40 (__stdcall JID, message; the manager is not used): the message goes to
// "MsgAbuserDump_YYYY_MM_DD.txt".
void SuspectUserManager_LogPacket(CUserMsgDumpMgr* pMgr, DWORD dwJID, CMsg* pMsg);
