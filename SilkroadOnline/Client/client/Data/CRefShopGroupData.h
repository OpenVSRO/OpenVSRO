#pragma once

// CRefShopGroupData.h: CRefShopGroupData, one row of refshopgroup.txt (a shop group: its NPC and
// the shops of refmappingshopgroup.txt). No RTTI, no vtable: class and member names ours. Created by
// CGlobalDataManager::LoadData 0x952890 (data type 52, new 0x3C) and filed under its group id
// (CGlobalDataManager +0x380) and its code name (+0x38C); deleted by ReleaseAllData (destructor
// 0x984280). The record is the object itself (GetData 0x983CA0 returns this). One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LWString, LVector<T>::Type

class CRefShopdata;                 // Data/CRefShopdata.h (owned by the manager map)
class CStringProcessW;
struct STRING_SEPARATORS_W;

class CRefShopGroupData
{
public:
    // 0x984830: service, group id and the mall flag 0; the string and the shop list empty.
    CRefShopGroupData();
    // 0x984280 (index ReleaseMembers): the shops are not deleted (the manager owns them).
    ~CRefShopGroupData();

    // 0x983CA0 (inline)
    CRefShopGroupData* GetData() { return this; }
    // 0x983CB0 (inline)
    LVector<CRefShopdata*>::Type* GetShops() { return &vecShops; }

    // 0x9842E0: service, group id, code name and the NPC code name ("xxx": none; an unknown NPC is
    // dereferenced), then four (int, text) column pairs dropped. A group without an NPC named
    // GROUP_MALL is the item mall's. Returns the group id.
    WORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x984990: a shop of refmappingshopgroup.txt (data type 53).
    void AddShop(CRefShopdata* pShop);

public:
    int                             nService;       // +00
    WORD                            wGroupID;       // +04 (ParseRecord's return)
    WORD                            wPad06;         // +06
    LWString                        strCodeName;    // +08
    DWORD                           dwNpcID;        // +24 the NPC of the group; 0 = none
                                                    //     (CGlobalDataManager::FindShopGroupByNpcId)
    BYTE                            bItemMall;      // +28 1: no NPC and named GROUP_MALL
    BYTE                            abyPad29[3];    // +29
    LVector<CRefShopdata*>::Type    vecShops;       // +2C
};

C_ASSERT(FIELD_OFFSET(CRefShopGroupData, wGroupID)    == 0x04);
C_ASSERT(FIELD_OFFSET(CRefShopGroupData, strCodeName) == 0x08);
C_ASSERT(FIELD_OFFSET(CRefShopGroupData, dwNpcID) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(CRefShopGroupData, bItemMall) == (sizeof(void*) == 8 ? 44 : 0x28));
C_ASSERT(FIELD_OFFSET(CRefShopGroupData, vecShops) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(sizeof(CRefShopGroupData) == (sizeof(void*) == 8 ? 72 : 0x3C));
