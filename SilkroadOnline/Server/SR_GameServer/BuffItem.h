#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/CompositeItemWork.h"

// CBuffItem (vftable 0xB051AC, 7 slots, 0x14 bytes; ctor 0x6544B0 chunk 67): the base's
// constructor, then the vftable.
class CBuffItem : public CCompositeItemWork
{
public:
    CBuffItem();                                                            // 0x6544B0 (chunk 67)
    virtual ~CBuffItem();                                                   // 0  0x654510 (chunk 67)
    virtual void OnStart();                                                 // 1  0x654580 (chunk 67)
    virtual void AddValue(float fValue);                                    // 2  0x654630 (chunk 67)
    virtual void Reset();                                                   // 3  0x654780 (chunk 67)
    virtual void OnEnd();                                                   // 4  0x654710 (chunk 67)
};

C_ASSERT(sizeof(CBuffItem) == (sizeof(void*) == 8 ? 32 : 0x14));
