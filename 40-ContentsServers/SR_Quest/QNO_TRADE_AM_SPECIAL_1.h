#pragma once

#include "QTradeSpecial.h"

class IGObj;

// QNO_TRADE_AM_SPECIAL_1.h: the quest QNO_TRADE_AM_SPECIAL_1, a special trade quest (C135: CQTradeSpecial<TQuest>,
// QTradeSpecial.h): level 20, job 1; NPC_AM_SPECIAL gives it, NPC_EU_UNION2 takes ITEM_QNO_TRADE_AM_SPECIAL_1_01;
// 20 kills of MOB_EU_SIREN. The AM copy also stores the single NPC's talk menu title and tests a free slot at
// the accept.
// Slots: 22 (0x8CE9C0; template Q018), 55 (0x8CE380), 70 (0x8CE6B0); the first NPC's talk sub_8CEA50.
QTRADE_SPECIAL_CLASS(CQNO_TRADE_AM_SPECIAL_1)

// The global object (0xD4C7B0; dynamic initializer sub_8CE310, template Q001).
extern CQNO_TRADE_AM_SPECIAL_1 g_QNO_TRADE_AM_SPECIAL_1;
