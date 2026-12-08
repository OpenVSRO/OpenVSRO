#pragma once

#include "QTradeSpecial.h"

class IGObj;

// QNO_TRADE_WC_SPECIAL2_1.h: the quest QNO_TRADE_WC_SPECIAL2_1, a special trade quest (C135: CQTradeSpecial<TQuest>,
// QTradeSpecial.h): level 30, job 1; NPC_WC_SPECIAL2 gives it, NPC_WC_WAREHOUSE_M takes ITEM_QNO_TRADE_WC_SPECIAL2_1_01;
// 20 kills of MOB_WC_HYEONGCHEON.
// Slots: 22 (0x8CC400; template Q018), 55 (0x8CBDC0), 70 (0x8CC0F0); the first NPC's talk sub_8CC490.
QTRADE_SPECIAL_CLASS(CQNO_TRADE_WC_SPECIAL2_1)

// The global object (0xD4B748; dynamic initializer sub_8CBD50, template Q001).
extern CQNO_TRADE_WC_SPECIAL2_1 g_QNO_TRADE_WC_SPECIAL2_1;
