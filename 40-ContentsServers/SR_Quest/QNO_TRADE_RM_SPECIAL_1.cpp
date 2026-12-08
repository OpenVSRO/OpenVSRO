#include "QNO_TRADE_RM_SPECIAL_1.h"

#include "QuestTemplates.h"
#include "QTradeSpecial.inl"

// QNO_TRADE_RM_SPECIAL_1.cpp: the quest objects of this .obj and the slots of CQNO_TRADE_RM_SPECIAL_1 (C135: the template
// CQTradeSpecial<TQuest> instantiated with the quest's texts).

// sub_8CD720 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TRADE_RM_SPECIAL_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TRADE_RM_SPECIAL_1, g_QNO_TRADE_RM_SPECIAL_1, "QNO_TRADE_RM_SPECIAL_1")

QTRADE_SPECIAL_TEXT(CQNO_TRADE_RM_SPECIAL_1, "QNO_TRADE_RM_SPECIAL_1", "NPC_RM_SPECIAL", "NPC_RM_YOUNGWOMAN1",
                    "MOB_RM_FEATHERMASK_CLON", 70, FALSE)

// The template's members for this quest: vf55 0x8CD790, vf70 0x8CDAC0, sub_8CDE60 (TalkFirstNPC).
template class CQTradeSpecial<CQNO_TRADE_RM_SPECIAL_1>;

// CQNO_TRADE_RM_SPECIAL_1::vf22 (0x8CDDD0; template Q018): slot 22 (OnEvent01).
QUEST_TRADE_ONEVENT01(CQNO_TRADE_RM_SPECIAL_1)
