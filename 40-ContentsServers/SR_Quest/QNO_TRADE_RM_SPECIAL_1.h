#pragma once

#include "QTradeSpecial.h"

class IGObj;

// QNO_TRADE_RM_SPECIAL_1.h: the quest QNO_TRADE_RM_SPECIAL_1, a special trade quest (C135: CQTradeSpecial<TQuest>,
// QTradeSpecial.h): level 70, job 1; NPC_RM_SPECIAL gives it, NPC_RM_YOUNGWOMAN1 takes ITEM_QNO_TRADE_RM_SPECIAL_1_01;
// 20 kills of MOB_RM_FEATHERMASK_CLON.
// Slots: 22 (0x8CDDD0; template Q018), 55 (0x8CD790), 70 (0x8CDAC0); the first NPC's talk sub_8CDE60.
QTRADE_SPECIAL_CLASS(CQNO_TRADE_RM_SPECIAL_1)

// The global object (0xD4C238; dynamic initializer sub_8CD720, template Q001).
extern CQNO_TRADE_RM_SPECIAL_1 g_QNO_TRADE_RM_SPECIAL_1;
