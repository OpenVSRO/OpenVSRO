#pragma once

#include "BasicQuest.h"
#include "QMeetrocEct.h"

class IGObj;

// QNO_RM_MEETROC_ECT_3.h: the quest QNO_RM_MEETROC_ECT_3, a CBasicQuest with a vftable of its own.

// The quest QNO_RM_MEETROC_ECT_3 (C136; CQMeetrocEct<TQuest>, QMeetrocEct.h): the repeatable
// deliver of fifteen ITEM_QNO_RM_MEETROC_ECT_03 at NPC_RM_VILLAGECHIEF (level 80, party level
// 100; the item needed to start). Its slot 28 refreshes the contents texts of ECT_1 / ECT_2.
class CQNO_RM_MEETROC_ECT_3 : public CQMeetrocEct<CQNO_RM_MEETROC_ECT_3>
{
public:
    explicit CQNO_RM_MEETROC_ECT_3(const char* pszCodeName)
        : CQMeetrocEct<CQNO_RM_MEETROC_ECT_3>(pszCodeName)
    {
    }

    // 28 (vf28 0x90EE60; from the asm; event 7, the player first): the _03 count shown in the
    // contents texts of QNO_RM_MEETROC_ECT_1 and _2.
    virtual int OnEvent07(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 28
    // 55 (vf55 0x90E740; template Q005): the configuration.
    virtual int SetupConfig();                                              // 55

    static const char* const s_pszItem;     // "ITEM_QNO_RM_MEETROC_ECT_03"
    static const int s_nItemCount;          // 15
};

// The global object (0xD62038; dynamic initializer sub_90E6D0, template Q001).
extern CQNO_RM_MEETROC_ECT_3 g_QNO_RM_MEETROC_ECT_3;
