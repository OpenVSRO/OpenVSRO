#include "QNO_CH_HWAN_1_3_1.h"

#include "QuestTemplates.h"

#include "QHwan131.inl"

// QNO_CH_HWAN_1_3_1.cpp: the quest objects of this .obj.

// sub_8F3930 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_3_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_3_1, g_QNO_CH_HWAN_1_3_1, "QNO_CH_HWAN_1_3_1")

// CQNO_CH_HWAN_1_3_1::vf29 (0x8F45A0; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_CH_HWAN_1_3_1, "ITEM_QNO_CH_HWAN_1_3_02", "ITEM_QNO_CH_HWAN_1_3_03")

// The texts of the quest (sQHwan131Text).
const sQHwan131Text CQNO_CH_HWAN_1_3_1::s_Text =
{
    "QNO_CH_HWAN_1_3",
    "NPC_CH_SHAMAN",
    "SN_CON_QNO_CH_HWAN_1_3_1",
    "SN_NPC_CH_SHAMAN_QS",
    {
        NULL,
        "SN_TALK_QNO_CH_HWAN_1_3_1_01",
        "SN_TALK_QNO_CH_HWAN_1_3_1_02",
        "SN_TALK_QNO_CH_HWAN_1_3_1_03",
        "SN_TALK_QNO_CH_HWAN_1_3_1_04",
        "SN_TALK_QNO_CH_HWAN_1_3_1_05",
        "SN_TALK_QNO_CH_HWAN_1_3_1_06",
        "SN_TALK_QNO_CH_HWAN_1_3_1_07",
        "SN_TALK_QNO_CH_HWAN_1_3_1_08",
        "SN_TALK_QNO_CH_HWAN_1_3_1_09",
        "SN_TALK_QNO_CH_HWAN_1_3_1_10",
        "SN_TALK_QNO_CH_HWAN_1_3_1_11",
        "SN_TALK_QNO_CH_HWAN_1_3_1_12"
    }
};
