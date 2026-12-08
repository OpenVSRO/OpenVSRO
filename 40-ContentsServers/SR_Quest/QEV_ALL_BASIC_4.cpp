#include "QEV_ALL_BASIC_4.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_4.cpp: the quest objects of this .obj.

// sub_879640 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_4, g_QEV_ALL_BASIC_4, "QEV_ALL_BASIC_4")

// CQEV_ALL_BASIC_4::vf23 (0x879A60; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_4, "SN_TALK_QEV_ALL_BASIC_4_03")

// CQEV_ALL_BASIC_4 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_4)

// CQEV_ALL_BASIC_4::vf55 (0x8796B0; template Q014): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_4, "QEV_ALL_BASIC_4", 1)
