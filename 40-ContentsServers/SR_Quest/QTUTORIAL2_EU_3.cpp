#include "QTUTORIAL2_EU_3.h"
#include "QuestTemplates.h"

// QTUTORIAL2_EU_3.cpp: the .obj of the quest QTUTORIAL2_EU_3 (0x885440 .. 0x886B50): its object,
// its helmet and the template CQTutorial2Step3 (QTutorial2Step3.inl) with its texts. The slot
// 63 body of this .obj (sub_885A90) also serves CQTUTORIAL2_CH_3 (identical-code folding).

#include <string.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/GameServerExtern.h"        // Util_StrCmpNoCase
#include "QuestGameServer.h"
#include "MissionBase.h"
#include "NormalEvent.h"       // g_pEventGameServer
#include "QEV_WINTER_EVENT_2009.h"  // sQuestReward
#include "QuestScriptUtil.h"   // sQuestMenuContext, GiveArmorPiece

#include "QTutorial2Step3.inl"

// The texts of the quest (sQTutorial2Step3Text).
const sQTutorial2Step3Text CQTUTORIAL2_EU_3::s_Text =
{
    "QTUTORIAL2_EU_3",
    "QTUTORIAL2_EU_2",
    "QTUTORIAL2_EU_4",
    "ITEM_EU_NECKLACE_01_A",
    "SN_CON_QTUTORIAL2_EU_3",
    "NPC_EU_ACCESSORY",
    "NPC_EU_ADVICE3",
    "SN_NPC_EU_ACCESSORY_QS",
    "SN_NPC_EU_ADVICE3_QS",
    {
        NULL,
        "SN_TALK_QTUTORIAL2_EU_3_01",
        "SN_TALK_QTUTORIAL2_EU_3_02",
        "SN_TALK_QTUTORIAL2_EU_3_03",
        "SN_TALK_QTUTORIAL2_EU_3_04",
        NULL,
        "SN_TALK_QTUTORIAL2_EU_3_06",
        "SN_TALK_QTUTORIAL2_EU_3_07",
        "SN_TALK_QTUTORIAL2_EU_3_08",
        "SN_TALK_QTUTORIAL2_EU_3_09",
    },
    {
        NULL,
        "SN_TALK_QTUTORIAL2_EU_4_01",
        "SN_TALK_QTUTORIAL2_EU_4_02",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        "SN_TALK_QTUTORIAL2_EU_4_08",
        NULL,
        "SN_TALK_QTUTORIAL2_EU_4_10",
    },
    1,
};

// sub_885490 (the dynamic initializer; template Q001): CBasicQuest::ctor with
// "QTUTORIAL2_EU_3", then the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_3, g_QTUTORIAL2_EU_3, "QTUTORIAL2_EU_3")

// sub_8859D0 (template Q035)
BOOL CQTUTORIAL2_EU_3::GiveHelmet(DWORD* pdwResult, IGObj* pPlayer)
{
    static const char* const s_apszHelmet[6] =
    {
        "ITEM_EU_M_CLOTHES_01_HA_A", "ITEM_EU_M_LIGHT_01_HA_A", "ITEM_EU_M_HEAVY_01_HA_A",
        "ITEM_EU_W_CLOTHES_01_HA_A", "ITEM_EU_W_LIGHT_01_HA_A", "ITEM_EU_W_HEAVY_01_HA_A",
    };
    return QuestScript::GiveArmorPiece(pdwResult, pPlayer, s_apszHelmet);
}

// The slots of the template (QTutorial2Step3.inl) for this quest.
template class CQTutorial2Step3<CQTUTORIAL2_EU_3>;
