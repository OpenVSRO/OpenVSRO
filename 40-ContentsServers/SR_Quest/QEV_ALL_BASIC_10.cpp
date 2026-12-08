#include "QEV_ALL_BASIC_10.h"

#include "QuestTemplates.h"

// QEV_ALL_BASIC_10.cpp: the quest objects of this .obj.

// sub_87B4D0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_10", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_10, g_QEV_ALL_BASIC_10, "QEV_ALL_BASIC_10")

// CQEV_ALL_BASIC_10::vf23 (0x87B900; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_10, "SN_TALK_QEV_ALL_BASIC_10_03")

// CQEV_ALL_BASIC_10 slot 31 (sub_87BE20, folded; QEV_ALL_BASIC_12.cpp).
QEV_ALL_BASIC_ONEVENT11(CQEV_ALL_BASIC_10)

// CQEV_ALL_BASIC_10::vf55 (0x87B540; template Q015, C136): SetupConfig (level 42).
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_10, "QEV_ALL_BASIC_10", 42)
