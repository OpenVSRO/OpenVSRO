#pragma once

// CRefRewardPolicyToBuyScrapItem.h: CRefRewardPolicyToBuyScrapItem, one row of the shop
// buy-scrap reward-policy ref table. No RTTI; struct/member names ours. Created and read by the
// data loader 0x952890 (new 0x9C), filed under the item id Parse returns (CGlobalDataManager map
// +0x3BC). One class per file. Own vftable (0xDE11F8, 1 slot = scalar deleting dtor).

#include <windows.h>                // BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefRewardPolicyToBuyScrapItem (0x98): record part, placed at the owner+4.
struct SRefRewardPolicyToBuyScrapItem
{
    BYTE     byType;                // +00
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    BYTE     abyCond[5];            // +88
    BYTE     _pad8D[3];             // +8D  alignment
    int      nItemID;              // +90  resolved item id (the key, Parse's return)
    int      nID;                  // +94
};

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefRewardPolicyToBuyScrapItem (vftable 0xDE11F8, 1 slot), size 0x9C.
class CRefRewardPolicyToBuyScrapItem
{
public:
    // 0x981EE0
    CRefRewardPolicyToBuyScrapItem();
    // 0x981EC0 (scalar deleting dtor 0x981F10)
    virtual ~CRefRewardPolicyToBuyScrapItem();                                  // 0

    // 0x981F30
    SRefRewardPolicyToBuyScrapItem* GetData();
    // 0x981CE0: id, five condition bytes, an item code name (resolved to an item id), type/value
    // and four param/desc pairs. Returns the resolved item id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefRewardPolicyToBuyScrapItem m_Data;      // +04
};
