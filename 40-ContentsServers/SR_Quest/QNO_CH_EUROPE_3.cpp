#include "QNO_CH_EUROPE_3.h"

#include "QuestTemplates.h"

#include "QPotion5.inl"

// QNO_CH_EUROPE_3.cpp: the quest objects of this .obj.

// sub_8916E0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_EUROPE_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_EUROPE_3, g_QNO_CH_EUROPE_3, "QNO_CH_EUROPE_3")

// The texts of the quest (sQPotion5Text).
const sQPotion5Text CQNO_CH_EUROPE_3::s_Text =
{
    "NPC_CH_EUROPE",
    { "SN_CON_QNO_CH_EUROPE_3_01", "SN_CON_QNO_CH_EUROPE_3_02", "SN_CON_QNO_CH_EUROPE_3_03" },
    { "MOB_WC_EARTHKING_CLON", "MOB_OA_DESERTTRUNKZ", "MOB_OA_REDSCORPION" },
    { "ITEM_QNO_CH_EUROPE_3_01", "ITEM_QNO_CH_EUROPE_3_02", "ITEM_QNO_CH_EUROPE_3_03" },
    { "ITEM_QNO_CH_EUROPE_3_04", "ITEM_QNO_CH_EUROPE_3_05", "ITEM_QNO_CH_EUROPE_3_06" },
    "SN_NPC_CH_EUROPE_QS",
    "SN_TALK_QNO_CH_EUROPE_3_02",   // accept
    "SN_TALK_QNO_CH_EUROPE_3_09",   // complete
    "SN_TALK_QNO_CH_EUROPE_3_01",   // first offer (page 1)
    NULL,
    NULL,
    "SN_TALK_QNO_CH_EUROPE_3_03",   // no accept
    "SN_TALK_QNO_CH_EUROPE_3_04",   // no reward
    "SN_TALK_QNO_CH_EUROPE_3_03",   // cannot pay
    "SN_TALK_QNO_CH_EUROPE_3_06",   // reward window (running)
    "SN_TALK_QNO_CH_EUROPE_3_05",   // reward window (status 2)
    "SN_TALK_QNO_CH_EUROPE_3_08",   // same day
    "SN_TALK_QNO_CH_EUROPE_3_07",   // daily items given
    "SN_TALK_QNO_CH_EUROPE_3_05",   // daily items do not fit
    FALSE
};

