#include "QEV_ALL_BASIC_1.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_1.cpp: the quest objects of this .obj.

// sub_8786F0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_1, g_QEV_ALL_BASIC_1, "QEV_ALL_BASIC_1")

// CQEV_ALL_BASIC_1::vf23 (0x878B20; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_1, "SN_TALK_QEV_ALL_BASIC_1_03")

// CQEV_ALL_BASIC_1 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_1)

// CQEV_ALL_BASIC_1::vf55 (0x878760; template Q015): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_1, "QEV_ALL_BASIC_1", 5)
