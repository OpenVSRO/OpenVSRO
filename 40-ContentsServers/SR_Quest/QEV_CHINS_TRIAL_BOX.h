#pragma once

#include "QEVChinsBox.h"

// QEV_CHINS_TRIAL_BOX.h: the event QEV_CHINS_TRIAL_BOX (ID 10142, vftable 0xB3E6E4), the trial
// treasure box NPC_TQ_TREASUREBOX2 of the tomb of Qin-Shi, opened with
// ITEM_ETC_TREASUREBOX_KEY_TRIAL (dropped by the tomb's monsters, 0.25 %).
//
// C134: slots 21 (vf21 0x913CC0) / 25 (vf25 0x9141E0) are the template CQEVChinsBoxT
// (QEVChinsBox.h; sub_913EF0 its GiveEquipment); 30 / 36 / 38 the folded CQEVChinsBox ones.
// CQEVChinsBox::HurtPlayer (sub_9140F0) and SpawnGuards (sub_913DE0) are in this .obj.
class CQEV_CHINS_TRIAL_BOX : public CQEVChinsBoxT<CQEV_CHINS_TRIAL_BOX>
{
public:
    explicit CQEV_CHINS_TRIAL_BOX(const char* pszCodeName)
        : CQEVChinsBoxT<CQEV_CHINS_TRIAL_BOX>(pszCodeName)
    {
    }

    // The set-up and the rewards of the box (QEV_CHINS_TRIAL_BOX.cpp).
    static const sChinsBoxConfig s_Config;
    static const sChinsBoxReward s_Reward;
};

// The global object (0xD65A58; dynamic initializer sub_913C50, template Q010).
extern CQEV_CHINS_TRIAL_BOX g_QEV_CHINS_TRIAL_BOX;
