#pragma once

// ShopGroupData.h: CShopGroupData, one row of shopgroupdata.txt (Silk mall shop groups: "1 <id>
// MALL_CONSUME_GROUP1 UIIT_STT_SILKMALL_CONSUMPTION"). Obj ShopData.cpp (0x95E950..0x95F230 with
// CShopData, CShopItemData, CShopTabData; one class per file here). Created and read by the data
// loader 0x952890 (GlobalDataManager.cpp), which reads the service column first.

#include <windows.h>

// ShopGroupRecord.h: SShopGroupRecord, the data part of CShopGroupData (ShopGroupData.h). No
// RTTI; name and member names ours (columns of shopgroupdata.txt). Implicit constructor 0x95EC50
// (no caller), destructor inline in ~CShopGroupData.


#include "BSLib/PoolStl.h"          // LWString

// SShopGroupRecord (0x3C)
struct SShopGroupRecord
{
    int         nID;            // +00
    LWString    strCodeName;    // +04 MALL_CONSUME_GROUP1
    LWString    strNameStrID;   // +20 UIIT_STT_SILKMALL_CONSUMPTION (text table key)
};

C_ASSERT(sizeof(SShopGroupRecord) == (sizeof(void*) == 8 ? 72 : 0x3C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CShopGroupData (vftable 0xDDFA68, 1 slot), size 0x40.
class CShopGroupData
{
public:
    // 0x95EDF0
    CShopGroupData();
    // 0x95ECD0 (scalar deleting dtor 0x95EE20)
    virtual ~CShopGroupData();                                                  // 0

    // 0x95EC40
    SShopGroupRecord* GetData();
    // 0x95ECE0: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SShopGroupRecord m_Data;     // +04
};

C_ASSERT(sizeof(CShopGroupData) == (sizeof(void*) == 8 ? 80 : 0x40));
