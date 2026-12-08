#pragma once

#include "BasicQuest.h"
#include "QuestTemplates.h"

// QEV_ALL_BASIC_0.h: the quest QEV_ALL_BASIC_0, a CBasicQuest with a vftable of its own (its .obj
// is QEV_WINTER_EVENT_2009.cpp; a header of its own because QEV_WINTER_EVENT_2009.h is included
// by QuestScriptUtil.h before CBasicQuest is known). Its own slots come with later chunks.

QEV_ALL_BASIC_CLASS(CQEV_ALL_BASIC_0)

// The global object (0xD25780; dynamic initializer sub_878050, template Q001).
extern CQEV_ALL_BASIC_0 g_QEV_ALL_BASIC_0;
