#include "QNO_TRADE_CH_SPECIAL2_1.h"

#include "QuestTemplates.h"
#include "QTradeSpecial.inl"

// QNO_TRADE_CH_SPECIAL2_1.cpp: the quest objects of this .obj and the slots of CQNO_TRADE_CH_SPECIAL2_1 (C135: the template
// CQTradeSpecial<TQuest> instantiated with the quest's texts).

// sub_8CB160 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TRADE_CH_SPECIAL2_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TRADE_CH_SPECIAL2_1, g_QNO_TRADE_CH_SPECIAL2_1, "QNO_TRADE_CH_SPECIAL2_1")

QTRADE_SPECIAL_TEXT(CQNO_TRADE_CH_SPECIAL2_1, "QNO_TRADE_CH_SPECIAL2_1", "NPC_CH_SPECIAL2", "NPC_CH_KISAENG3",
                    "MOB_CH_WHITETIGER", 20, FALSE)

// The template's members for this quest: vf55 0x8CB1D0, vf70 0x8CB500, sub_8CB8A0 (TalkFirstNPC).
template class CQTradeSpecial<CQNO_TRADE_CH_SPECIAL2_1>;

// CQNO_TRADE_CH_SPECIAL2_1::vf22 (0x8CB810; template Q018): slot 22 (OnEvent01).
QUEST_TRADE_ONEVENT01(CQNO_TRADE_CH_SPECIAL2_1)
