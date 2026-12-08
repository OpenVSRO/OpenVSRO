#pragma once

// TypeID.h: STypeID, the 16-bit item / object type key of the client's data loader (no RTTI;
// name ours after the TypeID columns). The packing is the one of the reference data's TypeID
// (server ServerCommon\RefData\RefDataObj.h RefTypeID_Pack): bit 0 CashItem (always 0 here), bit 1
// Bionic, bits 2-4 TypeID1, 5-6 TypeID2, 7-10 TypeID3, 11-15 TypeID4. CStallNetworkData::
// ReadTidGroupMap returns the same key computed inline (Bionic 0).

#include <windows.h>

// STypeID (0x02)
struct STypeID
{
    // sro_client 0x6D5520 (__thiscall, retn 0x14; the out-of-line copy lies in the
    // StallNetworkData.cpp range): the key of the five columns; the data loader 0x952890 builds
    // its map keys with it (Bionic 0 at both call sites). eax: this.
    STypeID(BYTE byBionic, BYTE byTypeID1, BYTE byTypeID2, BYTE byTypeID3, WORD wTypeID4)
    {
        wValue = (WORD)(2 * (byBionic & 1 | 2 * (byTypeID1 & 7 | 8 * (byTypeID2 & 3
            | 4 * ((wTypeID4 << 4) | byTypeID3 & 0xF)))));
    }

    // Field accessors of the packing above.
    bool Bionic() const   { return (wValue & 2) != 0; }
    BYTE GetTID1() const  { return (BYTE)((wValue >> 2) & 7); }
    BYTE GetTID2() const  { return (BYTE)((wValue >> 5) & 3); }
    BYTE GetTID3() const  { return (BYTE)((wValue >> 7) & 0xF); }
    BYTE GetTID4() const  { return (BYTE)((wValue >> 11) & 0x1F); }

    // Out-of-line predicates of the client (__thiscall on the key; names from the index). Each is
    // one Bionic/TypeID1/TypeID2[/TypeID3] test; CIGIDObject::CreateIGIDObjectByType picks the
    // spawned object's class with them.
    // 0x9C1CA0: not bionic, TypeID1 4, TypeID2 1 (CITeleportGate).
    bool IsTypeId_4_1() const { return !Bionic() && GetTID1() == 4 && GetTID2() == 1; }
    // 0x9C1CC0: not bionic, TypeID1 4, TypeID2 2 (CIEventRuntimeObj).
    bool IsTypeId_4_2() const { return !Bionic() && GetTID1() == 4 && GetTID2() == 2; }
    // 0x69A3F0: bionic, TypeID1 1, TypeID2 2, TypeID3 2 (CICNPC).
    bool IsTypeId_Flag1_1_2_2() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 2; }
    // (Inline in the binary, e.g. the character state handlers 0xA59FC0 / 0xA5A6B0): a player character
    // (TypeID 1 / 1).
    bool IsPlayer() const { return Bionic() && GetTID1() == 1 && GetTID2() == 1; }
    // 0x504F20: bionic, TypeID1 1, TypeID2 2, TypeID3 3 (CICCos).
    bool IsTypeId_1_2_3() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 3; }
    // 0x564A60: bionic, TypeID1 1, TypeID2 2, TypeID3 4 (CICGuard).
    bool IsTidItemEquip4() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 4; }
    // 0x564A90 / 0x564B10 (index IsTidItemEquip4Tid4Is1 / Is3): a guard-type fortress object with
    // TypeID4 1 / 3; TypeID4 4 is the same test inlined (CIFTargetWindowFortressStructure).
    bool IsTypeId_1_2_4_1() const { return IsTidItemEquip4() && GetTID4() == 1; }
    bool IsTypeId_1_2_4_3() const { return IsTidItemEquip4() && GetTID4() == 3; }
    bool IsTypeId_1_2_4_4() const { return IsTidItemEquip4() && GetTID4() == 4; }
    // 0x564B50 (index IsTidItemTid3Is5Tid4Is6): structure (TypeID3 5) TypeID4 6.
    bool IsTypeId_1_2_5_6() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 5 && GetTID4() == 6; }
    // 0x52DC00: bionic, TypeID1 1, TypeID2 2, TypeID3 5 (CICATStruct).
    bool IsTeleportPortal() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 5; }
    // 0x52DC30 (index IsTeleportGate): structure TypeID4 5 (the fortress gates).
    bool IsTypeId_1_2_5_5() const { return IsTeleportPortal() && GetTID4() == 5; }
    // 0x871D60 / 0x871DA0: structure TypeID4 2 / 4 (the fortress towers / camps).
    bool IsTypeId_1_2_5_2() const { return IsTeleportPortal() && GetTID4() == 2; }
    bool IsTypeId_1_2_5_4() const { return IsTeleportPortal() && GetTID4() == 4; }

    // The key of a packed type word read from a record (SObjectDefinition::wTypeBits, an item's type
    // id parameter, ...).
    explicit STypeID(WORD wPacked) : wValue(wPacked) {}

    // The item predicates (not bionic, TypeID1 3) of the item classifiers: out-of-line __thiscall on
    // the type word in the original (names ours after the cue / tooltip strings they select).
    bool IsItem() const { return !Bionic() && GetTID1() == 3; }
    // 0x56FA30 (index IsArmorItemTypeId): equipment (TypeID2 1) with TypeID3 1, 2, 3, 9, 10 or 11
    // (the garment / protector / armor kinds of both races).
    bool IsArmor() const
    {
        if ( !IsItem() || GetTID2() != 1 )
            return false;
        BYTE byTid3 = GetTID3();
        return byTid3 == 2 || byTid3 == 3 || byTid3 == 1 || byTid3 == 10 || byTid3 == 11 || byTid3 == 9;
    }
    // 0x56FAB0 (index IsShieldItemTypeId): equipment, TypeID3 4, TypeID4 1 or 2.
    bool IsShield() const
    {
        return IsItem() && GetTID2() == 1 && GetTID3() == 4 && (GetTID4() == 1 || GetTID4() == 2);
    }
    // 0x56FB40 (index IsAccessoryItemTypeId): equipment, TypeID3 5 or 12.
    bool IsAccessory() const
    {
        return IsItem() && GetTID2() == 1 && (GetTID3() == 5 || GetTID3() == 12);
    }
    // 0x666E60 (index IsTypeId_3_1_7_Tier123): equipment, TypeID3 7 (job suit), TypeID4 1, 2 or 3.
    bool IsJobSuit() const
    {
        return IsItem() && GetTID2() == 1 && GetTID3() == 7 && GetTID4() >= 1 && GetTID4() <= 3;
    }
    // 0x9C8440 / 0x9C8480 / 0x9C84C0 (index IsTypeId_3_1_7_1 / _2 / _3): the trader / thief / hunter
    // suit (the "TRADER" / "THIEF" / "HUNTER" cue categories).
    bool IsTraderSuit() const { return IsItem() && GetTID2() == 1 && GetTID3() == 7 && GetTID4() == 1; }
    bool IsThiefSuit() const  { return IsItem() && GetTID2() == 1 && GetTID3() == 7 && GetTID4() == 2; }
    bool IsHunterSuit() const { return IsItem() && GetTID2() == 1 && GetTID3() == 7 && GetTID4() == 3; }
    // 0x6ABB30 (index IsItemTypeGroup2800): equipment TypeID3 7, TypeID4 5 (the free-battle suit
    // CIFEquipment::DefaultReject checks against the summoned COS).
    bool IsTypeId_3_1_7_5() const { return IsItem() && GetTID2() == 1 && GetTID3() == 7 && GetTID4() == 5; }
    // 0x808F60 (index IsGrantMagicAttributeItem): equipment TypeID3 13, TypeID4 4 (the magic attribute
    // grant items, CIFSlotWithHelp / 0xA5C540).
    bool IsTypeId_3_1_13_4() const { return IsItem() && GetTID2() == 1 && GetTID3() == 13 && GetTID4() == 4; }
    // 0x871E20 / 0x871E60 / 0x871EA0 (index IsTypeIdItem_3_3_1_1 / _2 / _3): consumable (TypeID2 3)
    // TypeID3 1 (potion) with TypeID4 1, 2 or 3.
    bool IsTypeId_3_3_1_1() const { return IsItem() && GetTID2() == 3 && GetTID3() == 1 && GetTID4() == 1; }
    bool IsTypeId_3_3_1_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 1 && GetTID4() == 2; }
    bool IsTypeId_3_3_1_3() const { return IsItem() && GetTID2() == 3 && GetTID3() == 1 && GetTID4() == 3; }
    // 0x666D70 (index IsTypeId_3_3_3): consumable TypeID3 3 (scroll).
    bool IsTypeId_3_3_3() const { return IsItem() && GetTID2() == 3 && GetTID3() == 3; }
    // 0x60AE20 (index IsTypeId_3_3_4): consumable TypeID3 4 (ammunition).
    bool IsTypeId_3_3_4() const { return IsItem() && GetTID2() == 3 && GetTID3() == 4; }
    // 0x871DE0 (index IsTypeIdItem_3_3_5_NotFirst): consumable TypeID3 5 with TypeID4 not 1 (gold).
    bool IsGold() const { return IsItem() && GetTID2() == 3 && GetTID3() == 5 && GetTID4() != 1; }
    // 0x56FBB0 (index IsItemType_3_3_10_1): consumable TypeID3 10, TypeID4 1.
    bool IsTypeId_3_3_10_1() const { return IsItem() && GetTID2() == 3 && GetTID3() == 10 && GetTID4() == 1; }
    // 0x56FC30 (index IsTypeId3_3_10_4): consumable TypeID3 10, TypeID4 4.
    bool IsTypeId_3_3_10_4() const { return IsItem() && GetTID2() == 3 && GetTID3() == 10 && GetTID4() == 4; }
    // 0x56FCA0 / 0x56FCE0 (index IsTypeId3_3_11_1 / _2): consumable TypeID3 11, TypeID4 1 / 2.
    bool IsTypeId_3_3_11_1() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 1; }
    bool IsTypeId_3_3_11_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 2; }
    // 0x56FD60 / 0x591EC0 (index IsTypeId3_3_11_4 / IsItemType_3_3_11_8): consumable TypeID3 11,
    // TypeID4 4 / 8.
    bool IsTypeId_3_3_11_4() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 4; }
    bool IsTypeId_3_3_11_8() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 8; }
    // 0x666DE0: consumable TypeID3 1 (the potions).
    bool IsTypeId_3_3_1() const { return IsItem() && GetTID2() == 3 && GetTID3() == 1; }
    // 0x5DD680: consumable TypeID3 13.
    bool IsTypeId_3_3_13() const { return IsItem() && GetTID2() == 3 && GetTID3() == 13; }
    // 0x666E10 / 0x666CE0: consumable TypeID3 2 / 6.
    bool IsTypeId_3_3_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 2; }
    bool IsTypeId_3_3_6() const { return IsItem() && GetTID2() == 3 && GetTID3() == 6; }
    // 0x60AE50 (index IsTypeId_3_3_Tid3_1or2): consumable TypeID3 1 or 2 (potions, cure pills).
    bool IsTypeId_3_3_1or2() const { return IsItem() && GetTID2() == 3 && (GetTID3() == 1 || GetTID3() == 2); }
    // 0x666D10: consumable TypeID3 9.
    bool IsTypeId_3_3_9() const { return IsItem() && GetTID2() == 3 && GetTID3() == 9; }
    // 0x666F00 / 0x666F40 / 0x666F80: consumable TypeID3 12, TypeID4 2 / 5 / 7.
    bool IsTypeId_3_3_12_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 12 && GetTID4() == 2; }
    bool IsTypeId_3_3_12_5() const { return IsItem() && GetTID2() == 3 && GetTID3() == 12 && GetTID4() == 5; }
    bool IsTypeId_3_3_12_7() const { return IsItem() && GetTID2() == 3 && GetTID3() == 12 && GetTID4() == 7; }
    // 0x56FBF0 (index IsItemType_3_3_10_2): consumable TypeID3 10, TypeID4 2.
    bool IsTypeId_3_3_10_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 10 && GetTID4() == 2; }
    // 0x56FD20 / 0x56FDA0 / 0x56FE20: consumable TypeID3 11, TypeID4 3 / 5 / 7.
    bool IsTypeId_3_3_11_3() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 3; }
    bool IsTypeId_3_3_11_5() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 5; }
    // 0x56FDE0 (index IsItemType_3_3_11_6): consumable TypeID3 11, TypeID4 6.
    bool IsTypeId_3_3_11_6() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 6; }
    bool IsTypeId_3_3_11_7() const { return IsItem() && GetTID2() == 3 && GetTID3() == 11 && GetTID4() == 7; }
    // 0x666EB0 (index IsPackedTypeInGroup): consumable TypeID3 12, TypeID4 1, 2 or 3.
    bool IsTypeId_3_3_12_123() const
    {
        return IsItem() && GetTID2() == 3 && GetTID3() == 12 && GetTID4() >= 1 && GetTID4() <= 3;
    }
    // 0x667000 (index IsTypeId_3_3_12_3): consumable TypeID3 12, TypeID4 3.
    bool IsTypeId_3_3_12_3() const { return IsItem() && GetTID2() == 3 && GetTID3() == 12 && GetTID4() == 3; }

    // The item kinds of the item instance code (CSOItem, SOItem.cpp; out-of-line __thiscall on the
    // type word in the original, names after the index).
    // 0x56FA00 (index IsTypeId3_1_7): equipment TypeID3 7 (the job suits).
    bool IsTypeId_3_1_7() const { return IsItem() && GetTID2() == 1 && GetTID3() == 7; }
    // 0x4E8DF0: equipment TypeID3 13.
    bool IsTypeId_3_1_13() const { return IsItem() && GetTID2() == 1 && GetTID3() == 13; }
    // 0x6ABB70 (index IsItemTypeGroup1800): avatar TypeID4 3 (the attachment that needs a dress).
    bool IsTypeId_3_1_13_3() const { return IsTypeId_3_1_13() && GetTID4() == 3; }
    // 0x55EDF0 (index TestTypeFlags): equipment TypeID3 14 (the time-limited equipment).
    bool IsTypeId_3_1_14() const { return IsItem() && GetTID2() == 1 && GetTID3() == 14; }
    // Equipment TypeID3 6 (a weapon; the same test as SObjectDefinition::IsWeapon).
    bool IsWeapon() const { return IsItem() && GetTID2() == 1 && GetTID3() == 6; }
    // 0x56FB00 (index IsTypeId3_1_6_16): weapon TypeID4 16.
    bool IsTypeId_3_1_6_16() const { return IsItem() && GetTID2() == 1 && GetTID3() == 6 && GetTID4() == 16; }
    // 0x8BAC40 (index RefObjIsEquipCategory1or9): equipment TypeID3 1 or 9 (the garments).
    bool IsGarment() const { return IsItem() && GetTID2() == 1 && (GetTID3() == 1 || GetTID3() == 9); }
    // 0x56F9E0: TypeID2 2 (a COS item).
    bool IsCosItem() const { return IsItem() && GetTID2() == 2; }
    // 0x666C80 / 0x666CB0: COS items TypeID3 1 (the pet summoners) / 2.
    bool IsTypeId_3_2_1() const { return IsItem() && GetTID2() == 2 && GetTID3() == 1; }
    bool IsTypeId_3_2_2() const { return IsItem() && GetTID2() == 2 && GetTID3() == 2; }
    // 0x56FE90 (index IsTypeId3_2_3_1): COS item TypeID3 3, TypeID4 1.
    bool IsTypeId_3_2_3_1() const { return IsItem() && GetTID2() == 2 && GetTID3() == 3 && GetTID4() == 1; }
    // 0x538410 (index IsEtcItem): TypeID2 3 (an expendable).
    bool IsExpendable() const { return IsItem() && GetTID2() == 3; }
    // 0x8BAC00: expendable TypeID3 1, TypeID4 10.
    bool IsTypeId_3_3_1_10() const { return IsItem() && GetTID2() == 3 && GetTID3() == 1 && GetTID4() == 10; }
    // The fortress structure items (expendable TypeID3 3) of CSOItem::CanUseFortressItem by TypeID4.
    bool IsTypeId_3_3_3(BYTE byTid4) const { return IsTypeId_3_3_3() && GetTID4() == byTid4; }
    // 0x667C40: expendable TypeID3 6, TypeID4 2.
    bool IsTypeId_3_3_6_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 6 && GetTID4() == 2; }
    // 0x538510: expendable TypeID3 14, TypeID4 1 (the gacha coins of CIFGhaCha).
    bool IsTypeId_3_3_14_1() const { return IsItem() && GetTID2() == 3 && GetTID3() == 14 && GetTID4() == 1; }
    // 0x666FC0: expendable TypeID3 14, TypeID4 2.
    bool IsTypeId_3_3_14_2() const { return IsItem() && GetTID2() == 3 && GetTID3() == 14 && GetTID4() == 2; }

    // The COS character kinds (bionic, TypeID1 1, TypeID2 2, TypeID3 3).
    bool IsCos() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 3; }
    // 0x666B80 / 0x666BC0 / 0x666C40: COS TypeID4 1 / 2 / 4.
    bool IsTypeId_1_2_3_1() const { return IsCos() && GetTID4() == 1; }
    bool IsTypeId_1_2_3_2() const { return IsCos() && GetTID4() == 2; }
    bool IsTypeId_1_2_3_4() const { return IsCos() && GetTID4() == 4; }
    // 0x666C00 / 0x69A470 (index IsTypeId_1_2_3_3 / IsTypeId_Flag1_1_2_3_5): COS TypeID4 3 (the
    // guards) / 5 (the trade COS).
    bool IsTypeId_1_2_3_3() const { return IsCos() && GetTID4() == 3; }
    bool IsTypeId_1_2_3_5() const { return IsCos() && GetTID4() == 5; }
    // 0x78E7A0 / 0x78E7E0 / 0x78E820 (index IsItemTypeGroup3000 / 3800 / 4000): COS TypeID4 6 (the
    // quest capture monsters) / 7 / 8.
    bool IsTypeId_1_2_3_6() const { return IsCos() && GetTID4() == 6; }
    bool IsTypeId_1_2_3_7() const { return IsCos() && GetTID4() == 7; }
    bool IsTypeId_1_2_3_8() const { return IsCos() && GetTID4() == 8; }
    // 0x779DD0 / 0x779E20 (index IsPackedTypeIdMatch / IsItemTypeGroup1800B): bionic, TypeID1 1,
    // TypeID2 2, TypeID3 1 (monster), TypeID4 2 / 3 (the thief / hunter side monsters of a trade
    // job: CICMonster tests them by the local character's job kind 2 / 3).
    bool IsTypeId_1_2_1_2() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 1 && GetTID4() == 2; }
    bool IsTypeId_1_2_1_3() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 1 && GetTID4() == 3; }
    // 0x69A420 (index IsTypeId_Flag1_1_2_3_Tier34): COS TypeID4 3 or 4.
    bool IsTypeId_1_2_3_Tier34() const { return IsCos() && (GetTID4() == 3 || GetTID4() == 4); }

    WORD        wValue;     // +00
};

C_ASSERT(sizeof(STypeID) == 0x02);
