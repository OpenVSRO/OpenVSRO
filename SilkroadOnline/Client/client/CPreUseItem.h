#pragma once

#include <windows.h>   // MSG
#include "CGObj.h"

// CPreUseItem (no RTTI; the index names it after the item targeting it drives): the targeting of an
// inventory item that is used on a ground position (the targeting modes 1 / 4 of CGInterface; the
// selection marker shows the spot, the item's range decides). CGInterface owns one (+0x7F4,
// MemCacheAlloc(0x20) + the constructor; deleted through slot 2). Base CGObj @0, no own members
// (sizeof 0x20). vftable 0xD9A29C: CGObj's slots, slot 2 the scalar deleting destructor 0x629F80
// (MemCacheFree).
class CPreUseItem : public CGObj
{
public:
    // 0x629ED0
    CPreUseItem();
    // 0x629EF0 (slot 2: scalar deleting 0x629F80)
    virtual ~CPreUseItem();

    // 0x629F00 (`retn 4`): start the targeting of the inventory item of slot nSlot: its delay gauge
    // (kind 3) and the targeting mode 11.
    BYTE BeginItemTargeting(int nSlot);
    // 0x629FA0 (`retn 4`): the cursor of pMsg moved: in the modes 1 / 4 the selection marker follows
    // the ground point (texture 1 in range, 3 out of range; hidden without a hit); mode 10 draws the
    // marker.
    BYTE UpdateItemTargeting(const MSG* pMsg);
    // 0x62A1C0 (`retn 8`): the click of pMsg in mode 1: out of range / no ground point an error
    // (0xB04C to the own handlers); else the item of slot nSlot is used (its confirmation box 37 first,
    // when one is open).
    BYTE ConfirmItemTarget(const MSG* pMsg, int nSlot);
    // 0x62A5A0 (`retn 8`): the click of pMsg in mode 4: as ConfirmItemTarget, with the confirmation
    // box 38 (without it the targeting ends).
    BYTE ConfirmAlternateItemTarget(const MSG* pMsg, int nSlot);
    // 0x62A900 (`retn 4`): a click while targeting: mode 1 / 4 confirm the item of the targeting
    // context, 11 / 100 swallow the click.
    BYTE DispatchItemTargetAction(const MSG* pMsg);
};

C_ASSERT(sizeof(CPreUseItem) == (sizeof(void*) == 8 ? 56 : 0x20));
