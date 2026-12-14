#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GameExtern.h"          // g_pCallUserMgr
#include "SR_GameServer/GameSingleton.h"
#include "BSLib/SingletonT.h"

// CallUserMgr.h: the game server's call user manager (RTTI CCallUserMgr /
// CSingletonT<CCallUserMgr>, vftable 0xAFE4B8 with the deleting destructor only, 4 bytes; static
// object 0xCE2EC8, g_pCallUserMgr 0xD6A98C). It has no data: the recall requests are members of
// CGObjPC (RequestGuildRecall / RequestUserRecall, Party.cpp) and the shard manager's answer
// 0x3833 is GameMsg_5BA170; the callers only assert the manager. SR_ShardManager's CCallUserMgr
// (SR_ShardManager\CallUserMgr.h) is the other side of the requests.
class CCallUserMgr : public CSingletonT<CCallUserMgr>
{
public:
    // Inlined in sub_5B9D20 (the dynamic initializer of the static object): the singleton step.
    CCallUserMgr() {}
    // sub_5B9DB0 (deleting destructor vf00 0x5B9D90): the vftable, then g_pCallUserMgr 0.
    virtual ~CCallUserMgr() {}                                              // 0
};

C_ASSERT(sizeof(CCallUserMgr) == (sizeof(void*) == 8 ? 8 : 4));

// 0xCE2EC8: the static object (dynamic initializer sub_5B9D20).
extern CCallUserMgr g_CallUserMgr;
