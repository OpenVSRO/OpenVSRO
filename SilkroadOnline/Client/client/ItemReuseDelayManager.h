#pragma once

// ItemReuseDelayManager.h: CItemReuseDelayManager, the reuse delays (cool downs) of items and of
// other timed actions on the client. Obj ItemReuseDelayManager.cpp (0x9B7820..0x9BADF0; the
// CSkillCoolTimeManager code after it is SkillCoolTimeManager.cpp). CGInterface creates it in its
// constructor (0x78D050: new 0x28, kept at +0x77C, accessor 0x778BC0) and calls Update every frame
// (0x77B140); the slot windows (CIFSlotWithHelp) read the remaining times / rates. Three stores:
//   - a list with one delay per kind (the packet handlers' kinds 1..30, see ReuseDelay.h),
//   - delays per item group (the BYTE at +0x53C of an item record, its delay at +0x540; skills
//     with a group at +0x8B of their data put a group delay as well, 0x778910),
//   - delays per item ID (items without a group).
// Method names ours (no strings); the stores are found by the key the callers pass.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LList, LMap
#include "client/ReuseDelay.h"

// CItemReuseDelayManager (vftable 0xDE1B7C, 1 slot), size 0x28.
class CItemReuseDelayManager
{
public:
    // 0x9BAAF0
    CItemReuseDelayManager();
    // 0x9BAA20 (scalar deleting dtor 0x9BABA0): Clear, then the containers' destructors.
    virtual ~CItemReuseDelayManager();                                          // 0

    // 0x9B7D50 (inline in the destructor's out-of-line copy): empties all three stores.
    void Clear();
    // Not in the original (fix; packet handler 0x88E090): empties the group and item delays; the
    // list by kind stays.
    void ClearItemDelays();
    // 0x9B9F60 (CGInterface 0x77B140, every frame): counts every delay down by g_dwElapsedTime
    // and sets its rate; expired list delays are erased (except REUSE_DELAY_KIND_PERSISTENT,
    // held at 1 ms), expired group / item delays are collected and erased after the walk.
    void Update();

    // Delays by kind (the list).
    // 0x9B93E0 (0x778960): a new delay of nTime ms, appended (a second one of the same kind is
    // appended too; the lookups find the first).
    void AddDelay(DWORD dwKind, int nTime);
    // 0x9B9440 (packet handler 0x88DAD0): the remaining time of the first delay of the kind.
    void SetRemainTime(DWORD dwKind, int nRemainTime);
    // 0x9B9480 (0x88DAD0)
    bool HasDelay(DWORD dwKind);
    // 0x9B94D0 (CIFSlotWithHelp 0x67CFB0): 0 when there is none.
    float GetRemainRate(DWORD dwKind);
    // 0x9B9520 (CIFSlotWithHelp 0x67CBF0, 0x796660): 0 when there is none.
    int GetRemainTime(DWORD dwKind);
    // 0x9BA400 (no caller): erases the first delay of the kind.
    void RemoveDelay(DWORD dwKind);
    // 0x9BA390 (CGWnd 0x787860): erases every REUSE_DELAY_KIND_PERSISTENT delay.
    void RemovePersistentDelays();

    // Delays by item group (map, key = the group).
    // 0x9BA460 (0x778910, 0x778960, CGInterface 0x77B660): kind REUSE_DELAY_KIND_ITEM; an
    // existing delay of the group stays as it is (map insert).
    void AddGroupDelay(BYTE byGroup, int nRemainTime, int nTotalTime);
    // 0x9BA4C0 (no caller)
    void SetGroupRemainTime(BYTE byGroup, int nRemainTime);
    // 0x9BA510 (no caller)
    void RemoveGroupDelay(BYTE byGroup);
    // 0x9BA560 (CIFSlotWithHelp 0x67CFB0): 0 when there is none.
    float GetGroupRemainRate(BYTE byGroup);
    // 0x9BA5C0 (CIFSlotWithHelp, 0x796660): 0 when there is none.
    int GetGroupRemainTime(BYTE byGroup);

    // Delays by item ID (map, key = the item's ref ID).
    // 0x9BA620 (0x778960, packet handler 0x88E090): kind REUSE_DELAY_KIND_ITEM, group 0; an
    // existing delay of the item stays as it is.
    void AddItemDelay(DWORD dwItemID, int nRemainTime, int nTotalTime);
    // 0x9BA680 (CIFSlotWithHelp 0x67CFB0): 0 when there is none.
    float GetItemRemainRate(DWORD dwItemID);
    // 0x9BA6E0 (CIFSlotWithHelp, 0x796660): 0 when there is none.
    int GetItemRemainTime(DWORD dwItemID);

public:
    LList<SReuseDelay>::Type        m_listDelay;        // +04 28-byte nodes
    LMap<BYTE, SReuseDelay>::Type   m_mapGroupDelay;    // +10 40-byte nodes
    LMap<DWORD, SReuseDelay>::Type  m_mapItemDelay;     // +1C 40-byte nodes
};

C_ASSERT(FIELD_OFFSET(CItemReuseDelayManager, m_mapGroupDelay) == 0x10);
C_ASSERT(FIELD_OFFSET(CItemReuseDelayManager, m_mapItemDelay) == 0x1C);
C_ASSERT(sizeof(CItemReuseDelayManager) == 0x28);
