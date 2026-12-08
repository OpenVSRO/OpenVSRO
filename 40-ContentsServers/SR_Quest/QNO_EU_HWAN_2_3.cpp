#include "QNO_EU_HWAN_2_3.h"

#include "QuestTemplates.h"

#include "QHwan2x.inl"

// QNO_EU_HWAN_2_3.cpp: the quest objects of this .obj.

// sub_908920 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_2_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_2_3, g_QNO_EU_HWAN_2_3, "QNO_EU_HWAN_2_3")

// vf55 0x908990, vf01 0x908CB0, vf27 0x908FD0 (C136): CQHwan23<CQNO_EU_HWAN_2_3> (QHwan2x.inl).
QHWAN2X_TEXT(CQNO_EU_HWAN_2_3, "QNO_EU_HWAN_2_3", "QNO_EU_HWAN_2_2", "NPC_EU_WITCH")
template class CQHwan23<CQNO_EU_HWAN_2_3>;
