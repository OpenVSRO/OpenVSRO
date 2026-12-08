#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "Client/Interface/CNIFWnd.h"

// SEquipCooldownWndView: the interface window 187 (CNInterfaceResource::GetInterface(187), inlined
// getter 0x799A10; unported) as far as CICUser::Render touches it when the equipment cooldown of a
// character runs out: the sub-window at +0x348 (inlined getter 0x5A4E50) gets its +0x370 dword cleared
// (inlined setter 0x5A5430). It is a CNIFWnd-derived window (its first own field is the gauge), so the
// view derives from the real CNIFWnd. Typed view; no sizeof claim. Never constructed.
struct SEquipCooldownWndView : public CNIFWnd
{
    struct SGauge
    {
        BYTE  reserved_000[0x370];   // +0x000 .. +0x36F
        DWORD dwValue;               // +0x370 set to 0 when the cooldown ends
    };

    SGauge* pGauge;                  // +0x348
};
C_ASSERT(offsetof(SEquipCooldownWndView::SGauge, dwValue) == 0x370);
C_ASSERT(offsetof(SEquipCooldownWndView, pGauge)          == 0x348);
