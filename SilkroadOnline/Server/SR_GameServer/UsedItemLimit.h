#pragma once

#include "SR_GameServer/UsedObjectLimit.h"

class CMsg;

// CUsedItemLimit (vftable 0xB05164, 8 slots, 0x1C bytes): a limited use item (the item of the
// record's Data2): the opcodes 0x3159 / 0x315B / 0x315A / 0x3161.
class CUsedItemLimit : public CUsedObjectLimit
{
public:
    // CUsedItemLimit::ctor (0x653FA0, __stdcall): the base, then the opcodes.
    CUsedItemLimit();
    // 0x654010 (scalar deleting; the destructor 0x654030: the vftable, then the base).
    virtual ~CUsedItemLimit();                                              // 0
    // CUsedItemLimit::vf07 (0x654080): the item of the record's Data2 (asserted, 2) must be an
    // expendable (TypeID 3-3 without the bionic bit, else 2); a dead player (GetLifeState 2)
    // may only use a resurrection item 3-3-13-6 (else 0x1889). By TID3 / TID4: 13-6
    // UseResurrection (Params 0 / 2 / 1), 3-1 UseResurrectScroll (Params 0 / 1, Descs 2 / 3),
    // 3-3 UseReturnScroll with the message (Params 0 / 1), 1-8 the Hwan item: CheckHwanItem,
    // then, when this is the last use (remaining count - 1 not above 0), the service of kind 5
    // ('UIL1', the item) gets its TimeToKeep set to now and a kind 10 service (0x706874) must
    // exist (logged "pTimedJob has NULL Pointer!" and asserted, 2) and answer its slot 11 (else
    // asserted, 2); the item's cool time starts (when it has one); then UseHwanItem (Params[0]).
    // Other types: 2. A result of 1 is logged (LogUse 1, remaining count - 1). The result.
    virtual WORD Use(CMsg* pMsg);                                           // 7
};

C_ASSERT(sizeof(CUsedItemLimit) == (sizeof(void*) == 8 ? 40 : 0x1C));
