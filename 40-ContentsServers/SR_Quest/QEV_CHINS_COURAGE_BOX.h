#pragma once

#include "QEVChinsBox.h"

// QEV_CHINS_COURAGE_BOX.h: the event QEV_CHINS_COURAGE_BOX (ID 10141, vftable 0xB3E624), the
// courage treasure box NPC_TQ_TREASUREBOX1 of the tomb of Qin-Shi, opened with
// ITEM_ETC_TREASUREBOX_KEY_COURAGE (dropped by the tomb's monsters, 0.5 %).
//
// C134: slots 21 (vf21 0x913680) / 25 (vf25 0x9139A0) are the template CQEVChinsBoxT
// (QEVChinsBox.h; sub_9137A0 its GiveEquipment); 30 / 36 / 38 the folded CQEVChinsBox ones.
class CQEV_CHINS_COURAGE_BOX : public CQEVChinsBoxT<CQEV_CHINS_COURAGE_BOX>
{
public:
    explicit CQEV_CHINS_COURAGE_BOX(const char* pszCodeName)
        : CQEVChinsBoxT<CQEV_CHINS_COURAGE_BOX>(pszCodeName)
    {
    }

    // The set-up and the rewards of the box (QEV_CHINS_COURAGE_BOX.cpp).
    static const sChinsBoxConfig s_Config;
    static const sChinsBoxReward s_Reward;
};

// The global object (0xD65170; dynamic initializer sub_913610, exit function sub_9135C0 runs
// CNormalEvent::dtor).
extern CQEV_CHINS_COURAGE_BOX g_QEV_CHINS_COURAGE_BOX;
