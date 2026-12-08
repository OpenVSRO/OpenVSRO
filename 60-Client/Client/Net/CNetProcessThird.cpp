// CNetProcessThird.cpp: the third handler set of the game server's messages (see CNetProcessThird.h).
#include "CNetProcessThird.h"
#include "Client/GameGuide/CAlramGuideMgrWnd.h"
#include "Client/Skill/CIFMagicStateBoard.h"
#include "MsgStreamBuffer.h"
#include "Client/Interface/CGInterface.h"                // g_pCGInterface
#include "Client/CGlobalDataManager.h"         // g_GlobalDataManager: the item mall stock
#include "Client/Data/CShopItemStockQuantity.h"
#include "Client/CTextStringManager.h"         // g_TextStringManager
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/CIEventRuntimeObj.h"          // SetVisualState (packet 0x351E)
#include "BSLib/BSDebug.h"              // BSDebugOutput
#include "Client/Object/Character/CICPlayer.h"                  // g_pLocalPlayer
#include "Client/COS/CCOSDataMgr.h"
#include "Client/Item/CIFInventory.h"
#include "Client/Interface/CIFMainPopup.h"
#include "Client/Interface/Controls/CIFSlotWithHelp.h"
#include "Client/COS/CIFCOS.h"
#include "Client/BattleArena/CBattleArenaMgr.h"
#include "Client/BattleArena/CNIFBattleArenaRankWnd.h"
#include "Client/BattleArena/CNIFBattleArenaResultWnd.h"
#include "Client/BattleArena/CNIFBattleArenaScoreWnd.h"
#include "Client/Util/WStringFromQuotedLine.h"
#include "Client/COS/CIFCOSInventory.h"
#include "Client/Community/CNIFBlockWnd.h"
#include "Client/QuickSlot/CNIFUnderMenuBar.h"
#include "Client/Skill/BUF_CHARACTER_STATUS.h"          // the COS inventory buff stream
#include "Client/Util/StringConvert.h"               // MultiToWide
#include <stdio.h>                      // swprintf_s
#include "Client/Item/CSOItem.h"
#include "Client/CGame.h"                      // g_Game: the server clock
#include "Client/Data/CItemData.h"
#include "EngineCommon/MemPoolManager.h"   // MemCacheAlloc / MemCacheFree
#include <new>                          // placement new
#include <string.h>                     // memset
#include <time.h>                       // _mktime32
#include "Client/Interface/CNInterfaceResource.h"        // g_NInterfaceResource
#include "Client/Event/CNIFServerEvent.h"            // the server event window (0x34F2)
#include "Client/Sound/CGEffSoundBody.h"            // g_pSoundBody
#include "Client/Util/SOwnedTimerData.h"
#include "Client/Data/CSkillData.h"           // CSkillData::m_params
#include "Client/Data/CCharacterData.h"       // SCharacterRecord
#include <stdlib.h>                    // free
#include "Client/Community/CNIFConfirmReputation.h"
#include "Client/Party/CNIFSummonPartyUserWnd.h"
#include "Client/CGFXMainFrame.h"              // g_pMainFrame: the current process
#include "Client/CProcess.h"                   // DispatchToHandlers
#include "Client/Data/CCharacterDependentData.h"     // g_charDependentData: the training camp
#include "Client/Community/STrainingCampInfo.h"
#include "Client/Community/STrainingCampMember.h"
#include "Client/Community/CIFApprenticeShip.h"
#include "Client/Community/CIFMentorMatch.h"              // DeleteRegistrationIfCampFull
#include "Client/NPC/CIF_NPCWindow.h"
#include "Client/NPC/CIF_NPCTalk.h"
#include "Client/OpenMarket/CNIFOpenMarket.h"
#include "Client/OpenMarket/CNIFOpenMarketSearchWnd.h"
#include "Client/OpenMarket/CNIFOpenMarketRegistrationWnd.h"
#include "Client/OpenMarket/CNIFOpenMarketBalanceWnd.h"
#include "Client/OpenMarket/CNIFOpenMarketAlramWnd.h"
#include "Client/Interface/CNIFPageManager.h"
#include "Client/OpenMarket/SMarketEntry.h"
#include "Client/ItemMall/CIFNewItemMall.h"               // the history window ids
#include "Client/ItemMall/CNIFSilkBuyList.h"
#include "Client/ItemMall/CNIFSilkRecieveList.h"
#include "Client/Interface/Controls/CIFTimerWnd.h"
#include "Client/Item/CIFCompositeItemWnd.h"
#include "Client/Alchemy/CIFGrantMagicAttributeWnd.h"
#include "Client/Chat/CIFNotify.h"   // ShowNotification (0x7B3EB0)

// --- unported callees ---
// CIFMagicStateBoard (unported; interface panel 22): the skill / item state maps (the original passes
// the board in esi).

namespace
{
    const BYTE  STOCK_RESULT_OK         = 1;        // OnStockQuantityUpdate results
    const BYTE  STOCK_RESULT_ERROR      = 2;
    const BYTE  RESULT_OK               = 1;        // the result byte of most answers
    const BYTE  RESULT_ERROR            = 2;
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
    const int   CONTROL_MAGIC_STATE_BOARD = 22;     // CGInterface panel: CIFMagicStateBoard (0x799860)
    const int   INTERFACE_MESSAGE_ICON  = 4;        // CGInterface::SendMessageByType types
    const int   INTERFACE_MESSAGE_STATE = 5;
    const int   INTERFACE_MESSAGE_TICKET = 13;
    const WORD  ERROR_TRAINING_CAMP_WITH_VALUE = 0x681D;
    const BYTE  EVENT_OBJECT_STATE      = 16;
    const int   CONTROL_COS             = 120;      // CGInterface panels: CIFCOS
    const int   CONTROL_GRANT_MAGIC_ATTRIBUTE = 156;    // CIFGrantMagicAttributeWnd (0x7998C0)
    const int   EQUIPMENT_SLOT_COUNT    = 13;       // inventory slots of the messages count the equipment
    const BYTE  TIMED_EFFECT_KIND_COS   = 5;        // CSOItem::SetTimedEffect
    const DWORD TIMED_EFFECT_PARAM_COS  = 0x42435331;
    const DWORD TIMER_SLOT_EFFECT       = 16;       // CObjChild timers
    const DWORD TIMER_COS_EFFECT        = 1001;
    const int   INTERFACE_MESSAGE_ITEM_TIMER = 10;
    const DWORD ITEM_PARAM_CODE_THP     = 0x00706874;   // the timed item parameter codes (four characters)
    const DWORD ITEM_PARAM_CODE_PREU    = 0x70657275;
    const DWORD ITEM_PARAM_CODE_PRSU    = 0x70737275;
    const BYTE  REPUTATION_INFO_ENTRIES = 0;        // OnReputationInfo kinds
    const BYTE  REPUTATION_INFO_NOTICE  = 1;
    const DWORD REPUTATION_ENTRY_COUNT  = 2;
    const int   TEXT_REPUTATION_NOTICE  = 7206;
    const DWORD NIF_REPUTATION          = 166;      // CNInterfaceResource ids
    const DWORD NIF_SUMMON_PARTY_USER   = 214;
    const int   CONTROL_COMPOSITE_ITEM  = 36;       // CGInterface panel: CIFCompositeItemWnd (0x798D20)
    const WORD  MSG_ITEM_USE_ANSWER     = 0xB04C;
    const WORD  ERROR_TRAINING_CAMP_OPEN_WITH_VALUE = 0x681C;
    const DWORD MS_PER_MINUTE           = 60000;
    const int   INTERFACE_MESSAGE_CAMP_BUFF  = 7;   // CGInterface::SendMessageByType types
    const int   INTERFACE_MESSAGE_HONOR_BUFF = 8;
    const BYTE  CAMP_BUFF_STARTED_0     = 0;        // OnTrainingCampBuff kinds
    const BYTE  CAMP_BUFF_STARTED_1     = 1;
    const BYTE  CAMP_BUFF_ENDED_5       = 5;
    const BYTE  CAMP_BUFF_SAVED         = 7;
    const BYTE  CAMP_BUFF_ENDED_8       = 8;
    const BYTE  CAMP_BUFF_ENDED_9       = 9;
    const BYTE  CAMP_BUFF_ERROR         = 2;        // OnTrainingCampMemberBuffs
    const BYTE  COS_TYPE_ATTACK_PET     = 3;        // SCOSInfo::byType (inline test 0x99DD70)
    const BYTE  TIMED_EFFECT_PET_INVENTORY = 1;     // OnCosTimedEffectEnded: the pet inventory extension
    const BYTE  BLOCK_RESULT_OK         = 0;        // OnWhisperBlockResult results
    const BYTE  BLOCK_RESULT_NAME_EXISTS = 1;
    const BYTE  BLOCK_RESULT_NOT_ALLOWED = 2;
    const BYTE  BLOCK_RESULT_LIST_FULL  = 3;
    const BYTE  BLOCK_KIND_BLOCK        = 1;        // OnWhisperBlockResult kinds
    const BYTE  BLOCK_KIND_ADMIT        = 2;
    const int   COMMUNITY_CONTROL_BLOCK = 0x3B;     // the block window in the community tab window
    const int   INTERFACE_MESSAGE_FATIGUE = 9;      // CGInterface::SendMessageByType types
    const int   FATIGUE_MODE_FULL       = 0;        // OnFatigueTime modes (the state ids of message 9)
    const int   FATIGUE_MODE_HALF       = 1;
    const int   FATIGUE_MODE_NONE       = 2;
    const DWORD NIF_UNDER_MENU_BAR      = 175;      // CNInterfaceResource::GetInterface
    const DWORD NIF_ARENA_RANK          = 163;      // CNIFBattleArenaRankWnd
    const DWORD NIF_ARENA_RESULT        = 181;      // CNIFBattleArenaResultWnd
    const DWORD NIF_ARENA_SCORE         = 200;      // CNIFBattleArenaScoreWnd
    const UINT  CONTROL_NOTIFY          = 20;       // CGInterface panel: CIFNotify (inline 0x777BF0)
    const BYTE  ARENA_GUIDANCE_0        = 0x00;     // OnBattleArena kinds
    const BYTE  ARENA_GUIDANCE_1        = 0x01;
    const BYTE  ARENA_GUIDANCE_2        = 0x02;
    const BYTE  ARENA_JOINED            = 0x03;
    const BYTE  ARENA_SET_UP            = 0x04;
    const BYTE  ARENA_ENDED             = 0x05;
    const BYTE  ARENA_IGNORED_6         = 0x06;
    const BYTE  ARENA_IGNORED_7         = 0x07;
    const BYTE  ARENA_STARTED           = 0x08;
    const BYTE  ARENA_RESULT            = 0x09;
    const BYTE  ARENA_JOINING_B         = 0x0B;
    const BYTE  ARENA_JOINING_C         = 0x0C;
    const BYTE  ARENA_START_ALARM_5     = 0x0D;
    const BYTE  ARENA_START_ALARM_1     = 0x0E;
    const BYTE  ARENA_GUIDANCE_WAITING  = 0x0F;
    const BYTE  ARENA_IGNORED_16        = 0x10;
    const BYTE  ARENA_EXTENDED          = 0xFF;
    const WORD  ARENA_FLAG_SCORE_WAR    = 0x20;     // the guidance flags
    const WORD  ARENA_FLAG_FLAG_WAR     = 0x40;
    const BYTE  ARENA_JOIN_CANCELLED    = 2;        // ARENA_EXT_JOIN_RESULT kinds
    const BYTE  ARENA_EXT_JOIN_RESULT   = 0x00;     // OnBattleArenaExtended codes
    const BYTE  ARENA_EXT_ALREADY_JOINED = 0x02;
    const BYTE  ARENA_EXT_UNKNOWN_USER  = 0x03;
    const BYTE  ARENA_EXT_NOT_NOW       = 0x04;
    const BYTE  ARENA_EXT_LEVEL_ERROR   = 0x05;
    const BYTE  ARENA_EXT_GAME_CANCELLED = 0x06;
    const BYTE  ARENA_EXT_ENTRANCE_FAILED = 0x08;
    const BYTE  ARENA_EXT_ENTERED_ERROR = 0x09;
    const BYTE  ARENA_EXT_PARTY_CONDITION = 0x0B;
    const BYTE  ARENA_EXT_GUILD_CONDITION = 0x0C;
    const BYTE  ARENA_EXT_CONDITION     = 0x0D;
    const BYTE  ARENA_EXT_SCORE_ACQUIRED = 0x40;
    const BYTE  ARENA_EXT_RANKS         = 0x41;
    const BYTE  ARENA_EXT_FLAG_OUR_TEAM = 0x80;
    const BYTE  ARENA_EXT_FLAG_OTHER_TEAM = 0x81;
    const BYTE  ARENA_EXT_FLAG_COOLDOWN = 0x82;
    const BYTE  ARENA_EXT_FLAG_DROPPED  = 0x83;
    const BYTE  ARENA_EXT_FLAG_INSTALLED = 0x84;
    const BYTE  ARENA_EXT_PLAYER_PICKUP = 0x85;
    const BYTE  ARENA_EXT_PLAYER_PUTDOWN = 0x86;
    const BYTE  ARENA_EXT_SAFEZONE      = 0x87;
    const BYTE  ARENA_EXT_SCORES        = 0x88;
    const BYTE  ARENA_EXT_PICKUP_ERROR  = 0x89;
    const BYTE  ARENA_EXT_STARTED       = 0xF0;
    const BYTE  ARENA_EXT_END_GUIDANCE  = 0xF1;
    const BYTE  ARENA_EXT_REWARD_ERROR  = 0xF2;

    // The reputation window shows the reputation entries again (when it is open).
    void RefreshReputationWnd()
    {
        if ( g_NInterfaceResource.GetInterface(NIF_REPUTATION) )
            static_cast<CNIFConfirmReputation*>(g_NInterfaceResource.GetInterface(NIF_REPUTATION))->RefreshReputation();
    }

    // The arena texts: the text of szKey with its quotes resolved (0x8C7110).
    LWString ArenaText(const wchar_t* pszKey)
    {
        return WStringFromQuotedLine(g_TextStringManager.GetText(pszKey)->c_str());
    }

    void ShowArenaText(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(0, ArenaText(pszKey).c_str());
    }

    // The name of an arena type: 0 random match, 1 party, 2 guild, 3 job; empty for another.
    LWString ArenaTypeName(BYTE byType)
    {
        switch ( byType )
        {
        case 0: return ArenaText(L"UIIT_STT_ARENA_RANDOMMATCH");
        case 1: return ArenaText(L"UIIT_STT_ARENA_PARTY");
        case 2: return ArenaText(L"UIIT_STT_ARENA_GUILD");
        case 3: return ArenaText(L"UIIT_STT_ARENA_JOB");
        default: return LWString();
        }
    }

    CIFMagicStateBoard* MagicStateBoard()
    {
        return static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true));
    }

    // Result 2 carries a WORD text id shown as a system message of nType; other results nothing.
    void ShowResult2Error(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult != RESULT_ERROR )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }

    // Every result but 1 carries a WORD text id shown as a system message of nType.
    void ShowResultError(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult == RESULT_OK )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }

    // --- the open market handlers ---
    const DWORD NIF_OPEN_MARKET_WND     = 190;      // CNIFOpenMarket (the three pages)
    const DWORD NIF_OPEN_MARKET_ALARM   = 197;      // CNIFOpenMarketAlramWnd (inlined 0x7999A0)
    const int   GUIDE_OPEN_MARKET       = 198;      // the market guide of the alarm guide manager
    const int   OPEN_MARKET_MESSAGE_TYPE = 34;      // the system message type of the market errors
    const int   PAGE_GROUP_SIZE         = 4;        // page buttons per group of the page controls
    const BYTE  DETAIL_SEARCH_PAGE      = 0;        // OnOpenMarketItemDetail
    const BYTE  DETAIL_REGISTRATION_PAGE = 1;
    const BYTE  MARKET_STATE_ON_SALE    = 0;        // SMarketEntry::byState
    const BYTE  MARKET_STATE_SOLD       = 1;
    const BYTE  MARKET_STATE_EXPIRED    = 2;
    const BYTE  MARKET_STATE_DELETED    = 0xFF;     // only in OnOpenMarketEntryState
    const BYTE  MY_PAGE_PAGE_COUNT      = 5;        // the pages of the registration / settlement lists
    const DWORD TICKET_CAPACITY_SMALL   = 20;       // the registrations a consignment ticket allows
    const DWORD TICKET_CAPACITY_MEDIUM  = 30;
    const DWORD TICKET_CAPACITY_LARGE   = 50;
    const int   SECONDS_PER_DAY         = 86400;

    CNIFOpenMarket* GetOpenMarket()
    {
        return static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    }

    // The market errors: a WORD text id shown as a system message of type 34.
    void ShowOpenMarketError(CMsgStreamBuffer* pMsg)
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(OPEN_MARKET_MESSAGE_TYPE, wError, kSystemMessageColor, 0, 1);
    }

    // The alarm window (when open) rebuilds its lists from the market pages.
    void RebuildOpenMarketAlarm()
    {
        CNIFOpenMarketAlramWnd* pAlarmWnd = static_cast<CNIFOpenMarketAlramWnd*>(
            g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_ALARM));
        if ( pAlarmWnd )
            pAlarmWnd->RebuildMarketLists();
    }

    // The market icon blinks while the alarm guide manager shows the market guide.
    void BlinkOpenMarketIconOnGuide(CNIFOpenMarket* pMarket)
    {
        if ( static_cast<CAlramGuideMgrWnd*>(g_pCGInterface->GetAlarmGuideManager())->HasGuideWindow(GUIDE_OPEN_MARKET) )
            pMarket->StartIconBlink();
    }

    // A system line (type 0) from the text pszFormatKey with the name of item dwRefItemId.
    void ShowOpenMarketItemLine(const wchar_t* pszFormatKey, DWORD dwRefItemId)
    {
        const wchar_t* pszName = g_TextStringManager.GetText(
            g_GlobalDataManager.GetItemData(dwRefItemId)->strNameStrID)->c_str();
        wchar_t szLine[128];
        swprintf_s(szLine, 128, g_TextStringManager.GetText(pszFormatKey)->c_str(), pszName);
        g_pCGInterface->ShowSystemMessageByType(0, szLine);
    }

    // The same with the days left after the name.
    void ShowOpenMarketItemDaysLine(const wchar_t* pszFormatKey, DWORD dwRefItemId, int nDays)
    {
        const wchar_t* pszName = g_TextStringManager.GetText(
            g_GlobalDataManager.GetItemData(dwRefItemId)->strNameStrID)->c_str();
        wchar_t szLine[128];
        swprintf_s(szLine, 128, g_TextStringManager.GetText(pszFormatKey)->c_str(), pszName, nDays);
        g_pCGInterface->ShowSystemMessageByType(0, szLine);
    }

    // RegisterPacketHandlers: the table of the original, in its insert order (a NULL handler is one of
    // the original's handlers not ported yet; its address follows).
    struct SPacketHandlerEntry
    {
        WORD wOpcode;
        CNetProcessThird::PFN_PACKET_HANDLER pfnHandler;
    };
    const SPacketHandlerEntry kPacketHandlers[] =
    {
        { 0x3209, &CNetProcessThird::OnInterfaceIconSet },  // 0x898F80
        { 0x320A, &CNetProcessThird::OnInterfaceIconSet },  // 0x898FF0
        { 0x320B, &CNetProcessThird::OnInterfaceIconCleared },  // 0x899060
        { 0xB11A, &CNetProcessThird::OnSilkHistory },  // 0x8990C0
        { 0x3159, &CNetProcessThird::OnSkillStateAdded },  // 0x8992B0
        { 0x315A, &CNetProcessThird::OnSkipStateRecord },  // 0x899350
        { 0x315B, &CNetProcessThird::OnSkillStateRemoved },  // 0x8993B0
        { 0x315C, &CNetProcessThird::OnItemStateAdded },  // 0x899480
        { 0x315D, &CNetProcessThird::OnSkipThreeDwords },  // 0x8994E0
        { 0x315E, &CNetProcessThird::OnItemStateRemoved },  // 0x899530
        { 0x3161, &CNetProcessThird::OnSkillStateCount },  // 0x899420
        { 0xB15F, &CNetProcessThird::OnSkillStateUsed },  // 0x89B660
        { 0xB160, &CNetProcessThird::OnSkipResultB160 },  // 0x899580
        { 0x325C, &CNetProcessThird::OnCosTimedEffectAdded },  // 0x899CF0
        { 0x325D, &CNetProcessThird::OnCosTimedEffectDuration },  // 0x899E60
        { 0x325E, &CNetProcessThird::OnCosTimedEffectEnded },
        { 0xB121, &CNetProcessThird::OnStockQuantityUpdate },
        { 0xB30D, &CNetProcessThird::OnWhisperBlockResult },
        { 0xB168, &CNetProcessThird::OnResult2Error1 },  // 0x8995E0
        { 0xB470, &CNetProcessThird::OnTrainingCampOpened },  // 0x899630
        { 0x3C81, &CNetProcessThird::OnTrainingCampData },  // 0x8986C0
        { 0xB471, &CNetProcessThird::OnTrainingCampResult },  // 0x899730
        { 0xB472, &CNetProcessThird::OnResult2Error29ClearWait },  // 0x8997A0
        { 0xB473, &CNetProcessThird::OnResult2Error29 },  // 0x899800
        { 0xB474, &CNetProcessThird::OnResult2Error29 },  // 0x899850
        { 0xB475, &CNetProcessThird::OnResult2Error29 },  // 0x8998A0
        { 0xB476, &CNetProcessThird::OnResult2Error29 },  // 0x8998F0
        { 0xB477, &CNetProcessThird::OnTrainingCampNoticeUpdated },  // 0x899940
        { 0xB478, &CNetProcessThird::OnTrainingCampInvitations },
        { 0x3C80, &CNetProcessThird::OnTrainingCampEvent },  // 0x8A2110
        { 0x3C82, &CNetProcessThird::OnTrainingCampBuff },  // 0x89BCC0
        { 0x3C86, &CNetProcessThird::OnTrainingCampBuffTime },  // 0x89BF00
        { 0xB483, &CNetProcessThird::OnTrainingCampMemberBuffs },
        { 0x3C87, &CNetProcessThird::OnTrainingCampHonorBuff },  // 0x89BAE0
        { 0x3122, &CNetProcessThird::OnFatigueTime },
        { 0x34AA, &CNetProcessThird::OnItemGranted },  // 0x899F40
        { 0x325F, &CNetProcessThird::OnItemParamTimerStarted },  // 0x89A0D0
        { 0x3261, &CNetProcessThird::OnItemParamTimerEnded },  // 0x89A1A0
        { 0x34BE, &CNetProcessThird::OnServerDate },  // 0x89A250
        { 0x34D2, &CNetProcessThird::OnBattleArena },
        { 0xB4DF, &CNetProcessThird::OnReputationInfo },  // 0x89A310
        { 0xB4E0, &CNetProcessThird::OnReputationValues },  // 0x89A4C0
        { 0x34E1, &CNetProcessThird::OnEventIconState },  // 0x89A540
        { 0x34F2, &CNetProcessThird::OnServerEventMission },
        { 0xB519, &CNetProcessThird::OnPartySummonUsers },  // 0x89A590
        { 0x751A, &CNetProcessThird::OnPartySummonRequest },  // 0x89F010
        { 0xB51A, &CNetProcessThird::OnResultError35 },  // 0x89A6C0
        { 0xB51C, &CNetProcessThird::OnResult2Error13 },  // 0x89A710
        { 0xB51D, &CNetProcessThird::OnResultError1 },  // 0x89A760
        { 0x351E, &CNetProcessThird::OnEventObjectState },  // 0x89A7B0
        { 0xB50C, &CNetProcessThird::OnOpenMarketSearchResult },  // 0x89A820
        { 0xB50E, &CNetProcessThird::OnOpenMarketMyPage },  // 0x8A38A0
        { 0xB507, &CNetProcessThird::OnOpenMarketClosed },  // 0x89A9A0
        { 0xB508, &CNetProcessThird::OnOpenMarketRegistered },  // 0x8A31D0
        { 0xB509, &CNetProcessThird::OnOpenMarketWithdrawn },  // 0x89AA00
        { 0x350D, &CNetProcessThird::OnOpenMarketEntryState },  // 0x8A3470
        { 0xB506, &CNetProcessThird::OnOpenMarketItemDetail },  // 0x89AB50
        { 0xB50A, &CNetProcessThird::OnOpenMarketBought },  // 0x89AC00
        { 0xB50B, &CNetProcessThird::OnOpenMarketSettled },  // 0x89AD90
        { 0x3530, &CNetProcessThird::OnOpenMarketTicketBegin },  // 0x89AE80
        { 0x3531, &CNetProcessThird::OnOpenMarketTicketTime },  // 0x89AFA0
        { 0x3532, &CNetProcessThird::OnOpenMarketTicketEnd },  // 0x89B000
    };
    C_ASSERT(sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]) == 62);
}

// 0x8A4820
CNetProcessThird::CNetProcessThird()
    : m_pChunkStream(NULL)
{
    RegisterPacketHandlers();
    RegisterWithCurrentProcess(1);
    m_pChunkStream = new CMsgStreamBuffer();
}

// 0x89C2C0 (deleting 0x89C380)
CNetProcessThird::~CNetProcessThird()
{
    UnregisterFromCurrentProcess();
    delete m_pChunkStream;
}

// 0x8A4010
void CNetProcessThird::RegisterPacketHandlers()
{
    for ( size_t i = 0; i < sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]); ++i )
    {
        if ( !kPacketHandlers[i].pfnHandler )
            continue;
        m_hashHandlers.insert(LHashMap<WORD, PFN_PACKET_HANDLER>::Type::value_type(kPacketHandlers[i].wOpcode,
                                                                                   kPacketHandlers[i].pfnHandler));
    }
}

// 0x8A1B10
int CNetProcessThird::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type::iterator it = m_hashHandlers.find(pMsg->m_wMsgID);
    if ( it == m_hashHandlers.end() )
        return 0;
    (this->*(it->second))(pMsg);
    return 1;
}

// 0x8A1360 [0xB121]
void CNetProcessThird::OnStockQuantityUpdate(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == STOCK_RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        return;
    }
    if ( byResult != STOCK_RESULT_OK )
        return;
    WORD wGroupId = 0;
    BYTE byCount = 0;
    *pMsg >> wGroupId;
    *pMsg >> byCount;
    for ( int i = 0; i < byCount; ++i )
    {
        DWORD dwPackageId = 0;
        WORD  wQuantity = 0;
        *pMsg >> dwPackageId;
        *pMsg >> wQuantity;
        // Every stock record of the group and package (the whole map is walked; 0x8CB8F0 / 0x986DF0 inline).
        LMap<WORD, CShopItemStockQuantity*>::Type& mapStock = g_GlobalDataManager.m_mapStockQuantity;
        for ( LMap<WORD, CShopItemStockQuantity*>::Type::iterator it = mapStock.begin(); it != mapStock.end(); ++it )
        {
            SShopItemStockQuantity& stock = it->second->m_Data;
            if ( stock.wGroupID == wGroupId && stock.nPackageID == static_cast<int>(dwPackageId) )
                stock.wQuantity = wQuantity;
        }
    }
    g_pCGInterface->ToggleNewItemMallWnd(1);
}

// 0x898F80 [0x3209], 0x898FF0 [0x320A] (two copies)
void CNetProcessThird::OnInterfaceIconSet(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwValue = 0;
    DWORD dwId = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwValue;
    *pMsg >> dwId;
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_ICON, dwId, 1, dwValue, 0, 1, 0);
}

// 0x899060 [0x320B]
void CNetProcessThird::OnInterfaceIconCleared(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwId = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwId;
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_ICON, dwId, 0, 0, 0, 1, 0);
}

// 0x8990C0 [0xB11A]
void CNetProcessThird::OnSilkHistory(CMsgStreamBuffer* pMsg)
{
    BYTE byList = 0;
    BYTE byUnused = 0;
    BYTE byResult = 0;
    *pMsg >> byList;
    *pMsg >> byUnused;
    *pMsg >> byResult;
    if ( byResult )
        return;
    WORD wCount = 0;
    *pMsg >> wCount;
    DWORD dwAmount = 0;
    DWORD dwDate = 0;
    if ( byList == 1 )
    {
        CNIFSilkBuyList* pList = static_cast<CNIFSilkBuyList*>(
            g_NInterfaceResource.GetInterface(CIFNewItemMall::WINDOW_PURCHASE_HISTORY));   // 0x7D6E30 (inline)
        pList->m_mapRecords.clear();
        for ( WORD i = 0; i < wCount; ++i )
        {
            *pMsg >> dwAmount;
            *pMsg >> dwDate;
            pList->AddRecord(i, dwAmount, dwDate);
        }
        if ( !wCount )
            pList->ShowNotInquired();
        pList->UpdateScrollRange();
        pList->RefreshRows();
    }
    else
    {
        CNIFSilkRecieveList* pList = static_cast<CNIFSilkRecieveList*>(
            g_NInterfaceResource.GetInterface(CIFNewItemMall::WINDOW_RECEIVE_HISTORY));    // 0x7D6E20 (inline)
        pList->m_mapRecords.clear();
        for ( WORD i = 0; i < wCount; ++i )
        {
            *pMsg >> dwAmount;
            *pMsg >> dwDate;
            pList->AddRecord(i, dwAmount, dwDate, byList);
        }
        if ( !wCount )
            pList->ShowNotInquired();
        pList->UpdateScrollRange();
        pList->RefreshRows(byList);
    }
}

// 0x8992B0 [0x3159]
void CNetProcessThird::OnSkillStateAdded(CMsgStreamBuffer* pMsg)
{
    DWORD dwId = 0;
    DWORD dwValue = 0;
    DWORD dwKey = 0;
    BYTE  byCount = 0;
    *pMsg >> dwId;
    *pMsg >> dwValue;
    *pMsg >> dwKey;
    *pMsg >> byCount;
    MagicStateBoard()->AddSkillStateMapping(dwId, dwKey, byCount);
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_STATE, dwId, 1, dwValue, 0, 1, 0);
}

// 0x899350 [0x315A]: three DWORDs and a byte, dropped.
void CNetProcessThird::OnSkipStateRecord(CMsgStreamBuffer* pMsg)
{
    DWORD adwValue[3] = { 0, 0, 0 };
    BYTE  byValue = 0;
    *pMsg >> adwValue[0];
    *pMsg >> adwValue[1];
    *pMsg >> adwValue[2];
    *pMsg >> byValue;
}

// 0x8993B0 [0x315B]
void CNetProcessThird::OnSkillStateRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwId = 0;
    DWORD dwKey = 0;
    *pMsg >> dwId;
    *pMsg >> dwKey;
    MagicStateBoard()->RemoveSkillStateMapping(dwKey);
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_STATE, dwId, 0, 0, 0, 1, 0);
}

// 0x899420 [0x3161]
void CNetProcessThird::OnSkillStateCount(CMsgStreamBuffer* pMsg)
{
    DWORD dwFirst = 0;
    DWORD dwSecond = 0;
    *pMsg >> dwFirst;
    *pMsg >> dwSecond;
    MagicStateBoard()->RefreshSkillStateCount(dwFirst, dwSecond);
}

// 0x899480 [0x315C]
void CNetProcessThird::OnItemStateAdded(CMsgStreamBuffer* pMsg)
{
    DWORD dwId = 0;
    DWORD dwUnused = 0;
    DWORD dwKey = 0;
    *pMsg >> dwId;
    *pMsg >> dwUnused;
    *pMsg >> dwKey;
    MagicStateBoard()->AddItemStateMapping(dwId, dwKey);
}

// 0x8994E0 [0x315D]: three DWORDs, dropped.
void CNetProcessThird::OnSkipThreeDwords(CMsgStreamBuffer* pMsg)
{
    DWORD adwValue[3] = { 0, 0, 0 };
    *pMsg >> adwValue[0];
    *pMsg >> adwValue[1];
    *pMsg >> adwValue[2];
}

// 0x899530 [0x315E]
void CNetProcessThird::OnItemStateRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwKey = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwKey;
    MagicStateBoard()->RemoveItemStateMapping(dwKey);
}

// 0x899580 [0xB160]: result 1 two DWORDs, 2 a byte; all dropped.
void CNetProcessThird::OnSkipResultB160(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
        *pMsg >> dwValue;
    }
    else if ( byResult == RESULT_ERROR )
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
    }
}

// 0x8995E0 [0xB168]
void CNetProcessThird::OnResult2Error1(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 1);
}

// 0x899730 [0xB471]: result 2 an error (29); the error 0x681D carries a DWORD (dropped).
void CNetProcessThird::OnTrainingCampResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != RESULT_ERROR )
        return;
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
    if ( wError == ERROR_TRAINING_CAMP_WITH_VALUE )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
    }
}

// 0x8997A0 [0xB472]: result 2 clears the interface wait flag (+0x509) and shows the error (29).
void CNetProcessThird::OnResult2Error29ClearWait(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != RESULT_ERROR )
        return;
    g_pCGInterface->m_by509 = 0;                // inline setter 0x777BD0
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
}

// 0x899800 [0xB473], 0x899850 [0xB474], 0x8998A0 [0xB475], 0x8998F0 [0xB476] (four copies)
void CNetProcessThird::OnResult2Error29(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 29);
}

// 0x899940 [0xB477]: result 1 the training camp notice was updated, 2 an error (29).
void CNetProcessThird::OnTrainingCampNoticeUpdated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_TC_COMMON_KNOW_REMIND_UPDATE"));
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x89A540 [0x34E1]: 1 shows the icon of window 158, 0 hides it and empties the global data map +0x764.
void CNetProcessThird::OnEventIconState(CMsgStreamBuffer* pMsg)
{
    BYTE byState = 0;
    *pMsg >> byState;
    if ( byState == 1 )
    {
        g_pCGInterface->ToggleModeGuideIcon(1);
    }
    else if ( byState == 0 )
    {
        g_pCGInterface->ToggleModeGuideIcon(0);
        g_GlobalDataManager.ClearEntryMap764();
    }
}

// 0x89A6C0 [0xB51A]
void CNetProcessThird::OnResultError35(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 35);
}

// 0x89A710 [0xB51C]
void CNetProcessThird::OnResult2Error13(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 13);
}

// 0x89A760 [0xB51D]
void CNetProcessThird::OnResultError1(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 1);
}

// 0x89A7B0 [0x351E]: kind 16 sets the state of an event object.
void CNetProcessThird::OnEventObjectState(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byKind = 0;
    BYTE  byState = 0;
    *pMsg >> dwGID;
    *pMsg >> byKind;
    *pMsg >> byState;
    if ( byKind != EVENT_OBJECT_STATE )
        return;
    if ( CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID) )
        static_cast<CIEventRuntimeObj*>(pObject)->SetVisualState(byState);   // no kind check (original)
}

// 0x89A9A0 [0xB507]: result 1 the open market interaction closed (a trace), 2 an error (34).
void CNetProcessThird::OnOpenMarketClosed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment closed _ interaction closed -Close-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xc1\xbe\xb7\xe1 _ \xc0\xce\xc5\xcd\xb7\xba\xbc\xc7 \xc1\xbe\xb7\xe1 -Close-");
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(34, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x89AFA0 [0x3531]: the time of a consignment ticket item.
void CNetProcessThird::OnOpenMarketTicketTime(CMsgStreamBuffer* pMsg)
{
    // "consignment paid item update -TicketTimeUpdate-" (EUC-KR)
    BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xc0\xaf\xb7\xe1 \xbe\xc6\xc0\xcc\xc5\xdb \xbe\xf7\xb5\xa5\xc0\xcc\xc6\xae -TicketTimeUpdate-");
    DWORD dwId = 0;
    DWORD dwValue = 0;
    *pMsg >> dwId;
    *pMsg >> dwValue;
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_TICKET, dwId, 1, dwValue, 0, 1, 0);
}

// 0x89A820 [0xB50C]: a page of search results.
void CNetProcessThird::OnOpenMarketSearchResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CNIFOpenMarketSearchWnd* pSearchWnd = GetOpenMarket()->m_pSearchWnd;
    if ( byResult == RESULT_OK )
    {
        // "consignment search -Search-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xb0\xcb\xbb\xf6 -Search-");
        BYTE byRowCount = 0;
        BYTE byPageCount = 0;
        *pMsg >> byRowCount;
        *pMsg >> byPageCount;
        if ( !byPageCount )
            return;
        pSearchWnd->ResizePages(byPageCount);
        BYTE byCurrentPage = pSearchWnd->GetCurrentPage();
        pSearchWnd->SetPageCount(byPageCount);

        // The page control gets the number of pages left in the last group (not the page count) when
        // the current page lies in a partly filled last group of four.
        BYTE byShownPageCount = byPageCount;
        int nPageNumber = byCurrentPage + 1;
        if ( nPageNumber >= PAGE_GROUP_SIZE && byPageCount % PAGE_GROUP_SIZE != 0
             && nPageNumber % PAGE_GROUP_SIZE != 0
             && (BYTE)(nPageNumber / PAGE_GROUP_SIZE) == byPageCount / PAGE_GROUP_SIZE )
            byShownPageCount = byPageCount % PAGE_GROUP_SIZE;
        CNIFPageManager* pPageManager = pSearchWnd->m_pPageManager;     // inlined 0x5E7900
        pPageManager->SetPages(byCurrentPage, byShownPageCount);
        pPageManager->SetVisible(1);
        pPageManager->LayoutButtons(CNIFPageManager::ALIGN_CENTER);

        if ( !pSearchWnd->GetCurrentPageEntryCount() )
        {
            for ( int nRow = 1; nRow <= byRowCount; ++nRow )
                pSearchWnd->AddSearchResultRow(pMsg, nRow);
        }
        pSearchWnd->RefreshPage(0);
        pSearchWnd->SetSearchPending(0);
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x89AA00 [0xB509]: registrations withdrawn.
void CNetProcessThird::OnOpenMarketWithdrawn(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment registration cancel info update -PutOut-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xb5\xee\xb7\xcf\xc3\xeb\xbc\xd2 \xc1\xa4\xba\xb8 \xb0\xbb\xbd\xc5 -PutOut-");
        BYTE byCount = 0;
        *pMsg >> byCount;
        CNIFOpenMarketRegistrationWnd* pRegistrationWnd = GetOpenMarket()->m_pRegistrationWnd;
        if ( !byCount )
            return;
        // (The original also constructs and destroys an unused local CSOItem here.)
        for ( ; byCount; --byCount )
            pRegistrationWnd->OnEntryRemoved(pMsg);
        RebuildOpenMarketAlarm();
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x89AB50 [0xB506]: the item of a search result or of a registration changed.
void CNetProcessThird::OnOpenMarketItemDetail(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment item detail info -Detail-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xbe\xc6\xc0\xcc\xc5\xdb \xbb\xf3\xbc\xbc\xc1\xa4\xba\xb8 -Detail-");
        CNIFOpenMarket* pMarket = GetOpenMarket();
        CNIFOpenMarketSearchWnd* pSearchWnd = pMarket->m_pSearchWnd;
        CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
        BYTE byPage = 0;
        *pMsg >> byPage;
        if ( byPage == DETAIL_SEARCH_PAGE )
            pSearchWnd->UpdateEntryItem(pMsg);
        else if ( byPage == DETAIL_REGISTRATION_PAGE )
            pRegistrationWnd->UpdateEntryItem(pMsg);
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x89AC00 [0xB50A]: the purchase succeeded.
void CNetProcessThird::OnOpenMarketBought(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment item purchase -BuyItem-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xbe\xc6\xc0\xcc\xc5\xdb \xb1\xb8\xc0\xd4 -BuyItem-");
        CNIFOpenMarketSearchWnd* pSearchWnd = GetOpenMarket()->m_pSearchWnd;
        SMarketEntry& entry = CNIFOpenMarketSearchWnd::s_buyEntry;
        *pMsg >> entry.dwId;
        *pMsg >> entry.byItemSlot;
        entry.item.Read(pMsg, 1);
        ShowOpenMarketItemLine(L"UIIT_STT_OPEN_MARKET_SELL_COMMODITY", entry.item.GetRefItemId());   // 0xDDD618
        if ( pSearchWnd )
            pSearchWnd->OnBuySucceeded();
        else
            CNIFOpenMarketSearchWnd::ShowBoughtItem();
        RebuildOpenMarketAlarm();
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x89AD90 [0xB50B]: settled entries leave the settlement page.
void CNetProcessThird::OnOpenMarketSettled(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment item settlement -Receipt-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xbe\xc6\xc0\xcc\xc5\xdb \xc1\xa4\xbb\xea -Receipt-");
        CNIFOpenMarketBalanceWnd* pBalanceWnd = GetOpenMarket()->m_pBalanceWnd;
        BYTE byCount = 0;
        *pMsg >> byCount;
        for ( ; byCount; --byCount )
        {
            DWORD dwId = 0;
            *pMsg >> dwId;
            pBalanceWnd->RemoveEntry(dwId);
        }
        pBalanceWnd->UpdateTotalsTexts();
        pBalanceWnd->RefreshPage(0);
        RebuildOpenMarketAlarm();
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x89AE80 [0x3530]: a consignment ticket item started.
void CNetProcessThird::OnOpenMarketTicketBegin(CMsgStreamBuffer* pMsg)
{
    // "consignment paid item use -TicketTimeBegin-" (EUC-KR)
    BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xc0\xaf\xb7\xe1 \xbe\xc6\xc0\xcc\xc5\xdb\xbb\xe7\xbf\xeb -TicketTimeBegin-");
    DWORD dwRefItemId = 0;
    DWORD dwValue = 0;
    *pMsg >> dwRefItemId;
    *pMsg >> dwValue;
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_TICKET, dwRefItemId, 1, dwValue, 0, 1, 0);
    g_pCGInterface->ShowOpenMarketIcon(1);
    CNIFOpenMarket* pMarket = GetOpenMarket();
    CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
    CNIFOpenMarketBalanceWnd* pBalanceWnd = pMarket->m_pBalanceWnd;
    pMarket->SetAlarmPending(1);

    // The ticket's Param2 is the number of registrations it allows.
    DWORD dwCapacity = g_GlobalDataManager.GetItemData(dwRefItemId)->adwParamType[1];
    if ( dwCapacity != TICKET_CAPACITY_SMALL && dwCapacity != TICKET_CAPACITY_MEDIUM
         && dwCapacity != TICKET_CAPACITY_LARGE )
        return;
    pRegistrationWnd->SetEntryCount((BYTE)dwCapacity);
    pRegistrationWnd->m_pPageManager->LayoutButtons(CNIFPageManager::ALIGN_CENTER);    // inlined 0x5DCAC0
    pBalanceWnd->SetEntryCount((BYTE)dwCapacity);
    pBalanceWnd->m_pPageManager->LayoutButtons(CNIFPageManager::ALIGN_CENTER);         // inlined 0x5D3FB0
}

// 0x89B000 [0x3532]: the consignment ticket ended.
void CNetProcessThird::OnOpenMarketTicketEnd(CMsgStreamBuffer* pMsg)
{
    // "consignment paid item end -TicketTimeEnd-" (EUC-KR)
    BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xc0\xaf\xb7\xe1 \xbe\xc6\xc0\xcc\xc5\xdb \xc1\xbe\xb7\xe1 -TicketTimeEnd-");
    DWORD dwRefItemId = 0;
    *pMsg >> dwRefItemId;
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_TICKET, dwRefItemId, 0, 0, 0, 1, 0);
    g_pCGInterface->ShowOpenMarketIcon(0);
    CNIFOpenMarket* pMarket = GetOpenMarket();
    CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
    CNIFOpenMarketBalanceWnd* pBalanceWnd = pMarket->m_pBalanceWnd;
    pMarket->SetAlarmPending(0);

    pRegistrationWnd->m_pPageManager->SetVisible(0);
    pRegistrationWnd->m_byCurrentPage = 0;                  // inlined 0x5DCAB0
    pRegistrationWnd->m_pPageManager->SelectPage(0);
    pRegistrationWnd->RefreshPage(0);

    pBalanceWnd->m_pPageManager->SetVisible(0);
    pBalanceWnd->m_byCurrentPage = 0;                       // inlined 0x5D3FA0
    pBalanceWnd->m_pPageManager->SelectPage(0);
    pBalanceWnd->RefreshPage(0);
    RebuildOpenMarketAlarm();
}

// 0x8A31D0 [0xB508]: items registered.
void CNetProcessThird::OnOpenMarketRegistered(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment registration info update -PutOn-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xb5\xee\xb7\xcf \xc1\xa4\xba\xb8 \xb0\xbb\xbd\xc5 -PutOn-");
        BYTE byCount = 0;
        *pMsg >> byCount;
        if ( !byCount )
            return;
        CNIFOpenMarketRegistrationWnd* pRegistrationWnd = GetOpenMarket()->m_pRegistrationWnd;
        BYTE byRowNumber = pRegistrationWnd->RecountEntries();
        do
        {
            ++byRowNumber;
            BYTE byItemSlot = 0;
            BYTE byState = 0;
            DWORD dwId = 0;
            DWORD dwRefItemId = 0;
            __int64 n64Deposit = 0;
            __int64 n64Commission = 0;
            __time32_t tExpire = 0;
            *pMsg >> byItemSlot;
            *pMsg >> byState;
            *pMsg >> dwId;
            *pMsg >> dwRefItemId;
            *pMsg >> n64Deposit;
            *pMsg >> n64Commission;
            *pMsg >> tExpire;

            SMarketEntry entry;
            entry.dwId = dwId;
            entry.byState = byState;
            entry.dwRefItemId = dwRefItemId;
            entry.n64Deposit = n64Deposit;
            entry.n64Commission = n64Commission;
            entry.tExpire = tExpire;
            BYTE byInventorySlot = (BYTE)(byItemSlot - EQUIPMENT_SLOT_COUNT);
            entry.byItemSlot = byInventorySlot;
            pRegistrationWnd->AddEntry(entry, byRowNumber);
            pRegistrationWnd->UpdateTotalDepositText();

            // The registered item leaves its inventory slot, which stays enabled.
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            CSOItem* pItem = pInventory->GetItemAt(byInventorySlot);
            pItem->m_bValid = 0;
            pInventory->RefreshSlot(byInventorySlot, pItem);
            pInventory->SetSlotEnabled(byInventorySlot, 1);
        }
        while ( --byCount );
        pRegistrationWnd->RefreshPage(0);
        RebuildOpenMarketAlarm();
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x8A3470 [0x350D]: registrations changed state.
void CNetProcessThird::OnOpenMarketEntryState(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    if ( !byCount )
        return;
    // "consignment item notice info present -Notice-" (EUC-KR)
    BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xbe\xc6\xc0\xcc\xc5\xdb \xb3\xeb\xc6\xbd\xc1\xa4\xba\xb8\xc0\xd6\xc0\xbd -Notice-");
    CNIFOpenMarket* pMarket = GetOpenMarket();
    CNIFOpenMarketBalanceWnd* pBalanceWnd = pMarket->m_pBalanceWnd;
    CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
    pRegistrationWnd->RecountEntries();
    do
    {
        DWORD dwId = 0;
        DWORD dwRefItemId = 0;
        BYTE byState = 0;
        __time32_t tExpire = 0;
        *pMsg >> dwId;
        *pMsg >> dwRefItemId;
        *pMsg >> byState;
        *pMsg >> tExpire;

        // (The original fills a second, balance-page entry with the same fields and never uses it.)
        SMarketEntry entry;
        entry.dwId = dwId;
        entry.byState = byState;
        entry.dwRefItemId = dwRefItemId;
        entry.tExpire = tExpire;
        bool bChanged = true;
        switch ( byState )
        {
        case MARKET_STATE_SOLD:
            ShowOpenMarketItemLine(L"UIIT_STT_OPEN_MARKET_SELL", dwRefItemId);              // 0xDDE5E0
            BlinkOpenMarketIconOnGuide(pMarket);
            pRegistrationWnd->MoveEntryToBalance(entry);
            pRegistrationWnd->RefreshPage(0);
            pBalanceWnd->RefreshPage(0);
            pBalanceWnd->UpdateTotalsTexts();
            break;
        case MARKET_STATE_EXPIRED:
            ShowOpenMarketItemLine(L"UIIT_STT_OPEN_MARKET_SELL_TIME_OVER", dwRefItemId);    // 0xDDE618
            BlinkOpenMarketIconOnGuide(pMarket);
            pRegistrationWnd->UpdateEntry(entry);
            pRegistrationWnd->RefreshPage(0);
            break;
        case MARKET_STATE_DELETED:
            ShowOpenMarketItemLine(L"UIIT_STT_OPEN_MARKET_ITEM_DELETE", dwRefItemId);       // 0xDDE660
            pRegistrationWnd->MoveEntryToBalance(entry);
            pRegistrationWnd->RefreshPage(0);
            pBalanceWnd->RemoveEntry(dwId);
            pBalanceWnd->RefreshPage(0);
            break;
        default:
            bChanged = false;
            break;
        }
        if ( bChanged )
            RebuildOpenMarketAlarm();
    }
    while ( --byCount );
}

// 0x8A38A0 [0xB50E]: the own registrations and settlements.
void CNetProcessThird::OnOpenMarketMyPage(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment item info update -MyPage-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xbe\xc6\xc0\xcc\xc5\xdb \xc1\xa4\xba\xb8 \xb0\xbb\xbd\xc5 -MyPage-");
        BYTE byCount = 0;
        *pMsg >> byCount;
        CNIFOpenMarket* pMarket = GetOpenMarket();
        CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
        CNIFOpenMarketBalanceWnd* pBalanceWnd = pMarket->m_pBalanceWnd;
        pRegistrationWnd->ResizePages(MY_PAGE_PAGE_COUNT);
        pBalanceWnd->ResizePages(MY_PAGE_PAGE_COUNT);

        DWORD dwRegistrationRow = 0;
        DWORD dwBalanceRow = 0;
        for ( int nEntry = 0; nEntry < byCount; ++nEntry )
        {
            DWORD dwId = 0;
            BYTE byState = 0;
            DWORD dwRefItemId = 0;
            DWORD dwQuantity = 0;
            __int64 n64Price = 0;
            __int64 n64Deposit = 0;
            __int64 n64Commission = 0;
            __time32_t tExpire = 0;
            *pMsg >> dwId;
            *pMsg >> byState;
            *pMsg >> dwRefItemId;
            *pMsg >> dwQuantity;
            *pMsg >> n64Price;
            *pMsg >> n64Deposit;
            *pMsg >> n64Commission;
            *pMsg >> tExpire;

            // The whole days left of the sale (server time).
            struct tm tmNow;
            memset(&tmNow, 0, sizeof(tmNow));
            tmNow.tm_isdst = 1;
            g_Game.GetCurrentServerTime(&tmNow);
            int nDaysLeft = (int)(tExpire - _mktime32(&tmNow)) / SECONDS_PER_DAY;

            bool bTargetMissing = (byState == MARKET_STATE_SOLD) ? !pBalanceWnd : !pRegistrationWnd;
            if ( byState > MARKET_STATE_EXPIRED )
                continue;
            if ( bTargetMissing )
            {
                g_pCGInterface->ShowSystemMessageByType(0, L"ERROR - pOpenMarketRegistrationWnd != NULL");  // 0xDDE6D0
                continue;
            }

            SMarketEntry entry;
            entry.dwId = dwId;
            entry.byState = byState;
            entry.dwRefItemId = dwRefItemId;
            entry.dwQuantity = dwQuantity;
            entry.n64Deposit = n64Deposit;
            entry.n64Commission = n64Commission;
            entry.tExpire = tExpire;
            entry.n64Price = n64Price;
            if ( byState == MARKET_STATE_ON_SALE )
            {
                pRegistrationWnd->AddEntry(entry, ++dwRegistrationRow);
                continue;
            }
            if ( byState == MARKET_STATE_SOLD )
            {
                pBalanceWnd->AddEntry(entry, ++dwBalanceRow);
                ShowOpenMarketItemLine(L"UIIT_STT_OPEN_MARKET_SELL", dwRefItemId);          // 0xDDE5E0
            }
            else
            {
                pRegistrationWnd->AddEntry(entry, ++dwRegistrationRow);
                ShowOpenMarketItemLine(L"UIIT_STT_OPEN_MARKET_SELL_TIME_OVER", dwRefItemId); // 0xDDE618
            }
            BlinkOpenMarketIconOnGuide(pMarket);
            // A warning 10, 5, 2 and 1 days before the entry is deleted.
            if ( nDaysLeft == 10 || nDaysLeft == 5 || nDaysLeft == 2 || nDaysLeft == 1 )
            {
                ShowOpenMarketItemDaysLine(L"UIIT_STT_OPEN_MARKET_DELETE_WARNING", dwRefItemId, nDaysLeft); // 0xDDE728
                BlinkOpenMarketIconOnGuide(pMarket);
            }
        }
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowOpenMarketError(pMsg);
    }
}

// 0x899CF0 [0x325C]: a timed effect of a COS (its item in the inventory and the COS window follow);
// the COS object's timer 1001 restarts.
void CNetProcessThird::OnCosTimedEffectAdded(CMsgStreamBuffer* pMsg)
{
    DWORD dwCosId = 0;
    DWORD dwEffectId = 0;
    int   nSeconds = 0;
    BYTE  byValue = 0;
    *pMsg >> dwCosId;
    *pMsg >> dwEffectId;
    *pMsg >> nSeconds;
    *pMsg >> byValue;
    CIGIDObject* pCosObject = CIGIDObject::GetGidObject(dwCosId);
    if ( !pCosObject || nSeconds <= 0 )
        return;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    CSOItem* pCosItem = pInventory->FindItemByCosUniqueId(dwCosId);
    if ( pCos )
    {
        pCos->AddTimedEntry(dwEffectId, byValue, nSeconds);
        if ( pCosItem )
        {
            pCosItem->SetTimedEffect(TIMED_EFFECT_KIND_COS, dwEffectId, 1000 * nSeconds, TIMED_EFFECT_PARAM_COS, byValue);
            if ( CIFSlotWithHelp* pSlot = g_pCGInterface->GetMainPopup()->GetInventory()->GetSlotWnd(pCosItem->GetSlot()) )
                pSlot->AddTimer(TIMER_SLOT_EFFECT, 1000);
        }
        if ( CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true)) )
        {
            DWORD dwShownCos = 0;
            if ( *pCosWnd->GetCosId(&dwShownCos) == dwCosId && pCosWnd->GetInfoWnd() )
                pCosWnd->GetInfoWnd()->BuildStatusSlots();
        }
    }
    pCosObject->AddTimer(TIMER_COS_EFFECT, 1000);
}

// 0x89F710 [0x325E]: a timed effect of a COS ended: a pet-inventory extension (kind 1, not on an attack
// pet) gives its extra slots back, the effect and the first cooldown are dropped and the COS window
// follows.
void CNetProcessThird::OnCosTimedEffectEnded(CMsgStreamBuffer* pMsg)
{
    DWORD dwCosId = 0;
    DWORD dwItemId = 0;
    BYTE  byValue = 0;
    *pMsg >> dwCosId;
    *pMsg >> dwItemId;
    *pMsg >> byValue;
    if ( !CIGIDObject::GetGidObject(dwCosId) )
        return;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( !pCos )
        return;

    if ( pCos->byType != COS_TYPE_ATTACK_PET && byValue == TIMED_EFFECT_PET_INVENTORY )   // inline 0x99DD70
    {
        CItemData* pItem = g_GlobalDataManager.FindItemDataOnDemand(dwItemId);
        if ( !pItem->GetExtra() )
            return;
        BUF_CHARACTER_STATUS* pBuff = static_cast<BUF_CHARACTER_STATUS*>(
            pItem->GetExtra()->FindStream(TIMED_EFFECT_PARAM_COS, s_strBufStatusIncInventorySize));
        if ( !pBuff )
            return;
        pCos->dwItemCount -= pBuff->m_vecStatus[0];
    }
    pCos->RemoveTimedEntry(byValue);
    pCos->RemoveCooldown(0, 0);

    CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
    if ( !pCosWnd )
        return;
    DWORD dwShownCos = 0;
    if ( *pCosWnd->GetCosId(&dwShownCos) != dwCosId )
        return;
    if ( pCosWnd->GetInfoWnd() )
        pCosWnd->GetInfoWnd()->ClearStatusSlots();
    if ( pCosWnd->GetInventoryWnd() )
        pCosWnd->GetInventoryWnd()->SetPet(dwCosId);
}

// 0x89C3A0 [0xB30D]: the answer of a whisper block request: result 0 the block window follows (kind 1
// blocked / 2 admitted, with a system message), results 1 .. 3 an error text.
void CNetProcessThird::OnWhisperBlockResult(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    BYTE byResult = 0;
    *pMsg >> byKind;
    *pMsg >> byResult;
    switch ( byResult )
    {
    case BLOCK_RESULT_OK:
    {
        LString  strName;
        LWString strWideName;
        *pMsg >> strName;
        MultiToWide(strName.c_str(), &strWideName);
        // 0x58EEB0: the block window, child 0x3B of the community tab window.
        CNIFWnd* pCommunityTab = static_cast<CNIFWnd*>(g_pCGInterface->GetCommunityTabWnd());
        CNIFBlockWnd* pBlockWnd = static_cast<CNIFBlockWnd*>(pCommunityTab->FindChildById(COMMUNITY_CONTROL_BLOCK));
        pBlockWnd->OnServerBlockResult(byKind, &strWideName);
        const wchar_t* pszFormat = NULL;
        if ( byKind == BLOCK_KIND_BLOCK )
            pszFormat = g_TextStringManager.GetText(L"UIIT_MSG_CHAT_WHISPER_BLOCK")->c_str();
        else if ( byKind == BLOCK_KIND_ADMIT )
            pszFormat = g_TextStringManager.GetText(L"UIIT_MSG_CHAT_WHISPER_ADMISSION")->c_str();
        if ( pszFormat )
        {
            wchar_t szText[256];
            swprintf_s(szText, 256, pszFormat, strWideName.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        break;
    }
    case BLOCK_RESULT_NAME_EXISTS:
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_COSPETERR_PETNAME_SUMENESS")->c_str());
        break;
    case BLOCK_RESULT_NOT_ALLOWED:
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_ALIAS_ACTION_ERR_NOTALLOW")->c_str());
        break;
    case BLOCK_RESULT_LIST_FULL:
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_BLOCKMAN_DELETE_LISTFULL")->c_str());
        break;
    default:
        // Result 4: a Korean debug text into the no-op trace nullsub_1 (0x49D620).
        break;
    }
}

// 0x89C620 [0xB478]: result 1 the training camp invitations (the honor rank window opens), 2 an error (29).
void CNetProcessThird::OnTrainingCampInvitations(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        LString  strName;
        LString  strText;
        LWString strWideName;
        LWString strWideText;
        g_charDependentData.ClearInvitations();
        BYTE byCount = 0;
        *pMsg >> byCount;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            DWORD dwValue00 = 0;
            BYTE  byValue04 = 0;
            BYTE  byValue24 = 0;
            BYTE  byValue25 = 0;
            DWORD dwValue28 = 0;
            *pMsg >> dwValue00;
            *pMsg >> byValue04;
            *pMsg >> strName;
            *pMsg >> byValue24;
            *pMsg >> byValue25;
            *pMsg >> dwValue28;
            *pMsg >> strText;
            MultiToWide(strName.c_str(), &strWideName);
            MultiToWide(strText.c_str(), &strWideText);
            g_charDependentData.AddInvitation(dwValue00, byValue04, strWideName, byValue24, byValue25,
                                              dwValue28, strWideText);
        }
        g_pCGInterface->ToggleApprenticeShipHonorRankWnd(1);
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x89B7B0 [0xB483]: the training camp member buffs (interface message 8): kind 0 started (a notice
// for another member's buff), 1 restored, 2 an error, 5 / 8 / 9 ended.
void CNetProcessThird::OnTrainingCampMemberBuffs(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    BYTE  byCount = 0;
    DWORD dwMinutes = 0;
    DWORD dwKey = 0;
    DWORD dwValue = 0;
    switch ( byKind )
    {
    case CAMP_BUFF_STARTED_0:
    {
        // The time is not reset per entry: an entry of 0 minutes reuses the time before (as the original).
        DWORD dwTimeMs = 0;
        *pMsg >> byCount;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            *pMsg >> dwMinutes;
            *pMsg >> dwKey;
            *pMsg >> dwValue;
            if ( dwMinutes )
                dwTimeMs = MS_PER_MINUTE * dwMinutes;
            // (The original also passes the minutes, which the function does not read.)
            g_charDependentData.AddTrainingCampMemberValue(dwKey, dwValue);
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_HONOR_BUFF, dwKey, 1, dwTimeMs + 1, 0, 1, 0);
            STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByKey(dwKey);
            if ( pMember && !(pMember->strName == g_pLocalPlayer->GetCharName()) )   // inline 0x989D20
                g_pCGInterface->ShowSystemMessageFormat(0, g_TextStringManager.GetText(L"UIIT_MSG_TC_RECIEVE_BUFF")->c_str(),
                                                        pMember->strName.c_str());
        }
        break;
    }
    case CAMP_BUFF_STARTED_1:
        *pMsg >> byCount;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            *pMsg >> dwMinutes;
            *pMsg >> dwKey;
            *pMsg >> dwValue;
            if ( dwMinutes )
            {
                g_charDependentData.AddTrainingCampMemberValue(dwKey, dwValue);
                g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_HONOR_BUFF, dwKey, 1,
                                              MS_PER_MINUTE * dwMinutes, 0, 1, 0);
            }
        }
        break;
    case CAMP_BUFF_ERROR:
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_TC_PASS_ERROR")->c_str());
        break;
    case CAMP_BUFF_ENDED_5:
    case CAMP_BUFF_ENDED_8:
    case CAMP_BUFF_ENDED_9:
        *pMsg >> byCount;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            *pMsg >> dwMinutes;
            *pMsg >> dwKey;
            *pMsg >> dwValue;
            if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_HONOR_BUFF, dwKey) )
            {
                g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_HONOR_BUFF, dwKey, 0, 0, 0, 1, 0);
                g_charDependentData.EraseTrainingCampValue(dwKey);
            }
        }
        break;
    default:
        break;
    }
}

// 0x8999B0 [0x3122]: the play time of the fatigue system (Vietnam): the window of hours [start, end)
// splits it into full (100%), half (50%) and no (0%) reward; the state icon (interface message 9) and
// the mode tooltip of the under menu bar follow.
void CNetProcessThird::OnFatigueTime(CMsgStreamBuffer* pMsg)
{
    // Function statics of the original (0xEEC004 / 0xEEC005, guard 0xEEC008).
    static BYTE s_byStartHour = 0;
    static BYTE s_byEndHour = 0;

    WORD wPlayTime = 0;
    BYTE byStartHour = 0;
    BYTE byEndHour = 0;
    *pMsg >> wPlayTime;
    *pMsg >> byStartHour;
    *pMsg >> byEndHour;
    if ( byStartHour && byEndHour && byStartHour < 24 && byEndHour < 24 && byStartHour < byEndHour )
    {
        s_byStartHour = byStartHour;
        s_byEndHour = byEndHour;
    }
    g_pCGInterface->m_wPlaySeconds = wPlayTime;          // inline setter 0x777BB0
    if ( g_Game.m_settings.dwLanguage == 1 && wPlayTime >= 60000 )   // the settings accessor 0x4F9CA0
        return;

    int nMode;
    if ( wPlayTime <= 3600 * s_byStartHour )
        nMode = FATIGUE_MODE_FULL;
    else
        nMode = wPlayTime > 3600 * s_byEndHour ? FATIGUE_MODE_NONE : FATIGUE_MODE_HALF;

    switch ( nMode )
    {
    case FATIGUE_MODE_FULL:
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_FULL, 1,
                                      (WORD)(3600 * s_byStartHour - wPlayTime), 0, 1, 0);
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_100")->c_str());
        if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_HALF) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_HALF, 0, 0, 0, 1, 0);
        else if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_NONE) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_NONE, 0, 0, 0, 1, 0);
        break;
    case FATIGUE_MODE_HALF:
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_HALF, 1,
                                      (WORD)(3600 * s_byEndHour - wPlayTime), 0, 1, 0);
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_50")->c_str());
        if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_FULL) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_FULL, 0, 0, 0, 1, 0);
        else if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_NONE) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_NONE, 0, 0, 0, 1, 0);
        break;
    case FATIGUE_MODE_NONE:
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_NONE, 1, 0, 0, 1, 0);
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_0")->c_str());
        if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_FULL) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_FULL, 0, 0, 0, 1, 0);
        else if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_HALF) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_FATIGUE, FATIGUE_MODE_HALF, 0, 0, 0, 1, 0);
        break;
    }
    static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))->UpdateModeTooltip(nMode);
}

// 0x89C940 (stdcall): the extended battle arena notices of 0x34D2 (kind 0xFF): join / cancel results,
// errors, the score and rank boards, the flag war flags and the arena start.
void CNetProcessThird::OnBattleArenaExtended(BYTE byCode, CMsgStreamBuffer* pMsg)
{
    wchar_t szText[256];
    memset(szText, 0, sizeof(szText));
    switch ( byCode )
    {
    case ARENA_EXT_JOIN_RESULT:
    {
        BYTE byKind = 0;
        BYTE byType = 0;
        *pMsg >> byKind;
        *pMsg >> byType;
        const LWString strType = ArenaTypeName(byType);
        const LWString strFormat = ArenaText(byKind == ARENA_JOIN_CANCELLED ? L"UIIT_MGS_ARENA_CANCEL_DISPLAY"
                                                                            : L"UIIT_MGS_ARENA_JOIN_WINDOW_COMPLETION_DISPLAY");
        swprintf_s(szText, 256, strFormat.c_str(), strType.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        break;
    }
    case ARENA_EXT_ALREADY_JOINED:     ShowArenaText(L"UIIT_MGS_ARENA_ALREADY_JOIN_ERR");                     break;
    case ARENA_EXT_UNKNOWN_USER:       ShowArenaText(L"UIIT_MGS_ARENA_UNKNOWN_USER");                         break;
    case ARENA_EXT_NOT_NOW:            ShowArenaText(L"UIIT_MGS_ARENA_CANT_PARTICIPATE_RIGHT_NOW");           break;
    case ARENA_EXT_LEVEL_ERROR:        ShowArenaText(L"UIIT_MSG_FLAGWAR_GAME_JOIN_LEVEL_ERORR");              break;
    case ARENA_EXT_GAME_CANCELLED:     ShowArenaText(L"UIIT_MSG_FLAGWAR_GAME_CANCEL");                        break;
    case ARENA_EXT_ENTRANCE_FAILED:    ShowArenaText(L"UIIT_MGS_ARENA_ENTRANCE_FAIL");                        break;
    case ARENA_EXT_ENTERED_ERROR:      ShowArenaText(L"UIIT_MSG_ARENA_GAME_ENTERD_ERORR");                    break;
    case ARENA_EXT_PARTY_CONDITION:    ShowArenaText(L"UIIT_MGS_ARENA_CANT_PARTICIPATE_ENTRANCE_CONDITION_PARTY"); break;
    case ARENA_EXT_GUILD_CONDITION:    ShowArenaText(L"UIIT_MGS_ARENA_CANT_PARTICIPATE_ENTRANCE_CONDITION_GUILD"); break;
    case ARENA_EXT_CONDITION:          ShowArenaText(L"UIIT_MGS_ARENA_CANT_PARTICIPATE_ENTRANCE_CONDITION");  break;
    case ARENA_EXT_SCORE_ACQUIRED:
    {
        DWORD dwScore = 0;
        *pMsg >> dwScore;
        g_pCGInterface->GetOrCreateBattleArena()->PlayArenaEffect(dwScore);
        swprintf_s(szText, 256, ArenaText(L"UIIT_MGS_ARENA_SCORE_ACQUISITION").c_str(), dwScore);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        break;
    }
    case ARENA_EXT_RANKS:
    {
        LString strName;
        DWORD   dwScoreA = 0;
        DWORD   dwScoreB = 0;
        BYTE    byCount = 0;
        *pMsg >> dwScoreA;
        *pMsg >> dwScoreB;
        *pMsg >> byCount;
        if ( CNIFBattleArenaScoreWnd* pScoreWnd = static_cast<CNIFBattleArenaScoreWnd*>(g_NInterfaceResource.GetInterface(NIF_ARENA_SCORE)) )
        {
            if ( !pScoreWnd->IsVisible() )
                pScoreWnd->SetVisible(1);
            pScoreWnd->SetScores(dwScoreA, dwScoreB);
        }
        CNIFBattleArenaRankWnd* pRankWnd = static_cast<CNIFBattleArenaRankWnd*>(g_NInterfaceResource.GetInterface(NIF_ARENA_RANK));
        for ( BYTE i = 0; i < byCount; ++i )
        {
            BYTE  byTeam = 0;
            DWORD dwPoints = 0;
            *pMsg >> byTeam;
            *pMsg >> strName;
            *pMsg >> dwPoints;
            if ( pRankWnd )
                pRankWnd->SetRankEntry(i, byTeam, dwPoints, MultiToLWString(strName.c_str()));
        }
        if ( pRankWnd )
        {
            if ( !pRankWnd->IsVisible() )
                pRankWnd->SetVisible(1);
            pRankWnd->RefreshRankEntries();
        }
        break;
    }
    case ARENA_EXT_FLAG_OUR_TEAM:
    {
        LString strName;
        *pMsg >> strName;
        const LWString strWideName = MultiToLWString(strName.c_str());
        swprintf_s(szText, 256, ArenaText(L"UIIT_MSG_FLAGWAR_PICKUP_FLAG_OURTEAM").c_str(), strWideName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        break;
    }
    case ARENA_EXT_FLAG_OTHER_TEAM:    ShowArenaText(L"UIIT_MSG_FLAGWAR_PICKUP_FLAG_OTHERTEAM");              break;
    case ARENA_EXT_FLAG_COOLDOWN:
        if ( g_pLocalPlayer )
            g_pLocalPlayer->StartEquipCooldown(5);
        break;
    case ARENA_EXT_FLAG_DROPPED:       ShowArenaText(L"UIIT_MSG_FLAGWAR_FLAG_DROP");                          break;
    case ARENA_EXT_FLAG_INSTALLED:
    {
        BYTE    byTeam = 0;
        LString strName;
        *pMsg >> byTeam;
        *pMsg >> strName;
        const LWString strTeam = ArenaText(byTeam ? L"UIIT_MGS_ARENA_FLAGWAR_BLUE" : L"UIIT_MGS_ARENA_FLAGWAR_RED");
        const LWString strWideName = MultiToLWString(strName.c_str());
        swprintf_s(szText, 256, ArenaText(L"UIIT_MGS_ARENA_FLAGWAR_INSTALLED_DISPLAY").c_str(), strTeam.c_str(),
                   strWideName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        break;
    }
    case ARENA_EXT_PLAYER_PICKUP:      ShowArenaText(L"UIIT_MSG_FLAGWAR_PLAYER_FLAG_PICKUP");                 break;
    case ARENA_EXT_PLAYER_PUTDOWN:     ShowArenaText(L"UIIT_MGS_ARENA_FLAGWAR_PLAYER_PUTDOWN_FLAG");          break;
    case ARENA_EXT_SAFEZONE:           ShowArenaText(L"UIIT_MGS_ARENA_FLAGWAR_ERR_CANT_PICKING_FLAG_IN_SAFEZONE"); break;
    case ARENA_EXT_SCORES:
    {
        DWORD dwScoreA = 0;
        DWORD dwScoreB = 0;
        *pMsg >> dwScoreA;
        *pMsg >> dwScoreB;
        if ( CNIFBattleArenaScoreWnd* pScoreWnd = static_cast<CNIFBattleArenaScoreWnd*>(g_NInterfaceResource.GetInterface(NIF_ARENA_SCORE)) )
        {
            if ( !pScoreWnd->IsVisible() )
                pScoreWnd->SetVisible(1);
            pScoreWnd->SetScores(dwScoreA, dwScoreB);
        }
        break;
    }
    case ARENA_EXT_PICKUP_ERROR:       ShowArenaText(L"UIIT_MGS_ARENA_ERR_FLAG_PICKUP");                      break;
    case ARENA_EXT_STARTED:
    {
        DWORD dwEndTime = 0;
        DWORD dwNow = 0;
        BYTE  byMode = 0;
        BYTE  byType = 0;
        *pMsg >> dwEndTime;
        *pMsg >> dwNow;
        *pMsg >> byMode;
        *pMsg >> byType;
        if ( !g_pCGInterface->m_pBattleArena )          // inline 0x779670
        {
            if ( CBattleArenaMgr* pArena = g_pCGInterface->GetOrCreateBattleArena() )
            {
                pArena->SetArenaMode(byMode, byType);
                pArena->EnsureScoreWindow();
                pArena->SetWindowsVisible(0);
                pArena->m_dwEndTime = dwEndTime;
            }
        }
        CGWnd* pArenaWnd = g_pCGInterface->GetArenaWnd();
        if ( !pArenaWnd->IsVisible() )
            pArenaWnd->SetVisible(1);
        if ( CGWnd* pScoreWnd = g_NInterfaceResource.GetInterface(NIF_ARENA_SCORE) )
            if ( !pScoreWnd->IsVisible() )
                pScoreWnd->SetVisible(1);
        if ( CGWnd* pRankWnd = g_NInterfaceResource.GetInterface(NIF_ARENA_RANK) )
            if ( !pRankWnd->IsVisible() )
                pRankWnd->SetVisible(1);
        static_cast<CIFTimerWnd*>(pArenaWnd)->SetTimeRange(dwEndTime - dwNow, 0);
        static_cast<CIFTimerWnd*>(pArenaWnd)->Start();
        break;
    }
    case ARENA_EXT_END_GUIDANCE:
        swprintf_s(szText, 256, ArenaText(L"UIIT_MGS_ARENA_END_GUIDANCE").c_str(), 10);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        break;
    case ARENA_EXT_REWARD_ERROR:       ShowArenaText(L"UIIT_MSG_ARENA_REWARD_MESSAGE_ERR");                   break;
    default:
        break;
    }
}

// 0x89F860 [0x34D2]: the battle arena: the join guidance (kinds 0 .. 2, 0x0F), the registration done,
// the arena set up / ended / started, the result window, the waiting and start alarms; 0xFF the
// extended notices (OnBattleArenaExtended).
void CNetProcessThird::OnBattleArena(CMsgStreamBuffer* pMsg)
{
    wchar_t szText[256];
    memset(szText, 0, sizeof(szText));
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == ARENA_EXTENDED )
    {
        BYTE byCode = 0;
        *pMsg >> byCode;
        OnBattleArenaExtended(byCode, pMsg);
        return;
    }

    switch ( byKind )
    {
    case ARENA_GUIDANCE_0:
    case ARENA_GUIDANCE_1:
    case ARENA_GUIDANCE_2:
    case ARENA_GUIDANCE_WAITING:
    {
        BYTE byType = 0;
        WORD wFlags = 0;
        *pMsg >> byType;
        *pMsg >> wFlags;
        const LWString strType = ArenaTypeName(byType);
        // The waiting kind (0x0F) has its own text and no notice.
        const wchar_t* pszGuidance = byKind == ARENA_GUIDANCE_WAITING ? L"UIIT_MGS_ARENA_JOIN_ING2"
                                                                      : L"UIIT_MGS_ARENA_JOIN_GUIDANCE_DISPLAY";
        if ( wFlags & ARENA_FLAG_SCORE_WAR )
        {
            swprintf_s(szText, 256, ArenaText(pszGuidance).c_str(), strType.c_str(),
                       g_TextStringManager.GetText(L"UIIT_STT_ARENA_SCORE")->c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        if ( wFlags & ARENA_FLAG_FLAG_WAR )
        {
            swprintf_s(szText, 256, ArenaText(pszGuidance).c_str(), strType.c_str(),
                       g_TextStringManager.GetText(L"UIIT_STT_ARENA_FLAG")->c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        if ( byKind != ARENA_GUIDANCE_WAITING )
        {
            // inline 0x777BF0: the notify window (20) shows the text.
            const LWString strNotice = ArenaText(L"UIIT_MGS_ARENA_JOIN_GUIDANCE_DISPLAY_NOTIFY");
            static_cast<CIFNotify*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_NOTIFY, true))->ShowNotification(&strNotice);
        }
        ShowArenaText(L"UIIT_MGS_ARENA_JOIN_GUIDANCE");
        break;
    }
    case ARENA_JOINED:
    {
        BYTE byType = 0;
        WORD wFlags = 0;
        *pMsg >> byType;
        *pMsg >> wFlags;
        ShowArenaText(L"UIIT_MGS_ARENA_JOIN_WINDOW_COMPLETION");
        break;
    }
    case ARENA_SET_UP:
    {
        BYTE byMode = 0;
        BYTE byType = 0;
        *pMsg >> byMode;
        *pMsg >> byType;
        if ( CBattleArenaMgr* pArena = g_pCGInterface->GetOrCreateBattleArena() )
        {
            pArena->SetArenaMode(byMode, byType);
            pArena->EnsureScoreWindow();
            pArena->SetWindowsVisible(0);
        }
        else
        {
            g_pCGInterface->ShowSystemMessageByType(0, L"ERROR - pBattleMgr != NULL");
        }
        break;
    }
    case ARENA_ENDED:
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
        g_pCGInterface->DestroyBattleArena();
        ShowArenaText(L"UIIT_MGS_ARENA_END");
        break;
    }
    case ARENA_IGNORED_6:
    case ARENA_IGNORED_7:
    case ARENA_IGNORED_16:
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
        break;
    }
    case ARENA_STARTED:
    {
        DWORD dwEndTime = 0;
        *pMsg >> dwEndTime;
        if ( CBattleArenaMgr* pArena = g_pCGInterface->GetOrCreateBattleArena() )
        {
            pArena->SetWindowsVisible(1);
            pArena->m_dwEndTime = dwEndTime;
            if ( CGWnd* pArenaWnd = g_pCGInterface->GetArenaWnd() )
            {
                static_cast<CIFTimerWnd*>(pArenaWnd)->SetTimeRange(dwEndTime, 0);
                static_cast<CIFTimerWnd*>(pArenaWnd)->Start();
                pArenaWnd->SetVisible(1);
            }
        }
        ShowArenaText(L"UIIT_MGS_ARENA_START");
        break;
    }
    case ARENA_RESULT:
    {
        BYTE  byValue = 0;
        BYTE  byResult = 0;
        BYTE  byHonorMedals = 0;
        DWORD dwSkillPoints = 0;
        *pMsg >> byValue;
        *pMsg >> byResult;
        *pMsg >> byHonorMedals;
        *pMsg >> dwSkillPoints;
        int nScoreA = 0;
        int nScoreB = 0;
        if ( CNIFBattleArenaScoreWnd* pScoreWnd = static_cast<CNIFBattleArenaScoreWnd*>(g_NInterfaceResource.GetInterface(NIF_ARENA_SCORE)) )
            pScoreWnd->GetScores(&nScoreA, &nScoreB);
        if ( CBattleArenaMgr* pArena = g_pCGInterface->GetOrCreateBattleArena() )
            pArena->EnsureResultWindow();
        if ( CNIFBattleArenaResultWnd* pResultWnd = static_cast<CNIFBattleArenaResultWnd*>(g_NInterfaceResource.GetInterface(NIF_ARENA_RESULT)) )
        {
            pResultWnd->SetMatchResult(byResult);
            pResultWnd->SetScores(nScoreB, nScoreA);
            pResultWnd->SetRewardSummary(byHonorMedals, dwSkillPoints);
        }
        break;
    }
    case ARENA_JOINING_B:
    case ARENA_JOINING_C:
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
        ShowArenaText(L"UIIT_MGS_ARENA_JOIN_ING");
        break;
    }
    case ARENA_START_ALARM_5:
    case ARENA_START_ALARM_1:
    {
        BYTE byValue = 0;
        WORD wValue = 0;
        *pMsg >> byValue;
        *pMsg >> wValue;
        swprintf_s(szText, 256, ArenaText(L"UIIT_MGS_ARENA_START_ALARM").c_str(), byKind == ARENA_START_ALARM_5 ? 5 : 1);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        // (Not through the quoted-line cleanup in the original.)
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_ARENA_GAME_ENTERD_ERORR")->c_str());
        break;
    }
    default:
        break;
    }
}

// 0x899E60 [0x325D]: the duration of a COS's timed effect (the COS window follows).
void CNetProcessThird::OnCosTimedEffectDuration(CMsgStreamBuffer* pMsg)
{
    DWORD dwCosId = 0;
    DWORD dwUnused = 0;
    DWORD dwSeconds = 0;
    BYTE  byValue = 0;
    *pMsg >> dwCosId;
    *pMsg >> dwUnused;
    *pMsg >> dwSeconds;
    *pMsg >> byValue;
    if ( !CIGIDObject::GetGidObject(dwCosId) )
        return;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( !pCos )
        return;
    pCos->SetTimedEntryDuration(byValue, dwSeconds);
    if ( CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true)) )
    {
        DWORD dwShownCos = 0;
        if ( *pCosWnd->GetCosId(&dwShownCos) == dwCosId && pCosWnd->GetInfoWnd() )
            pCosWnd->GetInfoWnd()->BuildStatusSlots();
    }
}

// 0x899F40 [0x34AA]: result 1 an avatar item with a new magic option in its inventory slot (the magic
// attribute window follows), 2 an error (32).
void CNetProcessThird::OnItemGranted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        g_pCGInterface->GetMainPopup()->GetInventory();     // the result is not used
        BYTE bHasItem = 0;
        BYTE bySlot = 0;
        *pMsg >> bHasItem;
        *pMsg >> bySlot;
        if ( !bHasItem )
            return;
        void* pMemory = MemCacheAlloc(sizeof(CSOItem));
        CSOItem* pItem = pMemory ? new (pMemory) CSOItem : NULL;
        pItem->Read(pMsg, 1);
        g_pCGInterface->GetMainPopup()->GetInventory()->RefreshSlot((BYTE)(bySlot - EQUIPMENT_SLOT_COUNT), pItem);
        if ( CIFWnd* pAttributeWnd = g_pCGInterface->m_windows.FindValueByKey(CONTROL_GRANT_MAGIC_ATTRIBUTE, true) )
        {
            static_cast<CIFGrantMagicAttributeWnd*>(pAttributeWnd)->OnAttributeRemoved(pItem->GetRefItemId());
            g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_AVATAR_MAGICOPTION_ADD")->c_str());
        }
        if ( pItem )
        {
            // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
            pItem->~CSOItem();
            MemCacheFree(pItem);
        }
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(32, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x89A0D0 [0x325F]: a timed item parameter starts (the "thp" code keeps its value in the local
// player; an item whose parameter type 3 is 1 shows interface message 10).
void CNetProcessThird::OnItemParamTimerStarted(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwItemId = 0;
    DWORD dwCode = 0;
    DWORD dwValue = 0;
    int   nSeconds = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwItemId;
    *pMsg >> dwCode;
    *pMsg >> dwValue;
    *pMsg >> nSeconds;
    if ( dwCode == ITEM_PARAM_CODE_THP && nSeconds > 0 )
        g_pLocalPlayer->SetUnknown20F8(dwValue);
    SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    if ( pItem && pItem->adwParamType[3] == 1 && nSeconds > 0 )
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_ITEM_TIMER, dwItemId, 1, nSeconds, 0, 1, 0);
}

// 0x89A1A0 [0x3261]: a timed item parameter ended.
void CNetProcessThird::OnItemParamTimerEnded(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwItemId = 0;
    DWORD dwCode = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwItemId;
    *pMsg >> dwCode;
    if ( dwCode == ITEM_PARAM_CODE_THP )
    {
        g_pLocalPlayer->SetUnknown20F8(0);
        return;
    }
    if ( dwCode == ITEM_PARAM_CODE_PREU || dwCode == ITEM_PARAM_CODE_PRSU )
    {
        if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_ITEM_TIMER, dwItemId) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_ITEM_TIMER, dwItemId, 0, 0, 0, 1, 0);
    }
}

// 0x89A250 [0x34BE]: the server date (packed as in the character data) re-bases the server clock,
// unless the game holds it.
void CNetProcessThird::OnServerDate(CMsgStreamBuffer* pMsg)
{
    DWORD dwServerDate = 0;
    *pMsg >> dwServerDate;
    if ( g_Game.m_by931 )                       // inline getter 0x834DE0
        return;
    struct tm tmServer;
    memset(&tmServer, 0, sizeof(tmServer));
    tmServer.tm_year = (dwServerDate & 0x3F) + 100;
    tmServer.tm_mon  = ((dwServerDate >> 6) & 0xF) - 1;
    tmServer.tm_mday = (dwServerDate >> 10) & 0x1F;
    tmServer.tm_hour = (dwServerDate >> 15) & 0x1F;
    tmServer.tm_min  = (dwServerDate >> 20) & 0x3F;
    tmServer.tm_sec  = dwServerDate >> 26;
    _mktime32(&tmServer);
    g_Game.SetServerTimeBase(&tmServer);
    g_Game.UpdateServerTimeDrift();
}

// 0x89A310 [0xB4DF]: kind 0 the two reputation entries (key, two groups of four bytes, two values; the
// reputation window opens and is refreshed); kind 1 a byte (1 shows text 7206 of system message 13).
void CNetProcessThird::OnReputationInfo(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == REPUTATION_INFO_ENTRIES )
    {
        for ( DWORD dwIndex = 0; dwIndex < REPUTATION_ENTRY_COUNT; ++dwIndex )
        {
            BYTE byKey = 0;
            BYTE abyFirst[4] = { 0, 0, 0, 0 };
            BYTE abySecond[4] = { 0, 0, 0, 0 };
            *pMsg >> byKey;
            for ( int i = 0; i < 4; ++i )
                *pMsg >> abyFirst[i];
            for ( int i = 0; i < 4; ++i )
                *pMsg >> abySecond[i];
            g_GlobalDataManager.SetShrineSchedule((BYTE)dwIndex, byKey, abySecond, abyFirst);
            DWORD dwValue1 = 0;
            DWORD dwValue2 = 0;
            *pMsg >> dwValue1;
            *pMsg >> dwValue2;
            g_GlobalDataManager.SetShrineReputation(dwIndex, dwValue1, dwValue2);
        }
        g_pCGInterface->ToggleReputationWnd(1);
        RefreshReputationWnd();
    }
    else if ( byKind == REPUTATION_INFO_NOTICE )
    {
        BYTE byNotice = 0;
        *pMsg >> byNotice;
        if ( byNotice == 1 )
            g_pCGInterface->ShowSystemMessage(13, TEXT_REPUTATION_NOTICE, kSystemMessageColor, 0, 1);
    }
}

// 0x89A4C0 [0xB4E0]: the values of the two reputation entries (the reputation window is refreshed).
void CNetProcessThird::OnReputationValues(CMsgStreamBuffer* pMsg)
{
    for ( DWORD dwIndex = 0; dwIndex < REPUTATION_ENTRY_COUNT; ++dwIndex )
    {
        DWORD dwValue1 = 0;
        DWORD dwValue2 = 0;
        *pMsg >> dwValue1;
        *pMsg >> dwValue2;
        g_GlobalDataManager.SetShrineReputation(dwIndex, dwValue1, dwValue2);
    }
    RefreshReputationWnd();
}

// 0x89A590 [0xB519]: result 1 the party members a summon can reach (the summon window shows them),
// else an error (13).
void CNetProcessThird::OnPartySummonUsers(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    static_cast<CNIFSummonPartyUserWnd*>(g_NInterfaceResource.GetInterface(NIF_SUMMON_PARTY_USER))->ClearUsers();
    if ( byResult != RESULT_OK )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(13, wError, kSystemMessageColor, 0, 1);
        return;
    }
    BYTE byCount = 0;
    *pMsg >> byCount;
    g_NInterfaceResource.GetInterface(NIF_SUMMON_PARTY_USER)->SetVisible(1);
    g_NInterfaceResource.GetInterface(NIF_SUMMON_PARTY_USER)->RequestTailReorder();
    for ( int nLeft = byCount; nLeft > 0; --nLeft )
    {
        DWORD dwPlayerId = 0;
        BYTE  byState = 0;
        BYTE  byLevel = 0;
        WORD  wMinutes = 0;
        *pMsg >> dwPlayerId;
        *pMsg >> byState;
        *pMsg >> byLevel;
        *pMsg >> wMinutes;
        static_cast<CNIFSummonPartyUserWnd*>(g_NInterfaceResource.GetInterface(NIF_SUMMON_PARTY_USER))
            ->AddUser(dwPlayerId, byState, byLevel, wMinutes);
    }
}

// 0x89F010 [0x751A]: a party member's summon call (the summon window asks).
void CNetProcessThird::OnPartySummonRequest(CMsgStreamBuffer* pMsg)
{
    DWORD   dwRequestId = 0;
    DWORD   dwValue = 0;
    DWORD   dwUnused = 0;
    LString strName;
    *pMsg >> dwRequestId;
    *pMsg >> dwValue;
    *pMsg >> dwUnused;
    *pMsg >> strName;
    static_cast<CNIFSummonPartyUserWnd*>(g_NInterfaceResource.GetInterface(NIF_SUMMON_PARTY_USER))
        ->ShowSummonRequest(dwRequestId, dwValue, strName.c_str());
}

// 0x89B660 [0xB15F]: result 1 a counted skill state was used (the magic state board and the composite
// item window's delay); result 2 is handed on as the item use answer 0xB04C {2, error}.
void CNetProcessThird::OnSkillStateUsed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwItemId = 0;
        *pMsg >> dwItemId;                      // a DWORD first, overwritten by the item id
        *pMsg >> dwItemId;
        MagicStateBoard()->DecrementSkillStateCount(dwItemId);
        static_cast<CIFCompositeItemWnd*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COMPOSITE_ITEM, true))->StartDelayForItem(dwItemId);
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        CMsgStreamBuffer msgUseAnswer(MSG_ITEM_USE_ANSWER);
        msgUseAnswer.BeginWrite();
        BYTE byAnswer = RESULT_ERROR;
        msgUseAnswer.WriteBytes(&byAnswer, sizeof(byAnswer));
        msgUseAnswer.WriteBytes(&wError, sizeof(wError));
        msgUseAnswer.BeginRead();
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msgUseAnswer);
    }
}

// 0x8986C0 [0x3C81]: the training camp data (the apprenticeship panel follows; a camp with its flag set
// hides window 161 and refreshes it).
void CNetProcessThird::OnTrainingCampData(CMsgStreamBuffer* pMsg)
{
    g_charDependentData.ResetTrainingCampState();
    g_charDependentData.ReadTrainingCampData(pMsg);
    g_pCGInterface->GetMainPopup()->m_pApprenticeShipWnd->RefreshMembers();   // inline 0x6A1EB0
    if ( g_charDependentData.GetTrainingCamp()->byValue20 )
    {
        g_pCGInterface->HideWnd161();           // the original passes 1, the callee hides anyway
        g_pCGInterface->RefreshWnd161();
    }
}

// 0x899630 [0xB470]: result 1 the training camp was opened (its data, the NPC menu, panel 77, the
// apprenticeship panel, a message); 2 an error (29; 0x681C carries a DWORD).
void CNetProcessThird::OnTrainingCampOpened(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        g_charDependentData.ReadTrainingCampData(pMsg);
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowNpcMenu();
        g_pCGInterface->ShowPanel77();
        g_pCGInterface->GetMainPopup()->m_pApprenticeShipWnd->RefreshMembers();   // inline 0x6A1EB0
        g_pCGInterface->HideWnd161();           // the original passes 1, the callee hides anyway
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_TC_OPEN_SUCCESS")->c_str());
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
        if ( wError == ERROR_TRAINING_CAMP_OPEN_WITH_VALUE )
        {
            DWORD dwValue = 0;
            *pMsg >> dwValue;
        }
    }
}

// 0x89BAE0 [0x3C87]: the minutes of a training camp honor buff (interface message 8; 0 minutes: 1 ms).
void CNetProcessThird::OnTrainingCampHonorBuff(CMsgStreamBuffer* pMsg)
{
    DWORD dwMinutes = 0;
    DWORD dwId = 0;
    *pMsg >> dwMinutes;
    *pMsg >> dwId;
    const DWORD dwTimeMs = dwMinutes ? MS_PER_MINUTE * dwMinutes : 0;
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_HONOR_BUFF, dwId, 1, dwTimeMs + 1, 0, 1, 0);
}

// 0x89BCC0 [0x3C82]: the own training camp buff: 0 / 1 started, 7 saved (a notice), 5 / 8 / 9 ended
// (interface message 7 on the own camp member; the buff value kept in g_charDependentData +0x300).
void CNetProcessThird::OnTrainingCampBuff(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    DWORD dwMinutes = 0;
    DWORD dwValue = 0;
    switch ( byKind )
    {
    case CAMP_BUFF_STARTED_0:
    case CAMP_BUFF_STARTED_1:
    case CAMP_BUFF_SAVED:
    {
        *pMsg >> dwMinutes;
        *pMsg >> dwValue;
        const DWORD dwTimeMs = dwMinutes ? MS_PER_MINUTE * dwMinutes : 0;
        if ( byKind == CAMP_BUFF_SAVED )
            g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_CTL_TC_SAVE_BUFF_TIME_OVER")->c_str());
        g_charDependentData.m_dw300 = dwValue;  // inline setter 0x987160
        STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByName(g_pLocalPlayer->GetCharName());
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CAMP_BUFF, pMember->dwMemberId, 1, dwTimeMs + 1, 0, 1, 0);
        break;
    }
    case CAMP_BUFF_ENDED_5:
    case CAMP_BUFF_ENDED_8:
    case CAMP_BUFF_ENDED_9:
    {
        g_charDependentData.m_dw300 = 0;
        STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByName(g_pLocalPlayer->GetCharName());
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CAMP_BUFF, pMember->dwMemberId, 0, 0, 0, 1, 0);
        break;
    }
    default:
        break;
    }
}

// 0x89BF00 [0x3C86]: the minutes of the own training camp buff (interface message 7).
void CNetProcessThird::OnTrainingCampBuffTime(CMsgStreamBuffer* pMsg)
{
    DWORD dwMinutes = 0;
    *pMsg >> dwMinutes;
    const DWORD dwTimeMs = dwMinutes ? MS_PER_MINUTE * dwMinutes : 0;
    if ( !g_pLocalPlayer )
        return;
    STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByName(g_pLocalPlayer->GetCharName());
    g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CAMP_BUFF, pMember->dwMemberId, 1, dwTimeMs + 1, 0, 1, 0);
}

// --- 0x8A2110 [0x3C80]: the training camp events ---

namespace
{
    const BYTE  CAMP_EVENT_DISSOLVED      = 1;      // OnTrainingCampEvent kinds
    const BYTE  CAMP_EVENT_MEMBER_JOINED  = 2;
    const BYTE  CAMP_EVENT_MEMBER_LEFT    = 3;
    const BYTE  CAMP_EVENT_GRADUATED      = 4;
    const BYTE  CAMP_EVENT_MEMBER_UPDATE  = 5;
    const BYTE  CAMP_EVENT_NOTICE         = 7;
    const BYTE  CAMP_EVENT_JOINED         = 10;
    const BYTE  CAMP_EVENT_HONOR_LEVEL    = 12;
    const BYTE  CAMP_EVENT_MEMBER_VALUES  = 13;
    const BYTE  CAMP_LEAVE_SELF           = 1;      // CAMP_EVENT_MEMBER_LEFT reasons
    const BYTE  CAMP_LEAVE_EXPELLED       = 2;
    const BYTE  CAMP_LEAVE_REMOVED        = 3;
    const BYTE  CAMP_GRADUATION_0         = 0;      // CAMP_EVENT_GRADUATED kinds (handled alike)
    const BYTE  CAMP_GRADUATION_1         = 1;
    const int   TRAINING_CAMP_MESSAGE_TYPE = 29;    // CGInterface::ShowSystemMessage

    // The apprenticeship panel of the main popup shows the camp again (inline 0x6A1EB0).
    void RefreshApprenticeShipPanel()
    {
        g_pCGInterface->GetMainPopup()->m_pApprenticeShipWnd->RefreshMembers();
    }

    // The local character left the camp (dissolved, left, expelled, graduated): no camp data, the panel
    // empty, window 161 hidden, no mentor registration, the beginner guide icon.
    void ResetLocalTrainingCamp()
    {
        g_charDependentData.ResetTrainingCampState();
        RefreshApprenticeShipPanel();
        g_pCGInterface->HideWnd161();               // the original passes 0
        g_charDependentData.m_mentorReg.SetEntry(NULL);
        g_pCGInterface->ShowBeginnerGuideIcon();
    }

    // The honor buff states (interface message 8) of every camp value are dropped with the values.
    void RemoveTrainingCampHonorBuffs()
    {
        LMap<DWORD, STrainingCampValue*>::Type mapValues;
        g_charDependentData.CopyTrainingCampValues(mapValues);
        for ( LMap<DWORD, STrainingCampValue*>::Type::iterator it = mapValues.begin(); it != mapValues.end(); ++it )
        {
            const DWORD dwKey = it->second->dwKey;
            if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_HONOR_BUFF, dwKey) )
            {
                g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_HONOR_BUFF, dwKey, 0, 0, 0, 1, 0);
                g_charDependentData.EraseTrainingCampValue(dwKey);
            }
        }
    }

    // Another member left the camp: the message pszTextKey with his name, the member removed with his
    // honor buff, then (as for the local character) his camp buff state.
    void RemoveOtherMember(DWORD dwMemberId, const STrainingCampMember* pMember, const wchar_t* pszTextKey)
    {
        g_pCGInterface->ShowSystemMessageFormat(0, g_TextStringManager.GetText(pszTextKey)->c_str(),
                                                pMember->strName.c_str());
        g_charDependentData.RemoveTrainingCampMember(dwMemberId);
        RefreshApprenticeShipPanel();
        g_pCGInterface->RefreshWnd161();
        if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_HONOR_BUFF, dwMemberId) )
        {
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_HONOR_BUFF, dwMemberId, 0, 0, 0, 1, 0);
            g_charDependentData.EraseTrainingCampValue(dwMemberId);
        }
    }

    // The camp buff state (interface message 7) of the member dwMemberId is dropped.
    void RemoveCampBuffState(DWORD dwMemberId)
    {
        if ( MagicStateBoard()->HasState(INTERFACE_MESSAGE_CAMP_BUFF, dwMemberId) )
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CAMP_BUFF, dwMemberId, 0, 0, 0, 1, 0);
    }

    bool IsLocalMember(const STrainingCampMember* pMember)
    {
        return g_pLocalPlayer->GetCharName() == pMember->strName;   // 0x4E9530
    }
}

// 0x8A2110 [0x3C80]
void CNetProcessThird::OnTrainingCampEvent(CMsgStreamBuffer* pMsg)
{
    BYTE byEvent;
    *pMsg >> byEvent;
    switch ( byEvent )
    {
    case CAMP_EVENT_DISSOLVED:
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_STT_TC_DISSOLUTION_SUCCESS"));
        ResetLocalTrainingCamp();
        RemoveTrainingCampHonorBuffs();
        break;

    case CAMP_EVENT_MEMBER_JOINED:
    {
        DWORD dwValue00, dwMemberId, dwModelId;
        LString strName;
        BYTE byKind, byValue46;
        DWORD dwValue48, dwValue4C, dwValue50, dwValue54;
        BYTE byValue58, byLevel;
        DWORD dwValue5C;
        BYTE byStatus;
        DWORD dwValue78;
        WORD wValue7C, wValue7E, wValue80, wValue82;
        LString strText;
        *pMsg >> dwValue00;
        *pMsg >> dwMemberId;
        *pMsg >> dwModelId;
        *pMsg >> strName;
        *pMsg >> byKind;
        *pMsg >> byValue46;
        *pMsg >> dwValue48;
        *pMsg >> dwValue4C;
        *pMsg >> dwValue50;
        *pMsg >> dwValue54;
        *pMsg >> byValue58;
        *pMsg >> byLevel;
        *pMsg >> dwValue5C;
        *pMsg >> byStatus;
        *pMsg >> dwValue78;
        *pMsg >> wValue7C;
        *pMsg >> wValue7E;
        *pMsg >> wValue80;
        *pMsg >> wValue82;
        *pMsg >> strText;
        LWString strWideName;
        LWString strWideText;
        MultiToWide(strName.c_str(), &strWideName);
        MultiToWide(strText.c_str(), &strWideText);
        g_charDependentData.AddTrainingCampMember(dwValue00, dwMemberId, dwModelId, strWideName, byKind, byValue46,
                                                  dwValue48, dwValue4C, dwValue50, dwValue54, byValue58, byLevel,
                                                  dwValue5C, byStatus, dwValue78, wValue7C, wValue7E, wValue80,
                                                  wValue82, strWideText);
        g_pCGInterface->ShowSystemMessageFormat(0,
            g_TextStringManager.GetText(L"UIIT_MSG_TC_MACHING_JOINING_MEMBER")->c_str(), strWideName.c_str());
        g_pCGInterface->m_by509 = 0;                // inline setter 0x777BD0
        RefreshApprenticeShipPanel();
        g_pCGInterface->RefreshWnd161();
        CIFMentorMatch::DeleteRegistrationIfCampFull();
        break;
    }

    case CAMP_EVENT_MEMBER_LEFT:
    {
        DWORD dwMemberId;
        BYTE byReason;
        *pMsg >> dwMemberId;
        *pMsg >> byReason;
        STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByKey(dwMemberId);
        if ( byReason == CAMP_LEAVE_SELF || byReason == CAMP_LEAVE_EXPELLED )
        {
            const bool bExpelled = byReason == CAMP_LEAVE_EXPELLED;
            if ( IsLocalMember(pMember) )
            {
                ResetLocalTrainingCamp();
                g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(
                    bExpelled ? L"UIIT_MSG_TC_EXPULSION_RESULT_ANNOUNCE" : L"UIIT_STT_TC_OUT_TRAININGCAMP_ANNOUNCE"));
                RemoveTrainingCampHonorBuffs();
            }
            else
            {
                RemoveOtherMember(dwMemberId, pMember,
                                  bExpelled ? L"UIIT_MSG_TC_EXPULSION_RESULT" : L"UIIT_STT_TC_OUT_TRAININGCAMP_OTHER_USER");
            }
            RemoveCampBuffState(dwMemberId);
        }
        else if ( byReason == CAMP_LEAVE_REMOVED )
        {
            // Only the record of another member goes; the local character's is kept.
            if ( !IsLocalMember(pMember) )
            {
                g_charDependentData.RemoveTrainingCampMember(dwMemberId);
                RefreshApprenticeShipPanel();
                g_pCGInterface->RefreshWnd161();
            }
        }
        break;
    }

    case CAMP_EVENT_GRADUATED:
    {
        DWORD dwMemberId;
        BYTE byKind;
        *pMsg >> dwMemberId;
        *pMsg >> byKind;
        STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByKey(dwMemberId);
        if ( byKind != CAMP_GRADUATION_0 && byKind != CAMP_GRADUATION_1 )
            break;
        if ( IsLocalMember(pMember) )
        {
            ResetLocalTrainingCamp();
            g_pCGInterface->ShowNotificationIfNonEmpty(
                g_TextStringManager.GetText(L"UIIT_STT_TC_GRADUATION_CONGRATULATIONS"));
            RemoveTrainingCampHonorBuffs();
        }
        else
        {
            RemoveOtherMember(dwMemberId, pMember, L"UIIT_STT_TC_GRADUATION_ANNOUNCE");
        }
        RemoveCampBuffState(dwMemberId);
        break;
    }

    case CAMP_EVENT_MEMBER_UPDATE:
    {
        DWORD dwMemberId = 0;
        BYTE byUpdateType = 0;
        *pMsg >> dwMemberId;
        *pMsg >> byUpdateType;
        g_pCGInterface->GetMainPopup()->GetApprenticeShipWnd()->OnMemberUpdate(dwMemberId, byUpdateType, pMsg);
        RefreshApprenticeShipPanel();
        g_pCGInterface->RefreshWnd161();
        break;
    }

    case CAMP_EVENT_NOTICE:
    {
        LString strTitle;
        LString strText;
        *pMsg >> strTitle >> strText;
        LWString strWideTitle;
        LWString strWideText;
        MultiToWide(strTitle.c_str(), &strWideTitle);
        MultiToWide(strText.c_str(), &strWideText);
        g_charDependentData.SetTrainingCampNotice(strWideTitle, strWideText);
        g_pCGInterface->ShowNotificationIfNonEmpty(
            g_TextStringManager.GetText(L"UIIT_MSG_TC_COMMON_KNOW_REMIND_UPDATE"));
        RefreshApprenticeShipPanel();
        break;
    }

    case CAMP_EVENT_JOINED:
    {
        BYTE byResult;
        *pMsg >> byResult;
        if ( byResult == RESULT_OK )
        {
            g_charDependentData.ResetTrainingCampState();
            g_charDependentData.ReadTrainingCampData(pMsg);
            g_pCGInterface->ShowPanel77();
            RefreshApprenticeShipPanel();
            g_pCGInterface->HideWnd161();           // the original passes 1, the callee hides anyway
            g_pCGInterface->RefreshWnd161();
            g_pCGInterface->ShowBeginnerGuideIcon();
            g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_STT_TC_JOIN_ANNOUNCE"));
        }
        else if ( byResult == RESULT_ERROR )
        {
            WORD wError;
            *pMsg >> wError;
            g_pCGInterface->ShowSystemMessage(TRAINING_CAMP_MESSAGE_TYPE, wError, kSystemMessageColor, 0, 1);
        }
        break;
    }

    case CAMP_EVENT_HONOR_LEVEL:
    {
        BYTE byLevel = 0;
        *pMsg >> byLevel;
        g_charDependentData.SetTrainingCampHonorLevel(byLevel);
        RefreshApprenticeShipPanel();
        break;
    }

    case CAMP_EVENT_MEMBER_VALUES:
    {
        DWORD dwMemberId;
        LString strText;
        DWORD dwValue78;
        WORD wValue7C, wValue7E, wValue80, wValue82;
        *pMsg >> dwMemberId;
        *pMsg >> strText;
        *pMsg >> dwValue78;
        *pMsg >> wValue7C;
        *pMsg >> wValue7E;
        *pMsg >> wValue80;
        *pMsg >> wValue82;
        LWString strWideText;
        MultiToWide(strText.c_str(), &strWideText);
        g_charDependentData.UpdateTrainingCampMember(dwMemberId, strWideText, wValue7C, wValue7E, wValue80,
                                                     wValue82, dwValue78);
        break;
    }

    default:
        break;
    }
}

// --- 0x89DBF0 [0x34F2]: the server event missions -------------------------------------------------

namespace
{
    enum
    {
        SERVER_EVENT_MISSION_RESULT     = 1,    // a mission is cleared (progress, reward)
        SERVER_EVENT_MISSION_LIST       = 2,    // the progress of several missions
        SERVER_EVENT_MISSION_PROGRESS   = 3,
        SERVER_EVENT_START              = 5,
        SERVER_EVENT_END                = 6,
        SERVER_EVENT_REWARD_LIST        = 7,    // the running experience rewards (after a login)
        SERVER_EVENT_REWARD_END         = 8,
    };
    const BYTE  SERVER_EVENT_WINNER_NAMED   = 2;    // the clear line names the winner
    const BYTE  SERVER_EVENT_PROGRESS_SET   = 1;    // the event window's progress only
    const BYTE  SERVER_EVENT_PROGRESS_SHOW  = 3;    // the event window with progress and maximum
    const BYTE  SERVER_EVENT_REWARD_EXP     = 1;    // the reward kinds of a cleared mission
    const BYTE  SERVER_EVENT_REWARD_SKILL   = 2;
    const BYTE  SERVER_EVENT_REWARD_RECALL  = 3;
    const BYTE  SPECIAL_STATE_SERVER_EVENT  = 12;   // CGInterface::SendMessageByType kind
    const DWORD NIF_SERVER_EVENT            = 180;  // CNInterfaceResource: CNIFServerEvent
    const DWORD SKILL_DURATION_PER_MINUTE   = 60000;

    // The text key of the mission dwMissionId ("SN_SERVER_EVENT_MISSION_<id>") resolved.
    const wchar_t* MissionName(DWORD dwMissionId)
    {
        wchar_t szKey[512];
        swprintf_s(szKey, _countof(szKey), L"SN_SERVER_EVENT_MISSION_%d", dwMissionId);
        return g_TextStringManager.GetText(szKey)->c_str();
    }

    void ShowServerEventLine(const wchar_t* pszText)
    {
        g_pCGInterface->ShowSystemMessageByType(0, pszText);
        LWString strText(pszText);
        g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
    }

    void PlayEventSound(const char* pszFile)
    {
        LString strFile(pszFile);
        g_pSoundBody->PlayOneShotSound(strFile, reinterpret_cast<const Vector3*>(&g_pLocalPlayer->m_vWorldPos), 1.0f);
    }

    CNIFServerEvent* ServerEventWnd()
    {
        return static_cast<CNIFServerEvent*>(g_NInterfaceResource.GetInterface(NIF_SERVER_EVENT));   // 0x799490
    }

    // A new reward block (operator new 0x18: malloc in this CRT, freed with free) registered as the
    // owned data of dwStateKey; the magic state board shows it (special state 12). Dropped when the
    // key is taken.
    void RegisterExpReward(DWORD dwMissionId, DWORD dwStateKey, DWORD dwDuration, DWORD dwRemaining,
                           float fJobExp, float fSkillExp)
    {
        SOwnedTimerData* pData = static_cast<SOwnedTimerData*>(operator new(sizeof(SOwnedTimerData)));
        pData->dwMissionId = dwMissionId;
        pData->dwStateKey = dwStateKey;
        pData->dwRewardType = SERVER_EVENT_REWARD_EXP;
        pData->dwDurationSeconds = dwDuration;
        pData->dwRemainingSeconds = dwRemaining;
        pData->byJobExpPercent = (BYTE)(int)(fJobExp * 100.0);
        pData->bySkillExpPercent = (BYTE)(int)(100.0 * fSkillExp);
        if ( !g_pCGInterface->RegisterOwnedData(dwStateKey, pData) )
        {
            free(pData);
            return;
        }
        g_pCGInterface->SendMessageByType(SPECIAL_STATE_SERVER_EVENT, dwStateKey, 1, 0, 0, 1, 0);
    }
}

// 0x89DBF0 [0x34F2]. The cleared mission line is "<mission> ... <minutes> ... <reward>" (the
// winner in front for mode 2); an experience reward also runs as a timed state.
void CNetProcessThird::OnServerEventMission(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    wchar_t szText[512];
    switch ( byKind )
    {
    case SERVER_EVENT_MISSION_RESULT:
        {
            wchar_t szReward[512];
            memset(szReward, 0, sizeof(szReward));
            DWORD dwMissionId = 0;
            BYTE  byMode = 0;
            *pMsg >> dwMissionId;
            *pMsg >> byMode;
            LWString strWinner;
            if ( byMode == SERVER_EVENT_WINNER_NAMED )
            {
                LString strName;
                *pMsg >> strName;
                MultiToWide(strName.c_str(), &strWinner);
            }
            BYTE byProgress = 0;
            *pMsg >> byProgress;
            if ( byProgress == SERVER_EVENT_PROGRESS_SET )
            {
                DWORD dwProgress = 0;
                *pMsg >> dwProgress;
                if ( ServerEventWnd() )
                    ServerEventWnd()->UpdateProgress(dwProgress);
            }
            else if ( byProgress == SERVER_EVENT_PROGRESS_SHOW )
            {
                DWORD dwProgress = 0;
                DWORD dwMax = 0;
                *pMsg >> dwProgress;
                *pMsg >> dwMax;
                g_pCGInterface->ShowServerEventWnd(dwMissionId, dwProgress, dwMax);
            }
            DWORD dwStateKey = 0;
            BYTE  byReward = 0;
            *pMsg >> dwStateKey;
            *pMsg >> byReward;

            if ( byReward == SERVER_EVENT_REWARD_EXP )
            {
                DWORD dwSeconds = 0;
                float fJobExp = 0.0f;
                float fSkillExp = 0.0f;
                *pMsg >> dwSeconds;
                *pMsg >> fJobExp;
                *pMsg >> fSkillExp;
                LWString strReward;
                wchar_t szPart[512];
                if ( fJobExp > 0.0f )
                {
                    swprintf_s(szPart, _countof(szPart), L"%s %.0f",
                               g_TextStringManager.GetText(L"UIIT_STT_JOBEXP")->c_str(), fJobExp * 100.0);
                    strReward.append(szPart);
                }
                if ( fSkillExp > 0.0f )
                {
                    swprintf_s(szPart, _countof(szPart), fJobExp <= 0.0f ? L"%s %.0f" : L" %s %.0f",
                               g_TextStringManager.GetText(L"PARAM_SEXP")->c_str(), fSkillExp * 100.0);
                    strReward.append(szPart);
                }
                swprintf_s(szReward, _countof(szReward), L"%s", strReward.c_str());
                swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_SERVER_EVENT_CLEAR")->c_str(),
                           MissionName(dwMissionId), dwSeconds / 60, szReward);
                SOwnedTimerData* pData = static_cast<SOwnedTimerData*>(operator new(sizeof(SOwnedTimerData)));
                pData->dwMissionId = dwMissionId;
                pData->dwStateKey = dwStateKey;
                pData->dwRewardType = SERVER_EVENT_REWARD_EXP;
                pData->dwDurationSeconds = dwSeconds;
                pData->dwRemainingSeconds = dwSeconds;
                pData->byJobExpPercent = (BYTE)(int)(fJobExp * 100.0);
                pData->bySkillExpPercent = (BYTE)(int)(100.0 * fSkillExp);
                if ( g_pCGInterface->RegisterOwnedData(dwStateKey, pData) )
                {
                    PlayEventSound("prim\\snd\\eu_mob\\event_completion.wav");
                    g_pCGInterface->SendMessageByType(SPECIAL_STATE_SERVER_EVENT, pData->dwStateKey, 1, 0, 0, 1, 0);
                    ShowServerEventLine(szText);
                }
                else
                {
                    free(pData);
                }
            }
            else if ( byReward == SERVER_EVENT_REWARD_SKILL )
            {
                DWORD dwSkillId = 0;
                *pMsg >> dwSkillId;
                g_GlobalDataManager.GetSkillData(dwSkillId);
                CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
                DWORD dwMinutes = 0;
                if ( pSkill )
                {
                    const SSkillParamPointers& params = pSkill->m_params;
                    dwMinutes = *params.pDura / SKILL_DURATION_PER_MINUTE;
                    if ( params.pHste )
                        swprintf_s(szReward, _countof(szReward), L"%s %d",
                                   g_TextStringManager.GetText(L"PARAM_HSTE")->c_str(), *params.pHste);
                    const wchar_t* pszParam = NULL;
                    const DWORD*   pValue = NULL;
                    if ( params.pGdr )
                        { pszParam = L"PARAM_GOLD_DROP"; pValue = params.pGdr; }
                    else if ( params.pSpi )
                        { pszParam = L"PARAM_SP"; pValue = params.pSpi; }
                    else if ( params.pAlcu )
                        { pszParam = L"PARAM_ALCU"; pValue = params.pAlcu; }
                    else if ( params.pLuck )
                        { pszParam = L"PARAM_LUCK"; pValue = params.pLuck; }
                    if ( pszParam )
                    {
                        swprintf_s(szReward, _countof(szReward), L"%s %d",
                                   g_TextStringManager.GetText(pszParam)->c_str(), *pValue);
                    }
                    else if ( params.pExpu )
                    {
                        // 'expu': the job and the skill experience.
                        LWString strReward;
                        wchar_t szPart[512];
                        if ( params.pExpu[0] )
                        {
                            swprintf_s(szPart, _countof(szPart), L"%s %d",
                                       g_TextStringManager.GetText(L"UIIT_STT_JOBEXP")->c_str(), params.pExpu[0]);
                            strReward.append(szPart);
                        }
                        if ( params.pExpu[1] )
                        {
                            swprintf_s(szPart, _countof(szPart), params.pExpu[0] ? L" %s %d" : L"%s %d",
                                       g_TextStringManager.GetText(L"PARAM_SEXP")->c_str(), params.pExpu[1]);
                            strReward.append(szPart);
                        }
                        swprintf_s(szReward, _countof(szReward), L"%s", strReward.c_str());
                    }
                }
                if ( byMode == SERVER_EVENT_WINNER_NAMED )
                    swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_SERVER_EVENT_WINER")->c_str(),
                               strWinner.c_str(), MissionName(dwMissionId), dwMinutes, szReward);
                else
                    swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_SERVER_EVENT_CLEAR")->c_str(),
                               MissionName(dwMissionId), dwMinutes, szReward);
                ShowServerEventLine(szText);
            }
            else if ( byReward == SERVER_EVENT_REWARD_RECALL )
            {
                DWORD dwRefObjId = 0;
                *pMsg >> dwRefObjId;
                SCharacterRecord* pMonster = g_GlobalDataManager.GetCharacterData(dwRefObjId);
                PlayEventSound("prim\\snd\\eu_mob\\event_becoming.wav");
                swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_SERVER_EVENT_CLEAR_RECALL")->c_str(),
                           MissionName(dwMissionId), g_TextStringManager.GetText(pMonster->strNameStrID)->c_str());
                ShowServerEventLine(szText);
            }
        }
        break;

    case SERVER_EVENT_MISSION_LIST:
        {
            BYTE  byProgress = 0;
            DWORD dwCount = 0;
            *pMsg >> byProgress;
            *pMsg >> dwCount;
            for ( DWORD i = 0; i < dwCount; ++i )
            {
                DWORD dwMissionId = 0;
                DWORD dwProgress = 0;
                *pMsg >> dwMissionId;
                *pMsg >> dwProgress;
                if ( byProgress == SERVER_EVENT_PROGRESS_SHOW )
                {
                    DWORD dwMax = 0;
                    *pMsg >> dwMax;
                    g_pCGInterface->ToggleAchievementGuideIcon(1);
                    g_pCGInterface->ShowServerEventWnd(dwMissionId, dwProgress, dwMax);
                }
                else if ( byProgress == SERVER_EVENT_PROGRESS_SET )
                {
                    ServerEventWnd()->UpdateProgress(dwProgress);     // not checked for NULL (as original)
                }
            }
        }
        break;

    case SERVER_EVENT_MISSION_PROGRESS:
        {
            DWORD dwMissionId = 0;
            BYTE  byProgress = 0;
            *pMsg >> dwMissionId;
            *pMsg >> byProgress;
            if ( byProgress == 2 )
            {
                DWORD dwMax = 0;
                *pMsg >> dwMax;
                g_pCGInterface->ShowServerEventWnd(dwMissionId, 0, dwMax);
            }
            else if ( byProgress == 0 && ServerEventWnd() )
            {
                ServerEventWnd()->UpdateProgress(0);
            }
        }
        break;

    case SERVER_EVENT_START:
        {
            DWORD dwMissionId = 0;
            BYTE  bShow = 0;
            *pMsg >> dwMissionId;
            *pMsg >> bShow;
            if ( bShow )
            {
                DWORD dwMax = 0;
                *pMsg >> dwMax;
                g_pCGInterface->ShowServerEventWnd(dwMissionId, 0, dwMax);
            }
            swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_SERVER_EVENT_START")->c_str(),
                       MissionName(dwMissionId));
            ShowServerEventLine(szText);
        }
        break;

    case SERVER_EVENT_END:
        {
            DWORD dwMissionId = 0;
            *pMsg >> dwMissionId;
            g_pCGInterface->CloseServerEventWnd();
            g_pCGInterface->ToggleAchievementGuideIcon(0);
            swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_SERVER_EVENT_END")->c_str(),
                       MissionName(dwMissionId));
            ShowServerEventLine(szText);
        }
        break;

    case SERVER_EVENT_REWARD_LIST:
        {
            DWORD dwCount = 0;
            *pMsg >> dwCount;
            for ( DWORD i = 0; i < dwCount; ++i )
            {
                DWORD dwMissionId = 0;
                DWORD dwStateKey = 0;
                BYTE  byReward = 0;
                *pMsg >> dwMissionId;
                *pMsg >> dwStateKey;
                *pMsg >> byReward;
                if ( byReward != SERVER_EVENT_REWARD_EXP )
                    continue;
                DWORD dwDuration = 0;
                float fJobExp = 0.0f;
                float fSkillExp = 0.0f;
                DWORD dwRemaining = 0;
                *pMsg >> dwDuration;
                *pMsg >> fJobExp;
                *pMsg >> fSkillExp;
                *pMsg >> dwRemaining;
                RegisterExpReward(dwMissionId, dwStateKey, dwDuration, dwRemaining, fJobExp, fSkillExp);
            }
        }
        break;

    case SERVER_EVENT_REWARD_END:
        {
            DWORD dwMissionId = 0;
            DWORD dwStateKey = 0;
            *pMsg >> dwMissionId;
            *pMsg >> dwStateKey;
            g_pCGInterface->SendMessageByType(SPECIAL_STATE_SERVER_EVENT, dwStateKey, 0, 0, 0, 1, 0);
            g_pCGInterface->RemoveOwnedData(dwStateKey);
        }
        break;

    default:
        break;
    }
}

