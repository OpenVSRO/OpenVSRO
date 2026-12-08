#include "WorldContextController.h"
#include "InstanceWorldContextController.h"

#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/Object/GObjPC.h"

// InstanceWorldContextController.cpp: the folded slot bodies 0x605310 / 0x605400 of the world
// context controllers (0x605310 .. 0x605430 of SR_GameServer); CInstanceWorldContextController
// itself is declared in InstanceWorldContextController.h.

// NoOp_10 (slot 13; not empty: the player's select, sub_52B040, the object in edx, the target
// in ecx).
int CWorldContextController::ForwardSelectObject(CGObjChar* pChar, CGObjChar* pTarget)
{
    return static_cast<CGObjPC*>(pChar)->SelectObject(pTarget);
}

// sub_605400 (slot 12): slot 417.
int CWorldContextController::ForwardSlot12(CGObjChar* pChar)
{
    return static_cast<CGObjPC*>(pChar)->vf417();
}
