#pragma once

#include "BasicQuest.h"
#include "QMeetrocEct.h"

// QNO_RM_MEETROC_ECT_2.h: the quest QNO_RM_MEETROC_ECT_2, a CBasicQuest with a vftable of its own.

// The quest QNO_RM_MEETROC_ECT_2 (C140 porter; CQMeetrocEct<TQuest>, QMeetrocEct.h): the
// repeatable deliver of ten ITEM_QNO_RM_MEETROC_ECT_02 at NPC_RM_YOUNGWOMAN2 (level 80, party
// level 100; the item needed to start).
class CQNO_RM_MEETROC_ECT_2 : public CQMeetrocEct<CQNO_RM_MEETROC_ECT_2>
{
public:
    explicit CQNO_RM_MEETROC_ECT_2(const char* pszCodeName)
        : CQMeetrocEct<CQNO_RM_MEETROC_ECT_2>(pszCodeName)
    {
    }

    // 55 (vf55 0x90DF30; template Q005): the configuration.
    virtual int SetupConfig();                                              // 55

    static const char* const s_pszItem;     // "ITEM_QNO_RM_MEETROC_ECT_02"
    static const int s_nItemCount;          // 10
};

// The global object (0xD61AC0; dynamic initializer sub_90DEC0, template Q001).
extern CQNO_RM_MEETROC_ECT_2 g_QNO_RM_MEETROC_ECT_2;
