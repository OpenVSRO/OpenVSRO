#include "QEV_ALL_BASIC_2.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_2.cpp: the quest objects of this .obj.

// sub_878C10 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_2, g_QEV_ALL_BASIC_2, "QEV_ALL_BASIC_2")

// CQEV_ALL_BASIC_2::vf23 (0x879030; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_2, "SN_TALK_QEV_ALL_BASIC_2_03")

// CQEV_ALL_BASIC_2 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_2)

// CQEV_ALL_BASIC_2::vf55 (0x878C80; template Q014): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_2, "QEV_ALL_BASIC_2", 1)
