#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SRefSetItemGroup: one row of refsetitemgroup.txt (data type 81 of CGlobalDataManager::LoadData
// 0x952890: operator new(0xA8), string init 0x8EC860), filed by id in the hash at +0x6DC. No vptr;
// names after the id are ours (read order of the columns).
struct SRefSetItemGroup
{
    enum { BONUS_COUNT = 11 };

    // 0x9733C0 (thiscall): the number of bits set in dwEquipSlotMask, i.e. the number of member pieces
    // (the original counts the 32 bits four at a time).
    int CountEquipSlots() const
    {
        int nCount = 0;
        for ( int nBit = 0; nBit < 32; ++nBit )
            if ( (dwEquipSlotMask >> nBit) & 1 )
                ++nCount;
        return nCount;
    }

    // 0x666470 (thiscall): the set-item list key of an armor piece of this set: dwID << 16 |
    // 3 * (byPieceGroup + 3 * (byCountry + 3 * (byDegreeGroup + 37 * byRarity))) + the armor kind
    // (TypeID3 1..3 -> 0..2, 9..11 -> 0..2). CItemData::Parse passes the item's TypeID3, country,
    // +0x1D4 / +0x1E0 bytes and rarity.
    DWORD PackArmorSetKey(BYTE byTID3, BYTE byCountry, BYTE byPieceGroup, BYTE byDegreeGroup, BYTE byRarity) const
    {
        const DWORD dwKind = (byTID3 <= 3) ? (DWORD)(byTID3 - 1) : (DWORD)(byTID3 - 9);
        const DWORD dwGroup = byPieceGroup + 3 * (byCountry + 3 * (byDegreeGroup + 37 * byRarity));
        return (dwID << 16) | (3 * dwGroup + dwKind);
    }

    DWORD       dwID;           // +00 column 2
    LWString    str04;          // +04 column 3
    LWString    str20;          // +20 column 4
    LWString    strSetName;     // +3C column 5 (CSOItem::GetSetItemName)
    LWString    str58;          // +58 column 6
    BYTE        byValue74;      // +74 column 7
    // +78 columns 8..18: the refmagicoptgroup.txt group of the bonus with n pieces equipped at
    // [n - 1] (0: none; CSOItem::UpdateSetBonus walks down from the equipped count).
    DWORD       adwBonusGroupId[BONUS_COUNT];
    DWORD       dwEquipSlotMask; // +A4 0 (set by the loader); CItemData::Parse ORs in the bit of each
                                 //     member item's equipment slot (GetEquipSlotFromTypeId; 0x1000 for
                                 //     a two-slot piece)
};

C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, strSetName) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, str58) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, byValue74) == (sizeof(void*) == 8 ? 136 : 0x74));
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, adwBonusGroupId) == (sizeof(void*) == 8 ? 140 : 0x78));
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, dwEquipSlotMask) == (sizeof(void*) == 8 ? 184 : 0xA4));
C_ASSERT(sizeof(SRefSetItemGroup) == (sizeof(void*) == 8 ? 192 : 0xA8));
