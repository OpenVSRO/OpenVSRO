#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString

// SMallNotifyRecord: the item mall event notice of event\mall_notify.txt (keys Mall_Type,
// Mall_ButtonPosition, Mall_MainTabIndex, Mall_SubTabIndex, Mall_FrontImg, Mall_ButtonImg,
// Mall_ButtonString, Mall_ManItemString, Mall_WomanItemString, Mall_SellingTime). No RTTI; name ours.
// Read by CIFItemMall::LoadMallNotify (0x7BE6A0) and CIFNewItemMall's configuration reader (0x7D76E0),
// copied into the event popup (CIFMallEventPopup +0x428, ApplyEventRecord 0x7D1290). sizeof 0xC4.
// Constructor 0x7BE590 (scalars zeroed, the strings empty), destructor 0x7BDCA0 (the strings).
struct SMallNotifyRecord
{
    // 0x7BE590
    SMallNotifyRecord()
        : byType(0)
        , nButtonX(0)
        , nButtonY(0)
        , nButtonWidth(0)
        , nButtonHeight(0)
        , nMainTabIndex(0)
        , nSubTabIndex(0)
    {
    }

    BYTE     byType;             // +0x00 Mall_Type
    BYTE     abyPad01[3];        // +0x01
    int      nButtonX;           // +0x04 Mall_ButtonPosition "x, y, width, height"
    int      nButtonY;           // +0x08
    int      nButtonWidth;       // +0x0C
    int      nButtonHeight;      // +0x10
    int      nMainTabIndex;      // +0x14 Mall_MainTabIndex
    int      nSubTabIndex;       // +0x18 Mall_SubTabIndex
    LString  strFrontImage;      // +0x1C Mall_FrontImg
    LString  strButtonImage;     // +0x38 Mall_ButtonImg
    LWString wstrButtonText;     // +0x54 Mall_ButtonString
    LWString wstrManItemText;    // +0x70 Mall_ManItemString
    LWString wstrWomanItemText;  // +0x8C Mall_WomanItemString
    LWString wstrSellingTime;    // +0xA8 Mall_SellingTime
};

C_ASSERT(offsetof(SMallNotifyRecord, nButtonX)          == 0x04);
C_ASSERT(offsetof(SMallNotifyRecord, nMainTabIndex)     == 0x14);
C_ASSERT(offsetof(SMallNotifyRecord, nSubTabIndex)      == 0x18);
C_ASSERT(offsetof(SMallNotifyRecord, strFrontImage) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SMallNotifyRecord, strButtonImage) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(offsetof(SMallNotifyRecord, wstrButtonText) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(SMallNotifyRecord, wstrManItemText) == (sizeof(void*) == 8 ? 128 : 0x70));
C_ASSERT(offsetof(SMallNotifyRecord, wstrWomanItemText) == (sizeof(void*) == 8 ? 160 : 0x8C));
C_ASSERT(offsetof(SMallNotifyRecord, wstrSellingTime) == (sizeof(void*) == 8 ? 192 : 0xA8));
C_ASSERT(sizeof(SMallNotifyRecord) == (sizeof(void*) == 8 ? 224 : 0xC4));
