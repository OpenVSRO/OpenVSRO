#include "QNO_RM_ARCHEMY_3.h"

#include "QuestTemplates.h"

#include "QArchemy.inl"

// QNO_RM_ARCHEMY_3.cpp: the quest objects of this .obj.

// sub_910090 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_ARCHEMY_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_ARCHEMY_3, g_QNO_RM_ARCHEMY_3, "QNO_RM_ARCHEMY_3")

// CQNO_RM_ARCHEMY_3::vf55 (0x910100; template Q005): SetupConfig.
QUEST_SETUP_GATHER_AT_NPC(CQNO_RM_ARCHEMY_3, "QNO_RM_ARCHEMY_3", "ITEM_QNO_RM_ARCHEMY_3", "NPC_KT_ACCESSORY", "MOB_RM_ROC", 3)

// The pay item of CQArchemy<CQNO_RM_ARCHEMY_3> (C140 porter).
const char* const CQNO_RM_ARCHEMY_3::s_pszItem = "ITEM_QNO_RM_ARCHEMY_3";

// CQNO_RM_ARCHEMY_3::vf22 (0x910390) and slot 63 (sub_9108B0): QArchemy.inl.
template class CQArchemy<CQNO_RM_ARCHEMY_3>;
