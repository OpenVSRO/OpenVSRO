#include "QTUTORIAL2_CH_4.h"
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

// QTUTORIAL2_CH_4.cpp: the quest objects of this .obj and the texts of the step 4 template.

// The texts of the quest (sQTutorial2Step4Text).
const sQTutorial2Step4Text CQTUTORIAL2_CH_4::s_Text =
{
    "QTUTORIAL2_CH_3",
    "QTUTORIAL2_CH_5",
    "NPC_CH_SOLDIER_SO1",
    "NPC_CH_ACCESSORY",
    "SN_CON_QTUTORIAL2_CH_4_1",
    "MOB_CH_MANGNYANG",
    "SN_NPC_CH_SOLDIER_SO1_QS",
    {
        NULL,
        "SN_TALK_QTUTORIAL2_CH_4_01",
        "SN_TALK_QTUTORIAL2_CH_4_02",
        "SN_TALK_QTUTORIAL2_CH_4_03",
        "SN_TALK_QTUTORIAL2_CH_4_04",
        "SN_TALK_QTUTORIAL2_CH_4_05",
        "SN_TALK_QTUTORIAL2_CH_4_06",
        "SN_TALK_QTUTORIAL2_CH_4_07",
        "SN_TALK_QTUTORIAL2_CH_4_08",
        "SN_TALK_QTUTORIAL2_CH_4_09",
        "SN_TALK_QTUTORIAL2_CH_4_10",
    },
    {
        NULL,
        "SN_TALK_QTUTORIAL2_CH_5_01",
        "SN_TALK_QTUTORIAL2_CH_5_02",
    },
    0,
};

// sub_880890 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_CH_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_CH_4, g_QTUTORIAL2_CH_4, "QTUTORIAL2_CH_4")

// sub_880E00 (template Q035; the CH armour types 1 clothes / 2 light)
BOOL CQTUTORIAL2_CH_4::GiveShoulder(DWORD* pdwResult, IGObj* pPlayer)
{
    static const char* const s_apszShoulder[6] =
    {
        "ITEM_CH_M_CLOTHES_01_SA_B", "ITEM_CH_M_LIGHT_01_SA_B", "ITEM_CH_M_HEAVY_01_SA_B",
        "ITEM_CH_W_CLOTHES_01_SA_B", "ITEM_CH_W_LIGHT_01_SA_B", "ITEM_CH_W_HEAVY_01_SA_B",
    };
    return QuestScript::GiveArmorPiece(pdwResult, pPlayer, s_apszShoulder, 1, 2);
}

// The slots of the template (QTutorial2Step4.inl) for this quest.
template class CQTutorial2Step4<CQTUTORIAL2_CH_4>;
