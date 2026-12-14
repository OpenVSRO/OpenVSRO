#pragma once

// CItemData.h: a static game-data row of the item table (itemdata_*.txt), sibling of
// CCharacterData / CTeleportBuilding. NOT a runtime inventory item. Parsed by Parse 0x975A10 (only
// caller CGlobalDataManager::CreateAndRegisterItemRecord 0x93EDD0), registered in g_GlobalDataManager,
// looked up by id (GetItemData 0x93F5F0). RTTI .?AVCItemData@@, vftable 0xDE0FFC (1 slot). Obj in
// CItemData.cpp (ctor 0x974A00, dtor body 0x976640, deleting dtor 0x9766C0, Parse 0x975A10,
// CollectReferences 0x974FA0).

#include <windows.h>

#include "BSLib/PoolStl.h"                   // LString, LWString, LVector
#include "client/Data/SObjectDefinition.h"
#include "client/Data/SItemExtraData.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SItemReferenceEntry (0x20; no RTTI, name ours): one object an item refers to, the element of the
// reference list CItemData::CollectReferences builds (push 0x974A60) and CGlobalDataManager files by
// item id (+0x638), then attaches to SItemRecord::pSpecialItemRefs. The guide's item collector
// (CEventGuideManagerCore 0x979360) picks the entry for the character level.
struct SItemReferenceEntry
{
    BYTE    byReqLevel;             // +00 the character level the entry starts at (0: any)
    BYTE    abyPad01[3];            // +01
    DWORD   dwRefObjId;             // +04 the referenced object (a COS character record, ...)
    DWORD   adwRefObjIds[5];        // +08 the five-id form of CollectReferences
    DWORD   dwLinkedId;             // +1C
};
C_ASSERT(FIELD_OFFSET(SItemReferenceEntry, dwRefObjId) == 0x04);
C_ASSERT(FIELD_OFFSET(SItemReferenceEntry, dwLinkedId) == 0x1C);
C_ASSERT(sizeof(SItemReferenceEntry) == 0x20);

// The record embedded in CItemData: the shared SObjectDefinition base plus the item extension
// (rec +0x1C0..+0x557). Field names past the base are ours (offset comments kept until the data
// tables name them). Float columns stored into DWORD fields are marked int(F) -- read as float,
// truncated to int (quirk 1).
struct SItemRecord : public SObjectDefinition
{
    // 0x974870 (folded): base ctor 0x9718C0, then construct the 20 LWString param slots.
    SItemRecord();
    // 0x973A90 (folded): destroy the 20 param slots, then base dtor 0x9725E0.
    ~SItemRecord();

    // 0x973640 (thiscall): the item has a model -- its own model file, or (when that is empty) the
    // model file of its original object dwOrgObjID.
    BOOL HasModelFile() const;

    DWORD       dwExt1C0;           // +1C0
    DWORD       dwExt1C4;           // +1C4 low byte used in the set key
    DWORD       dwExt1C8;           // +1C8
    DWORD       dwExt1CC;           // +1CC
    BYTE        byExt1D0;           // +1D0 used in the set key
    BYTE        byPad1D1[3];        // +1D1
    DWORD       dwSetId;            // +1D4 set id; 0 = none
    DWORD       dwExt1D8;           // +1D8 int(F)
    DWORD       dwExt1DC;           // +1DC int(F)
    float       fExt1E0;           // +1E0
    float       fExt1E4;           // +1E4
    float       fExt1E8;           // +1E8
    DWORD       dwExt1EC;           // +1EC int(F)
    DWORD       dwExt1F0;           // +1F0 int(F)
    float       fExt1F4;           // +1F4
    float       fExt1F8;           // +1F8
    float       fExt1FC;           // +1FC
    float       fExt200;           // +200
    DWORD       dwExt204;           // +204 int(F)
    DWORD       dwExt208;           // +208 int(F)
    float       afExt20C[6];        // +20C .. +220
    float       afExt224[4];        // +224 .. +230  (ReadFloat / 1000)
    DWORD       adwExt234[9];        // +234 .. +254  ReadInt
    DWORD       adwExt258[4];        // +258 .. +264  int(F)
    float       fExt268;           // +268
    DWORD       adwExt26C[4];        // +26C .. +278  int(F)
    float       fExt27C;           // +27C
    float       afExt280[8];        // +280 .. +29C  (ReadFloat / 1000)
    DWORD       dwExt2A0;           // +2A0 int(F)
    DWORD       dwExt2A4;           // +2A4 int(F)
    float       fExt2A8;           // +2A8
    DWORD       dwExt2AC;           // +2AC int(F)
    DWORD       dwExt2B0;           // +2B0 int(F)
    DWORD       adwParamType[20];   // +2B4 one per param slot; 1 on slots 1..4 = expression list
    LWString    astrParam[20];      // +304 param strings (wide SSO, 0x1C each)
    BYTE        byExt534;           // +534
    BYTE        byExt535;           // +535
    BYTE        byPad536[2];        // +536
    DWORD       dwExt538;           // +538
    BYTE        byCoolTime;         // +53C derived: COOLTIME:<hex> value, 0 otherwise
    BYTE        byPad53D[3];        // +53D
    DWORD       dwCoolTimeParamId;  // +540 derived: adwParamType of the COOLTIME slot, 0 otherwise
    DWORD       dwItemCategoryMask; // +544 derived item category mask (RefShopLookups dwAvatarVisualSlot)
    LVector<SItemReferenceEntry>::Type* pSpecialItemRefs; // +548 the references of a special item (CGlobalDataManager::
                                    //      AttachSpecialItemReferences; the vector is owned by +0x638)
    DWORD       dwPad54C;           // +54C never written
    DWORD       dwShopNpcID;        // +550 the special NPC that sells the item (ctor sets 0;
                                    //      CGlobalDataManager::AssignShopNpcIdsToItems)
    DWORD       dwPad554;           // +554 never written
};

C_ASSERT(FIELD_OFFSET(SItemRecord, dwExt1C0) == (sizeof(void*) == 8 ? 504 : 0x1C0));
C_ASSERT(FIELD_OFFSET(SItemRecord, dwSetId) == (sizeof(void*) == 8 ? 524 : 0x1D4));
C_ASSERT(FIELD_OFFSET(SItemRecord, adwParamType) == (sizeof(void*) == 8 ? 748 : 0x2B4));
C_ASSERT(FIELD_OFFSET(SItemRecord, astrParam) == (sizeof(void*) == 8 ? 832 : 0x304));
C_ASSERT(FIELD_OFFSET(SItemRecord, dwItemCategoryMask) == (sizeof(void*) == 8 ? 1488 : 0x544));
C_ASSERT(sizeof(SItemRecord) == (sizeof(void*) == 8 ? 1520 : 0x558));

class CItemData
{
public:
    // 0x974A00
    CItemData();
    // 0x976640 (scalar deleting dtor 0x9766C0)
    virtual ~CItemData();                                                      // 0

    // 0x973420 (inline)
    SItemRecord* GetRecord() { return &m_record; }
    // 0x973430 (inline)
    SItemExtraData* GetExtra() { return m_pExtra; }

    // 0x975A10: reads the shared columns, the item extension and the 20 param slots; registers the
    // item in the global set / special-item / visual-change tables. Returns the item id.
    DWORD Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    // 0x974FA0: collect the ref-object ids this item points at (by type). Caller
    // BuildSpecialItemIndex 0x93A830; all indexed reference kinds are collected here.
    int CollectReferences(LVector<SItemReferenceEntry>::Type* pOutRefs);

public:
    // +04: compiler padding after the vptr (the record holds __int64 members, so the class is
    // 8-aligned and MSVC pads the vfptr to 8); never written.
    SItemExtraData*     m_pExtra;      // +08 expression-object trees (NULL unless the item has them)
    DWORD               m_dwPadC;       // +0C never written
    SItemRecord         m_record;       // +10
};

C_ASSERT(FIELD_OFFSET(CItemData, m_pExtra) == 0x08);
C_ASSERT(FIELD_OFFSET(CItemData, m_record) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CItemData) == (sizeof(void*) == 8 ? 1544 : 0x568));
