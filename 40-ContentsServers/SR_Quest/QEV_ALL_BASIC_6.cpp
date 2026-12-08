#include "QEV_ALL_BASIC_6.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_6.cpp: the quest objects of this .obj.

// sub_87A070 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_6, g_QEV_ALL_BASIC_6, "QEV_ALL_BASIC_6")

// CQEV_ALL_BASIC_6::vf23 (0x87A490; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_6, "SN_TALK_QEV_ALL_BASIC_6_03")

// CQEV_ALL_BASIC_6 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_6)

// CQEV_ALL_BASIC_6::vf55 (0x87A0E0; template Q014): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_6, "QEV_ALL_BASIC_6", 1)
