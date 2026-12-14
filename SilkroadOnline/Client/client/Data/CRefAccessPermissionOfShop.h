#pragma once

// CRefAccessPermissionOfShop.h: CRefAccessPermissionOfShop, one row of the shop access-permission
// ref table. No RTTI; struct/member names ours. Created and read by the data loader 0x952890
// (new 0x94), which files it under the shop id Parse returns (CGlobalDataManager map +0x398). One
// class per file. No common base: own vftable (0xDE11C0, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefAccessPermissionOfShop (0x90): the record part, placed at CRefAccessPermissionOfShop+4.
struct SRefAccessPermissionOfShop
{
    BYTE     byType;                // +00
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    int      nID;                   // +88
    int      nShopID;               // +8C  resolved shop id (the key, Parse's return)
};

C_ASSERT(sizeof(SRefAccessPermissionOfShop) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(SRefAccessPermissionOfShop, nValue) == 4);
C_ASSERT(FIELD_OFFSET(SRefAccessPermissionOfShop, anParam) == 8);
C_ASSERT(FIELD_OFFSET(SRefAccessPermissionOfShop, astrParamDesc) == 24);
C_ASSERT(FIELD_OFFSET(SRefAccessPermissionOfShop, nID) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(SRefAccessPermissionOfShop, nShopID) == (sizeof(void*) == 8 ? 156 : 0x8C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefAccessPermissionOfShop (vftable 0xDE11C0, 1 slot), size 0x94.
class CRefAccessPermissionOfShop
{
public:
    // 0x97FFE0
    CRefAccessPermissionOfShop();
    // 0x97FFC0 (scalar deleting dtor 0x980010)
    virtual ~CRefAccessPermissionOfShop();                                      // 0

    // 0x97FE30: reads the id, the shop code name (resolved to a shop id), the type/value and the
    // four param/desc pairs. Returns the resolved shop id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefAccessPermissionOfShop m_Data;      // +04
};

C_ASSERT(FIELD_OFFSET(CRefAccessPermissionOfShop, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefAccessPermissionOfShop) == (sizeof(void*) == 8 ? 168 : 0x94));
