#include "QNO_RM_ARCHEMY_2.h"

#include "QuestTemplates.h"

#include "QArchemy.inl"

// QNO_RM_ARCHEMY_2.cpp: the quest objects of this .obj.

// sub_90F800 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_ARCHEMY_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_ARCHEMY_2, g_QNO_RM_ARCHEMY_2, "QNO_RM_ARCHEMY_2")

// CQNO_RM_ARCHEMY_2::vf55 (0x90F870; template Q005): SetupConfig.
QUEST_SETUP_GATHER_AT_NPC(CQNO_RM_ARCHEMY_2, "QNO_RM_ARCHEMY_2", "ITEM_QNO_RM_ARCHEMY_2", "NPC_KT_ARMOR", "MOB_RM_ROC", 3)

// The pay item of CQArchemy<CQNO_RM_ARCHEMY_2> (C140 porter).
const char* const CQNO_RM_ARCHEMY_2::s_pszItem = "ITEM_QNO_RM_ARCHEMY_2";

// CQNO_RM_ARCHEMY_2::vf22 (0x90FB00) and slot 63 (sub_9108B0): QArchemy.inl.
template class CQArchemy<CQNO_RM_ARCHEMY_2>;
