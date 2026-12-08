#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/Item/UsedItemLimit.h"       // CCompositeItemWork

// CBuffCharacterStatus (vftable 0xB051CC, 7 slots, 0x14 bytes; ctor 0x6548B0 chunk 67): a work
// of CTJ_CompositeItemKeeper (kind 'BCS1'). Chunk 65 only declares it; the constructor (the
// base's, then the vftable) and the slots come with chunk 67.
class CBuffCharacterStatus : public CCompositeItemWork
{
public:
    CBuffCharacterStatus();                                                 // 0x6548B0 (chunk 67)
    virtual ~CBuffCharacterStatus();                                        // 0  0x654910 (chunk 67)
    virtual int Slot01();                                                   // 1  0x654980 (chunk 67)
    virtual void AddValue(float fValue);                                    // 2  0x654A50 (chunk 67)
    virtual void Reset();                                                   // 3  0x654BE0 (chunk 67)
    virtual int Slot04();                                                   // 4  0x654B50 (chunk 67)
};

C_ASSERT(sizeof(CBuffCharacterStatus) == 0x14);
