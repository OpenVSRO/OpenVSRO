#include "QNO_RM_ARCHEMY_1.h"

#include "QuestTemplates.h"

#include "QArchemy.inl"

// QNO_RM_ARCHEMY_1.cpp: the quest objects of this .obj.

// sub_90EF70 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_ARCHEMY_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_ARCHEMY_1, g_QNO_RM_ARCHEMY_1, "QNO_RM_ARCHEMY_1")

// CQNO_RM_ARCHEMY_1::vf55 (0x90EFE0; template Q005): SetupConfig.
QUEST_SETUP_GATHER_AT_NPC(CQNO_RM_ARCHEMY_1, "QNO_RM_ARCHEMY_1", "ITEM_QNO_RM_ARCHEMY_1", "NPC_KT_SMITH", "MOB_RM_ROC", 3)

// The pay item of CQArchemy<CQNO_RM_ARCHEMY_1> (C140 porter).
const char* const CQNO_RM_ARCHEMY_1::s_pszItem = "ITEM_QNO_RM_ARCHEMY_1";

// CQNO_RM_ARCHEMY_1::vf22 (0x90F270) and slot 63 (sub_9108B0): QArchemy.inl.
template class CQArchemy<CQNO_RM_ARCHEMY_1>;
