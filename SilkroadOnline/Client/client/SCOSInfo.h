#pragma once

#include <windows.h>                // DWORD, WORD, BYTE, C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LMap<K,V>::Type, LWString
#include "CSOItem.h"                // CSOItem (the item slots)
#include "SCosCooldown.h"           // the timed entries of m_mapCooldown

// SCOSInfo: the pooled per-COS record (COS001 pool g_poolCosInfo 0xEEEF18, 0x163F8 bytes) that
// CCOSDataMgr keeps in its map by COS id (no RTTI, name ours; source COSDataMgr.cpp). Field names past
// the ones the readers touch are ours; unresolved fields keep their offset in the name.
//
// The inventory is 7 pages of 28 CSOItem slots (page stride 12992); dwField60 holds the page count
// the item helpers walk (7 after the constructor), dwItemCount the usable slot count.
struct SCOSInfo
{
    enum
    {
        SLOTS_PER_PAGE = 28,
        PAGE_COUNT     = 7,
        SLOT_COUNT     = SLOTS_PER_PAGE * PAGE_COUNT,
    };

    // 0x9A14C0: an empty record (no items, empty maps), page count 7, dwField163D0 -1.
    SCOSInfo();
    // 0x9A1330: the SCosCooldown objects of m_mapCooldown are freed; the maps, the item slots and the
    // name are destroyed by their own destructors.
    ~SCOSInfo();

    // --- the item slots (COSDataMgr.cpp) ---
    // 0x99DB50: every slot of the dwField60 pages emptied (valid 0, object state 0); the inventory
    // flag cleared.
    void ClearInventory();
    // 0x99DBA0: the slot nIndex of page nPage (not checked).
    CSOItem* GetInventorySlot(int nPage, int nIndex);
    // 0x99DBD0: the slot nSlot (page * 28 + index).
    CSOItem* GetInventorySlotByIndex(int nSlot);
    // 0x99DC10: the first empty slot number of page nPage, -1 when the page is full, past the page
    // count or past dwItemCount.
    int FindEmptySlotInPage(int nPage);
    // 0x99DC70: nSlot when it is empty and usable, else the first empty slot of its page (-1: none).
    int FindEmptySlotNear(int nSlot);
    // 0x99DD00: none of the 7 pages holds an item.
    bool IsInventoryEmpty() const;
    // 0x99DD50: a job / trade COS (type 2 or 3).
    bool IsStateTwoOrThree() const;
    // 0x99DDC0 / 0x99DDD0 (inline): the COS trades at the specialty store.
    void SetInventoryFlag(BYTE byFlag)  { byField163D4 = byFlag; }
    BYTE GetInventoryFlag() const       { return byField163D4; }
    // 0x9A2050: the slot nIndex of page nPage becomes a copy of *pItem; returns the slot.
    CSOItem* SetInventorySlot(int nPage, int nIndex, CSOItem* pItem);
    // 0x9A20A0: SetInventorySlot by the slot number nSlot (page * 28 + index).
    CSOItem* SetInventorySlotByIndex(int nSlot, CSOItem* pItem);

    // --- the skill cooldowns (m_mapSkillCooldown, seconds) ---
    // 0x99F800: every cooldown loses dwElapsedMs (whole seconds), floored at 0.
    void UpdateCooldowns(DWORD dwElapsedMs);
    // 0x9A07C0: the cooldown of skill dwId becomes nMs (seconds); a new entry is added (0 for a
    // negative time), an existing one is only changed for nMs >= 0.
    void SetCooldown(DWORD dwId, int nMs);
    // 0x9A0870: bByKey: remove the cooldown of dwKey; else remove the first one.
    void RemoveCooldown(int bByKey, DWORD dwKey);
    // 0x9A08F0: bByKey: the seconds left of dwKey (0: none); else those of the first cooldown.
    int GetCooldown(int bByKey, DWORD dwKey);

    // --- the timed entries (m_mapCooldown) ---
    // 0x9A0970: a new entry (dwId, bySlot, nSeconds) under bySlot (kept out when bySlot is taken).
    void AddTimedEntry(DWORD dwId, BYTE bySlot, int nSeconds);
    // 0x9A09D0: the entry of bySlot runs nSeconds from now.
    void SetTimedEntryDuration(BYTE bySlot, int nSeconds);
    // 0x9A0A30: the entry of bySlot is freed and removed.
    void RemoveTimedEntry(BYTE bySlot);
    // 0x9A0AA0: the entry of bySlot loses dwElapsedMs (whole seconds), floored at 0.
    void UpdateTimedEntry(BYTE bySlot, DWORD dwElapsedMs);
    // 0x9A0B20: the seconds left of the entry of bySlot (0: none).
    int GetTimedEntryDuration(BYTE bySlot);

    // 0x9A0F30: the hunger drains by fElapsed * fHungerRate (whole points; the fraction is kept in
    // fHungerAccum). Crossing below 3000 tells the COS manager the COS got hungry. TRUE when the
    // hunger changed. nUnused is not read.
    BOOL UpdateResourceDecay(float fElapsed, int nUnused);

    DWORD    dwRefId;        // +0000  ref-object / char-data id (GetCharData key; poisoned on free)
    DWORD    dwCosId;        // +0004  the m_mapCos key
    DWORD    dwField08;      // +0008  packet value; refreshed from CharData (+0x1C8)
    DWORD    dwField0C;      // +000C  packet value; refreshed from CharData (+0x1CC)
    WORD     wHunger;        // +0010  hunger (10000 full; < 3000 counts as hungry)
    BYTE     byField12;      // +0012  packet byte (type 3 path; COS-type-row key)
    BYTE     byField13;      // +0013
    BYTE     byType;         // +0014  0..4 COS type
    BYTE     _pad15[3];      // +0015
    DWORD    dwItemCount;    // +0018  item-slot count byte from the packet (stored as a dword)
    LWString strName;        // +001C  (0x1C) COS display name
    DWORD    dwField38;      // +0038  refreshed stat (item flag 4)
    DWORD    dwField3C;      // +003C  refreshed stat (item flag 4)
    DWORD    dwField40;      // +0040  refreshed stat (item flag 8)
    DWORD    dwField44;      // +0044  refreshed stat (item flag 8)
    WORD     wStat48;        // +0048  CharData +0x1E0 (halved when hungry)
    WORD     wStat4A;        // +004A  CharData +0x1E4
    WORD     wStat4C;        // +004C  CharData +0x1F8
    WORD     wStat4E;        // +004E  CharData +0x1F0
    DWORD    dwField50;      // +0050  packet qword low (type 3)
    DWORD    dwField54;      // +0054  packet qword high (type 3)
    DWORD    dwField58;      // +0058  COS-type-row[2] (type 3)
    DWORD    dwField5C;      // +005C  COS-type-row[3] (type 3)
    DWORD    dwField60;      // +0060  the inventory page count (7 after the constructor)
    DWORD    dwField64;      // +0064  (not touched by the ctor)
    CSOItem  m_items[SLOT_COUNT];  // +0068  7 pages x 28 slots (page stride 12992, slot stride 0x1D0)
    DWORD    dwField163A8;   // +163A8 packet value (type 3/4 high flags) else 0
    float    fHungerRate;    // +163AC hunger drain rate (RefreshCosStats)
    float    fHungerAccum;   // +163B0 accumulated hunger fraction
    DWORD    dwField163B4;   // +163B4 (ctor 0)
    // The place the COS was last seen (CICCos::Despawn stores its server position here; the pet
    // pickup search falls back to it while the COS object is gone). Never initialised.
    WORD     wLastRegionId;  // +163B8
    WORD     wPad163BA;      // +163BA
    float    afLastPos[3];   // +163BC region-local x / y / z
    DWORD    dwField163C8;   // +163C8 (ctor 0)
    DWORD    dwField163CC;   // +163CC (ctor 0) a GID; CICCos::Update clears it once that object is gone,
                             //        not a character, or in state 1
    DWORD    dwField163D0;   // +163D0 (ctor -1)
    BYTE     byField163D4;   // +163D4 (ctor 0) the COS trades at the specialty store (inventory flag)
    BYTE     _pad163D5[3];   // +163D5
    LMap<DWORD, int>::Type          m_mapSkillCooldown;  // +163D8 (0x0C) skill id -> remaining seconds
    LMap<BYTE, SCosCooldown*>::Type m_mapCooldown;       // +163E4 (0x0C) slot -> heap timed entry
    DWORD    dwField163F0;   // +163F0 (ctor 0) g_dwFrameTime when the COS despawned with running
                             //        cooldowns (inlined getter 0x99DDF0 / setter 0x99DDE0)
    DWORD    dwField163F4;   // +163F4 tail (untouched)

private:
    SCOSInfo(const SCOSInfo&);              // not defined
    SCOSInfo& operator=(const SCOSInfo&);   // not defined
};

C_ASSERT(FIELD_OFFSET(SCOSInfo, dwCosId) == 0x04);
C_ASSERT(FIELD_OFFSET(SCOSInfo, wHunger) == 0x10);
C_ASSERT(FIELD_OFFSET(SCOSInfo, byType) == 0x14);
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwItemCount) == 0x18);
C_ASSERT(FIELD_OFFSET(SCOSInfo, strName) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(FIELD_OFFSET(SCOSInfo, wStat48) == (sizeof(void*) == 8 ? 80 : 0x48));
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField60) == (sizeof(void*) == 8 ? 104 : 0x60));
C_ASSERT(FIELD_OFFSET(SCOSInfo, m_items) == (sizeof(void*) == 8 ? 112 : 0x68));
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField163A8) == (sizeof(void*) == 8 ? 105168 : 0x163A8));
C_ASSERT(FIELD_OFFSET(SCOSInfo, fHungerRate) == (sizeof(void*) == 8 ? 105172 : 0x163AC));
C_ASSERT(FIELD_OFFSET(SCOSInfo, fHungerAccum) == (sizeof(void*) == 8 ? 105176 : 0x163B0));
C_ASSERT(FIELD_OFFSET(SCOSInfo, wLastRegionId) == (sizeof(void*) == 8 ? 105184 : 0x163B8));
C_ASSERT(FIELD_OFFSET(SCOSInfo, afLastPos) == (sizeof(void*) == 8 ? 105188 : 0x163BC));
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField163CC) == (sizeof(void*) == 8 ? 105204 : 0x163CC));
C_ASSERT(FIELD_OFFSET(SCOSInfo, byField163D4) == (sizeof(void*) == 8 ? 105212 : 0x163D4));
C_ASSERT(FIELD_OFFSET(SCOSInfo, m_mapSkillCooldown) == (sizeof(void*) == 8 ? 105216 : 0x163D8));
C_ASSERT(FIELD_OFFSET(SCOSInfo, m_mapCooldown) == (sizeof(void*) == 8 ? 105232 : 0x163E4));
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField163F0) == (sizeof(void*) == 8 ? 105248 : 0x163F0));
C_ASSERT(sizeof(SCOSInfo) == (sizeof(void*) == 8 ? 105256 : 0x163F8));
