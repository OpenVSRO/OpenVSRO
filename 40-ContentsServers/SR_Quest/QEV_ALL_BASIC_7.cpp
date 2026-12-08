#include "QEV_ALL_BASIC_7.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_7.cpp: the quest objects of this .obj.

// sub_87A580 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_7", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_7, g_QEV_ALL_BASIC_7, "QEV_ALL_BASIC_7")

// CQEV_ALL_BASIC_7::vf23 (0x87A9B0; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_7, "SN_TALK_QEV_ALL_BASIC_7_03")

// CQEV_ALL_BASIC_7 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_7)

// CQEV_ALL_BASIC_7::vf55 (0x87A5F0; template Q015): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_7, "QEV_ALL_BASIC_7", 20)
