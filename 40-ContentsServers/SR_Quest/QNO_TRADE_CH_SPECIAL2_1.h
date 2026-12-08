#pragma once

#include "QTradeSpecial.h"

class IGObj;

// QNO_TRADE_CH_SPECIAL2_1.h: the quest QNO_TRADE_CH_SPECIAL2_1, a special trade quest (C135: CQTradeSpecial<TQuest>,
// QTradeSpecial.h): level 20, job 1; NPC_CH_SPECIAL2 gives it, NPC_CH_KISAENG3 takes ITEM_QNO_TRADE_CH_SPECIAL2_1_01;
// 20 kills of MOB_CH_WHITETIGER.
// Slots: 22 (0x8CB810; template Q018), 55 (0x8CB1D0), 70 (0x8CB500); the first NPC's talk sub_8CB8A0.
QTRADE_SPECIAL_CLASS(CQNO_TRADE_CH_SPECIAL2_1)

// The global object (0xD4B1D0; dynamic initializer sub_8CB160, template Q001).
extern CQNO_TRADE_CH_SPECIAL2_1 g_QNO_TRADE_CH_SPECIAL2_1;
