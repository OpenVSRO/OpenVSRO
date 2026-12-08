#include "QEV_CHINS_COURAGE_BOX.h"

#include "QEVChinsBox.inl"

// QEV_CHINS_COURAGE_BOX.cpp: the event object of QEV_CHINS_COURAGE_BOX and the constants of its
// template slots (0x9135C0 .. 0x913C00).

// vf21 (0x913680): the ratios as the binary's floats.
const sChinsBoxConfig CQEV_CHINS_COURAGE_BOX::s_Config =
{
    10141,
    "SN_QET_TQ_TREASUREBOX1",
    "NPC_TQ_TREASUREBOX1",
    "ITEM_ETC_TREASUREBOX_KEY_COURAGE",
    0.5f,
    "SN_NPC_TQ_TREASUREBOX1_QS",
    { 9.2818f, 30.0f, 30.0f, 20.0f, 10.0f, 0.5666f, 0.0944f, 0.0566f, 0.0006f },
};

// vf25 (0x9139A0): the switch cases 0 .. 8; the equipment of sub_9137A0 (flag, eighth
// argument, kind as pushed).
const sChinsBoxReward CQEV_CHINS_COURAGE_BOX::s_Reward =
{
    10.0f,
    38000,
    50,
    "ITEM_ETC_ALL_POTION_05",
    "ITEM_ETC_ARCHEMY_REINFORCE_RECIPE_SHIELD_B",
    { { 0, 4, 0 }, { 1, 1, 0 }, { 0, 0, 1 }, { 1, 0, 1 } },
};

template class CQEVChinsBoxT<CQEV_CHINS_COURAGE_BOX>;

// sub_913610 (the dynamic initializer): CNormalEvent::ctor with the code name, then the vftable
// of the class.
CQEV_CHINS_COURAGE_BOX g_QEV_CHINS_COURAGE_BOX("QEV_CHINS_COURAGE_BOX");
