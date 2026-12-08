#include "QNO_RM_MEETROC_ECT_2.h"

#include "QuestTemplates.h"

#include "QMeetrocEct.inl"

// QNO_RM_MEETROC_ECT_2.cpp: the quest objects of this .obj.

// sub_90DEC0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_MEETROC_ECT_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_MEETROC_ECT_2, g_QNO_RM_MEETROC_ECT_2, "QNO_RM_MEETROC_ECT_2")

// CQNO_RM_MEETROC_ECT_2::vf55 (0x90DF30; template Q005): SetupConfig.
QUEST_SETUP_GATHER_AT_NPC(CQNO_RM_MEETROC_ECT_2, "QNO_RM_MEETROC_ECT_2", "ITEM_QNO_RM_MEETROC_ECT_02", "NPC_RM_YOUNGWOMAN2", "MOB_RM_ROC", 10)

// The deliver item of CQMeetrocEct<CQNO_RM_MEETROC_ECT_2> (C140 porter).
const char* const CQNO_RM_MEETROC_ECT_2::s_pszItem = "ITEM_QNO_RM_MEETROC_ECT_02";
const int CQNO_RM_MEETROC_ECT_2::s_nItemCount = 10;

// CQNO_RM_MEETROC_ECT_2::vf22 (0x90E1C0; diffed with ECT_1 0x90D9B0: the item and its count)
// and slot 63 (sub_9108B0): QMeetrocEct.inl.
template class CQMeetrocEct<CQNO_RM_MEETROC_ECT_2>;
