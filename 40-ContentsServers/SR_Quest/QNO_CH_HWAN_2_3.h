#pragma once

#include "BasicQuest.h"
#include "QHwan2x.h"

// QNO_CH_HWAN_2_3.h: the quest QNO_CH_HWAN_2_3, a CBasicQuest with a vftable of its own (C135;
// C136: on the template CQHwan23<TQuest>, QHwan2x.h): after QNO_CH_HWAN_2_2, level 100, at
// NPC_CH_SHAMAN.
class CQNO_CH_HWAN_2_3 : public CQHwan23<CQNO_CH_HWAN_2_3>
{
public:
    explicit CQNO_CH_HWAN_2_3(const char* pszCodeName)
        : CQHwan23<CQNO_CH_HWAN_2_3>(pszCodeName)
    {
    }

    static const sQHwan2xText s_Text;
};

// The global object (0xD5CE30; dynamic initializer sub_902BF0, template Q001).
extern CQNO_CH_HWAN_2_3 g_QNO_CH_HWAN_2_3;
