#include "QNO_EU_HWAN_1_3.h"

#include "QuestTemplates.h"

#include <string>

#include "SR_GameServer/Object/GObj.h"
#include "QuestGameServer.h"
#include "NormalEvent.h"       // g_pEventGameServer
#include "QuestScriptUtil.h"   // sQuestMenuContext, QuestScript::InquireItem

// QNO_EU_HWAN_1_3.cpp: the quest objects of this .obj and the slots of CQNO_EU_HWAN_1_3 (C140
// porter).

// sub_8FAF00 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_3, g_QNO_EU_HWAN_1_3, "QNO_EU_HWAN_1_3")

// vf55 (0x8FAF70; Q090) and vf22 (0x8FB230; Q091, from the pseudocode; diffed with
// CQNO_CH_HWAN_1_3: the giver NPC_EU_WITCH, the pre-quest and the texts).
QUEST_HWAN_1_3_SETUP(CQNO_EU_HWAN_1_3, "QNO_EU_HWAN_1_3", "QNO_EU_HWAN_1_2", "NPC_EU_WITCH")
QUEST_HWAN_1_3_TALK(CQNO_EU_HWAN_1_3, "NPC_EU_WITCH")
