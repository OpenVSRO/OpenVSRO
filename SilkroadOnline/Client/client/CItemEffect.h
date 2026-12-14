#pragma once

// CItemEffect.h: the item effects of itemeffect.txt (CGlobalDataManager::LoadData data type 77): the
// effect a character shows for an item, by the item's code name or by its TypeID, in four
// categories. A function-local singleton (GetInstance 0x95E450: the object at 0xEEEAA8, constructor
// 0x95E3D0, destructor 0x95E360 through atexit 0xD7CC90). No RTTI, no vtable: class name ours.
// sizeof 0xD0.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE, WORD

#include "BSLib/PoolStl.h"          // LWString, LHashMap, LMap
#include "client/SItemEffectEntry.h"

class CICharactor;

class CItemEffect
{
public:
    enum
    {
        CATEGORY_COUNT = 4,
    };

    // 0x95E3D0 (index ConstructSlotTable): the four name hashes, the four TypeID maps.
    CItemEffect();
    // 0x95E360 (index DestructSlotTable)
    ~CItemEffect();

    // 0x95E450: the singleton, built on the first call.
    static CItemEffect* GetInstance();

    // 0x95E230: entry under its item code name in category byCategory (kept when already there).
    void AddByItemCodeName(const SItemEffectEntry& entry, BYTE byCategory);
    // 0x95D610: entry under its TypeID in category byCategory (kept when already there).
    void AddByTypeID(const SItemEffectEntry& entry, BYTE byCategory);
    // 0x95D950 (index ApplyEntryAndPostMessage): the effect of the item strItemCodeName (else of the
    // TypeID wTypeID) in category byCategory, started as a decoration attached to pCharacter. FALSE
    // when pCharacter is NULL or the item has no effect.
    BOOL AttachEffect(BYTE byCategory, LWString strItemCodeName, WORD wTypeID, CICharactor* pCharacter);

public:
    typedef LHashMap<LWString, SItemEffectEntry>::Type  EntriesByName;
    typedef LMap<WORD, SItemEffectEntry>::Type          EntriesByTypeID;

    EntriesByName       m_hashByItemCodeName[CATEGORY_COUNT];   // +00
    EntriesByTypeID     m_mapByTypeID[CATEGORY_COUNT];          // +A0
};

C_ASSERT(sizeof(CItemEffect::EntriesByName) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CItemEffect, m_mapByTypeID) == (sizeof(void*) == 8 ? 256 : 0xA0));
C_ASSERT(sizeof(CItemEffect) == (sizeof(void*) == 8 ? 320 : 0xD0));
