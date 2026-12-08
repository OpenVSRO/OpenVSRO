#pragma once

#include "QEVChinsBox.h"

// QEV_CHINS_HERO_BOX.h: the event QEV_CHINS_HERO_BOX (vftable 0xB3E864), a CNormalEvent: the
// hero treasure box NPC_TQ_TREASUREBOX4 of the tomb of Qin-Shi, opened with
// ITEM_ETC_TREASUREBOX_KEY_HERO. The global object (0xD66C28, dynamic initializer 0x914E20) comes
// with chunk 91, the other slots with chunk 105.
//
// C134: the base is CQEVChinsBox (QEVChinsBox.h: the folded slots 30 / 36 / 38, whose bodies are
// in QEV_CHINS_HERO_BOX.cpp by address).
// C140 porter: slot 25 (vf25 0x9151C0) is CQEVChinsBoxT's (diffed: the constants; sub_914FC0
// its GiveEquipment, its reward 1 CQEV_CHINS_CHALLENGE_BOX's one guard sub_9146E0): the box is
// a CQEVChinsBoxT<CQEV_CHINS_HERO_BOX> now. SetupConfig stays its own (the binary's store
// order; s_Config holds the same values for the template).

class CQEV_CHINS_HERO_BOX : public CQEVChinsBoxT<CQEV_CHINS_HERO_BOX>
{
public:
    explicit CQEV_CHINS_HERO_BOX(const char* pszCodeName)
        : CQEVChinsBoxT<CQEV_CHINS_HERO_BOX>(pszCodeName)
    {
    }

    // CQEV_CHINS_HERO_BOX::vf21 (0x914E90): event 10144, a global event, the NPC and its talk
    // texts, nine pay items (all ITEM_ETC_HP_SPOTION_01) with their ratios and the key as the
    // drop item (2.5 %). Returns 1.
    virtual int SetupConfig();                                              // 21

    // Reward 1 of the template: CQEV_CHINS_CHALLENGE_BOX::SpawnRewardGuards (sub_9146E0, one
    // guard; QEV_CHINS_HERO_BOX.cpp).
    static int SpawnRewardGuards(IGObj* pPlayer);

    // The set-up and the rewards of the box (QEV_CHINS_HERO_BOX.cpp).
    static const sChinsBoxConfig s_Config;
    static const sChinsBoxReward s_Reward;
};

// The global object (0xD66C28; dynamic initializer sub_914E20, template Q010).
extern CQEV_CHINS_HERO_BOX g_QEV_CHINS_HERO_BOX;

// QEV_CHINS_CHALLENGE_BOX (vftable 0xB3E7A4; ID 10143): the challenge treasure box
// NPC_TQ_TREASUREBOX3 of the tomb of Qin-Shi, opened with ITEM_ETC_TREASUREBOX_KEY_CHALLENGE
// (1/6 %). C136: slots 21 (vf21 0x9145C0) / 25 (vf25 0x914B70) are the template CQEVChinsBoxT
// (diffed: other constants; sub_9147F0 its GiveEquipment); 30 / 36 / 38 the folded
// CQEVChinsBox ones. Its reward 1 is one guard (sub_9146E0).
class CQEV_CHINS_CHALLENGE_BOX : public CQEVChinsBoxT<CQEV_CHINS_CHALLENGE_BOX>
{
public:
    explicit CQEV_CHINS_CHALLENGE_BOX(const char* pszCodeName)
        : CQEVChinsBoxT<CQEV_CHINS_CHALLENGE_BOX>(pszCodeName)
    {
    }

    // sub_9146E0 (__stdcall; from the asm): SpawnGuards with one MOB_TQ_TREASURE_GUARD (hides
    // CQEVChinsBox::SpawnRewardGuards for the template's reward 1).
    static int SpawnRewardGuards(IGObj* pPlayer);

    // The set-up and the rewards of the box (QEV_CHINS_HERO_BOX.cpp).
    static const sChinsBoxConfig s_Config;
    static const sChinsBoxReward s_Reward;
};

// The global object (0xD66340; dynamic initializer sub_914550, template Q010).
extern CQEV_CHINS_CHALLENGE_BOX g_QEV_CHINS_CHALLENGE_BOX;
