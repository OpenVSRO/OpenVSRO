#include "QNO_CH_HWAN_2_3.h"

#include "QuestTemplates.h"

#include "QHwan2x.inl"

// QNO_CH_HWAN_2_3.cpp: the quest objects of this .obj and the slots of CQNO_CH_HWAN_2_3 (C135;
// C136: the bodies moved to the template CQHwan23<TQuest>, QHwan2x.inl, shared with
// CQNO_EU_HWAN_2_3).

// sub_902BF0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_3, g_QNO_CH_HWAN_2_3, "QNO_CH_HWAN_2_3")

// vf55 0x902C60, vf01 0x902F80, vf27 0x9032A0: CQHwan23<CQNO_CH_HWAN_2_3> (QHwan2x.inl).
QHWAN2X_TEXT(CQNO_CH_HWAN_2_3, "QNO_CH_HWAN_2_3", "QNO_CH_HWAN_2_2", "NPC_CH_SHAMAN")
template class CQHwan23<CQNO_CH_HWAN_2_3>;
