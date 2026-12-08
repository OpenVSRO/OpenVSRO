#pragma once

#include "BasicQuest.h"
#include "QMeetrocEct.h"

// QNO_RM_MEETROC_ECT_1.h: the quest QNO_RM_MEETROC_ECT_1, a CBasicQuest with a vftable of its own.

// The quest QNO_RM_MEETROC_ECT_1 (C136; CQMeetrocEct<TQuest>, QMeetrocEct.h): the repeatable
// deliver of seven ITEM_QNO_RM_MEETROC_ECT_01 at NPC_RM_YOUNGWOMAN1 (level 80, party level 100;
// the item needed to start).
class CQNO_RM_MEETROC_ECT_1 : public CQMeetrocEct<CQNO_RM_MEETROC_ECT_1>
{
public:
    explicit CQNO_RM_MEETROC_ECT_1(const char* pszCodeName)
        : CQMeetrocEct<CQNO_RM_MEETROC_ECT_1>(pszCodeName)
    {
    }

    // 55 (vf55 0x90D720; template Q005): the configuration.
    virtual int SetupConfig();                                              // 55

    static const char* const s_pszItem;     // "ITEM_QNO_RM_MEETROC_ECT_01"
    static const int s_nItemCount;          // 7
};

// The global object (0xD61548; dynamic initializer sub_90D6B0, template Q001).
extern CQNO_RM_MEETROC_ECT_1 g_QNO_RM_MEETROC_ECT_1;
