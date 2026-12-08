#include "QNO_CH_HWAN_1_3.h"

#include "QuestTemplates.h"

#include <string>

#include "SR_GameServer/Object/GObj.h"
#include "QuestGameServer.h"
#include "NormalEvent.h"       // g_pEventGameServer
#include "QuestScriptUtil.h"   // sQuestMenuContext, QuestScript::InquireItem

// QNO_CH_HWAN_1_3.cpp: the quest objects of this .obj and the slots of CQNO_CH_HWAN_1_3 (C135).

// sub_8F3130 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_3, g_QNO_CH_HWAN_1_3, "QNO_CH_HWAN_1_3")

// vf55 (0x8F31A0; Q090) and vf22 (0x8F3460; Q091): the macros since C140.
QUEST_HWAN_1_3_SETUP(CQNO_CH_HWAN_1_3, "QNO_CH_HWAN_1_3", "QNO_CH_HWAN_1_2", "NPC_CH_SHAMAN")
QUEST_HWAN_1_3_TALK(CQNO_CH_HWAN_1_3, "NPC_CH_SHAMAN")
