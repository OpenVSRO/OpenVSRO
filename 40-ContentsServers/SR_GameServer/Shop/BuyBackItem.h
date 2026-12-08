#pragma once
#include <winsock2.h>
#include <windows.h>
#include <vector>
#include "ServerCommon/RefData/InstanceRecords.h"
#include "SR_GameServer/Object/GObj.h"
#include <set>
#include "SR_GameServer/Object/GObjRelationMgr.h"

// An item a player sold to an NPC (0xE8 bytes): the item record, the price it can be bought
// back for and the value the storage update carries.
struct CBuyBackItem : public CInstanceItem
{
    // sub_42A3F0: InitData of the record, the price 0 (the value stays as it is).
    CBuyBackItem();

    __int64     m_nPrice;       // +D8
    __int64     m_nValue;       // +E0

    // Former free functions (R4b, CBuyBackItem placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_42A5C0 (count in bx, buy back item in edi, sold item in esi): FALSE (after an assert) for
    // a missing item, a stackable item without a count, no reference ID or a negative price.
    BOOL Init(CInstanceItem* pItem, short nCount, __int64 nPrice, __int64 nValue); // 0x42A5C0
    // sub_42A680 (packet in ecx, item in ebx): price, value, then the item in mode 3.
    void WriteToMsg(CMsg* pMsg);                            // 0x42A680
    // sub_42A730: the counterpart, with the binding options of the item (types 1 and 2).
    void ReadFromMsg(CMsg* pMsg);                           // 0x42A730
};

C_ASSERT(FIELD_OFFSET(CBuyBackItem, m_nPrice) == 0xD8);

C_ASSERT(FIELD_OFFSET(CBuyBackItem, m_nValue) == 0xE0);

C_ASSERT(sizeof(CBuyBackItem) == 0xE8);

// CObserver (the base of the observers, vftable 0xAE0BE0): GObjRelationMgr.h.
