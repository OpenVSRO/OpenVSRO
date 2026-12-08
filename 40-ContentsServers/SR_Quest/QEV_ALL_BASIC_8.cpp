#include "QEV_ALL_BASIC_8.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_8.cpp: the quest objects of this .obj.

// sub_87AAA0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_8", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_8, g_QEV_ALL_BASIC_8, "QEV_ALL_BASIC_8")

// CQEV_ALL_BASIC_8::vf23 (0x87AEC0; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_8, "SN_TALK_QEV_ALL_BASIC_8_03")

// CQEV_ALL_BASIC_8 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_8)

// CQEV_ALL_BASIC_8::vf55 (0x87AB10; template Q014): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_8, "QEV_ALL_BASIC_8", 1)
