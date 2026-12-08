#pragma once

#include "QPotion5.h"

// QNO_CH_POTION_5.h: the quest QNO_CH_POTION_5, a CBasicQuest with a vftable of its own.

// The quest QNO_CH_POTION_5 (C134; vftable 0xB2DD2C): the daily potion quest of NPC_CH_POTION
// (the template CQPotion5, QPotion5.h, shared with QNO_CH_EUROPE_3). Own slots 22 / 55 / 103 /
// 104.
class CQNO_CH_POTION_5 : public CQPotion5<CQNO_CH_POTION_5>
{
public:
    explicit CQNO_CH_POTION_5(const char* pszCodeName)
        : CQPotion5<CQNO_CH_POTION_5>(pszCodeName)
    {
    }

    // The texts of the quest (QNO_CH_POTION_5.cpp).
    static const sQPotion5Text s_Text;
};

// The global object (0xD2F950; dynamic initializer sub_8908C0, template Q001).
extern CQNO_CH_POTION_5 g_QNO_CH_POTION_5;
