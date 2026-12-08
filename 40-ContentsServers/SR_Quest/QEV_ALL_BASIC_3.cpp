#include "QEV_ALL_BASIC_3.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_3.cpp: the quest objects of this .obj.

// sub_879120 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_3, g_QEV_ALL_BASIC_3, "QEV_ALL_BASIC_3")

// CQEV_ALL_BASIC_3::vf23 (0x879550; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_3, "SN_TALK_QEV_ALL_BASIC_3_03")

// CQEV_ALL_BASIC_3 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_3)

// CQEV_ALL_BASIC_3::vf55 (0x879190; template Q015): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_3, "QEV_ALL_BASIC_3", 10)
