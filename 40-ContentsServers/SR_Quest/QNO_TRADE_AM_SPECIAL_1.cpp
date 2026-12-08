#include "QNO_TRADE_AM_SPECIAL_1.h"

#include "QuestTemplates.h"
#include "QTradeSpecial.inl"

// QNO_TRADE_AM_SPECIAL_1.cpp: the quest objects of this .obj and the slots of CQNO_TRADE_AM_SPECIAL_1 (C135: the template
// CQTradeSpecial<TQuest> instantiated with the quest's texts).

// sub_8CE310 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TRADE_AM_SPECIAL_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TRADE_AM_SPECIAL_1, g_QNO_TRADE_AM_SPECIAL_1, "QNO_TRADE_AM_SPECIAL_1")

QTRADE_SPECIAL_TEXT(CQNO_TRADE_AM_SPECIAL_1, "QNO_TRADE_AM_SPECIAL_1", "NPC_AM_SPECIAL", "NPC_EU_UNION2",
                    "MOB_EU_SIREN", 20, TRUE)

// The template's members for this quest: vf55 0x8CE380, vf70 0x8CE6B0, sub_8CEA50 (TalkFirstNPC).
template class CQTradeSpecial<CQNO_TRADE_AM_SPECIAL_1>;

// CQNO_TRADE_AM_SPECIAL_1::vf22 (0x8CE9C0; template Q018): slot 22 (OnEvent01).
QUEST_TRADE_ONEVENT01(CQNO_TRADE_AM_SPECIAL_1)
