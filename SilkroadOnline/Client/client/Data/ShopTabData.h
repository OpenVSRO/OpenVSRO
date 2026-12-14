#pragma once

// ShopTabData.h: CShopTabData, one row of shoptabdata.txt ("1 579 STORE_CH_SMITH_TAB1 8
// SN_TAB_WEAPON"). Obj ShopData.cpp (0x95E950..0x95F230; one class per file here). Created and
// read by the data loader 0x952890 (GlobalDataManager.cpp); CShopData links its tabs through
// GetData.

#include <windows.h>

// ShopTabRecord.h: SShopTabRecord, the data part of CShopTabData (ShopTabData.h). No RTTI;
// name and member names ours (columns of shoptabdata.txt). Implicit constructor 0x95F030 (no
// caller), destructor inline in ~CShopTabData.


#include "BSLib/PoolStl.h"          // LWString

// SShopTabRecord (0x40)
struct SShopTabRecord
{
    int         nID;            // +00
    LWString    strCodeName;    // +04 STORE_CH_SMITH_TAB1
    int         nGroupID;       // +20 8 / 9 ...: a group number of the tab
    LWString    strNameStrID;   // +24 SN_TAB_WEAPON (text table key)
};

C_ASSERT(sizeof(SShopTabRecord) == (sizeof(void*) == 8 ? 80 : 0x40));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CShopTabData (vftable 0xDDFA78, 1 slot), size 0x44.
class CShopTabData
{
public:
    // 0x95F1E0
    CShopTabData();
    // 0x95F0B0 (scalar deleting dtor 0x95F210)
    virtual ~CShopTabData();                                                  // 0

    // 0x95F020
    SShopTabRecord* GetData();
    // 0x95F0C0: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SShopTabRecord m_Data;     // +04
};

C_ASSERT(sizeof(CShopTabData) == (sizeof(void*) == 8 ? 88 : 0x44));
