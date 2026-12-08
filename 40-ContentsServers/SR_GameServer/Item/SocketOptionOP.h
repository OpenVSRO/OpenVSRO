#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/BattleArena/BattleArenaInfoFlag.h"     // IBindingOptionOP

class CGItem;

class CGObjPC;

// SocketOptionOP.h: CSocketOptionOP (vftable 0xB05F20; pool 0xD160B0 "CSocketOptionOP"), the
// socket options of the equipped items (CGObjChar::m_apBindingOptionOP[3]): the skills of the
// sockets of an item go onto the owner when it is put on (slot 6) and leave it when it is taken
// off (slot 7). No members of its own are known. Slots 0 and 1 are nullsubs (0x9BF500 /
// 0x66B100), slot 2 is IBindingOptionOP::Release.
class CSocketOptionOP : public IBindingOptionOP
{
public:
    virtual void Init(CGObjPC* pOwner)                                      // 0
    {
    }
    virtual void Reset()                                                    // 1
    {
    }
    // CSocketOptionOP::vf03 (0x66E1C0, chunk 74): logged ("SetParamKeeperForMagicOpt") and
    // asserted, 2.
    virtual WORD Apply(CGObjPC* pOwner, CGItem* pItem);                     // 3
    // 4 (sub_66E1E0; CAlchemyMagicOptionOP's slot 4 is folded into it) / 5 (sub_66B220, folded
    // with CAlchemyMagicOptionOP's): logged and asserted, 0.
    virtual BYTE AddBindingOption(DWORD dwArg1, DWORD dwArg2);              // 4
    virtual BYTE RemoveBindingOption(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 5
    // CSocketOptionOP::vf06 (0x66E200, chunk 107) / vf07 (0x66E2A0, chunk 74)
    virtual void PutOnTheBindingItem(CGObjPC* pOwner, CGItem* pItem);       // 6
    virtual void PutoutTheBindingItem(CGObjPC* pOwner, CGItem* pItem);      // 7
    // CSocketOptionOP::vf09 (0x66E160, chunk 74)
    virtual void Delete();                                                  // 9

    static CChunkAllocatorST<CSocketOptionOP> s_Pool;
};
