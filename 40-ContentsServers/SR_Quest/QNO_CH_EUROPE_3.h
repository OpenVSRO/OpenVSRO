#pragma once

#include "QPotion5.h"

// QNO_CH_EUROPE_3.h: the quest QNO_CH_EUROPE_3, a CBasicQuest with a vftable of its own.

// The quest QNO_CH_EUROPE_3 (C134; vftable 0xB2E074): QNO_CH_POTION_5 at NPC_CH_EUROPE with its
// own monsters and items (the template CQPotion5, QPotion5.h). Its first offer is page 1 (no
// page 10). Own slots 22 / 55 / 103 / 104.
class CQNO_CH_EUROPE_3 : public CQPotion5<CQNO_CH_EUROPE_3>
{
public:
    explicit CQNO_CH_EUROPE_3(const char* pszCodeName)
        : CQPotion5<CQNO_CH_EUROPE_3>(pszCodeName)
    {
    }

    // The texts of the quest (QNO_CH_EUROPE_3.cpp).
    static const sQPotion5Text s_Text;
};

// The global object (0xD30440; dynamic initializer sub_8916E0, template Q001).
extern CQNO_CH_EUROPE_3 g_QNO_CH_EUROPE_3;
