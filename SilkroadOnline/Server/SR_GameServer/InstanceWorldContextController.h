#pragma once

#include "SR_GameServer/WorldContextController.h"

// InstanceWorldContextController.h: CInstanceWorldContextController (vftable 0xB0142C, 14
// slots, 4 bytes; ctor 0x605330 / dtor sub_6053B0, only the vftable and the base; deleting slot
// 0 0x605390), the controller of the quest / Qin-Shi / Roc instance worlds and of the plain
// worlds without a normalize type (CGameWorldMgr::Initialize). Kind 2; every other slot keeps
// the defaults.

class CInstanceWorldContextController : public CWorldContextController
{
public:
    CInstanceWorldContextController() {}
    virtual ~CInstanceWorldContextController() {}                           // 0

    // ReturnConst_2 (0x605320): 2.
    virtual int GetKind() { return 2; }                                     // 1

    WORLD_CONTEXT_CONTROLLER_FORWARD_SLOTS()                                // 3 .. 13
};

C_ASSERT(sizeof(CInstanceWorldContextController) == (sizeof(void*) == 8 ? 8 : 4));
