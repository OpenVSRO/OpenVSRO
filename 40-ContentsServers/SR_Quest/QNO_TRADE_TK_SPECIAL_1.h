#pragma once

#include "QTradeSpecial.h"

class IGObj;

// QNO_TRADE_TK_SPECIAL_1.h: the quest QNO_TRADE_TK_SPECIAL_1, a special trade quest (C135: CQTradeSpecial<TQuest>,
// QTradeSpecial.h): level 60, job 1; NPC_TK_SPECIAL gives it, NPC_KT_SPECIAL takes ITEM_QNO_TRADE_TK_SPECIAL_1_01;
// 20 kills of MOB_TK_EDIMMU_CLON.
// Slots: 22 (0x8CD1E0; template Q018), 55 (0x8CCBA0), 70 (0x8CCED0); the first NPC's talk sub_8CD270.
QTRADE_SPECIAL_CLASS(CQNO_TRADE_TK_SPECIAL_1)

// The global object (0xD4BCC0; dynamic initializer sub_8CCB30, template Q001).
extern CQNO_TRADE_TK_SPECIAL_1 g_QNO_TRADE_TK_SPECIAL_1;
