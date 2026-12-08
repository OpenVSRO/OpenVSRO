#pragma once

#include "BasicQuest.h"

// QNO_RM_MEETROC_1.h: the quest QNO_RM_MEETROC_1 (C141), a CBasicQuest with a vftable of its own
// (0xB3CF64; only SetupConfig is its own): level 80, party level 100, at NPC_RM_VILLAGECHIEF;
// two gather missions (kind 1: ITEM_QNO_RM_MEETROC_1_01 from MOB_QT_RM_FEATHERMASK_01 at 50 %,
// _02 from MOB_QT_RM_ROCKY_CLON_01 at 100 %) and ITEM_QNO_RM_MEETROC_1_03 delivered to
// NPC_RM_SLAVE1 (kind 3).
BASIC_QUEST_CLASS(CQNO_RM_MEETROC_1)

// The global object (0xD604E0; dynamic initializer sub_90B920, template Q001).
extern CQNO_RM_MEETROC_1 g_QNO_RM_MEETROC_1;
