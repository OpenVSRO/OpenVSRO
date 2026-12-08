#include "QTUTORIAL2_EU_4.h"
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
#include "QuestScriptUtil.h"   // sQuestMenuContext, GiveArmorPiece

#include "QTutorial2Step4.inl"

// QTUTORIAL2_EU_4.cpp: the quest objects of this .obj and the texts of the step 4 template.

// The texts of the quest (sQTutorial2Step4Text).
const sQTutorial2Step4Text CQTUTORIAL2_EU_4::s_Text =
{
    "QTUTORIAL2_EU_3",
    "QTUTORIAL2_EU_5",
    "NPC_EU_ADVICE3",
    "NPC_EU_ADVICE3",
    "SN_CON_QTUTORIAL2_EU_4_1",
    "MOB_EU_MOVOI_CLON",
    "SN_NPC_EU_ADVICE3_QS",
    {
        NULL,
        "SN_TALK_QTUTORIAL2_EU_4_01",
        "SN_TALK_QTUTORIAL2_EU_4_02",
        "SN_TALK_QTUTORIAL2_EU_4_03",
        "SN_TALK_QTUTORIAL2_EU_4_04",
        "SN_TALK_QTUTORIAL2_EU_4_05",
        "SN_TALK_QTUTORIAL2_EU_4_06",
        "SN_TALK_QTUTORIAL2_EU_4_07",
        "SN_TALK_QTUTORIAL2_EU_4_08",
        "SN_TALK_QTUTORIAL2_EU_4_09",
        "SN_TALK_QTUTORIAL2_EU_4_10",
    },
    {
        NULL,
        "SN_TALK_QTUTORIAL2_EU_5_01",
        "SN_TALK_QTUTORIAL2_EU_5_02",
    },
    1,
};

// sub_886BA0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_EU_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_4, g_QTUTORIAL2_EU_4, "QTUTORIAL2_EU_4")

// sub_887110 (template Q035)
BOOL CQTUTORIAL2_EU_4::GiveShoulder(DWORD* pdwResult, IGObj* pPlayer)
{
    static const char* const s_apszShoulder[6] =
    {
        "ITEM_EU_M_CLOTHES_01_SA_B", "ITEM_EU_M_LIGHT_01_SA_B", "ITEM_EU_M_HEAVY_01_SA_B",
        "ITEM_EU_W_CLOTHES_01_SA_B", "ITEM_EU_W_LIGHT_01_SA_B", "ITEM_EU_W_HEAVY_01_SA_B",
    };
    return QuestScript::GiveArmorPiece(pdwResult, pPlayer, s_apszShoulder);
}

// The slots of the template (QTutorial2Step4.inl) for this quest.
template class CQTutorial2Step4<CQTUTORIAL2_EU_4>;
