#pragma once

#include "BasicQuest.h"
#include "QHwan2x.h"

// QNO_EU_HWAN_2_3.h: the quest QNO_EU_HWAN_2_3, a CBasicQuest with a vftable of its own (C136;
// CQHwan23<TQuest>, QHwan2x.h): CQNO_CH_HWAN_2_3 (diffed) after QNO_EU_HWAN_2_2 at NPC_EU_WITCH
// with the EU texts (the CH items and fail text kept, as the binary).
class CQNO_EU_HWAN_2_3 : public CQHwan23<CQNO_EU_HWAN_2_3>
{
public:
    explicit CQNO_EU_HWAN_2_3(const char* pszCodeName)
        : CQHwan23<CQNO_EU_HWAN_2_3>(pszCodeName)
    {
    }

    static const sQHwan2xText s_Text;
};

// The global object (0xD5EF00; dynamic initializer sub_908920, template Q001).
extern CQNO_EU_HWAN_2_3 g_QNO_EU_HWAN_2_3;
