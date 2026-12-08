#include "QNO_CH_POTION_5.h"

#include "QuestTemplates.h"

#include "QPotion5.inl"

// QNO_CH_POTION_5.cpp: the quest objects of this .obj.

// sub_8908C0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_POTION_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_POTION_5, g_QNO_CH_POTION_5, "QNO_CH_POTION_5")

// The texts of the quest (sQPotion5Text).
const sQPotion5Text CQNO_CH_POTION_5::s_Text =
{
    "NPC_CH_POTION",
    { "SN_CON_QNO_CH_POTION_5_01", "SN_CON_QNO_CH_POTION_5_02", "SN_CON_QNO_CH_POTION_5_03" },
    { "MOB_WC_HYEONGCHEON", "MOB_OA_ONG", "MOB_OA_REDSCORPION_CLON" },
    { "ITEM_QNO_CH_POTION_5_01", "ITEM_QNO_CH_POTION_5_02", "ITEM_QNO_CH_POTION_5_03" },
    { "ITEM_QNO_CH_POTION_5_04", "ITEM_QNO_CH_POTION_5_05", "ITEM_QNO_CH_POTION_5_06" },
    "SN_NPC_CH_POTION_QS",
    "SN_TALK_QNO_CH_POTION_5_04",   // accept
    "SN_TALK_QNO_CH_POTION_5_11",   // complete
    "SN_TALK_QNO_CH_POTION_5_01",   // first offer
    "SN_TALK_QNO_CH_POTION_5_02",   // its answer (page 10)
    "SN_TALK_QNO_CH_POTION_5_03",   // intro (page 10 -> 1)
    "SN_TALK_QNO_CH_POTION_5_05",   // no accept
    "SN_TALK_QNO_CH_POTION_5_06",   // no reward
    "SN_TALK_QNO_CH_POTION_5_07",   // cannot pay
    "SN_TALK_QNO_CH_POTION_5_08",   // reward window (running)
    "SN_TALK_QNO_CH_POTION_5_07",   // reward window (status 2)
    "SN_TALK_QNO_CH_POTION_5_10",   // same day
    "SN_TALK_QNO_CH_POTION_5_09",   // daily items given
    "SN_TALK_QNO_CH_POTION_5_07",   // daily items do not fit
    TRUE
};

