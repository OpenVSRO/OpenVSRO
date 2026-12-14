#pragma once

// SObjectDefinition.h: the shared base record of the client's static ref-object rows -- one row of
// the _RefObjCommon text table (characterdata_*, itemdata_*, teleportbuilding). Embedded BY VALUE
// (no vptr, no RTTI, no base class) at CCharacterData+8, CItemData+0x10, CTeleportBuilding+8; each
// owner ctor runs this record ctor and each owner Parse calls ParseObjectDefinition first, then
// reads its own extension columns starting at record+0x1C0. Name ours (no RTTI). Obj in
// SObjectDefinition.cpp (ctor 0x9718C0, dtor 0x9725E0, ParseObjectDefinition 0x972910). The server
// twin is ServerCommon/RefDataObj.h RefObjCommon (same _RefObjCommon columns).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString, LVector

class CStringProcessW;
struct STRING_SEPARATORS_W;

// Plain data record, size 0x1C0. 8-aligned so the two QWORD price fields keep their offsets and the
// owner embeds (+8 / +0x10) stay valid.
struct SObjectDefinition
{
    // 0x9718C0 (thiscall, EH frame): every scalar zeroed, the ten strings default-constructed.
    SObjectDefinition();
    // 0x9725E0 (thiscall): deletes the raw operator-new LString* elements of m_vecAssocFileObj,
    // then the real string/vector members tear themselves down.
    ~SObjectDefinition();

    // 0x972910 (thiscall, retn 8): reads the _RefObjCommon columns of one row. pLine: the row with
    // its read position; pSeparators: the loader's wide separator set. Return value is register
    // garbage in the original -- void here.
    void ParseObjectDefinition(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    // Packed type word accessors (see the bit layout on wTypeBits below).
    bool CashItem() const { return (wTypeBits & 1) != 0; }
    bool Bionic()   const { return (wTypeBits & 2) != 0; }
    BYTE GetTID1()  const { return (BYTE)((wTypeBits >> 2) & 7); }
    BYTE GetTID2()  const { return (BYTE)((wTypeBits >> 5) & 3); }
    BYTE GetTID3()  const { return (BYTE)((wTypeBits >> 7) & 0xF); }
    BYTE GetTID4()  const { return (BYTE)((wTypeBits >> 11) & 0x1F); }
    // 0x4E8DD0 (__thiscall on the type word, inlined by most callers): equipment (not bionic,
    // TypeID1 3, TypeID2 1).
    bool IsEquipment() const { return !Bionic() && GetTID1() == 3 && GetTID2() == 1; }
    // 0x56FA80 (__thiscall on the type word): a weapon (equipment with TypeID3 6).
    bool IsWeapon() const { return IsEquipment() && GetTID3() == 6; }
    // 0x666D40 (__thiscall on the type word): not bionic, TypeID1 3, TypeID2 3, TypeID3 8.
    bool IsTypeId_3_3_8() const { return !Bionic() && GetTID1() == 3 && GetTID2() == 3 && GetTID3() == 8; }
    // 0x5DD660 (__thiscall on the type word): not bionic, TypeID1 3, a cash item.
    bool IsCashTypeId1_3() const { return !Bionic() && GetTID1() == 3 && CashItem(); }
    // 0x666DA0
    bool IsTypeId_3_3_3_2() const
    {
        return !Bionic() && GetTID1() == 3 && GetTID2() == 3 && GetTID3() == 3 && GetTID4() == 2;
    }
    // 0x5DD780 (__thiscall on the type word): not bionic, TypeID 3 / 3 / 13 / 15.
    bool IsTypeId_3_3_13_15() const
    {
        return !Bionic() && GetTID1() == 3 && GetTID2() == 3 && GetTID3() == 13 && GetTID4() == 15;
    }

    // --- layout, rec +0x000 .. +0x1BF (see SObjectDefinition.h header note) ---
    WORD        wTypeBits;          // +000 packed: b0 CashItem, b1 Bionic, b2-4 TID1, b5-6 TID2,
                                    //      b7-10 TID3, b11-15 TID4
    WORD        wPad002;            // +002 never written
    DWORD       dwID;               // +004 ID (first token)
    LWString    strCodeName;        // +008 CodeName128
    LWString    strObjName;         // +024 ObjName128: read AND dropped, stays empty (quirk 4)
    LWString    strOrgObjCodeName;  // +040 OrgObjCodeName128
    DWORD       dwOrgObjID;         // +05C parse writes 0; resolved later by the loader 0x93EC90
    LWString    strNameStrID;       // +060 NameStrID128
    LWString    strDescStrID;       // +07C DescStrID128
    DWORD       dwDecayTime;        // +098 DecayTime
    BYTE        byCountry;          // +09C Country (truncated to byte)
    BYTE        byCountryCopy;      // +09D same read as +09C; CCharacterData::Parse may set it to 1
    WORD        wPad09E;            // +09E
    DWORD       dwRarity;           // +0A0 Rarity
    BYTE        byCanTrade;         // +0A4 CanTrade
    BYTE        byCanSell;          // +0A5 CanSell
    BYTE        byCanBuy;           // +0A6 CanBuy
    BYTE        byCanBorrow;        // +0A7 CanBorrow
    BYTE        byCanDrop;          // +0A8 CanDrop
    BYTE        byCanPick;          // +0A9 CanPick
    BYTE        byCanRepair;        // +0AA CanRepair
    BYTE        byCanRevive;        // +0AB CanRevive
    BYTE        byCanUse;           // +0AC CanUse
    BYTE        byCanThrow;         // +0AD CanThrow
    WORD        wPad0AE;            // +0AE
    unsigned __int64 qwPrice;       // +0B0 Price: ReadInt64, only the low dword kept (quirk 2)
    unsigned __int64 qwSellPrice;   // +0B8 SellPrice: ReadInt64, low dword kept
    DWORD       dwCostRepair;       // +0C0 CostRepair
    DWORD       dwCostRevive;       // +0C4 CostRevive
    DWORD       dwCostBorrow;       // +0C8 CostBorrow
    DWORD       dwKeepingFee;       // +0CC KeepingFee
    DWORD       adwReqLevelType[4]; // +0D0 ReqLevelType1..4
    DWORD       adwReqLevel[4];     // +0E0 ReqLevel1..4
    DWORD       dwMaxContain;       // +0F0 MaxContain
    DWORD       dwRegionID;         // +0F4 RegionID
    DWORD       dwDir;              // +0F8 Dir
    DWORD       dwOffsetX;          // +0FC OffsetX
    DWORD       dwOffsetY;          // +100 OffsetY
    DWORD       dwOffsetZ;          // +104 OffsetZ
    DWORD       dwSpeed1;           // +108 Speed1
    DWORD       dwSpeed2;           // +10C Speed2
    DWORD       dwScale;            // +110 Scale
    DWORD       dwBCHeight;         // +114 BCHeight
    DWORD       dwBCRadius;         // +118 BCRadius
    DWORD       dwEventID;          // +11C EventID
    DWORD       dwLinkID;           // +120 resolved link object id (parse step 6)
    LString     strModelFile;       // +124 first path of AssocFileObj128 (the main model file)
    LString     strAssocFileDrop;   // +140 AssocFileDrop128, lowercased, folder "res\"
    LString     strAssocFileIcon;   // +15C AssocFileIcon128, lowercased, folder "icon\"
    LString     strAssocFile1;      // +178 AssocFile1_128, NOT lowercased, folder 0 (link key)
    LString     strAssocFile2;      // +194 AssocFile2_128, NOT lowercased, folder 0
    LVector<LString*>::Type m_vecAssocFileObj;  // +1B0 AssocFileObj128 comma list; each a new LString
};

C_ASSERT(sizeof(SObjectDefinition) == (sizeof(void*) == 8 ? 504 : 0x1C0));
C_ASSERT(FIELD_OFFSET(SObjectDefinition, dwID) == 0x004);
C_ASSERT(FIELD_OFFSET(SObjectDefinition, qwPrice) == (sizeof(void*) == 8 ? 200 : 0x0B0));
C_ASSERT(FIELD_OFFSET(SObjectDefinition, dwLinkID) == (sizeof(void*) == 8 ? 312 : 0x120));
C_ASSERT(FIELD_OFFSET(SObjectDefinition, strModelFile) == (sizeof(void*) == 8 ? 320 : 0x124));
C_ASSERT(FIELD_OFFSET(SObjectDefinition, m_vecAssocFileObj) == (sizeof(void*) == 8 ? 480 : 0x1B0));

// 0x4FCDB0 (index GetNextToken, defined in SObjectDefinition.cpp): split src on any of pszDelims
// starting at *pPos, skipping empty tokens; *pOut = the next token. false at the end.
bool SplitToken(LWString src, LWString* pOut, const wchar_t* pszDelims, size_t* pPos);
