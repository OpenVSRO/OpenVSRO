#include "QTUTORIAL2_EU_5.h"
#include "QuestTemplates.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/GameServerExtern.h"
#include "QuestGameServer.h"
#include "MissionBase.h"
#include "NormalEvent.h"       // g_pEventGameServer
#include "QEV_WINTER_EVENT_2009.h"  // sQuestReward
#include "QuestScriptUtil.h"   // sQuestMenuContext

#include "QTutorial2Step5.inl"

// QTUTORIAL2_EU_5.cpp: the quest objects of this .obj and the texts of the step 5 template
// (C136).

// The texts of the quest (sQTutorial2Step5Text; vf55 0x8879A0, vf22 0x887C00).
const sQTutorial2Step5Text CQTUTORIAL2_EU_5::s_Text =
{
    "QTUTORIAL2_EU_4",
    "QTUTORIAL2_EU_6",
    "NPC_EU_ADVICE3",
    "SN_CON_QTUTORIAL2_EU_5",
    "MOB_EU_EDENP",
    "SN_NPC_EU_ADVICE3_QS",
    {
        NULL,
        "SN_TALK_QTUTORIAL2_EU_5_01",
        "SN_TALK_QTUTORIAL2_EU_5_02",
        "SN_TALK_QTUTORIAL2_EU_5_03",
        "SN_TALK_QTUTORIAL2_EU_5_04",
        "SN_TALK_QTUTORIAL2_EU_5_05",
        "SN_TALK_QTUTORIAL2_EU_5_06",
        "SN_TALK_QTUTORIAL2_EU_5_07",
        "SN_TALK_QTUTORIAL2_EU_5_08",
    },
    {
        NULL,
        "SN_TALK_QTUTORIAL2_EU_6_01",
        "SN_TALK_QTUTORIAL2_EU_6_02",
        NULL,
        NULL,
        NULL,
        NULL,
        "SN_TALK_QTUTORIAL2_EU_6_07",
        NULL,
        "SN_TALK_QTUTORIAL2_EU_6_09",
    },
    1,
};

// The slots of the template (QTutorial2Step5.inl) for this quest.
template class CQTutorial2Step5<CQTUTORIAL2_EU_5>;

// sub_887930 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_EU_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_5, g_QTUTORIAL2_EU_5, "QTUTORIAL2_EU_5")
