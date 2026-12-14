// NetProcessInInterface.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInterface.cpp): the CNetProcessIn
// handlers that mostly drive interface windows.
#include "client/ClientNet.h"            // g_pClientNet: the server notice (winsock2.h before windows.h)
#include "CIFConsole.h"   // ConsolePrintf (0x541DB0)
#include "CIFGuildMasterElection.h"
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICUser.h"
#include "CICPlayer.h"                  // g_pLocalPlayer
#include "CGInterface.h"                // g_pCGInterface
#include "CIFCOS.h"
#include "CIFCOSInventory.h"
#include "CIFExchange.h"
#include "CIFWnd.h"                     // FormatToStaticWString
#include "CIFPlayerMiniInfo.h"
#include "CIFGhaCha.h"
#include "CIFRequestGuildWar.h"
#include "CIFFortressBusiness.h"
#include "CIFFortressMakeItemWnd.h"
#include "CIFFortressWarApplyWnd.h"
#include "GlobalEffectManager.h"         // ResolveNameToId
#include "CIFButton.h"
#include "CCharacterDependentData.h"     // g_charDependentData: the party
#include "SPartyInfo.h"
#include "SPartyMember.h"
#include "SPartyMemberPacket.h"
#include "CPartyRegDataMgr.h"
#include "CIFParty.h"
#include "CIFPartyMatch.h"
#include "EngineCommon/MemPool.h"            // CMemPool (the registration pool)
#include "gfx/gfxmainframe/FrameTime.h"     // g_dwFrameTime
#include "CMessageBoxManager.h"
#include "CTextStringManager.h"         // g_TextStringManager
#include "CIFMessageBox.h"              // MSGBOX_*
#include "CNIFQuestReward.h"
#include "CInterfaceNetSender.h"     // g_InterfaceNetSender
#include "StringConvert.h"              // MultiToLWString
#include "Data/LevelData.h"             // SLevelRecord
#include "BSLib/BSDebug.h"              // BSDebugOutput
#include "CNIFGuildIntroWnd.h"
#include "CNIFGuildWnd.h"
#include "CNIFFreeBattlePvp.h"
#include "CNIFFreeBattlePvpSlot.h"
#include "CNIFFriendWnd.h"
#include "SFriend.h"
#include "CNIFGPHistoryWnd.h"
#include "CNIFGuildWar.h"
#include "SGuildInfo.h"
#include "SGuildMember.h"
#include "SGuildVote.h"
#include "CNIFHostileGuild.h"
#include "CNIFLetter.h"
#include "CIFStoreForPackage.h"
#include "SServerNotice.h"
#include "CSOItem.h"
#include "CIFEquipment.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CGlobalDataManager.h"         // g_GlobalDataManager
#include "SCharacterDerivedStats.h"
#include <stdio.h>                      // swprintf_s
#include "CICharactor.h"
#include "CGEffSoundBody.h"             // g_pSoundBody
#include "CIF_NPCWindow.h"
#include "CIF_NPCTalk.h"
#include "SNPCTalkOption.h"
#include "CICNPC.h"                     // g_CICNPCRuntimeClass
#include "CICMonster.h"                 // g_CICMonsterRuntimeClass
#include "CICCos.h"                     // g_CICCosRuntimeClass
#include "CIFChatViewer.h"              // RememberWhisperTarget
#include "CNIFWnd.h"
#include "CNIFBlockWnd.h"               // IsPermanentlyBlocked
#include "SChatMessage.h"
#include "CITeleportGate.h"             // g_CITeleportGateRuntimeClass
#include "Data/CTeleportBuilding.h"
#include "Data/CItemData.h"
#include "Data/NPCChatData.h"
#include "Data/SObjectDefinition.h"
#include "TypeID.h"
#include "SDungeonEntry.h"
#include "CNInterfaceResource.h"        // g_NInterfaceResource
#include "CNIFEnchantWnd.h"              // the alchemy window (NIF 168)
#include "CNIFAlchemyWnd.h"              // its alchemy pane
#include "CNIFSocketWnd.h"
#include "CCOSDataMgr.h"
#include "CDropItemManager.h"             // g_DropItemManager
#include "EngineCommon/MemPoolManager.h" // MemCacheAlloc / MemCacheFree
#include <new>                          // placement new
#include "CNIFUnderMenuBar.h"
#include "CNIFEventWord.h"
#include "CIFVerticalScroll.h"
#include "CIFSkill.h"
#include "CIFQuickPartyWnd.h"
#include "SInstanceEnterRequest.h"
#include "SGuildRecord.h"
#include "CGuildManager.h"
#include "CNIFAllianceGuild.h"
#include "SAllianceGuild.h"
#include "SHostileGuildWar.h"
#include "SGuildWarDef.h"
#include "SStructNameRecord.h"
#include "CNIFWorldMap.h"
#include "Data/CCharacterData.h"
#include "CIFPartyMatchReqJoin.h"
#include "SQuestStateRecord.h"
#include "SQuestInfo.h"
#include "SQuest.h"
#include "CQuestManager.h"
#include "SSentOpcode.h"
#include "CGame.h"                      // GetSentOpcodeHistory, g_dwAutoMobItemRefObjId
#include "SDisplayConfig.h"              // the screen size (ShowNetOffMessage)
#include "CGFXMainFrame.h"               // g_pMainFrame
#include "CProcess.h"                    // the current process window
#include "CItemEffect.h"                // CItemEffect::AttachEffect (0x305C)
#include "CIEntity.h"
#include "CIDecoSkill.h"
#include "CEntityManager.h"             // g_pEntityManager
#include "CIParticleObj.h"              // g_CIParticleObjRuntimeClass
#include "SParticleObjCreateParam.h"
#include "Data/CSkillData.h"
#include <string.h>                     // memset
#include <stdlib.h>                     // _i64tow
#include "WStringFormat.h"               // FormatWString (0x653A20)
#include "FlagWarStatus.h"               // HandleFlagWarStatusPacket (0x4F8890)

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
#include "CIFFortressMap.h"
#include "CIFJobAlias.h"
#include "CIFNotify.h"   // ShowNotification (0x7B3EB0)
#include "CIFTaxManagement.h"


namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const char  kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInInterface.cpp";
    const int   ASSERT_LINE_EXCHANGE_PARTNER = 1549;   // OnExchangeStarted: GetGidObjectChecked
    const int   ASSERT_LINE_JOB_TYPE = 3092;           // OnJobExpUpdate
    const int   ASSERT_LINE_QUESTION_EXCHANGE = 1609;  // OnQuestionRequest: GetGidObjectChecked
    const int   ASSERT_LINE_QUESTION_KIND = 1677;      // OnQuestionRequest: a party kind other than 2 / 3
    // OnQuestionRequest: the question kinds of packet 0x3080.
    const BYTE  QUESTION_EXCHANGE           = 1;
    const BYTE  QUESTION_PARTY_INVITE       = 2;
    const BYTE  QUESTION_PARTY_INVITE2      = 3;
    const BYTE  QUESTION_RESURRECTION       = 4;
    const BYTE  QUESTION_GUILD_INVITE       = 5;
    const BYTE  QUESTION_UNION_INVITE       = 6;
    const BYTE  QUESTION_ENTER_INSTANCE     = 7;
    const BYTE  QUESTION_REBIRTH_MUTATION   = 8;
    const BYTE  QUESTION_TRAINING_CAMP_JOIN = 9;
    const BYTE  QUESTION_GUILD_WAR          = 10;
    const int   OPTION_ACCEPT_PARTY     = 1;           // SGameOptions::abOption00 switches
    const int   OPTION_ACCEPT_EXCHANGE  = 2;
    const DWORD TIMER_REBIRTH_ASK       = 15;          // the local player's rebirth question timer
    const int   SIMPLE_MSGBOX_REBIRTH_MUTATION   = 2;  // "simple_msgbox_type" of the boxes
    const int   SIMPLE_MSGBOX_ENTER_INSTANCE     = 4;
    const int   SIMPLE_MSGBOX_TRAINING_CAMP_JOIN = 8;
    const BYTE  JOB_DONATION_MENU = 0;                 // OnJobDonationResult kinds
    const BYTE  JOB_DONATION_DONE = 1;
    const BYTE  TOO_FAR_FROM_TRADE_CART = 1;           // OnTooFarError kinds
    const BYTE  TOO_FAR_FROM_MONSTER    = 2;
    const UINT  CONTROL_REQUEST_GUILD_WAR = 59;        // CGInterface panel: CIFRequestGuildWar (0x799890)
    const UINT  CONTROL_GP_HISTORY      = 186;         // CGInterface panel: CNIFGPHistoryWnd (0x799800)
    const WORD  ERROR_FRIEND_REQUEST_ANSWER = 0x640B;  // OnFriendRequestResult: an answer byte follows
    const BYTE  FRIEND_ANSWER_REFUSED   = 0;
    const BYTE  FRIEND_ANSWER_CANCELLED = 2;
    const BYTE  FRIEND_REQUEST_SENT     = 1;           // CNIFFriendWnd::m_byRequestState
    const BYTE  FRIEND_REQUEST_ASKED    = 2;

    // 0x799520: the friend window (child 646 of the NIF community window 177).
    CNIFFriendWnd* FriendWnd()
    {
        return static_cast<CNIFFriendWnd*>(g_pCGInterface->FindWnd177Child646());
    }
    const BYTE  JOB_TYPE_TRADER = 1;                   // CICUser::GetJobType
    const BYTE  JOB_TYPE_THIEF  = 2;
    const BYTE  JOB_TYPE_HUNTER = 3;
    // The job experience of a whole level in the level table column of the job type.
    int LevelJobExp(const SLevelRecord* pLevel, BYTE byJobType)
    {
        switch ( byJobType )
        {
        case JOB_TYPE_THIEF:  return pLevel->nJobExp_Robber;
        case JOB_TYPE_HUNTER: return pLevel->nJobExp_Hunter;
        default:              return pLevel->nJobExp_Trader;
        }
    }
    const DWORD NIF_QUEST_RE    = 188;                 // g_NInterfaceResource: CNIFQuestReward
    const int   CONTROL_PLAYER_MINI_INFO = 11;      // CGInterface child: CIFPlayerMiniInfo
    const UINT  CONTROL_SPECIALTY_STORE = 15;       // CGInterface panel: CIFStoreForPackage
    const BYTE  NPC_FUNCTION_11         = 11;       // OnNpcFunctionOpened: NPC functions without a FUNC_ name
    const BYTE  NPC_FUNCTION_13         = 13;
    const int   NPC_KIND_STORAGE        = 5;        // CGInterface::ToggleNpcTradeWnd: the storage
    const BYTE  JOB_ALIAS_CHECKED       = 0;        // OnJobAliasResult modes
    const BYTE  JOB_ALIAS_SET           = 1;
    const UINT  CONTROL_JOB_ALIAS       = 63;       // CGInterface panel: CIFJobAlias
    const BYTE  JOB_RANKING_ACTIVE      = 0;        // OnJobRanking kinds
    const BYTE  JOB_RANKING_CONTRIBUTION = 1;
    const BYTE  QUEST_TALK_QUEST_LIST   = 4;        // CIF_NPCTalk::SetupTalkMenu kinds with a quest list
    const BYTE  QUEST_TALK_QUEST_LIST_ITEM = 5;     //   (5: and an item name)
    const BYTE  GUILD_VOTE_STARTED      = 1;        // OnGuildVote actions
    const BYTE  GUILD_VOTE_ENDED        = 3;
    const BYTE  GUILD_VOTE_CHOICE_CHANGED = 4;
    const BYTE  GUILD_VOTE_TIME         = 5;
    const BYTE  GUILD_VOTE_ELECTED      = 1;        // GUILD_VOTE_ENDED outcomes
    const BYTE  GUILD_VOTE_BROKEN       = 2;
    const UINT  CONTROL_GUILD_MASTER_ELECTION = 57; // CGInterface panel: CIFGuildMasterElection
    const int   ASSERT_LINE_GUILD_VOTE_RESULT = 4928;
    const int   ASSERT_LINE_GUILD_VOTE_COUNT  = 4960;
    const int   ASSERT_LINE_GUILD_VOTE_ACTION = 4982;
    const BYTE  EQUIP_COOLDOWN_KIND     = 2;        // OnEquipCooldown
    const BYTE  EQUIP_COOLDOWN_STARTED  = 1;
    const BYTE  EQUIP_COOLDOWN_ENDED    = 2;
    const DWORD FREE_PVP_CAPE_COUNT     = 5;        // CICUser::GetUnknown828: the free-PVP cape 1 .. 5
    const int   EFFECT_FREE_PVP_CAPE_FIRST = (int)0x80000031;   // CICharactor::SetAttachedEffect, cape 1
    const BYTE  TIMER_FREE_PVP_CAPE_FIRST = 27;     // CGInterface::RestartTimer, cape 1
    const BYTE  GUILD_WAR_JOINED        = 0;        // OnUserGuildInfo: the guild war byte
    const BYTE  GUILD_WAR_LEFT          = 1;
    const BYTE  MESSENGER_FRIEND_ADDED  = 2;        // OnMessengerNotice jobs (MsgrJobNM)
    const BYTE  MESSENGER_FRIEND_REMOVED = 3;
    const BYTE  MESSENGER_FRIEND_STATUS = 4;
    const BYTE  MESSENGER_LETTER_RECEIVED = 8;
    const BYTE  MESSENGER_LETTER_UNKNOWN = 9;
    const BYTE  FRIEND_ONLINE           = 0;        // SFriend::byStatus
    const BYTE  FRIEND_OFFLINE          = 1;
    const int   ASSERT_LINE_MESSENGER_JOB = 5667;
    const BYTE  PVP_CAPE_NONE           = 0;        // CICUser::GetPvpCape
    const BYTE  PVP_CAPE_NONE_SPAWN     = 0xFF;
    const int   EFFECT_PVP_CAPE_FIRST   = (int)0x8000002C;   // CICharactor::SetAttachedEffect, cape 1
    const int   EFFECT_NAME_GUILD_WAR   = (int)0x80000028;
    const int   EFFECT_NAME_HOSTILE     = (int)0x8000001E;
    const BYTE  PARTY_INFO_SETTINGS     = 0x01;     // OnPartyInfo parts
    const BYTE  PARTY_INFO_MEMBERS      = 0x02;
    const BYTE  PARTY_JOB_DISBANDED     = 1;        // OnPartyUpdate jobs
    const BYTE  PARTY_JOB_MEMBER_JOINED = 2;
    const BYTE  PARTY_JOB_MEMBER_LEFT   = 3;
    const BYTE  PARTY_JOB_MEMBER_DATA   = 6;
    const BYTE  PARTY_JOB_LEADER_CHANGED = 9;
    const BYTE  PARTY_LEAVE_LOGOUT      = 1;        // PARTY_JOB_MEMBER_LEFT reasons
    const BYTE  PARTY_LEAVE_SECEDE      = 2;
    const BYTE  PARTY_LEAVE_SERVER_MIGRATION = 3;
    const BYTE  PARTY_LEAVE_BOOTED      = 4;
    const int   PARTY_GAUGE_STEPS       = 10;       // the health / mana nibbles of a party member
    const UINT  CONTROL_PARTY_MATCH     = 130;      // CGInterface panel: CIFPartyMatch (0x799680)
    const UINT  CONTROL_PARTY_MATCH_REQ_JOIN = 131; // CGInterface panel: CIFPartyMatchReqJoin (0x7996A0)

    // 0x799680: the party match window (NULL when not created).
    CIFPartyMatch* PartyMatchWnd()
    {
        return static_cast<CIFPartyMatch*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_PARTY_MATCH, true));
    }

    // The five cape checks of the free-PVP window: only cape byCape (1 .. 5; 0 none) checked.
    void SetCapeChecks(CNIFFreeBattlePvpSlot* pCapes, BYTE byCape)
    {
        pCapes->SetRedCapeChecked(byCape == 1);
        pCapes->SetGrayCapeChecked(byCape == 2);
        pCapes->SetBlueCapeChecked(byCape == 3);
        pCapes->SetWhiteCapeChecked(byCape == 4);
        pCapes->SetYellowCapeChecked(byCape == 5);
    }

    // The talk of a guild NPC (window shown) shows its menu again.
    void RefreshGuildNpcMenu()
    {
        CIFWnd* pNpcWindow = g_pCGInterface->GetNpcWindow();
        if ( !pNpcWindow->IsVisible() )
            return;
        CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(pNpcWindow)->GetTalk();
        if ( pTalk->HasFunction(CIF_NPCTalk::FUNC_GUILD) )
            pTalk->ShowNpcMenu();
    }

    // 0x7994B0: the specialty store (shop) window.
    CIFStoreForPackage* SpecialtyStore()
    {
        return static_cast<CIFStoreForPackage*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true));
    }
    const WORD  ERROR_GUILD_INVITATION_CLOSED = 0x4C10;   // OnGuildDataRefresh: closes the invitation box
    const int   MSGBOX_GUILD_INVITATION = 15;       // CMessageBoxManager::CloseMessageBox
    const WORD  ERROR_NOT_VOTE_TIME     = 0x4C33;   // OnMasterReleaseVote: a message box instead
    const WORD  ERROR_GUILD_WAR_NO_COMPENSATION = 0x4C45;   // OnGuildWarCompensation: likewise
    const BYTE  NPC_MENU_GUILD          = 15;       // CIF_NPCTalk menus
    const BYTE  NPC_MENU_JOB_FIRST      = 20;       // the job menus 20 .. 22
    const BYTE  NPC_MENU_JOB_LAST       = 22;

    // The NPC talk menu again when the talk offers a job menu (20 .. 22; the original finds 20 in the
    // talk's menu map inline, then asks HasMenu for 21 and 22).
    void ShowNpcJobMenu()
    {
        CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk();
        for ( BYTE byMenu = NPC_MENU_JOB_FIRST; byMenu <= NPC_MENU_JOB_LAST; ++byMenu )
        {
            if ( pTalk->HasFunction(byMenu) )
            {
                pTalk->ShowNpcMenu();
                return;
            }
        }
    }
    const BYTE  EXCHANGE_OFFER_ITEM     = 1;        // OnExchangeOwnOffer kinds
    const int   EQUIPMENT_SLOT_COUNT    = 13;       // inventory slots of the messages count the equipment
    const BYTE  SILK_RESULT_FAILURE     = 0xFF;     // OnSilkResult
    const UINT  CONTROL_NOTIFY          = 20;       // CGInterface panel: CIFNotify (inline 0x777BF0)
    // OnFortressAnswer (0xB05E) kinds (SUIEventInfo::byType).
    const BYTE  FORTRESS_TAX_INFO               = 0;
    const BYTE  FORTRESS_TAX_RATE               = 1;
    const BYTE  FORTRESS_TAX_COLLECTED          = 2;
    const BYTE  FORTRESS_STATE                  = 3;
    const BYTE  FORTRESS_STATE_NPC_MENU         = 4;
    const BYTE  FORTRESS_BUSINESS_INFO          = 5;
    const BYTE  FORTRESS_WAR_APPLY_INFO         = 6;
    const BYTE  FORTRESS_WAR_APPLIED            = 7;
    const BYTE  FORTRESS_WAR_APPLY_CANCELLED    = 8;
    const BYTE  FORTRESS_STRUCT_BUILT           = 10;
    const BYTE  FORTRESS_STRUCT_UPGRADED        = 11;
    const BYTE  FORTRESS_STRUCT_REPAIRED        = 12;
    const BYTE  FORTRESS_FORGE_OPEN             = 13;
    const BYTE  FORTRESS_FORGE_MADE             = 14;
    const BYTE  FORTRESS_FORGE_CANCELLED        = 15;
    const BYTE  FORTRESS_FORGE_DEALT            = 16;
    const BYTE  FORTRESS_FORGE_OPEN2            = 17;
    const BYTE  FORTRESS_FORGE_MADE2            = 18;
    const BYTE  FORTRESS_FORGE_CANCELLED2       = 19;
    const BYTE  FORTRESS_FORGE_DEALT2           = 20;
    const BYTE  FORTRESS_STRUCT_STATE           = 21;
    const BYTE  FORTRESS_DISMISSED              = 22;
    const BYTE  FORTRESS_STRUCT_DESTROYED       = 23;
    const BYTE  FORTRESS_STRUCT_VALUES          = 24;
    const BYTE  FORTRESS_GUILD_INTRODUCTION     = 25;
    const BYTE  FORTRESS_INTRODUCTION_CHANGED   = 26;
    const BYTE  FORTRESS_GP_HISTORY             = 27;
    const BYTE  FORTRESS_BUFF                   = 28;
    const BYTE  FORTRESS_DUNGEON_INFO           = 29;
    const BYTE  FORTRESS_NPC_MENU               = 30;
    const int   FORTRESS_OPTION_DUNGEON         = '3';  // CIF_NPCTalk::AddFortressOptions
    const UINT  CONTROL_GUILD_INTRO             = 185;  // CGInterface panel: CNIFGuildIntroWnd (0x7997F0)
    const UINT  CONTROL_FORTRESS_BUSINESS       = 302;  // CGInterface panel: CIFFortressBusiness (0x799790)
    const UINT  CONTROL_FORTRESS_WAR_APPLY      = 303;  // CGInterface panel: CIFFortressWarApplyWnd (0x7997B0)
    // OnGuildNotice (0x38F5) kinds.
    const BYTE  GUILD_NOTICE_REFRESH            = 0;
    const BYTE  GUILD_NOTICE_DISBANDED          = 1;
    const BYTE  GUILD_NOTICE_MEMBER_JOINED      = 2;
    const BYTE  GUILD_NOTICE_MEMBER_LEFT        = 3;
    const BYTE  GUILD_NOTICE_GUILD_UPDATE       = 5;
    const BYTE  GUILD_NOTICE_MEMBER_UPDATE      = 6;
    const BYTE  GUILD_NOTICE_ALLIANCE_JOINED    = 13;
    const BYTE  GUILD_NOTICE_ALLIANCE_GUILD_UPDATE = 14;
    const BYTE  GUILD_NOTICE_ALLIANCE_LEFT      = 18;
    const BYTE  GUILD_NOTICE_GRANT_RIGHTS       = 20;
    const BYTE  GUILD_NOTICE_MEMBERS_UPDATE     = 22;
    const BYTE  GUILD_NOTICE_WAR_STARTED        = 25;
    const BYTE  GUILD_NOTICE_WAR_END_COUNT      = 26;
    const BYTE  GUILD_NOTICE_WAR_END_COUNT2     = 27;
    const BYTE  GUILD_NOTICE_WAR_ENDED          = 28;
    const BYTE  GUILD_NOTICE_WAR_KILL           = 29;
    const BYTE  GUILD_NOTICE_WAR_VALUE          = 31;
    const BYTE  GUILD_NOTICE_HOSTILE_RENAMED    = 35;
    const BYTE  GUILD_NOTICE_WAR_REQUEST        = 50;
    const BYTE  GUILD_LEAVE_EXIT                = 1;    // GUILD_NOTICE_MEMBER_LEFT reasons
    const BYTE  GUILD_LEAVE_EXPELLED            = 2;
    const BYTE  ALLIANCE_LEAVE_EXIT             = 1;    // GUILD_NOTICE_ALLIANCE_LEFT reasons
    const BYTE  ALLIANCE_LEAVE_EXPELLED         = 2;
    const BYTE  ALLIANCE_LEAVE_DISSOLVED        = 3;
    const BYTE  ALLIANCE_UPDATE_NAME            = 0x01; // GUILD_NOTICE_ALLIANCE_GUILD_UPDATE field bits
    const BYTE  ALLIANCE_UPDATE_LEVEL           = 0x02;
    const BYTE  ALLIANCE_UPDATE_MASTER          = 0x04;
    const BYTE  ALLIANCE_UPDATE_MEMBER_COUNT    = 0x08;
    const BYTE  WAR_REQUEST_REFUSED             = 0;    // GUILD_NOTICE_WAR_REQUEST answers
    const BYTE  WAR_REQUEST_TIMED_OUT           = 2;
    const BYTE  WAR_REQUEST_SUGGESTION          = 3;
    const BYTE  HOSTILE_STATE_REQUESTING        = 1;    // CNIFHostileGuild::m_by78C
    const BYTE  HOSTILE_STATE_ASKED             = 2;
    const int   GUILD_WAR_END_COUNT_SECONDS     = 60;
    const WORD  OPCODE_PLAYER_ACTION            = 0x7074;
    const BYTE  PLAYER_ACTION_CANCEL            = 2;
    const WORD  ERROR_GUILD_SECESSION_PENALTY = 0x4C3C;   // OnGuildCreated: the remaining penalty follows
    const BYTE  EXCHANGE_OFFER_GOLD     = 2;
    const BYTE  GUILD_WAR_LIST_ADD      = 0;        // OnGuildWarListChange operations
    const BYTE  GUILD_WAR_LIST_REMOVE   = 1;
    const UINT  CONTROL_COS         = 120;      // CGInterface panel: CIFCOS
    const UINT  CONTROL_EXCHANGE    = 26;       // CGInterface panel: CIFExchange
    const WORD  ERROR_PARTY_JOIN_CANCELLED = 0x2C10;   // OnJoinPartyAck: closes the invitation box instead
    const int   MSGBOX_PARTY_INVITATION    = 6;        // CMessageBoxManager::CloseMessageBox
    const BYTE  ACTION_LOCK_MODE    = 2;        // CGInterface::m_by620 values from 2 keep the action flag

    const BYTE  RESULT_ERROR_2      = 2;        // OnNpcSelected
    const WORD  ERROR_CANT_SWAP_JOB_ITEM = 0x6007;
    const BYTE  VITAL_INFO_HP       = 0x01;     // the vital mask of a selected non-user
    const BYTE  VITAL_INFO_MP       = 0x02;
    const BYTE  VITAL_INFO_ABNORMAL = 0x04;
    const int   ASSERT_LINE_VITAL_MP       = 261;
    const int   ASSERT_LINE_VITAL_ABNORMAL = 262;
    const int   ASSERT_LINE_NPC_GATE       = 344;   // the GetGidObjectChecked lines of 0xB045
    const int   ASSERT_LINE_NPC_RECORD     = 459;
    const int   ASSERT_LINE_NPC_GATE_TIP   = 596;
    const BYTE  NPC_FUNCTION_2          = 2;        // the server's NPC function ids (CIF_NPCTalk::HasFunction)
    const BYTE  NPC_FUNCTION_STORE      = 4;
    const BYTE  NPC_FUNCTION_5          = 5;
    const BYTE  NPC_FUNCTION_JOB        = 12;
    const BYTE  NPC_FUNCTION_TELEPORT   = 28;
    const BYTE  NPC_FUNCTION_FORTRESS   = 31;
    const BYTE  NPC_FUNCTION_ARENA      = 33;
    const BYTE  JOB_STATE_NONE          = 4;        // a selected user without a job level
    const int   NPC_OPTION_FLAG_WAR     = 0x38;     // CIF_NPCTalk option ids
    const DWORD NPC_OPTION_ARENA        = 0x3A;
    const int   CONTROL_GHACHA          = 140;      // CGInterface panel: CIFGhaCha
    const DWORD NIF_UNDER_MENU_BAR      = 175;      // CNInterfaceResource ids
    const DWORD NIF_EVENT_WORD          = 178;
    const BYTE  ITEM_CHANGE_REF_ID      = 0x01;     // OnItemChanged mask bits
    const BYTE  ITEM_CHANGE_OPT_LEVEL   = 0x02;
    const BYTE  ITEM_CHANGE_VARIANCE    = 0x04;
    const BYTE  ITEM_CHANGE_QUANTITY    = 0x08;
    const BYTE  ITEM_CHANGE_DURABILITY  = 0x10;
    const BYTE  ITEM_CHANGE_MAGIC_PARAMS = 0x20;
    const BYTE  ITEM_CHANGE_STATE       = 0x40;
    const BYTE  ITEM_CHANGE_REMAIN_TIME = 0x80;
    const int   ASSERT_LINE_SKILL_LEARNED     = 2223;   // the skill / mastery answers
    const int   ASSERT_LINE_MASTERY_LEVEL_UP  = 2247;
    const int   ASSERT_LINE_MASTERY_WITHDRAWN = 2318;
    const int   ASSERT_LINE_DUMP_SENT_OPCODES = 6295;
    const BYTE  QUEST_STATE_ADDED       = 0;        // CICPlayer::UpdateQuestState kind
    const BYTE  QUEST_UPDATE_ADD        = 1;        // OnQuestUpdate kinds
    const BYTE  QUEST_UPDATE_CHANGE     = 2;
    const BYTE  QUEST_UPDATE_REMOVE     = 3;
    const BYTE  QUEST_UPDATE_REMOVE_2   = 4;
    const WORD  XMAS_ERROR_SOCKS        = 3;        // OnXmasEventResult errors
    const WORD  XMAS_ERROR_INVENTORY    = 4;

    CIFExchange* GetExchangeWnd()
    {
        return static_cast<CIFExchange*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_EXCHANGE, true));
    }
    const BYTE  QUEST_STATE_REMOVED = 1;        // CICPlayer::UpdateQuestState kind

    // Result 2 carries a WORD text id shown as a system message of nType; other results nothing.
    void ShowResult2Error(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult != 2 )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x86DBD0 [0xB006]
void CNetProcessIn::OnActionCancelAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->CancelLogoutCountdown();
        g_pCGInterface->RefreshPlayerActionState(0);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(15, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x871D50 [0x34B1]
void CNetProcessIn::OnStatusMessage(CMsgStreamBuffer* pMsg)
{
    HandleFlagWarStatusPacket(pMsg);
}

// 0x87FCB0 [0x3086]
void CNetProcessIn::OnExchangeSelfLocked(CMsgStreamBuffer* /*pMsg*/)
{
    GetExchangeWnd()->SetPartnerLocked(1);
}

// 0x87FD00 [0x3102]
void CNetProcessIn::OnAllianceGuilds(CMsgStreamBuffer* pMsg)
{
    g_charDependentData.ReadAllianceGuilds(pMsg);
    CNIFAllianceGuild* pAlliance = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetAllianceGuildWnd();
    pAlliance->RebuildGuildIdList();
    pAlliance->UpdateAllianceInfo(0);
    g_guildManager.UpdateGuildNameColors();
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    g_pLocalPlayer->SetGuildByName(&pGuild->strName, pGuild->dwGuildId, pGuild->dw08,
                                   g_charDependentData.m_dw248, g_charDependentData.m_dwAllianceId);
}

// 0x87FD90 [0x3109]
void CNetProcessIn::OnHostileGuilds(CMsgStreamBuffer* pMsg)
{
    g_charDependentData.ReadHostileGuilds(pMsg);
    CNIFGuildWar* pGuildWar = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetGuildWarWnd();
    if ( pGuildWar )
        pGuildWar->OnGuildWarChanged();
    g_guildManager.UpdateGuildNameColors();
    CICUser::UpdateAllUserNameColors();
}

// 0x880010 [0xB060]
void CNetProcessIn::OnCreatePartyAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput("OnCreatePartyAck[%d]", byResult);
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    if ( byResult == 1 )
    {
        DWORD dwPartyNumber = 0;
        *pMsg >> dwPartyNumber;
        g_charDependentData.GetParty()->dw18 = dwPartyNumber;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8800B0 [0xB062]
void CNetProcessIn::OnInvitePartyMemberAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput("OnInvitePartymemberAck[%d]", byResult);
    if ( byResult == 2 )
    {
        g_pCGInterface->m_by509 = 0;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880120 [0xB067]
void CNetProcessIn::OnJoinPartyAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput("OnJoinPartyAck[%d]", byResult);
    if ( g_charDependentData.IsLocalPartyLeader() )
        g_pCGInterface->m_by509 = 0;
    if ( byResult == 1 )
    {
        DWORD dwPartyNumber = 0;
        *pMsg >> dwPartyNumber;
        g_charDependentData.GetParty()->dw18 = dwPartyNumber;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_PARTY_JOIN_CANCELLED )
            g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(MSGBOX_PARTY_INVITATION);
        else
            g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880430 [0xB082]
void CNetProcessIn::OnExchangePartnerLocked(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        GetExchangeWnd()->SetSelfLocked(1);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8804A0 [0xB083]
void CNetProcessIn::OnExchangeConfirmed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    GetExchangeWnd()->SetConfirmed(1);
    if ( byResult == 1 )
    {
        GetExchangeWnd()->m_pConfirmButton->SetEnabled(false);     // inline 0x7B22F0
    }
    else if ( byResult == 2 )
    {
        GetExchangeWnd()->SetConfirmed(0);
        GetExchangeWnd()->m_pConfirmButton->SetEnabled(true);
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880520 [0xB084]
void CNetProcessIn::OnExchangeClosed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        GetExchangeWnd()->CIFWnd::CloseWindow();     // a direct call in the original
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880840 [0x3088]
void CNetProcessIn::OnExchangeFailed(CMsgStreamBuffer* pMsg)
{
    WORD wError = 0;
    *pMsg >> wError;
    if ( g_pCGInterface->m_by508 )                      // inline 0x777D70: the exchange window is open
        g_InterfaceNetSender.SendExchangeCancel();
    if ( g_pCGInterface->m_bHideStatusBars )            // inline 0x798DA0
        CGInterface::ForgetHiddenWindow(GetExchangeWnd()->GetWindowId());
    // The window must not be kept while it is hidden now (restored at the end).
    if ( !GetExchangeWnd()->IsKeepWhileHidden() )
        GetExchangeWnd()->SetKeepWhileHidden(1);
    g_pCGInterface->ToggleExchangeWnd(0);
    g_pCGInterface->m_by509 = 0;                        // inline setter 0x777BD0
    g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(CIFMessageBox::MSGBOX_PARTY_PROPOSAL2);
    g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(CIFMessageBox::MSGBOX_PARTY_PROPOSAL);
    g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(CIFMessageBox::MSGBOX_DEAL_ASK);
    g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_STT_STRGERR_ITEM_EXCHANGE_FAILED"));
    GetExchangeWnd()->SetKeepWhileHidden(0);
}

// 0x880970 [0x30E8]
void CNetProcessIn::OnCosGrade(CMsgStreamBuffer* pMsg)
{
    BYTE byGrade = 0;
    *pMsg >> byGrade;
    g_pLocalPlayer->m_byUnknown50E = byGrade;     // inline setter 0x9C7A70
    CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
    if ( pCosWnd && pCosWnd->GetInventoryWnd() )
        pCosWnd->GetInventoryWnd()->SetGradeStars(byGrade);
}

// 0x8809D0 [0xB05A]
void CNetProcessIn::OnResult2Error13(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 13);
}

// 0x880A70 [0xB03F]
void CNetProcessIn::OnResultError13(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 13);
}

// 0x880AC0 [0xB050]
void CNetProcessIn::OnStatPointUsed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        --g_pLocalPlayer->m_wStatPoints;
        g_pCGInterface->RefreshHudAfterAction();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;                         // dropped
    }
}

// 0x880B60 [0xB074]
void CNetProcessIn::OnActionLockMode(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    BYTE byMode = 0;
    *pMsg >> byResult;
    *pMsg >> byMode;
    g_pCGInterface->m_by620 = byMode;           // inline setter 0x778C30
    if ( byMode < ACTION_LOCK_MODE )
        g_pCGInterface->SetActionFlag(0);
    if ( byResult == 3 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(25, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881280 [0x30D7]
void CNetProcessIn::OnQuestRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwQuestId = 0;
    *pMsg >> dwQuestId;
    g_pLocalPlayer->UpdateQuestState(QUEST_STATE_REMOVED, dwQuestId, NULL);
}

// 0x8814B0 [0xB0D9]
void CNetProcessIn::OnQuestAbortResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwQuestId = 0;
        *pMsg >> dwQuestId;                      // dropped
        return;
    }
    if ( byResult != 2 )
        return;
    BYTE byError = 0;
    *pMsg >> byError;
    if ( byError == 4 )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_SR_ABORT_QUEST_ERROR_NOT_ALLOWED")->c_str());
    else if ( byError == 5 )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_QUEST_GIVEUP_1")->c_str());
}

// 0x881570 [0xB515]
void CNetProcessIn::OnQuestRewardResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    BYTE byError = 0;
    *pMsg >> byError;
    if ( byError == 2 )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_QUESTREWARD_ERROR")->c_str());
}

// 0x881670 [0x30EB]
void CNetProcessIn::OnSkipDword(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    *pMsg >> dwUnused;
}

// 0x881950 [0xB0F3]
void CNetProcessIn::OnResult2Error16ClearWait(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
}

// 0x8819B0 [0x3100]
void CNetProcessIn::OnGuildDataReleased(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    static_cast<CICUser*>(CIGIDObject::GetGidObject(dwGID))->ReleaseGuildData();
}

// 0x881F30 [0xB112]
void CNetProcessIn::OnResult2Error16(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 16);
}

// 0x882280 [0x3201]
void CNetProcessIn::OnEquipmentSlot7(CMsgStreamBuffer* pMsg)
{
    WORD wValue = 0;
    *pMsg >> wValue;
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    pEquipment->SetAmmunitionQuantity(wValue);
    pEquipment->ConsumeAmmunition(0);
}

// 0x882DE0 [0x3153]
void CNetProcessIn::OnInterfaceValues4AC(CMsgStreamBuffer* pMsg)
{
    DWORD dwA = 0;
    DWORD dwB = 0;
    DWORD dwC = 0;
    *pMsg >> dwA;
    *pMsg >> dwB;
    *pMsg >> dwC;
    g_pCGInterface->SetValues4AC(dwA, dwB, dwC);
}

// 0x8839E0 (called by the mission process 0x84AE90): the "network is off" message box. In game it is
// a message box of the interface (any older one closed, the interface timers stopped); before the
// interface exists a 308 x 144 box in the screen centre of the current process.
void CNetProcessIn::ShowNetOffMessage()
{
    if ( g_pCGInterface )
    {
        g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(CIFMessageBox::MSGBOX_NETOFF);
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, CIFMessageBox::MSGBOX_NETOFF, 0,
                                                                 g_dwLocalPlayerGID, LWString(L""));
        g_pCGInterface->ClearAllTimers();
        return;
    }
    const RECT rcBox = { GetCurrentDisplayConfig()->nScreenWidth / 2 - 150,
                         GetCurrentDisplayConfig()->nScreenHeight / 2 - 72, 308, 144 };
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
    pBox->SwitchBoxType(CIFMessageBox::LAYOUT_INFORMATION);
    pBox->SetupMessageBox(CIFMessageBox::MSGBOX_NETOFF, 0);
}

// 0x885550
void CNetProcessIn::ApplyGuildInfoBlock(CMsgStreamBuffer* pMsg)
{
    g_charDependentData.ClearAllGuildData();
    g_charDependentData.ReadGuildData(pMsg);
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RefreshGuildInfo();
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RebuildMemberList();
    g_pCGInterface->GetMainPopup()->m_pPartyWnd->RefreshParty();

    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(g_pLocalPlayer->GetCharName());
    if ( !pGuild->strName.empty() )
    {
        g_pLocalPlayer->SetGuildByName(&pGuild->strName, pGuild->dwGuildId, pGuild->dw08,
                                       g_charDependentData.m_dw248, g_charDependentData.m_dwAllianceId);
        if ( !pMember->strNickName.empty() )
            g_pLocalPlayer->SetGrantName(pMember->strNickName);
        if ( pMember->byAuthority )
            g_pLocalPlayer->SetSiegeAuthority(pMember->byAuthority);
    }
    g_charDependentData.RecomputeGuildMemberRanks();
    if ( CNIFGuildWar* pGuildWar = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetGuildWarWnd() )
        pGuildWar->SortContributions(0);
    if ( g_charDependentData.GetPendingVoteValue() )
    {
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                                           LWString(*g_TextStringManager.GetText(L"UIIT_CTL_MASTERRELEASE_NOTICE")),
                                           LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
    }
    g_guildManager.UpdateGuildNameColors();
}

// 0x880330 [0xB081]
void CNetProcessIn::OnExchangeStarted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    if ( byResult == 1 )
    {
        DWORD dwPartnerGID = 0;
        *pMsg >> dwPartnerGID;
        CICharactor* pPartner = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwPartnerGID, kSourceFile, ASSERT_LINE_EXCHANGE_PARTNER));
        if ( pPartner )
            GetExchangeWnd()->SetPartner(pPartner);
        GetExchangeWnd()->SetKeepWhileHidden(1);
        g_pCGInterface->ToggleExchangeWnd(1);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x88AA60 [0x3080]
void CNetProcessIn::OnQuestionRequest(CMsgStreamBuffer* pMsg)
{
    BYTE  byKind = 0;
    DWORD dwSenderGid = 0;
    *pMsg >> byKind >> dwSenderGid;
    CIGIDObject* pSender = CIGIDObject::GetGidObject(dwSenderGid);
    const SGameOptions& options = g_Game.m_gameOptions;
    CMessageBoxManager* pBoxes = g_pCGInterface->GetMessageBoxManager();
    switch ( byKind )
    {
    case QUESTION_EXCHANGE:
        // The exchange option off: refused at once.
        if ( !options.abOption00[OPTION_ACCEPT_EXCHANGE] )
        {
            g_InterfaceNetSender.SendExchangeAnswer(0);
            break;
        }
        if ( pSender && pSender->IsKindOf(&g_CICUserRuntimeClass) )
        {
            pBoxes->CloseGameplayMessageBoxes();
            pBoxes->CreateMessageBox(g_pCGInterface, CIFMessageBox::MSGBOX_DEAL_ASK, 0, dwSenderGid,
                                     pSender->m_strName);
            CICharactor* pPartner = static_cast<CICharactor*>(
                CIGIDObject::GetGidObjectChecked(dwSenderGid, kSourceFile, ASSERT_LINE_QUESTION_EXCHANGE));
            if ( pPartner )
                GetExchangeWnd()->SetPartner(pPartner);
        }
        break;

    case QUESTION_PARTY_INVITE:
    case QUESTION_PARTY_INVITE2:
    {
        BYTE bySettings = 0;
        *pMsg >> bySettings;
        if ( !options.abOption00[OPTION_ACCEPT_PARTY] )
        {
            // The party option off: refused at once.
            if ( byKind == QUESTION_PARTY_INVITE )
                g_InterfaceNetSender.SendPartyInviteRefuse();
            else if ( byKind == QUESTION_PARTY_INVITE2 )
                g_InterfaceNetSender.SendPartyInvite2Refuse();
            else if ( !BSAssertDialog(ASSERT_LINE_QUESTION_KIND, kSourceFile, "false") )
                __debugbreak();
            break;
        }
        // The proposal box gets the settings as (bit 2 << 2) | (bit 0 << 1) | bit 1.
        const BYTE bExpShared  = (bySettings & 1) ? 1 : 0;
        const BYTE bItemShared = (bySettings & 2) ? 1 : 0;
        const BYTE bSetting4   = (bySettings & 4) ? 1 : 0;
        if ( pSender && pSender->IsKindOf(&g_CICUserRuntimeClass) )
        {
            pBoxes->CloseGameplayMessageBoxes();
            const DWORD dwParam = ((bSetting4 * 2) | bExpShared) * 2 | bItemShared;
            pBoxes->CreateMessageBox(g_pCGInterface, CIFMessageBox::MSGBOX_PARTY_PROPOSAL, dwParam, dwSenderGid,
                                     pSender->m_strName);
        }
        break;
    }

    case QUESTION_RESURRECTION:
        // A resurrection offer replaces the rebirth boxes.
        g_pLocalPlayer->KillTimer(TIMER_REBIRTH_ASK);
        pBoxes->CloseMessageBox(CIFMessageBox::MSGBOX_REBIRTH);
        pBoxes->CloseMessageBox(CIFMessageBox::MSGBOX_SKILL_RESURRECTION);
        pBoxes->CreateMessageBox(g_pCGInterface, CIFMessageBox::MSGBOX_SKILL_RESURRECTION, 0, dwSenderGid, LWString(L""));
        break;

    case QUESTION_GUILD_INVITE:
    case QUESTION_UNION_INVITE:
        if ( pSender && pSender->IsKindOf(&g_CICUserRuntimeClass) )
        {
            SGuildRecord* pGuild = static_cast<CICUser*>(pSender)->GetGuild();
            if ( pGuild )
            {
                pBoxes->CloseGameplayMessageBoxes();
                const int nType = (byKind == QUESTION_GUILD_INVITE) ? CIFMessageBox::MSGBOX_GUILD_JOIN_REQUEST
                                                                     : CIFMessageBox::MSGBOX_GUILD_ALLY_JOIN;
                pBoxes->CreateMessageBox(g_pCGInterface, nType, 0, dwSenderGid, pGuild->strName);
            }
        }
        break;

    case QUESTION_ENTER_INSTANCE:
    {
        // The request body is read and dropped; the NPC window closes for the question.
        SInstanceEnterRequest request;
        request.Read(pMsg);
        if ( g_pCGInterface->GetNpcWindow() )
            g_pCGInterface->GetNpcWindow()->CloseWindow();
        CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
            g_pCGInterface, LWString(g_TextStringManager.GetText(L"UIIT_MSG_QUEST_ENTER_INSTANCE")->c_str()),
            LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL);
        if ( pBox )
        {
            pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_ENTER_INSTANCE);
            pBox->SetVisible(1);
            pBox->StartAutoCloseTimer();
        }
        break;
    }

    case QUESTION_REBIRTH_MUTATION:
    {
        g_pLocalPlayer->KillTimer(TIMER_REBIRTH_ASK);
        pBoxes->CloseMessageBox(CIFMessageBox::MSGBOX_REBIRTH);
        // (No NULL test of the box in the original.)
        CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
            NULL, *g_TextStringManager.GetText(L"UIIT_MSG_MSGBOX_ASK_REBIRTH_MUTATION"),
            LWString(L"UIIT_STT_AGREEMENT_BOX"), 1, NULL);
        pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_REBIRTH_MUTATION);
        pBox->StartAutoCloseTimer();
        break;
    }

    case QUESTION_TRAINING_CAMP_JOIN:
    {
        LString strNarrowName;
        *pMsg >> strNarrowName;
        LWString strName;
        strName.assign(MultiToLWString(strNarrowName), 0, LWString::npos);
        CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
            g_pCGInterface, LWString(L""), LWString(L"UIIT_PAG_PARTYMATCH_JOINREQUEST"), 1, NULL);
        if ( pBox )
        {
            LWString strText;
            LWString strFormatted;
            strText.assign(*FormatWString(&strFormatted, g_TextStringManager.GetText(L"UIIT_STT_TC_JOIN_REQUEST")->c_str(),
                                          strName.c_str()), 0, LWString::npos);
            pBox->SetMessageText(strText, 0xFFFFFFFF, 1);
            pBox->SetLayoutValue1(1);
            pBox->SetLayoutValue2(1);
            pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_TRAINING_CAMP_JOIN);
            pBox->SetVisible(1);
            pBox->StartAutoCloseTimer();
        }
        break;
    }

    case QUESTION_GUILD_WAR:
        OnGuildWarRequest(pMsg);
        break;
    }
}

// 0x8803F0 [0x3085]
void CNetProcessIn::OnExchangeRequested(CMsgStreamBuffer* pMsg)
{
    DWORD dwRequesterGID = 0;
    *pMsg >> dwRequesterGID;
    CIGIDObject* pRequester = CIGIDObject::GetGidObject(dwRequesterGID);
    if (!pRequester || !pRequester->IsKindOf(&g_CICUserRuntimeClass))
        return;
    GetExchangeWnd()->SetPartner(static_cast<CICharactor*>(pRequester));
    GetExchangeWnd()->SetKeepWhileHidden(1);
    g_pCGInterface->ToggleExchangeWnd(1);
}

// 0x880B10 [0xB051]
void CNetProcessIn::OnStatPointReturned(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        --g_pLocalPlayer->m_wStatPoints;
        g_pCGInterface->RefreshHudAfterAction();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
}

// 0x881090 [0x30CD]
void CNetProcessIn::OnPkPenaltyPoint(CMsgStreamBuffer* pMsg)
{
    DWORD dwSeconds = 0;
    *pMsg >> dwSeconds;
    g_pLocalPlayer->SetPKPenaltyPoint(dwSeconds);
    if ( !g_pCGInterface )
        return;
    static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO))->RefreshPkPenaltyTooltip();
    if ( g_pLocalPlayer->GetAccountFlag0() )
        g_pCGInterface->ShowSystemMessageColorFormat(0xFF, kSystemMessageColor, 1, L"(Test_GM)PK Penalties:%dseconds", dwSeconds);
}

// 0x881100 [0x30CE]
void CNetProcessIn::OnDailyPkCount(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    g_pLocalPlayer->SetDailyPK(byCount);
    if ( !g_pCGInterface )
        return;
    static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO))->RefreshPkPenaltyTooltip();
    if ( g_pLocalPlayer->GetAccountFlag0() )
        g_pCGInterface->ShowSystemMessageColorFormat(0xFF, kSystemMessageColor, 1, L"(Test_GM)PKCnt D:%d", byCount);
}

// 0x881170 [0x30D3]
void CNetProcessIn::OnTotalPkCount(CMsgStreamBuffer* pMsg)
{
    WORD wCount = 0;
    *pMsg >> wCount;
    g_pLocalPlayer->SetTotalPK(wCount);
    if ( !g_pCGInterface )
        return;
    static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO))->RefreshPkPenaltyTooltip();
    if ( g_pLocalPlayer->GetAccountFlag0() )
        g_pCGInterface->ShowSystemMessageColorFormat(0xFF, kSystemMessageColor, 1, L"(Test_GM)PKLevel L:%d", wCount);
}

// 0x881450 [0xB0D8]
void CNetProcessIn::OnQuestStarted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwQuestId = 0;
        *pMsg >> dwQuestId;
        g_pSoundBody->PlayUiSound(L"snd_quest");
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
}

// 0x881820 [0xB0F1]
void CNetProcessIn::OnGuildNpcMenuResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowNpcMenu();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881A70 [0xB0F9]
void CNetProcessIn::OnGuildNoticeUpdated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_COMMON_KNOW_REMIND_UPDATE"));
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881D00 [0xB106]
void CNetProcessIn::OnGuildVoteResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ReadVoteResult(pMsg);
        if ( SGuildVote* pVote = g_charDependentData.FindVoteByType(0) )
            g_pCGInterface->ToggleGuildMasterElectionWnd(1, pVote->dwVoteId, pVote->dwValue0C);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(21, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881D80 [0xB107]
void CNetProcessIn::OnResult2Error21(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 21);
}

// 0x881EC0 [0xB110]
void CNetProcessIn::OnHostileGuildResult(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 16);
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetHostileGuildWnd()->m_by78C = 0;   // setter 0x5BBF60
}

// 0x881FD0 [0xB304]
void CNetProcessIn::OnResultDwordError19(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(19, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x882030 [0xB30B]
void CNetProcessIn::OnLetterList(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ClearStoredEntries();
        g_charDependentData.ReadStoredEntries(pMsg);
        static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->RebuildLetterList();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881600 [0x30E0]
void CNetProcessIn::OnSpecialtyPrices(CMsgStreamBuffer* pMsg)
{
    CIFStoreForPackage* pStore = static_cast<CIFStoreForPackage*>(
        g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true));   // 0x7994B0
    BYTE byCount = 0;
    *pMsg >> byCount;
    for ( int nLeft = byCount; nLeft > 0; --nLeft )
    {
        DWORD dwRefItemId = 0;
        DWORD dwPrice = 0;
        *pMsg >> dwRefItemId;
        *pMsg >> dwPrice;
        pStore->SetItemPrice(dwRefItemId, dwPrice);
    }
}

// 0x8819E0 [0xB0F2], 0x881BD0 [0xB0FA] (two copies)
void CNetProcessIn::OnGuildNpcMenuResultChecked(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        if ( CIFWnd* pNpcWnd = g_pCGInterface->GetNpcWindow() )
        {
            if ( CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(pNpcWnd)->GetTalk() )
                pTalk->ShowNpcMenu();
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8820B0 [0xB309]
void CNetProcessIn::OnLetterSent(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_LETTER_SENDOK"));
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
    else
    {
        return;
    }
    static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->UpdateGuildLetterButtons();
}

// 0x882130 [0xB30A]
void CNetProcessIn::OnLetterDeleted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byIndex = 0;
        *pMsg >> byIndex;
        g_charDependentData.RemoveStoredEntry(byIndex);
        static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->RebuildLetterList();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x886AC0 [0xB04B]
void CNetProcessIn::OnEscapeResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    g_pCGInterface->OnEscapeCloseWnds();
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
    m_strLastTalkKey.assign("", (size_t)0);   // 0x886AFB: both branches clear the member (+0x58)
}

namespace
{
    // The fortress answer's one-byte schedule fields are stored as words (SYSTEMTIME).
    WORD ReadByteAsWord(CMsgStreamBuffer* pMsg)
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
        return byValue;
    }

    // The display name of the structure model dwRefObjId.
    const LWString* StructureName(DWORD dwRefObjId)
    {
        return g_TextStringManager.GetText(g_GlobalDataManager.GetCharacterData(dwRefObjId)->strNameStrID);
    }

    // 0x878B40, first part: the fields of the answer kind byKind into info (CNetProcessIn::m_uiEventInfo).
    void ReadFortressAnswer(SUIEventInfo& info, CMsgStreamBuffer* pMsg, BYTE byKind)
    {
        switch ( byKind )
        {
        case FORTRESS_TAX_INFO:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.wField0C;
            *pMsg >> info.nValue18;
            info.dwField00 = g_pCGInterface->GetSelectedObjectId();
            if ( CIFWnd* pTax = g_pCGInterface->GetWnd300() )
                static_cast<CIFTaxManagement*>(pTax)->OnTaxInfoReceived(&info);
            break;
        case FORTRESS_TAX_RATE:
            *pMsg >> info.wField0C;
            if ( CIFWnd* pTax = g_pCGInterface->GetWnd300() )
                static_cast<CIFTaxManagement*>(pTax)->OnTaxRateChanged(info.wField0C);
            break;
        case FORTRESS_TAX_COLLECTED:
        {
            *pMsg >> info.nValue10;
            if ( CIFWnd* pTax = g_pCGInterface->GetWnd300() )
                static_cast<CIFTaxManagement*>(pTax)->OnTaxCollected(info.nValue10);
            wchar_t szAmount[256];
            _i64tow(info.nValue10, szAmount, 10);
            g_pCGInterface->ShowSystemMessageFormat(0,
                g_TextStringManager.GetText(L"UIIT_MSG_FORT_MANAGER_TAXLEVY_COMPLETE")->c_str(), szAmount);   // 0xDDA828
            break;
        }
        case FORTRESS_STATE:
            *pMsg >> info.byField20;
            break;
        case FORTRESS_STATE_NPC_MENU:
            *pMsg >> info.byField20;
            static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowNpcMenu();
            break;
        case FORTRESS_BUSINESS_INFO:
            // Two schedules: month, day, day of week, hour, minute (one byte each).
            for ( int i = 0; i < 2; ++i )
            {
                SYSTEMTIME& time = info.aSchedule[i];
                time.wMonth     = ReadByteAsWord(pMsg);
                time.wDay       = ReadByteAsWord(pMsg);
                time.wDayOfWeek = ReadByteAsWord(pMsg);
                time.wHour      = ReadByteAsWord(pMsg);
                time.wMinute    = ReadByteAsWord(pMsg);
            }
            *pMsg >> info.byField7A;
            break;
        case FORTRESS_WAR_APPLY_INFO:
            // Four schedules (1 .. 4): month, day, hour, minute.
            for ( int i = 1; i < 5; ++i )
            {
                SYSTEMTIME& time = info.aSchedule[i];
                time.wMonth  = ReadByteAsWord(pMsg);
                time.wDay    = ReadByteAsWord(pMsg);
                time.wHour   = ReadByteAsWord(pMsg);
                time.wMinute = ReadByteAsWord(pMsg);
            }
            *pMsg >> info.byField21;
            if ( info.byField21 )
            {
                *pMsg >> info.dwField24;
                *pMsg >> info.byField28;
            }
            break;
        case FORTRESS_WAR_APPLIED:
            info.byField21 = 1;
            *pMsg >> info.dwField24;
            *pMsg >> info.byField28;
            break;
        case FORTRESS_WAR_APPLY_CANCELLED:
            info.byField21 = 0;
            *pMsg >> info.dwField24;
            *pMsg >> info.byField28;
            break;
        case FORTRESS_STRUCT_BUILT:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwField90;
            break;
        case FORTRESS_STRUCT_UPGRADED:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwField90;
            *pMsg >> info.byField98;
            break;
        case FORTRESS_STRUCT_REPAIRED:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwField90;
            *pMsg >> info.dwField94;
            break;
        case FORTRESS_FORGE_OPEN:
        case FORTRESS_FORGE_OPEN2:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.byFieldA0;
            if ( info.byFieldA0 )
            {
                *pMsg >> info.dwFieldA4;
                *pMsg >> info.wFieldA8;
                *pMsg >> info.byFieldAA;
                *pMsg >> info.nValueB0;
            }
            break;
        case FORTRESS_FORGE_MADE:
        case FORTRESS_FORGE_MADE2:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwFieldA4;
            *pMsg >> info.wFieldA8;
            *pMsg >> info.nValueB0;
            break;
        case FORTRESS_FORGE_CANCELLED:
        case FORTRESS_FORGE_CANCELLED2:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwFieldA4;
            break;
        case FORTRESS_FORGE_DEALT:
        case FORTRESS_FORGE_DEALT2:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwFieldA4;
            *pMsg >> info.wFieldA8;
            break;
        case FORTRESS_STRUCT_STATE:
            *pMsg >> info.dwSenderId;
            *pMsg >> info.dwFieldB8;
            *pMsg >> info.wFieldC2;
            g_pCGInterface->GetNpcWindow()->CloseWindow();
            break;
        case FORTRESS_STRUCT_DESTROYED:
            *pMsg >> info.dwFieldB8;
            break;
        case FORTRESS_STRUCT_VALUES:
        {
            *pMsg >> info.dwSenderId;
            BYTE byCount = 0;
            *pMsg >> byCount;
            for ( BYTE i = 0; i < byCount; ++i )
            {
                DWORD dwZoneId = 0;
                DWORD dwValue = 0;
                *pMsg >> dwZoneId;
                *pMsg >> dwValue;
                g_GlobalDataManager.FindStructure((BYTE)dwZoneId)->dwValue1C = dwValue;
            }
            if ( CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk() )
                pTalk->OpenFortressMap();
            break;
        }
        case FORTRESS_GUILD_INTRODUCTION:
        {
            *pMsg >> info.dwSenderId;
            LString strNarrow;
            *pMsg >> strNarrow;
            MultiToWide(strNarrow.c_str(), &info.strText);
            info.dwField00 = g_pCGInterface->GetSelectedObjectId();
            CNIFWnd* pIntro = g_NInterfaceResource.GetInterface(CONTROL_GUILD_INTRO);   // inline 0x7997F0
            if ( pIntro )
            {
                CGInterface::CenterNifWndOnScreen(pIntro);
                pIntro->SetVisible(1);
                pIntro->RequestTailReorder();
                static_cast<CNIFGuildIntroWnd*>(pIntro)->SetIntroduction(&info);
            }
            break;
        }
        case FORTRESS_GP_HISTORY:
        {
            BYTE byCount = 0;
            *pMsg >> byCount;
            CNIFWnd* pPanel = g_NInterfaceResource.GetInterface(CONTROL_GP_HISTORY);   // inline 0x799800
            if ( !pPanel )
                break;
            CNIFGPHistoryWnd* pHistory = static_cast<CNIFGPHistoryWnd*>(pPanel);
            CGInterface::CenterNifWndOnScreen(pHistory);
            pHistory->SetVisible(1);
            pHistory->RequestTailReorder();
            for ( BYTE i = 0; i < byCount; ++i )
            {
                __time32_t tTime = 0;
                DWORD      dwPoints = 0;
                BYTE       byCategory = 0;
                LString    strName;
                LWString   strWideName;
                *pMsg >> tTime;
                *pMsg >> strName;
                *pMsg >> dwPoints;
                *pMsg >> byCategory;
                MultiToWide(strName.c_str(), &strWideName);
                pHistory->AddHistoryEntry(tTime, strWideName, dwPoints, byCategory);
            }
            break;
        }
        }
    }

    // 0x878B40, second part: the windows and the messages of the answer kind byKind.
    void ShowFortressAnswer(SUIEventInfo& info, CMsgStreamBuffer* pMsg, BYTE byKind)
    {
        wchar_t szText[256];
        switch ( byKind )
        {
        case FORTRESS_TAX_INFO:
        case FORTRESS_TAX_RATE:
        case FORTRESS_TAX_COLLECTED:
            g_pCGInterface->ToggleTaxManagementWnd(1);
            break;
        case FORTRESS_STATE:
        case FORTRESS_STATE_NPC_MENU:
            g_charDependentData.SetDw310(info.byField20);
            break;
        case FORTRESS_BUSINESS_INFO:
            g_pCGInterface->ToggleFortressBusinessWnd(1);
            if ( CIFFortressBusiness* pBusiness = static_cast<CIFFortressBusiness*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_FORTRESS_BUSINESS, true)) )   // inline 0x799790
                pBusiness->OnBusinessInfoReceived(&info);
            break;
        case FORTRESS_WAR_APPLY_INFO:
        case FORTRESS_WAR_APPLIED:
        case FORTRESS_WAR_APPLY_CANCELLED:
            g_pCGInterface->ToggleFortressWarApplyWnd(1);
            if ( CIFWnd* pApply = g_pCGInterface->m_windows.FindValueByKey(CONTROL_FORTRESS_WAR_APPLY, true) )   // inline 0x7997B0
                static_cast<CIFFortressWarApplyWnd*>(pApply)->OnApplicationInfoReceived(&info);
            break;
        case FORTRESS_STRUCT_BUILT:
        {
            SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)info.dwField90);
            if ( !pStruct || !pStruct->adwValue00[0] )
                break;
            LWString strText = *StructureName(pStruct->adwValue00[0]);
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_FORT_BATTLEAIDE_CONSTRUCTION_COMPLETE")->c_str(),   // 0xDDA7C8
                       strText.c_str());
            strText = szText;
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            break;
        }
        case FORTRESS_STRUCT_UPGRADED:
        {
            SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)info.dwField90);
            if ( !pStruct )
                break;
            // The upgrade step of a gate tower (TypeID 1/2/5/2) of state 1 picks the target model.
            STypeID type = g_GlobalDataManager.GetTIDFromObjectID(pStruct->adwValue00[0]);
            int nStep = -1;
            if ( type.IsTypeId_1_2_5_2() && pStruct->byValue18 == 1 )
            {
                switch ( info.byField98 )
                {
                case 1: nStep = 0x40000000; break;
                case 2: nStep = (int)0x80000000; break;
                case 3: nStep = (int)0xC0000000; break;
                }
            }
            const DWORD dwNextId = g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[0], nStep);
            if ( g_GlobalDataManager.GetCharacterData(dwNextId) )
                pStruct->dwValue1C = g_GlobalDataManager.GetCharacterData(dwNextId)->adwExt264[2];
            LWString strText = *StructureName(pStruct->adwValue00[0]);
            const wchar_t* pszKey;
            if ( type.IsTypeId_1_2_5_5() )
            {
                pszKey = L"UIIT_MSG_FORT_BATTLEAIDE_CONSTRUCTION_COMPLETE";                    // 0xDDA7C8
            }
            else if ( !type.IsTypeId_1_2_5_4() || pStruct->byValue18 )
            {
                pStruct->adwValue00[0] = g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[0], -1);
                pszKey = L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_COMPLETE";                         // 0xDDA770
            }
            else
            {
                // A camp (TypeID 1/2/5/4) of state 0 becomes its built form: named after the new model.
                pStruct->adwValue00[0] = g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[0], -1);
                strText.assign(*StructureName(pStruct->adwValue00[0]), 0, LWString::npos);
                pszKey = L"UIIT_MSG_FORT_BATTLEAIDE_CONSTRUCTION_COMPLETE";                    // 0xDDA7C8
            }
            swprintf_s(szText, 256, g_TextStringManager.GetText(pszKey)->c_str(), strText.c_str());
            strText = szText;
            static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd())->OnRegionChanged();
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            break;
        }
        case FORTRESS_STRUCT_REPAIRED:
        {
            if ( SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)info.dwField90) )
            {
                pStruct->adwValue00[3] = info.dwField94;
                LWString strText = *StructureName(pStruct->adwValue00[0]);
                swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_FORT_BATTLEAIDE_REPAIR_COMPLETE")->c_str(),   // 0xDDA718
                           strText.c_str());
                strText = szText;
                g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
                g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            }
            static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd())->OnRegionChanged();
            if ( g_pCGInterface->GetWnd301() )
            {
                static_cast<CIFFortressMap*>(g_pCGInterface->GetWnd301())->RefreshWorldMap();
                static_cast<CIFFortressMap*>(g_pCGInterface->GetWnd301())->RefreshSelectedInfo();
            }
            break;
        }
        case FORTRESS_FORGE_OPEN:
        case FORTRESS_FORGE_OPEN2:
        {
            g_pCGInterface->ToggleFortressMakeItemWnd(1, byKind == FORTRESS_FORGE_OPEN ? 1 : 2);
            info.dwField00 = g_pCGInterface->GetSelectedObjectId();
            CIFWnd* pForge = g_pCGInterface->GetWnd304();
            static_cast<CIFFortressMakeItemWnd*>(pForge)->OnCraftingResponse(&info);
            int nMode = 0;
            if ( info.byFieldA0 )
                nMode = info.byFieldAA ? 1 : 2;
            static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->RefreshCraftingInfo(nMode);
            break;
        }
        case FORTRESS_FORGE_MADE:
        case FORTRESS_FORGE_MADE2:
            if ( g_pCGInterface->GetWnd304() )
            {
                info.dwField00 = g_pCGInterface->GetSelectedObjectId();
                static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->OnCraftingResponse(&info);
                static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->RefreshCraftingInfo(2);
            }
            break;
        case FORTRESS_FORGE_CANCELLED:
        case FORTRESS_FORGE_CANCELLED2:
            if ( g_pCGInterface->GetWnd304() )
                static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->RefreshCraftingInfo(0);
            break;
        case FORTRESS_FORGE_DEALT:
        case FORTRESS_FORGE_DEALT2:
            if ( CIFWnd* pForge = g_pCGInterface->GetWnd304() )
            {
                static_cast<CIFFortressMakeItemWnd*>(pForge)->SubtractCount(info.wFieldA8);
                const int nMode = static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->GetItemCount() != 0 ? 1 : 0;
                static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->RefreshCraftingInfo(nMode);
            }
            CIFFortressMakeItemWnd::ShowJobItemInInventory(info.wFieldA8);
            break;
        case FORTRESS_DISMISSED:
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(LWString(L"UIIT_MSG_FORT_COMMON_DISMISS_COMPLETE"))->c_str());   // 0xDDA6C8
            break;
        case FORTRESS_STRUCT_DESTROYED:
            // (The original does not check the structure for NULL.)
            g_GlobalDataManager.FindStructure((BYTE)info.dwFieldB8)->adwValue00[3] = 0;
            static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd())->OnRegionChanged();
            break;
        case FORTRESS_INTRODUCTION_CHANGED:
            g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_INTRODUCE_CHANGE"));   // 0xDDA658
            break;
        case FORTRESS_BUFF:
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(LWString(L"UIIT_MSG_FORTRESS_BUFF"))->c_str());   // 0xDDA698
            // (The original does not check the talk panel for NULL here.)
            static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowNpcMenu();
            break;
        case FORTRESS_DUNGEON_INFO:
        {
            BYTE byRemaining = 0, byState = 0, byLevel = 0, byField = 0;
            *pMsg >> byRemaining;
            *pMsg >> byState;
            if ( byState == 1 )
                *pMsg >> byLevel;
            *pMsg >> byField;
            CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk();
            SUIEventInfo* pRequest = pTalk->GetRequest();
            pRequest->abyFieldC4[0] = byRemaining;
            pRequest->abyFieldC4[1] = byLevel;
            pRequest->abyFieldC4[2] = byState;
            pRequest->abyFieldC4[3] = byField;
            int nIndex = 1;
            pTalk->AddFortressOptions(&nIndex, FORTRESS_OPTION_DUNGEON, 3);
            break;
        }
        case FORTRESS_NPC_MENU:
            if ( CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk() )
                pTalk->ShowNpcMenu();
            break;
        }
    }
}

// 0x878B40 [0xB05E]
void CNetProcessIn::OnFortressAnswer(CMsgStreamBuffer* pMsg)
{
    // (The original also constructs and destroys an unused local text record, 0x874E30.)
    BYTE byKind = 0;
    BYTE byResult = 0;
    *pMsg >> byKind;
    *pMsg >> byResult;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(30, wError, kSystemMessageColor, 0, 1);
        return;
    }
    if ( byResult != 1 )
        return;

    m_uiEventInfo.Reset();
    m_uiEventInfo.byType = byKind;
    ReadFortressAnswer(m_uiEventInfo, pMsg, byKind);
    ShowFortressAnswer(m_uiEventInfo, pMsg, byKind);
}

// 0x887330 [0x38F5] (stdcall in the original)
void CNetProcessIn::OnGuildNotice(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    CNIFGuildWnd* pGuildWnd = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd());
    wchar_t szText[256];
    switch ( byKind )
    {
    case GUILD_NOTICE_REFRESH:
        pGuildWnd->RefreshGuildInfo();
        pGuildWnd->RebuildMemberList();
        break;

    case GUILD_NOTICE_DISBANDED:
    {
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_BREAK_RESULT")->c_str(),   // 0xDDC3E0
                   g_charDependentData.GetGuild()->strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        LWString strNotice(szText);
        // inline 0x777BF0: the notify window (20) shows the text.
        static_cast<CIFNotify*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_NOTIFY, true))->ShowNotification(&strNotice);
        g_charDependentData.ClearAllGuildData();
        pGuildWnd->RefreshGuildInfo();
        pGuildWnd->RebuildMemberList();
        g_pCGInterface->GetMainPopup()->GetPartyWnd()->RefreshParty();     // 0x6A1EA0
        break;
    }

    case GUILD_NOTICE_MEMBER_JOINED:
    {
        DWORD dwMemberId = 0, dwRefObjId = 0, dw28 = 0, dwGrantRights = 0, dwDonatedPoints = 0;
        DWORD dwWarKills = 0, dwWarDeaths = 0;
        BYTE byLevel = 0, byPosition = 0, byStatus = 0, byAuthority = 0;
        LString strNameNarrow(""), strNickNarrow;
        LWString strName(L""), strNickName;
        *pMsg >> dwMemberId;
        *pMsg >> strNameNarrow;
        *pMsg >> byPosition;
        *pMsg >> byLevel;
        *pMsg >> dw28;
        *pMsg >> dwGrantRights;
        *pMsg >> dwDonatedPoints;
        *pMsg >> dwWarKills;
        *pMsg >> dwWarDeaths;
        *pMsg >> strNickNarrow;
        *pMsg >> dwRefObjId;
        *pMsg >> byAuthority;
        *pMsg >> byStatus;
        strName.assign(MultiToLWString(strNameNarrow), 0, LWString::npos);
        strNickName.assign(MultiToLWString(strNickNarrow), 0, LWString::npos);
        // The guild manager remembers the joining name (the guild window prints the join message once).
        g_guildManager.SetGuildName(strName);
        // (The original reads the authority byte but passes 0.)
        pGuildWnd->AddMember(dwMemberId, strName, dwRefObjId, byLevel, byPosition, dw28, dwGrantRights,
                             byStatus, dwDonatedPoints, dwWarKills, dwWarDeaths, strNickName, 0);
        g_pCGInterface->m_by509 = 0;                                        // inline setter 0x777BD0
        g_guildManager.UpdateGuildNameColors();
        break;
    }

    case GUILD_NOTICE_MEMBER_LEFT:
    {
        DWORD dwMemberId = 0;
        *pMsg >> dwMemberId;
        LWString strMemberName = g_charDependentData.FindGuildMember(dwMemberId)->strName;
        LWString strGuildName = g_charDependentData.GetGuild()->strName;
        const bool bSelf = strMemberName == g_pLocalPlayer->GetCharName();
        if ( bSelf )
            pGuildWnd->ResetGuild();
        else
            pGuildWnd->RemoveMember(dwMemberId);
        BYTE byReason = 0;
        *pMsg >> byReason;
        if ( byReason == GUILD_LEAVE_EXIT )
        {
            // Only the own exit is announced.
            if ( strMemberName == g_pLocalPlayer->GetCharName() )
            {
                swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_EXIT_RESULT")->c_str(),   // 0xDDC3A8
                           strGuildName.c_str());
                g_pCGInterface->ShowSystemMessageByType(0, szText);
            }
        }
        else if ( byReason == GUILD_LEAVE_EXPELLED )
        {
            if ( strMemberName == g_pLocalPlayer->GetCharName() )
                static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->UpdateGuildLetterButtons();
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_EXPULSION_RESULT")->c_str(),   // 0xDDC368
                       strMemberName.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        g_guildManager.UpdateGuildNameColors();
        break;
    }

    case GUILD_NOTICE_GUILD_UPDATE:
        pGuildWnd->OnGuildUpdate(pMsg);
        break;

    case GUILD_NOTICE_MEMBER_UPDATE:
    {
        DWORD dwMemberId = 0;
        BYTE byFlags = 0;
        *pMsg >> dwMemberId;
        *pMsg >> byFlags;
        pGuildWnd->OnMemberUpdate(dwMemberId, byFlags, pMsg);
        break;
    }

    case GUILD_NOTICE_ALLIANCE_JOINED:
    {
        DWORD dwGuildId = 0, dwMasterRefObjId = 0;
        BYTE byLevel = 0, byMemberCount = 0;
        LString strNameNarrow, strMasterNarrow;
        *pMsg >> dwGuildId;
        *pMsg >> strNameNarrow;
        *pMsg >> byLevel;
        *pMsg >> strMasterNarrow;
        *pMsg >> dwMasterRefObjId;
        *pMsg >> byMemberCount;
        CNIFAllianceGuild* pAlliance = pGuildWnd->GetAllianceGuildWnd();
        LWString strName = MultiToLWString(strNameNarrow);
        LWString strMasterName = MultiToLWString(strMasterNarrow);
        if ( pAlliance )
            pAlliance->OnAllianceGuildAdded(dwGuildId, byLevel, strName, strMasterName, dwMasterRefObjId, byMemberCount);
        g_guildManager.UpdateGuildNameColors();
        g_guildManager.UpdateGuildEmblems(&strName, dwGuildId, (DWORD)-1,
                                         g_charDependentData.m_dw248, g_charDependentData.m_dwAllianceId);
        break;
    }

    case GUILD_NOTICE_ALLIANCE_GUILD_UPDATE:
    {
        BYTE byFlags = 0;
        DWORD dwGuildId = 0, dwMasterRefObjId = 0;
        *pMsg >> byFlags;
        *pMsg >> dwGuildId;
        SAllianceGuild* pGuild = g_charDependentData.FindAllianceGuild(dwGuildId);
        if ( byFlags & ALLIANCE_UPDATE_NAME )
        {
            LString strNarrow;
            *pMsg >> strNarrow;
            pGuild->strName.assign(MultiToLWString(strNarrow), 0, LWString::npos);
        }
        if ( byFlags & ALLIANCE_UPDATE_LEVEL )
            *pMsg >> pGuild->byLevel;
        if ( byFlags & ALLIANCE_UPDATE_MASTER )
        {
            LString strNarrow;
            *pMsg >> strNarrow;
            pGuild->strMasterName.assign(MultiToLWString(strNarrow), 0, LWString::npos);
            *pMsg >> dwMasterRefObjId;
        }
        if ( byFlags & ALLIANCE_UPDATE_MEMBER_COUNT )
            *pMsg >> pGuild->byMemberCount;
        pGuildWnd->GetAllianceGuildWnd()->OnAllianceGuildChanged(dwGuildId, byFlags);
        // (The original does not check the alliance master guild for NULL.)
        if ( g_charDependentData.FindAllianceMasterGuild()->dwGuildId == dwGuildId )
            pGuildWnd->GetAllianceGuildWnd()->SetAllianceMaster(pGuild->strMasterName, dwMasterRefObjId);
        break;
    }

    case GUILD_NOTICE_ALLIANCE_LEFT:
    {
        BYTE byReason = 0;
        DWORD dwGuildId = 0;
        bool bAllianceGone = false;
        *pMsg >> byReason;
        switch ( byReason )
        {
        case ALLIANCE_LEAVE_EXIT:
        case ALLIANCE_LEAVE_EXPELLED:
        {
            *pMsg >> dwGuildId;
            LWString strName = g_charDependentData.FindAllianceGuild(dwGuildId)->strName;
            if ( strName == g_charDependentData.GetGuild()->strName )
            {
                // The own guild left: the alliance is gone for us.
                bAllianceGone = true;
                g_charDependentData.m_dwAllianceId = 0;
            }
            else
            {
                bAllianceGone = g_charDependentData.GetGuild()->mapAllianceGuilds.size() < 2;   // inline 0x988A60
            }
            const wchar_t* pszKey;
            if ( byReason == ALLIANCE_LEAVE_EXIT )
            {
                if ( g_charDependentData.GetAllianceMasterGuildId() == dwGuildId )
                    g_charDependentData.RefreshAllianceGuildDisplay();
                else
                    g_guildManager.UpdateGuildEmblems(&strName, dwGuildId, (DWORD)-1, 0, 0);
                pszKey = L"UIIT_MSG_GUILD_ALLY_EXIT_RESULT";                            // 0xDDC328
            }
            else
            {
                g_guildManager.UpdateGuildEmblems(&strName, dwGuildId, (DWORD)-1, 0, 0);
                pszKey = L"UIIT_MSG_GUILD_RESPECT_ALLY_EXPEL_RESULT";                   // 0xDDC2D0
            }
            swprintf_s(szText, 256, g_TextStringManager.GetText(pszKey)->c_str(), strName.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
            break;
        }
        case ALLIANCE_LEAVE_DISSOLVED:
            bAllianceGone = true;
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(L"UIIT_MSG_QUESTION_GUILD_RESPECT_ALLY_BREAKUP")->c_str());   // 0xDDC270
            g_charDependentData.RefreshAllianceGuildDisplay();
            break;
        }
        CNIFAllianceGuild* pAlliance = pGuildWnd->GetAllianceGuildWnd();
        if ( pAlliance )
        {
            if ( bAllianceGone )
                pAlliance->OnAllianceCleared();
            else
                pAlliance->OnAllianceGuildRemoved(dwGuildId);
        }
        g_guildManager.UpdateGuildNameColors();
        break;
    }

    case GUILD_NOTICE_GRANT_RIGHTS:
    {
        BYTE byCount = 0;
        *pMsg >> byCount;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            DWORD dwMemberId = 0, dwGrantRights = 0;
            *pMsg >> dwMemberId;
            *pMsg >> dwGrantRights;
            g_charDependentData.FindGuildMember(dwMemberId)->dwGrantRights = dwGrantRights;
        }
        break;
    }

    case GUILD_NOTICE_MEMBERS_UPDATE:
    {
        BYTE byCount = 0, byFlags = 0;
        *pMsg >> byCount;
        *pMsg >> byFlags;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            DWORD dwMemberId = 0;
            *pMsg >> dwMemberId;
            pGuildWnd->OnMemberUpdate(dwMemberId, byFlags, pMsg);
        }
        break;
    }

    case GUILD_NOTICE_WAR_STARTED:
    {
        SGuildWarDef def;
        def.Read(pMsg);
        if ( !def.dwGuildWarID )
            break;
        LString strNarrow;
        *pMsg >> strNarrow;
        LWString strHostileName = MultiToLWString(strNarrow);
        if ( CNIFGuildWar* pGuildWar = pGuildWnd->GetGuildWarWnd() )
            pGuildWar->OnGuildWarStarted(&def, &strHostileName);
        g_guildManager.UpdateGuildNameColors();
        CICUser::UpdateAllUserNameColors();
        break;
    }

    case GUILD_NOTICE_WAR_END_COUNT:
    case GUILD_NOTICE_WAR_END_COUNT2:
    {
        DWORD dwWarId = 0;
        *pMsg >> dwWarId;
        SHostileGuildInfo* pHostile = g_charDependentData.FindHostileGuild(dwWarId);
        LWString strGuildName = g_charDependentData.GetGuild()->strName;
        if ( pHostile )
        {
            wchar_t szBox[512];
            swprintf_s(szBox, 512, g_TextStringManager.GetText(L"UIIT_CTL_GUILDWAR_ENDCOUNT")->c_str(),   // 0xDDC1E0
                       strGuildName.c_str(), pHostile->strHostileGuildName.c_str());
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szBox), LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
            g_pCGInterface->StartGuildWarEndCountdown(GUILD_WAR_END_COUNT_SECONDS);
            pGuildWnd->GetHostileGuildWnd()->SetEndWarEnabled(0);
        }
        break;
    }

    case GUILD_NOTICE_WAR_ENDED:
    {
        DWORD dwWarId = 0, dwWinnerGuildId = 0;
        *pMsg >> dwWarId;
        *pMsg >> dwWinnerGuildId;
        if ( g_pLocalPlayer->m_nActionDelayMs )
        {
            // The own character (or the owner of the own COS) of a hostile guild stops its action.
            LWString strLocalName = *g_charDependentData.GetLocalName();
            CIGIDObject* pObject = CIGIDObject::GetGidObject(CIGIDObject::GetGidByName(strLocalName));
            CIGIDObject* pUser = NULL;
            if ( pObject )
            {
                if ( pObject->IsExactKindOf(&g_CICCosRuntimeClass) )
                    pUser = CIGIDObject::GetGidObject(static_cast<CICCos*>(pObject)->m_dwOwnerGID);
                else if ( pObject->IsExactKindOf(&g_CICUserRuntimeClass) )
                    pUser = pObject;
            }
            if ( pUser && g_charDependentData.IsHostileGuildName(*static_cast<CICUser*>(pUser)->GetGuildName())
                 && BeginNetRequest(OPCODE_PLAYER_ACTION, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_PLAYER_ACTION);
                BYTE byAction = PLAYER_ACTION_CANCEL;
                msg << byAction;
                SendNetMessage(&msg);
            }
        }
        if ( CNIFGuildWar* pGuildWar = pGuildWnd->GetGuildWarWnd() )
            pGuildWar->OnGuildWarEnded(dwWarId, dwWinnerGuildId);
        g_guildManager.UpdateGuildNameColors();
        CICUser::UpdateAllUserNameColors();
        break;
    }

    case GUILD_NOTICE_WAR_KILL:
    {
        BYTE byKillKind = 0;
        DWORD dwWarId = 0, dwScore = 0, dwMemberId = 0;
        LString strEnemyNarrow, strEnemyAltNarrow;
        *pMsg >> byKillKind;
        *pMsg >> dwWarId;
        *pMsg >> dwScore;
        *pMsg >> dwMemberId;
        *pMsg >> strEnemyNarrow;
        LWString strEnemyName = MultiToLWString(strEnemyNarrow);
        if ( strEnemyNarrow.empty() )
            *pMsg >> strEnemyAltNarrow;
        LWString strEnemyAltName = MultiToLWString(strEnemyAltNarrow);
        if ( CNIFGuildWar* pGuildWar = pGuildWnd->GetGuildWarWnd() )
            pGuildWar->OnGuildWarKill(byKillKind, dwWarId, dwScore, dwMemberId, &strEnemyName, &strEnemyAltName);
        break;
    }

    case GUILD_NOTICE_WAR_VALUE:
    {
        DWORD dwWarId = 0, dwValue = 0;
        *pMsg >> dwWarId;
        *pMsg >> dwValue;
        SHostileGuildWar* pWar = static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(dwWarId));
        pGuildWnd->GetGuildWarWnd();   // (the original fetches the war page without using it)
        pWar->dwField3C = dwValue;
        break;
    }

    case GUILD_NOTICE_HOSTILE_RENAMED:
    {
        DWORD dwGuildId = 0;
        LString strNarrow;
        *pMsg >> dwGuildId;
        *pMsg >> strNarrow;
        LWString strName = MultiToLWString(strNarrow);
        g_charDependentData.FindHostileGuildById(dwGuildId)->strHostileGuildName.assign(strName, 0, LWString::npos);
        if ( CNIFGuildWar* pGuildWar = pGuildWnd->GetGuildWarWnd() )
            pGuildWar->OnGuildWarChanged();
        g_guildManager.UpdateGuildNameColors();
        break;
    }

    case GUILD_NOTICE_WAR_REQUEST:
    {
        BYTE byAnswer = 0;
        *pMsg >> byAnswer;
        if ( byAnswer == WAR_REQUEST_REFUSED )
        {
            LString strNarrow;
            *pMsg >> strNarrow;
            LWString strName = MultiToLWString(strNarrow);
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILDWAR_WARREFUSAL")->c_str(),   // 0xDB1B14
                       strName.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
            LWString strNotice(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strNotice);
        }
        else if ( byAnswer == WAR_REQUEST_TIMED_OUT )
        {
            LString strNarrow;
            *pMsg >> strNarrow;
            LWString strName = MultiToLWString(strNarrow);
            CNIFHostileGuild* pHostile = pGuildWnd->GetHostileGuildWnd();
            const BYTE byState = pHostile->m_by78C;                         // inline 0x5BBF70
            if ( byState == HOSTILE_STATE_REQUESTING )
            {
                swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILDWARERR_REQUISITION_TIME_OUT")->c_str(),   // 0xDDC218
                           strName.c_str());
                g_pCGInterface->ShowSystemMessageByType(0, szText);
                LWString strNotice(szText);
                g_pCGInterface->ShowNotificationIfNonEmpty(&strNotice);
            }
            else if ( byState == HOSTILE_STATE_ASKED && pHostile->GetMsgBox() )
            {
                pHostile->DestroyMsgBox();
            }
        }
        else if ( byAnswer == WAR_REQUEST_SUGGESTION )
        {
            wchar_t szBox[512];
            swprintf_s(szBox, 256, L"%s\n%s",                                                   // 0xD93900
                       g_TextStringManager.GetText(L"UIIT_MSG_GUILDWAR_SUGGESTIONS_01")->c_str(),   // 0xDC0CC8
                       g_TextStringManager.GetText(L"UIIT_MSG_GUILDWAR_SUGGESTIONS_02")->c_str());  // 0xDC0D10
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szBox), LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        }
        break;
    }
    }
}

// 0x881740 [0xB0E6]
void CNetProcessIn::OnPrevJobInfo(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byJobA = 0, byJobC = 0, byJobB = 0;
        int  nValueA = 0, nValueC = 0, nValueB = 0;
        *pMsg >> byJobA;
        *pMsg >> nValueA;
        *pMsg >> byJobC;
        *pMsg >> nValueC;
        *pMsg >> byJobB;
        *pMsg >> nValueB;
        g_pCGInterface->TogglePrevJobInfoWnd(1, byJobA, nValueA, byJobB, nValueB, byJobC, nValueC);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881890 [0xB0F8]
void CNetProcessIn::OnGuildDataRefresh(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ReadGuildData(pMsg);
        g_charDependentData.RecomputeGuildMemberRanks();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RefreshGuildInfo();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RebuildMemberList();
        g_pCGInterface->GetMainPopup()->m_pPartyWnd->RefreshParty();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_GUILD_INVITATION_CLOSED )
            g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(MSGBOX_GUILD_INVITATION);
        else
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8832A0 [0x0FFC]
void CNetProcessIn::OnServerNotice(CMsgStreamBuffer* pMsg)
{
    pMsg->m_nRead = pMsg->m_nWritten;          // the message itself is not read
    SServerNotice notice;
    notice.byType = 0;
    notice.byKind = 0;
    notice.dwValue = 0;
    g_pClientNet->GetServerNotice(&notice);
    LWString strNotice = FormatTimeNoticeMessage(&notice);
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, strNotice.c_str());
}

// 0x88A770 [0x30EF]
void CNetProcessIn::OnGuildWarListChange(CMsgStreamBuffer* pMsg)
{
    BYTE  byOperation = 0;
    DWORD dwGuildId = 0;
    *pMsg >> byOperation;
    *pMsg >> dwGuildId;
    if ( byOperation == GUILD_WAR_LIST_ADD )
        g_guildWarMap.insert(dwGuildId);
    else if ( byOperation == GUILD_WAR_LIST_REMOVE )
        g_guildWarMap.erase(dwGuildId);
}

// 0x880590 [0x3089]
void CNetProcessIn::OnExchangeOwnOffer(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == EXCHANGE_OFFER_ITEM )
    {
        CSOItem item;
        BYTE bySlot = 0;
        *pMsg >> bySlot;
        item.Read(pMsg, 1);
        GetExchangeWnd()->SetSlotItem(true, bySlot, &item);
    }
    else if ( byKind == EXCHANGE_OFFER_GOLD )
    {
        __int64 n64Gold = 0;
        *pMsg >> n64Gold;
        GetExchangeWnd()->SetPartnerGold(n64Gold);
    }
}

// 0x880F80 [0x303D]
void CNetProcessIn::OnDerivedStats(CMsgStreamBuffer* pMsg)
{
    SCharacterDerivedStats* pStats = g_charDependentData.GetDerivedStats();
    *pMsg >> pStats->dwValue00;
    *pMsg >> pStats->dwValue04;
    *pMsg >> pStats->dwValue08;
    *pMsg >> pStats->dwValue0C;
    pMsg->ReadBytes(&pStats->dwValue10, 8);      // four WORDs (+0x10 .. +0x16)
    *pMsg >> pStats->dwMaxHealth;
    *pMsg >> pStats->dwMaxMana;
    *pMsg >> pStats->wStrength;
    *pMsg >> pStats->wIntellect;
    if ( !g_pLocalPlayer )
        return;
    g_pLocalPlayer->SetMaxHealth(pStats->dwMaxHealth);
    g_pLocalPlayer->SetMaxMana(pStats->dwMaxMana);
    g_pLocalPlayer->SetStrength(pStats->wStrength);
    g_pLocalPlayer->SetIntellect(pStats->wIntellect);
}

// 0x881AE0 [0xB0F6]
void CNetProcessIn::OnGuildPointsDonated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwPoints = 0;
        *pMsg >> dwPoints;
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_GP_SUBSCRIPION_RESULT")->c_str(), dwPoints);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8857B0 [0xB105]
void CNetProcessIn::OnMasterReleaseVote(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(*g_TextStringManager.GetText(L"UIIT_MSG_MRELEASE_VOTING")),
                                           LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_NOT_VOTE_TIME )
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                                               LWString(*g_TextStringManager.GetText(L"UIIT_MSG_MRELEASEERR_NOTVOTETIME")),
                                               LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        else
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x885AE0 [0xB114]
void CNetProcessIn::OnGuildWarCompensation(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwCount = 0;
        *pMsg >> dwCount;
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowGuildWarCompensation(dwCount);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_GUILD_WAR_NO_COMPENSATION )
            g_pCGInterface->CreateSimpleMsgBox(NULL, LWString(*g_TextStringManager.GetText(L"UIIT_CTL_GUILDWAR_NOTCOMPENSATION")),
                                               LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        else
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8890B0 [0xB0E1]
void CNetProcessIn::OnJobGuildJoined(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE  byJobType = 0;
        BYTE  byJobLevel = 0;
        DWORD dwJobData = 0;
        *pMsg >> byJobType;
        *pMsg >> byJobLevel;
        *pMsg >> dwJobData;
        g_pLocalPlayer->SetJobType(byJobType);
        g_pLocalPlayer->UpdateJobLevel(byJobLevel, dwJobData);
        ShowNpcJobMenu();
        g_GlobalDataManager.RequestJobGuide(byJobType);
        g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(L"UIIT_MSG_JOBGUILD_JOIN_COMPELET")->c_str());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x889210 [0xB0E2]
void CNetProcessIn::OnJobGuildLeft(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pLocalPlayer->SetJobType(0);
        g_pLocalPlayer->UpdateJobLevel(0, 0);
        g_pLocalPlayer->SetJobAlias(LWString(L""));
        ShowNpcJobMenu();
        g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(L"UIIT_MSG_JOBGUILD_WITHD_COMPELET")->c_str());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x889680 [0xB103]
void CNetProcessIn::OnGuildLeft(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIFWnd* pNpcWnd = g_pCGInterface->GetNpcWindow();
        CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(pNpcWnd)->GetTalk();
        if ( pNpcWnd->IsVisible() && pTalk->HasFunction(NPC_MENU_GUILD) )
            pTalk->ShowNpcMenu();
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(*g_TextStringManager.GetText(L"UIIT_MSG_MLEAVE_SUCCESS")),
                                           LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8806B0 [0x308C]
void CNetProcessIn::OnExchangeItems(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byCount = 0;
    *pMsg >> dwGID;
    *pMsg >> byCount;
    CIFExchange* pExchange = GetExchangeWnd();
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    // The own character's list carries the inventory slot of each item (the slots are locked).
    bool bOwnList;
    if ( dwGID == g_dwLocalPlayerGID )
    {
        bOwnList = true;
        pInventory->SetAllSlotsEnabled(1);
        pExchange->ClearSelfSlots();
    }
    else
    {
        bOwnList = false;
        pExchange->ClearPartnerSlots();
    }
    for ( int nLeft = byCount; nLeft > 0; --nLeft )
    {
        int nInventorySlot = 0;
        if ( bOwnList )
        {
            BYTE bySlot = 0;
            *pMsg >> bySlot;
            nInventorySlot = static_cast<BYTE>(bySlot - EQUIPMENT_SLOT_COUNT);
            pInventory->SetSlotEnabled(nInventorySlot, 0);
        }
        BYTE byIndex = 0;
        *pMsg >> byIndex;
        CSOItem item;
        item.Read(pMsg, 1);
        item.SetSlot(nInventorySlot);
        pExchange->SetSlotItem(!bOwnList, byIndex, &item);
    }
}

// 0x882E50 [0x3154]
void CNetProcessIn::OnSilkResult(CMsgStreamBuffer* pMsg)
{
    BYTE  byKind = 0;
    BYTE  byUnused = 0;
    DWORD dwAmount = 0;
    *pMsg >> byKind;
    *pMsg >> byUnused;
    *pMsg >> dwAmount;
    if ( byKind == SILK_RESULT_FAILURE )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_STRGERR_TRADE_FAILURE")->c_str());
        return;
    }
    static const wchar_t* const s_apszSilkTexts[] =
    {
        L"UIIT_STT_SILK_BUY_RESULT",          // 0
        L"UIIT_STT_SILK_BUY_CANCLE",          // 1
        L"UIIT_STT_SILK_BUY_RECEIVE",         // 2
        L"UIIT_STT_SILK_SEND_RESULT",         // 3
        L"UIIT_STT_SILK_POINT_BUY_RECEIVE",   // 4
        L"UIIT_STT_SILK_POINT_USE_RECEIVE",   // 5
    };
    if ( byKind >= sizeof(s_apszSilkTexts) / sizeof(s_apszSilkTexts[0]) )
        return;
    wchar_t szText[256];
    swprintf_s(szText, 256, g_TextStringManager.GetText(s_apszSilkTexts[byKind])->c_str(), dwAmount);
    g_pCGInterface->ShowSystemMessageByType(0, szText);
}

// 0x884A30 [0x30EC]
void CNetProcessIn::OnQuestTalkNotice(CMsgStreamBuffer* pMsg)
{
    LString strKey;
    *pMsg >> strKey;
    LWString strWideKey;
    strWideKey.assign(MultiToLWString(strKey), 0, LWString::npos);

    // While NPC talk windows are open (m_set4FC, inline 0x7787D0) a key repeated in a row is shown once.
    if ( !g_pCGInterface->m_set4FC.empty() )
    {
        if ( m_strLastTalkKey.compare(0, m_strLastTalkKey.size(), strKey.c_str(), strKey.size()) == 0 )
            return;
        m_strLastTalkKey.assign(strKey, 0, LString::npos);
    }

    const LWString* pText = g_TextStringManager.GetText(strWideKey);
    LWString strText;
    strText.assign(pText->c_str(), wcslen(pText->c_str()));
    g_pCGInterface->ShowNotificationIfNonEmpty42(&strText);
    if ( strKey.compare(0, strKey.size(), "SN_TALK_COMMON_END", 18) == 0 )
        g_pSoundBody->PlayUiSound(L"snd_quest_end");
}

// 0x884CA0 [0x3514]
void CNetProcessIn::OnQuestRewardWindow(CMsgStreamBuffer* pMsg)
{
    if ( CIFWnd* pNpcWnd = g_pCGInterface->GetNpcWindow() )
        pNpcWnd->SetVisible(0);

    DWORD   dwRewardId = 0;
    BYTE    byUnused = 0;                               // read, not used
    LString strTextKey;
    *pMsg >> dwRewardId;
    *pMsg >> byUnused;
    *pMsg >> strTextKey;
    g_pCGInterface->ToggleQuestReWnd(1);
    if ( g_NInterfaceResource.GetInterface(NIF_QUEST_RE) )        // inline 0x7995B0
    {
        CNIFQuestReward* pReward = static_cast<CNIFQuestReward*>(g_NInterfaceResource.GetInterface(NIF_QUEST_RE));
        pReward->SetQuestRewards(pMsg, dwRewardId, MultiToLWString(strTextKey), 0);
    }
}

// 0x884DD0 [0x30E6]
void CNetProcessIn::OnJobExpUpdate(CMsgStreamBuffer* pMsg)
{
    BYTE  byJobType = 0;
    BYTE  byJobLevel = 0;
    DWORD dwJobExp = 0;
    *pMsg >> byJobType;
    *pMsg >> byJobLevel;
    *pMsg >> dwJobExp;

    const BYTE  byOldLevel = g_pLocalPlayer->GetJobLevel();
    const DWORD dwOldExp   = g_pLocalPlayer->GetJobData0();
    if ( g_pLocalPlayer->GetJobType() != byJobType
         && !BSAssertDialog(ASSERT_LINE_JOB_TYPE, kSourceFile, "g_pMyPlayerObj->GetJobType() == byJobType") )
        __debugbreak();
    g_pLocalPlayer->UpdateJobLevel(byJobLevel, dwJobExp);

    LWString strJob;
    switch ( g_pLocalPlayer->GetJobType() )
    {
    case JOB_TYPE_TRADER: strJob.assign(L"MERCHANT", 8); break;
    case JOB_TYPE_THIEF:  strJob.assign(L"THIEF", 5);    break;
    case JOB_TYPE_HUNTER: strJob.assign(L"HUNTER", 6);   break;
    }

    wchar_t szKey[256];
    wchar_t szText[512];
    if ( byJobLevel > byOldLevel )
    {
        // The new class: its name, the level-up notice, then the experience gained over the old level.
        wchar_t szClassKey[256] = L"";     // the original leaves it uninitialised for another race
        wchar_t szLevelUpKey[256];
        switch ( g_pLocalPlayer->GetEffectiveReferenceData()->byCountry )   // slot 36
        {
        case 0: swprintf_s(szClassKey, 256, L"UIIT_STT_CLASS_%s_%d", strJob.c_str(), byJobLevel);    break;
        case 1: swprintf_s(szClassKey, 256, L"UIIT_STT_CLASS_EU_%s_%d", strJob.c_str(), byJobLevel); break;
        }
        swprintf_s(szLevelUpKey, 256, L"UIIT_STT_JOB_LVUP_%s_CLASS", strJob.c_str());
        const wchar_t* pszClass = g_TextStringManager.GetText(szClassKey)->c_str();
        swprintf_s(szText, 512, g_TextStringManager.GetText(szLevelUpKey)->c_str(), pszClass);
        LWString strNotice;
        strNotice.assign(szText, wcslen(szText));
        g_pCGInterface->ShowNotificationIfNonEmpty(&strNotice);

        swprintf_s(szKey, 256, L"UIIT_STT_JOB_EXP_%s_GET", strJob.c_str());
        SLevelRecord* pOldLevel = g_GlobalDataManager.GetLevelData(byOldLevel);
        swprintf_s(szText, 512, g_TextStringManager.GetText(szKey)->c_str(),
                   dwJobExp + LevelJobExp(pOldLevel, g_pLocalPlayer->GetJobType()) - dwOldExp);
        g_pCGInterface->ShowSystemMessageByType(1, szText);
        return;
    }

    if ( byJobLevel < byOldLevel )
    {
        swprintf_s(szKey, 256, L"UIIT_STT_JOB_EXP_%s_LOST", strJob.c_str());
        SLevelRecord* pNewLevel = g_GlobalDataManager.GetLevelData(byJobLevel);
        swprintf_s(szText, 256, g_TextStringManager.GetText(szKey)->c_str(),
                   dwOldExp + LevelJobExp(pNewLevel, g_pLocalPlayer->GetJobType()) - dwJobExp);
    }
    else if ( dwJobExp > dwOldExp )
    {
        swprintf_s(szKey, 256, L"UIIT_STT_JOB_EXP_%s_GET", strJob.c_str());
        swprintf_s(szText, 256, g_TextStringManager.GetText(szKey)->c_str(), dwJobExp - dwOldExp);
    }
    else if ( dwJobExp < dwOldExp )
    {
        swprintf_s(szKey, 256, L"UIIT_STT_JOB_EXP_%s_LOST", strJob.c_str());
        swprintf_s(szText, 512, g_TextStringManager.GetText(szKey)->c_str(), dwOldExp - dwJobExp);
    }
    else
    {
        return;
    }
    g_pCGInterface->ShowSystemMessageByType(1, szText);
}

// 0x881690 [0xB0EA]
void CNetProcessIn::OnControllerFlags(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 1 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        return;
    }
    DWORD dwFlagsLow = 0;
    DWORD dwFlagsHigh = 0;
    *pMsg >> dwFlagsLow;
    *pMsg >> dwFlagsHigh;
    // A late reply to the first welcome request can arrive after a retry.
    if ( dwFlagsLow == 1 && dwFlagsHigh == 0 && (g_GlobalDataManager.GetShownGuideMask() & 1) )
        return;
    g_GlobalDataManager.AddShownGuideMask(dwFlagsLow, dwFlagsHigh);
    if ( !g_pLocalPlayer )
        return;
    // The number of the highest set flag bit (1-based; 0 for no flag).
    // A logical shift (the original's arithmetic shift never reaches 0 with bit 63 set).
    unsigned __int64 nFlags = ((unsigned __int64)dwFlagsHigh << 32) | dwFlagsLow;
    DWORD dwBits = 0;
    while ( nFlags )
    {
        nFlags >>= 1;
        ++dwBits;
    }
    g_pLocalPlayer->ShowGameGuide(dwBits + 50000);
}

// 0x8830F0 [0xB0E5]
void CNetProcessIn::OnJobDonationResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byKind = 0;
        int  nValue = 0;
        *pMsg >> byKind;
        *pMsg >> nValue;
        if ( byKind == JOB_DONATION_MENU )
        {
            CIF_NPCWindow* pNpcWnd = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
            if ( pNpcWnd->GetTalk() )                   // inline 0x703FC0
            {
                int nIndex = 1;
                pNpcWnd->GetTalk()->ShowJobOutcome(&nIndex, nValue);
            }
        }
        else if ( byKind == JOB_DONATION_DONE )
        {
            g_pLocalPlayer->SetJobData2(nValue);
            g_pCGInterface->GetNpcWindow()->CloseWindow();
            const LWString strValue = FormatInt(nValue, 3, 0);
            g_pCGInterface->ShowSystemMessageByType(5, FormatToStaticWString(
                g_TextStringManager.GetText(L"UIIT_MSG_OUTCOM_COMPLETE")->c_str(), strValue.c_str()));
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        BYTE byUnused = 0;
        *pMsg >> wError;
        *pMsg >> byUnused;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x883520 [0xB059]
void CNetProcessIn::OnRebirthPointSet(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 1 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        return;
    }
    LWString strText;
    strText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_STATE_REBIRTH_POINT_APPOINT"), 0, LWString::npos);
    g_pCGInterface->ShowSystemMessageByType(5, strText.c_str());
    // The original looks the already translated text up as a key once more for the notice.
    g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strText));
}

// 0x883B10 [0x30E7]
void CNetProcessIn::OnTooFarError(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    wchar_t szText[512];
    LWString strText;
    if ( byKind == TOO_FAR_FROM_TRADE_CART )
        swprintf_s(szText, 512, g_TextStringManager.GetText(L"UIIT_MSG_COSERR_TOO_FAR_FROM_TRADECART")->c_str(), 100);
    else if ( byKind == TOO_FAR_FROM_MONSTER )
        swprintf_s(szText, 512, g_TextStringManager.GetText(L"UIIT_MSG_QUEST_ERR_TOO_FAR_FROM_MONSTER")->c_str(), 30);
    else
        return;
    strText.assign(szText, wcslen(szText));
    if ( !strText.empty() )
    {
        // The original looks the formatted text up as a key once more for the notice.
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strText));
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
}

// 0x885920 [0x7110] (also run by 0x88AA60)
void CNetProcessIn::OnGuildWarRequest(CMsgStreamBuffer* pMsg)
{
    LString strName;
    *pMsg >> strName;
    const LWString strWideName = MultiToLWString(strName);
    BYTE  byUnused = 0;
    BYTE  byWarKind = 0;
    DWORD dwValue1 = 0;
    DWORD dwValue2 = 0;
    *pMsg >> byUnused;
    *pMsg >> dwValue1;
    *pMsg >> byWarKind;
    *pMsg >> dwValue2;
    g_pCGInterface->ToggleRequestGuildWarWnd(1, 3);
    if ( CIFRequestGuildWar* pRequestWnd = static_cast<CIFRequestGuildWar*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_REQUEST_GUILD_WAR, true)) )   // inline 0x799890
    {
        pRequestWnd->SetWarDetails(strWideName, byWarKind, dwValue1, dwValue2);
        pRequestWnd->SetParam("overlapped_job_id", 0);
        pRequestWnd->SetParam("sender_jid", 0);
    }
    else
    {
        g_pCGInterface->ToggleRequestGuildWarWnd(0, 0);
    }
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetHostileGuildWnd()->m_by78C = 2;   // setter 0x5BBF60
}

// 0x885C20 [0xB501]
void CNetProcessIn::OnGuildPointHistory(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byCount = 0;
        *pMsg >> byCount;
        CNIFWnd* pPanel = g_NInterfaceResource.GetInterface(CONTROL_GP_HISTORY);   // inline 0x799800
        if ( !pPanel )
            return;
        CNIFGPHistoryWnd* pHistory = static_cast<CNIFGPHistoryWnd*>(pPanel);
        CGInterface::CenterNifWndOnScreen(pHistory);
        pHistory->CloseWindow();                        // hidden and emptied
        pHistory->SetVisible(1);
        pHistory->RequestTailReorder();
        LString  strName;
        LWString strWideName;
        for ( BYTE i = 0; i < byCount; ++i )
        {
            __time32_t tTime = 0;
            DWORD      dwPoints = 0;
            BYTE       byCategory = 0;
            *pMsg >> tTime;
            *pMsg >> strName;
            *pMsg >> dwPoints;
            *pMsg >> byCategory;
            MultiToWide(strName.c_str(), &strWideName);
            pHistory->AddHistoryEntry(tTime, strWideName, dwPoints, byCategory);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x885E50 [0xB302]
void CNetProcessIn::OnFriendRequestResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError != ERROR_FRIEND_REQUEST_ANSWER )
        {
            g_pCGInterface->ShowSystemMessage(19, wError, kSystemMessageColor, 0, 1);
        }
        else
        {
            BYTE byAnswer = 0;
            *pMsg >> byAnswer;
            LString strName;                            // read, not used
            if ( byAnswer == FRIEND_ANSWER_REFUSED )
            {
                *pMsg >> strName;
                g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(LWString(L"UIIT_MSG_FRIENDERR_REFUSAL")));
            }
            else if ( byAnswer == FRIEND_ANSWER_CANCELLED )
            {
                *pMsg >> strName;
                const BYTE byState = FriendWnd()->m_byRequestState;   // inline 0x5A6310
                if ( byState == FRIEND_REQUEST_SENT )
                    g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(LWString(L"UIIT_MSG_FRIEND_SYSCANCEL")));
                else if ( byState == FRIEND_REQUEST_ASKED )
                    g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(CIFMessageBox::MSGBOX_FRIEND_REQUEST);
            }
        }
    }
    FriendWnd()->m_byRequestState = 0;                  // inline 0x5A6300
}

// 0x886000 [0x7302]
void CNetProcessIn::OnFriendRequestReceived(CMsgStreamBuffer* pMsg)
{
    DWORD dwRequestId = 0;
    DWORD dwRequesterId = 0;
    LString strNameNarrow;
    *pMsg >> dwRequestId;
    *pMsg >> dwRequesterId;
    *pMsg >> strNameNarrow;
    LWString strName = MultiToLWString(strNameNarrow);
    CIFMessageBox* pBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
        g_pCGInterface, CIFMessageBox::MSGBOX_FRIEND_REQUEST, 2, g_dwLocalPlayerGID, strName);   // 0x77F0A0
    if ( pBox )
    {
        pBox->SetParam("1", dwRequestId);
        pBox->SetParam("2", dwRequesterId);
    }
    FriendWnd()->m_byRequestState = FRIEND_REQUEST_ASKED;      // inline 0x5A6300
}

// 0x886170 [0xB308]
void CNetProcessIn::OnLetterText(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byIndex = 0;
        LString strTextNarrow;
        *pMsg >> byIndex;
        *pMsg >> strTextNarrow;
        LWString strText = MultiToLWString(strTextNarrow);
        g_charDependentData.SetStoredEntryText(byIndex, strText);
        static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->OpenLetterByIndex(byIndex);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x888E30 [0xB046]
void CNetProcessIn::OnNpcFunctionOpened(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk();   // inline 0x703FC0
        BYTE byFunction = 0;
        *pMsg >> byFunction;
        g_pCGInterface->AddLock(byFunction);
        // The NPC's functions 13 and 11 lock as well when it offers them.
        const LSet<BYTE>::Type& setFunctions = pTalk->m_setNpcFunctions;
        if ( setFunctions.find(NPC_FUNCTION_13) != setFunctions.end() )
            g_pCGInterface->AddLock(NPC_FUNCTION_13);
        if ( setFunctions.find(NPC_FUNCTION_11) != setFunctions.end() )
            g_pCGInterface->AddLock(NPC_FUNCTION_11);

        switch ( byFunction )
        {
        case CIF_NPCTalk::FUNC_SHOP:
        {
            // The store of the selected line's shop tab group (0x778810).
            SNPCTalkOption* pOption = pTalk->GetSelectedOption();
            SpecialtyStore()->LoadStoreData(pOption->dwValue, pOption->dwParam, 0);
            g_pCGInterface->ToggleNpcTradeWnd(0, 1);
            break;
        }
        case CIF_NPCTalk::FUNC_STORAGE:
            g_pCGInterface->ToggleNpcTradeWnd(NPC_KIND_STORAGE, 1);
            break;
        case NPC_FUNCTION_11:
        case CIF_NPCTalk::FUNC_GACHA_MACHINE:
            g_pCGInterface->ToggleGhachaWindow(1);
            break;
        case CIF_NPCTalk::FUNC_SPECIAL_PRICE:
        {
            // The store again; the byte tells whether a trade pet trades here.
            SNPCTalkOption* pOption = pTalk->GetSelectedOption();
            BYTE bCosTrade = 0;
            *pMsg >> bCosTrade;
            SpecialtyStore()->SetCosTradeMode(bCosTrade != 0);
            SpecialtyStore()->LoadStoreData(pOption->dwValue, pOption->dwParam, bCosTrade);
            g_pCGInterface->ToggleNpcTradeWnd(0, 1);
            break;
        }
        case CIF_NPCTalk::FUNC_GUILD:
            g_InterfaceNetSender.SendOp7250Or7251(g_pCGInterface->GetSelectedObjectId(), 1);
            break;
        case CIF_NPCTalk::FUNC_MAGIC_OPTION:
            g_pCGInterface->ToggleGrantMagicAttributeWnd(1);
            g_pCGInterface->ShowInventoryPanel();
            break;
        case CIF_NPCTalk::FUNC_OPEN_MARKET:
            g_pCGInterface->ShowOpenMarketWindow(1);
            break;
        default:
            break;
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(13, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x889370 [0xB0E3]
void CNetProcessIn::OnJobAliasResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byMode = 0;
        LString strAliasNarrow;
        *pMsg >> byMode;
        *pMsg >> strAliasNarrow;
        LWString strAlias;
        strAlias.assign(MultiToLWString(strAliasNarrow), 0, LWString::npos);
        if ( byMode == JOB_ALIAS_CHECKED )
        {
            if ( CIFWnd* pAliasWnd = g_pCGInterface->m_windows.FindValueByKey(CONTROL_JOB_ALIAS, true) )   // 0x7998A0
                static_cast<CIFJobAlias*>(pAliasWnd)->OnAliasValidated(strAlias);
        }
        else if ( byMode == JOB_ALIAS_SET )
        {
            const bool bCreated = g_pLocalPlayer->GetJobAlias().size() == 0;
            const wchar_t* pszKey = bCreated ? L"UIIT_MSG_ALIAS_CREATE_COMPLETE"     // 0xDDC4FC
                                             : L"UIIT_MSG_ALIAS_MODIFY_COMPLETE";   // 0xDDC4BC
            g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(pszKey)->c_str());
            g_pLocalPlayer->SetJobAlias(strAlias);
        }
        // The talk of a job NPC shows its menu again.
        CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk();
        const LSet<BYTE>::Type& setFunctions = pTalk->m_setNpcFunctions;
        if ( setFunctions.find(CIF_NPCTalk::FUNC_JOB_TRADER) != setFunctions.end()
             || pTalk->HasFunction(CIF_NPCTalk::FUNC_JOB_THIEF)
             || pTalk->HasFunction(CIF_NPCTalk::FUNC_JOB_HUNTER) )
            pTalk->ShowNpcMenu();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        BYTE byMode = 0;
        LString strAliasNarrow;                     // read, not used
        *pMsg >> wError;
        *pMsg >> byMode;
        *pMsg >> strAliasNarrow;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x88A130 [0xB0E4]
void CNetProcessIn::OnJobRanking(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byJobType = 0;
        BYTE byRanking = 0;
        BYTE byRowCount = 0;
        *pMsg >> byJobType;
        *pMsg >> byRanking;
        *pMsg >> byRowCount;
        // A job type outside 1 .. 3 has no list (NULL): no rows and no window (the original
        // dereferences it).
        if ( byRanking == JOB_RANKING_ACTIVE )
        {
            LList<SGInterfaceTextRowA>::Type* pRows = g_pCGInterface->GetTextRowListA(byJobType);
            if ( !pRows )
                return;
            pRows->clear();
            for ( int nRow = 0; nRow < byRowCount; ++nRow )
            {
                SGInterfaceTextRowA row;
                *pMsg >> row.byRank;
                *pMsg >> row.strText;
                *pMsg >> row.by20;
                *pMsg >> row.dw24;
                *pMsg >> row.by28;
                pRows->push_back(row);
            }
            g_pCGInterface->ToggleJobActiveRankWnd(1, byJobType);
        }
        else if ( byRanking == JOB_RANKING_CONTRIBUTION )
        {
            LList<SGInterfaceTextRowB>::Type* pRows = g_pCGInterface->GetTextRowListB(byJobType);
            if ( !pRows )
                return;
            pRows->clear();
            for ( int nRow = 0; nRow < byRowCount; ++nRow )
            {
                SGInterfaceTextRowB row;
                *pMsg >> row.byRank;
                *pMsg >> row.strText;
                *pMsg >> row.by20;
                *pMsg >> row.dw24;
                pRows->push_back(row);
            }
            g_pCGInterface->ToggleJobContributionRankWnd(1, byJobType);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        BYTE byUnused = 0;
        *pMsg >> wError;
        *pMsg >> byUnused;
        *pMsg >> byUnused;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x889D90 [0x30D4]
void CNetProcessIn::OnQuestTalk(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    LString strKeyNarrow;
    *pMsg >> byKind;
    *pMsg >> strKeyNarrow;
    LWString strTextKey = MultiToLWString(strKeyNarrow);
    LList<LWString>::Type listQuests;
    LWString strItemCodeName;
    DWORD dwUnused = 0;
    if ( byKind >= QUEST_TALK_QUEST_LIST && byKind <= QUEST_TALK_QUEST_LIST_ITEM )
    {
        BYTE byQuestCount = 0;
        *pMsg >> byQuestCount;
        for ( int nQuest = 0; nQuest < byQuestCount; ++nQuest )
        {
            LString strQuestNarrow;
            *pMsg >> strQuestNarrow;
            listQuests.push_back(MultiToLWString(strQuestNarrow));
        }
        if ( byKind == QUEST_TALK_QUEST_LIST_ITEM )
        {
            LString strItemNarrow;
            *pMsg >> strItemNarrow;
            *pMsg >> dwUnused;
            strItemCodeName.assign(MultiToLWString(strItemNarrow), 0, LWString::npos);
        }
    }
    static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->SetupTalkMenu(
        &strTextKey, byKind, &listQuests, &strItemCodeName, dwUnused);
}

// 0x8897C0 [0x3908]
void CNetProcessIn::OnGuildVote(CMsgStreamBuffer* pMsg)
{
    BYTE byAction = 0;
    *pMsg >> byAction;
    switch ( byAction )
    {
    case GUILD_VOTE_STARTED:
    {
        DWORD dwVoteId = 0;
        BYTE byType = 0;
        DWORD dwValue = 0;
        *pMsg >> dwVoteId;
        *pMsg >> byType;
        *pMsg >> dwValue;
        g_charDependentData.AddVote(dwVoteId, byType, dwValue);
        RefreshGuildNpcMenu();
        break;
    }
    case GUILD_VOTE_ENDED:
    {
        DWORD dwVoteId = 0;
        BYTE byOutcome = 0;
        *pMsg >> dwVoteId;
        *pMsg >> byOutcome;
        if ( byOutcome == GUILD_VOTE_ELECTED )
        {
            DWORD dwMemberId = 0;
            *pMsg >> dwMemberId;
            const LWString& strGuild = g_charDependentData.GetGuild()->strName;
            const LWString* pMember = g_charDependentData.GetGuildMemberName(dwMemberId);
            wchar_t szText[256];
            swprintf_s(szText, 255, g_TextStringManager.GetText(L"UIIT_MSG_MRELEASE_BEELETED")->c_str(),   // 0xDDC5C4
                       strGuild.c_str(), pMember->c_str());
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szText), LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        }
        else if ( byOutcome == GUILD_VOTE_BROKEN )
        {
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, *g_TextStringManager.GetText(L"UIIT_MSG_MRELEASE_BROKEN"),   // 0xDDC590
                                               LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        }
        else if ( !BSAssertDialog(ASSERT_LINE_GUILD_VOTE_RESULT, kSourceFile,
                                  "\xc0\xdf\xb8\xf8\xb5\xc8 \xb0\xe1\xb0\xfa [%d]", byOutcome) )   // "wrong result [%d]" (EUC-KR)
        {
            __debugbreak();
        }
        g_charDependentData.RemoveVote(dwVoteId);
        RefreshGuildNpcMenu();
        if ( g_pCGInterface->m_windows.FindValueByKey(CONTROL_GUILD_MASTER_ELECTION, true) )   // 0x799880
            g_pCGInterface->ToggleGuildMasterElectionWnd(0, 0, -1);
        break;
    }
    case GUILD_VOTE_CHOICE_CHANGED:
    {
        DWORD dwVoteId = 0;
        BYTE byOldIndex = 0;
        BYTE byNewIndex = 0;
        BYTE byExpectedCount = 0;
        *pMsg >> dwVoteId;
        *pMsg >> byOldIndex;
        *pMsg >> byNewIndex;
        *pMsg >> byExpectedCount;
        if ( !g_charDependentData.FindVote(dwVoteId)->byState )
            break;
        if ( g_charDependentData.ChangeVoteChoice(dwVoteId, byOldIndex, byNewIndex) != (char)byExpectedCount
             && !BSAssertDialog(ASSERT_LINE_GUILD_VOTE_COUNT, kSourceFile,
                                "\xc5\xf5\xc7\xa5\xb0\xa1 \xc0\xcc\xbb\xf3\xc7\xd8.") )   // "the vote is strange." (EUC-KR)
        {
            __debugbreak();
        }
        if ( CIFWnd* pElection = g_pCGInterface->m_windows.FindValueByKey(CONTROL_GUILD_MASTER_ELECTION, true) )
            static_cast<CIFGuildMasterElection*>(pElection)->RefreshListItems();
        break;
    }
    case GUILD_VOTE_TIME:
    {
        DWORD dwVoteId = 0;
        DWORD dwRemaining = 0;
        *pMsg >> dwVoteId;
        *pMsg >> dwRemaining;
        g_charDependentData.SetVoteValue0C(dwVoteId, dwRemaining);
        if ( CIFWnd* pElection = g_pCGInterface->m_windows.FindValueByKey(CONTROL_GUILD_MASTER_ELECTION, true) )
            static_cast<CIFGuildMasterElection*>(pElection)->SetRemainingTime(dwRemaining);
        break;
    }
    default:
        if ( !BSAssertDialog(ASSERT_LINE_GUILD_VOTE_ACTION, kSourceFile, "FALSE") )
            __debugbreak();
        break;
    }
}

// 0x8822C0 [0x3041]
void CNetProcessIn::OnEquipCooldown(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE byKind = 0;
    *pMsg >> dwGID;
    *pMsg >> byKind;
    if ( byKind != EQUIP_COOLDOWN_KIND )
        return;
    BYTE byState = 0;
    *pMsg >> byState;
    if ( byState != EQUIP_COOLDOWN_STARTED && byState != EQUIP_COOLDOWN_ENDED )
        return;
    BYTE bySeconds = 0;
    *pMsg >> bySeconds;
    if ( g_pLocalPlayer->m_dwGID != dwGID )
    {
        // (The original does not check the object for NULL.)
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID);
        if ( pObject->IsKindOf(&g_CICUserRuntimeClass) )
            static_cast<CICUser*>(pObject)->StartEquipCooldown(bySeconds);
        return;
    }
    g_pLocalPlayer->StartEquipCooldown(bySeconds);
    if ( byState != EQUIP_COOLDOWN_STARTED || !bySeconds )
        return;
    // The free-PVP cape of the own character (1 .. 5): its effect, its timer; the cape choice locks.
    for ( DWORD dwCape = 1; dwCape <= FREE_PVP_CAPE_COUNT; ++dwCape )
    {
        if ( g_pLocalPlayer->GetUnknown828() != dwCape )
            continue;
        g_pLocalPlayer->SetAttachedEffect(EFFECT_FREE_PVP_CAPE_FIRST + (dwCape - 1));
        g_pCGInterface->RestartTimer((BYTE)(TIMER_FREE_PVP_CAPE_FIRST + (dwCape - 1)), bySeconds);
        CNIFFreeBattlePvp* pFreePvp = g_pCGInterface->GetFrPvpWnd();
        if ( pFreePvp && pFreePvp->GetCapeButtons() )
            pFreePvp->GetCapeButtons()->SetCapeChecksEnabled(0);
    }
}

// 0x88A420 [0x30FF]
void CNetProcessIn::OnUserGuildInfo(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    DWORD dwGuildId = 0;
    LString strGuildNarrow;
    *pMsg >> dwGID;
    *pMsg >> dwGuildId;
    *pMsg >> strGuildNarrow;
    LWString strGuildName = MultiToLWString(strGuildNarrow);
    // (The original casts the object to CICUser without a check.)
    CICUser* pUser = static_cast<CICUser*>(CIGIDObject::GetGidObject(dwGID));
    if ( !strGuildNarrow.empty() )
    {
        LString strGrantNarrow;
        DWORD dwCrestRevision = 0;
        DWORD dwUnionId = 0;
        DWORD dwUnionCrestRevision = 0;
        BYTE bySiegeAuthority = 0;
        BYTE byWarState = 0;
        *pMsg >> strGrantNarrow;
        *pMsg >> dwCrestRevision;
        *pMsg >> dwUnionId;
        *pMsg >> dwUnionCrestRevision;
        *pMsg >> bySiegeAuthority;
        pUser->SetSiegeAuthority(bySiegeAuthority);
        *pMsg >> byWarState;
        // The guilds at war with the local guild.
        if ( dwGuildId && byWarState == GUILD_WAR_JOINED )
            g_guildWarMap.insert(dwGuildId);
        if ( byWarState == GUILD_WAR_LEFT )
            g_guildWarMap.erase(dwGuildId);
        pUser->SetGuildByName(&strGuildName, dwGuildId, dwCrestRevision, dwUnionId, dwUnionCrestRevision);
        pUser->SetGrantName(MultiToLWString(strGrantNarrow));
    }
    if ( pUser->m_dwGID == g_pLocalPlayer->m_dwGID )
    {
        if ( CGWnd* pCommunity = g_pCGInterface->GetCommunityWnd() )
            static_cast<CNIFGuildWnd*>(pCommunity)->SetGuildName(strGuildName);
    }
}

// 0x886310 [0x3B07]
void CNetProcessIn::OnMessengerNotice(CMsgStreamBuffer* pMsg)
{
    BYTE byJob = 0;
    *pMsg >> byJob;
    switch ( byJob )
    {
    case MESSENGER_FRIEND_ADDED:
    {
        DWORD dwFriendId = 0;
        LString strNameNarrow;
        DWORD dwRefObjId = 0;
        *pMsg >> dwFriendId;
        *pMsg >> strNameNarrow;
        *pMsg >> dwRefObjId;
        LWString strName = MultiToLWString(strNameNarrow);
        g_charDependentData.AddFriend(dwFriendId, strName, dwRefObjId, FRIEND_ONLINE);
        FriendWnd()->RebuildFriendList();
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
            g_pCGInterface, CIFMessageBox::MSGBOX_FRIEND_CONCLUSION, 0, g_dwLocalPlayerGID, strName);   // 0x77F0A0
        break;
    }
    case MESSENGER_FRIEND_REMOVED:
    {
        DWORD dwFriendId = 0;
        *pMsg >> dwFriendId;
        g_charDependentData.RemoveFriend(dwFriendId);
        FriendWnd()->RebuildFriendList();
        break;
    }
    case MESSENGER_FRIEND_STATUS:
    {
        DWORD dwFriendId = 0;
        BYTE byStatus = 0xFF;
        *pMsg >> dwFriendId;
        *pMsg >> byStatus;
        g_charDependentData.SetFriendStatus(dwFriendId, byStatus);
        FriendWnd()->RefreshFriendRow(dwFriendId);
        const SFriend* pFriend = g_charDependentData.FindFriend(dwFriendId);
        // A friend of another name than the own character's logs in / out: a system line.
        const wchar_t* pszKey = NULL;
        if ( byStatus == FRIEND_ONLINE )
            pszKey = L"UIIT_MSG_FRIEND_CONNECT";        // 0xDDBFBC
        else if ( byStatus == FRIEND_OFFLINE )
            pszKey = L"UIIT_MSG_FRIEND_DISCONNECT";     // 0xDDBF84
        if ( pszKey && g_pLocalPlayer->GetCharName() != pFriend->strName )
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, g_TextStringManager.GetText(pszKey)->c_str(), pFriend->strName.c_str());
            LWString strText(szText);
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
        }
        break;
    }
    case MESSENGER_LETTER_RECEIVED:
    {
        LString strSenderNarrow;
        DWORD dwValue = 0;
        DWORD dwPackedTime = 0;
        *pMsg >> strSenderNarrow;
        *pMsg >> dwValue;
        *pMsg >> dwPackedTime;
        LWString strSender = MultiToLWString(strSenderNarrow);
        g_charDependentData.AddStoredEntry(strSender, dwValue, dwPackedTime, 0);
        static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->RebuildLetterList();
        // The letter icon unless the letter page is in view.
        if ( !g_pCGInterface->GetCommunityTabWnd()->IsVisible()
             || !static_cast<CGWnd*>(g_pCGInterface->FindWnd177Child700())->IsVisible() )
            g_pCGInterface->ToggleLetterAlarmIcon(1);
        break;
    }
    case MESSENGER_LETTER_UNKNOWN:
    {
        BYTE byUnused = 0;
        *pMsg >> byUnused;
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_LETTERERR_UNKNOWNLETTER"));   // 0xDDBF40
        break;
    }
    default:
        if ( !BSAssertDialog(ASSERT_LINE_MESSENGER_JOB, kSourceFile, "\xc0\xdf\xb8\xf8\xb5\xc8 MsgrJobNM (%d)", byJob) )   // "wrong MsgrJobNM (%d)" (EUC-KR)
            __debugbreak();
        break;
    }
}

// 0x8825D0 [0x3042]
void CNetProcessIn::OnEquipCooldownCancelled(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE byKind = 0;
    *pMsg >> dwGID;
    *pMsg >> byKind;
    if ( g_pLocalPlayer->m_dwGID != dwGID )
    {
        // (The original does not check the object for NULL.)
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID);
        if ( pObject->IsKindOf(&g_CICUserRuntimeClass) )
            static_cast<CICUser*>(pObject)->StartEquipCooldown(0);
        return;
    }
    g_pLocalPlayer->StartEquipCooldown(0);
    wchar_t szText[128];
    if ( byKind != EQUIP_COOLDOWN_KIND )
    {
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_STRIP_CANCEL")->c_str());     // 0xDDB704
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        return;
    }
    // The free-PVP cape change was cancelled.
    const wchar_t* pszKey;
    const BYTE byCape = g_pLocalPlayer->GetPvpCape();
    if ( g_pCGInterface->m_dw70C )                                          // inline 0x7796B0
        pszKey = L"UIIT_MGS_ERR_FRPVP_OFF_CANCEL";                          // 0xDDB7BC
    else if ( byCape != PVP_CAPE_NONE_SPAWN && byCape != PVP_CAPE_NONE )
        pszKey = L"UIIT_MGS_ERR_FRPVP_CANCEL_CHANGE_TEAM";                  // 0xDDB770
    else
        pszKey = L"UIIT_MGS_ERR_FRPVP_ON_CANCEL";                           // 0xDDB730
    swprintf_s(szText, 128, g_TextStringManager.GetText(pszKey)->c_str());
    g_pCGInterface->ShowSystemMessageByType(0, szText);

    CNIFFreeBattlePvp* pFreePvp = g_pCGInterface->GetFrPvpWnd();
    if ( pFreePvp && pFreePvp->GetCapeButtons() )
        pFreePvp->GetCapeButtons()->m_bCapeTakenOff = 0;                    // inline 0x5A5430
    g_pCGInterface->m_dw70C = 0;                                            // inline 0x7796C0
    for ( BYTE byTimer = TIMER_FREE_PVP_CAPE_FIRST; byTimer < TIMER_FREE_PVP_CAPE_FIRST + FREE_PVP_CAPE_COUNT; ++byTimer )
        g_pCGInterface->KillTimer(byTimer);
    if ( pFreePvp && pFreePvp->GetCapeButtons() )
    {
        CNIFFreeBattlePvpSlot* pCapes = pFreePvp->GetCapeButtons();
        pCapes->SetCapeChecksEnabled(1);
        for ( int nCape = 1; nCape <= (int)FREE_PVP_CAPE_COUNT; ++nCape )
            pCapes->SetCapeRequested(nCape, FALSE);
        SetCapeChecks(pCapes, 0);
    }

    // The own cape again: its effect and its check; without one the name effects of the spawn.
    const BYTE byNameEffects = g_pLocalPlayer->GetNameEffects();
    if ( byCape != PVP_CAPE_NONE_SPAWN && byCape != PVP_CAPE_NONE )
    {
        if ( byCape <= FREE_PVP_CAPE_COUNT )
        {
            g_pLocalPlayer->SetAttachedEffect(EFFECT_PVP_CAPE_FIRST + (byCape - 1));
            if ( pFreePvp && pFreePvp->GetCapeButtons() )
                SetCapeChecks(pFreePvp->GetCapeButtons(), byCape);
        }
        g_pLocalPlayer->SetUnknown828(0);
        return;
    }
    CICUser::s_bySpawnNameFlags &= ~CICUser::NAME_PVP_CAPE;
    g_pLocalPlayer->ClearAttachedEffect();
    g_pLocalPlayer->ApplyHostileAndNameFlags(CICUser::s_bySpawnNameFlags);
    BYTE byFlags = byNameEffects;
    const bool bHostile = (byNameEffects & CICUser::NAME_HOSTILE) != 0;
    if ( g_pLocalPlayer->HasHostileFlag() != bHostile || (g_pLocalPlayer->GetNameEffects() & CICUser::NAME_GUILD_WAR) )
        byFlags = bHostile ? (BYTE)(byFlags | CICUser::NAME_HOSTILE) : (BYTE)(byFlags & ~CICUser::NAME_HOSTILE);
    if ( g_pLocalPlayer->HasNameFlag() != (byFlags & CICUser::NAME_FLAG) )
    {
        byFlags = (CICUser::s_bySpawnNameFlags & CICUser::NAME_FLAG) ? (BYTE)(byFlags | CICUser::NAME_FLAG)
                                                                    : (BYTE)(byFlags & ~CICUser::NAME_FLAG);
    }
    g_pLocalPlayer->ApplyHostileAndNameFlags(byFlags);
    if ( byFlags & CICUser::NAME_GUILD_WAR )
        g_pLocalPlayer->SetAttachedEffect(EFFECT_NAME_GUILD_WAR);
    else if ( byFlags & CICUser::NAME_HOSTILE )
        g_pLocalPlayer->SetAttachedEffect(EFFECT_NAME_HOSTILE);
    else
        g_pLocalPlayer->ClearAttachedEffect();
    if ( pFreePvp && pFreePvp->GetCapeButtons() )
        SetCapeChecks(pFreePvp->GetCapeButtons(), 0);
    g_pLocalPlayer->SetUnknown828(0);
}

// 0x883CC0 [0x3065]
void CNetProcessIn::OnPartyInfo(CMsgStreamBuffer* pMsg)
{
    BYTE byParts = 0;
    *pMsg >> byParts;
    BSDebugOutput("OnPartyInfo[%d]", byParts);
    SPartyInfo* pParty = g_charDependentData.GetParty();
    *pMsg >> pParty->dwPartyId;
    if ( byParts & PARTY_INFO_SETTINGS )
    {
        DWORD dwLeaderId = 0;
        BYTE bySettings = 0;
        *pMsg >> dwLeaderId;
        *pMsg >> bySettings;
        g_charDependentData.ClearPartyMembers();
        pParty->dwLeaderId = dwLeaderId;
        g_charDependentData.SetLocalPartyLeader(dwLeaderId == pParty->dw18);
        g_charDependentData.SetPartySettings((bySettings & 1) != 0, (bySettings & 2) != 0, (bySettings & 4) != 0);
        g_pCGInterface->GetMainPopup()->GetPartyWnd()->UpdatePartySettingText();
        g_pCGInterface->GetQuickPartyWnd()->SetMoveLocked(0);
    }
    if ( byParts & PARTY_INFO_MEMBERS )
    {
        BYTE byMemberCount = 0;
        *pMsg >> byMemberCount;
        for ( int nMember = 0; nMember < byMemberCount; ++nMember )
        {
            SPartyMemberPacket member;
            member.Read(pMsg);
            if ( member.strName.empty() )
                g_pCGInterface->ShowSystemMessageColorFormat(255, kSystemMessageColor, 1, L"Party  member name very short!!");
            g_charDependentData.AddPartyMember(member, PARTY_GAUGE_STEPS, PARTY_GAUGE_STEPS);
            g_charDependentData.FindPartyPlayerById(member.dwPlayerId)->dwModelId = member.dwModelId;
        }
        CICUser::UpdateListedNameColors();
    }
    g_pCGInterface->GetMainPopup()->GetPartyWnd()->RefreshParty();     // 0x6A1EA0
    if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
    {
        pPartyMatch->RefreshMemberRows();
        pPartyMatch->RefreshButtonStates();
    }
}

// 0x883F90 [0xB069]
void CNetProcessIn::OnPartyMatchRegistered(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        SPartyRegPacket registration;
        registration.Read(pMsg);
        g_charDependentData.m_partyReg.SetRegistration(&registration);
        if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
        {
            pPartyMatch->RefreshMemberRows();
            pPartyMatch->RefreshButtonStates();
        }
        if ( CIFParty* pPartyWnd = g_pCGInterface->GetMainPopup()->GetPartyWnd() )
            pPartyWnd->SetSettingsButtonEnabled(0);
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_PARTYMATCH_RECORD_COMPLETE"));   // 0xDDBAB0
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8840D0 [0xB06A]
void CNetProcessIn::OnPartyMatchModified(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        SPartyRegPacket registration;
        registration.Read(pMsg);
        g_charDependentData.m_partyReg.SetRegistration(&registration);
        if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
        {
            pPartyMatch->RefreshMemberRows();
            pPartyMatch->RefreshButtonStates();
        }
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_PARTYMATCH_MODIFY_COMPLETE"));   // 0xDDBAF8
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8801E0 [0xB06B]
void CNetProcessIn::OnPartyMatchDeleted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwRegId = 0;
        *pMsg >> dwRegId;
        CPartyRegDataMgr& partyReg = g_charDependentData.m_partyReg;
        if ( partyReg.GetEntry()->dwRegId == dwRegId )
        {
            // The own registration is gone: the party settings may be changed again.
            partyReg.SetEntry(NULL);
            CIFParty* pPartyWnd = g_pCGInterface->GetMainPopup()->GetPartyWnd();
            if ( pPartyWnd && !g_charDependentData.IsPartyActive() && !PartyMatchWnd() )
                pPartyWnd->SetSettingsButtonEnabled(1);
        }
        else if ( CPartyRegData* pPage = partyReg.GetCurrentPageRegistrations() )
        {
            pPage->RemoveEntry(dwRegId);
        }
        else
        {
            g_InterfaceNetSender.SendPartyMatchListRequest(partyReg.m_byPage);
        }
        if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
        {
            pPartyMatch->RemovePartyId(dwRegId);
            pPartyMatch->RefreshMemberRows();
            pPartyMatch->RefreshButtonStates();
        }
        // A delete made to register again (CIFPartyMatch::ReRegisterOwnParty) reports its own text.
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(
            CIFPartyMatch::s_bDeleteForReRegister ? L"UIIT_MSG_PARTYMATCH_DELETE_COMPLETE2"
                                                  : L"UIIT_MSG_PARTYMATCH_DELETE_COMPLETE"));
        CIFPartyMatch::s_bDeleteForReRegister = 0;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8841F0 [0xB06C]
void CNetProcessIn::OnPartyMatchList(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byPageCount = 0;
        BYTE byPage = 0;
        BYTE byCount = 0;
        *pMsg >> byPageCount;
        *pMsg >> byPage;
        *pMsg >> byCount;
        CPartyRegDataMgr& partyReg = g_charDependentData.m_partyReg;
        partyReg.SetPageInfo(byPage, byPageCount);

        // The own registration is the one of the party master (or the local character alone).
        LWString strOwnMaster;
        if ( g_charDependentData.IsPartyActive() )
            strOwnMaster.assign(
                g_charDependentData.FindPartyPlayerById(g_charDependentData.GetParty()->dwLeaderId)->strName,
                0, LWString::npos);
        if ( strOwnMaster.empty() )
            strOwnMaster.assign(g_pLocalPlayer->m_strName, 0, LWString::npos);

        CPartyRegData* pPage = NULL;
        if ( byCount )
        {
            pPage = g_poolPartyRegData.New();                  // 0x882FF0
            pPage->m_dwReserved04 = g_dwFrameTime;
        }
        SPartyRegEntry entry;
        bool bOwnFound = false;
        for ( int i = 0; i < byCount; ++i )
        {
            LString strMaster;
            LString strTitle;
            *pMsg >> entry.dwRegId;
            *pMsg >> entry.dwReserved04;
            *pMsg >> strMaster;
            *pMsg >> entry.byCountry;
            *pMsg >> entry.byMemberCount;
            *pMsg >> entry.byPartyMode;
            *pMsg >> entry.byPurpose;
            *pMsg >> entry.byMinLevel;
            *pMsg >> entry.byMaxLevel;
            *pMsg >> strTitle;
            MultiToWide(strTitle.c_str(), &entry.strLeader);
            MultiToWide(strMaster.c_str(), &entry.strTitle);
            // Only the first registration can be the own one; it is kept apart from the page.
            if ( i == 0 && entry.strTitle == strOwnMaster )
            {
                partyReg.SetEntry(&entry);
                bOwnFound = true;
            }
            else if ( !bOwnFound || entry.strTitle != strOwnMaster )
            {
                pPage->AddEntry(&entry);
            }
        }
        partyReg.SetPageRegistrations(byPage, pPage);
        if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
        {
            pPartyMatch->RefreshPartyList();
            pPartyMatch->RefreshButtonStates();
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// The next queued party of the auto match is asked (UIIT_MSG_PARTYMATCH_AUTO_PROGRESS), or the auto
// match failed and the party-match buttons are enabled again (shared tail of 0x8847D0).
static void ContinueAutoMatch()
{
    const wchar_t* pszText;
    if ( g_pCGInterface->m_autoMatchQueue.ProcessNext() )
    {
        pszText = L"UIIT_MSG_PARTYMATCH_AUTO_PROGRESS";
    }
    else
    {
        if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
            pPartyMatch->SetButtonsDisabled(0);
        pszText = L"UIIT_MSG_PARTYMATCH_AUTO_FAILURE";
    }
    g_pCGInterface->ShowSystemMessageByType(4, g_TextStringManager.GetText(pszText)->c_str());
}

// 0x884660 [0x706D]
void CNetProcessIn::OnPartyMatchJoinRequest(CMsgStreamBuffer* pMsg)
{
    DWORD dwRequestA = 0;
    DWORD dwRequestB = 0;
    SPartyJoinRequest request;
    *pMsg >> dwRequestA >> dwRequestB >> request.dw00 >> request.dwMastery1 >> request.dwMastery2
          >> request.byObjectKind;
    request.member.Read(pMsg);
    g_pCGInterface->TogglePartyMatchReqJoinWnd(1);
    CIFWnd* pReqJoin = g_pCGInterface->m_windows.FindValueByKey(CONTROL_PARTY_MATCH_REQ_JOIN, true);
    if ( pReqJoin )
        static_cast<CIFPartyMatchReqJoin*>(pReqJoin)->SetRequest(dwRequestA, dwRequestB, request);
}

// 0x8847D0 [0xB06D]
void CNetProcessIn::OnPartyMatchJoinAnswer(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        WORD wAnswer = 0;
        *pMsg >> wAnswer;
        if ( wAnswer == 1 )
        {
            // The master accepted: the auto-match queue is dropped.
            g_pCGInterface->ShowNotificationIfNonEmpty(
                g_TextStringManager.GetText(L"UIIT_MSG_PARTYMATCH_JOIN_COMPLETE_MASTER"));
            if ( g_pCGInterface->m_autoMatchQueue.bActive )
                g_pCGInterface->m_autoMatchQueue.Reset();
        }
        else if ( wAnswer == 0 )
        {
            g_pCGInterface->ShowSystemMessageByType(
                4, g_TextStringManager.GetText(L"UIIT_MSG_PARTYERR_CREATE_PARTY_REFUSED")->c_str());
        }
        else if ( wAnswer == 2 )
        {
            g_pCGInterface->ShowSystemMessageByType(4, g_TextStringManager.GetText(L"UIIT_MSG_PARTYMATCH_JOIN_NOREPLY")->c_str());
        }
        // Refused or unanswered: the auto match goes on with the next party.
        if ( g_pCGInterface->m_autoMatchQueue.bActive && (wAnswer == 0 || wAnswer == 2) )
            ContinueAutoMatch();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
        if ( g_pCGInterface->m_autoMatchQueue.bActive )
            ContinueAutoMatch();
    }
    if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
        pPartyMatch->ShowJoinProgress(0, LWString(L""), LWString(L""));
}

// 0x886B10 [0x3864]
void CNetProcessIn::OnPartyUpdate(CMsgStreamBuffer* pMsg)
{
    BYTE byJob = 0;
    *pMsg >> byJob;
    SPartyRegEntry* pRegEntry = g_charDependentData.m_partyReg.GetEntry();     // 0x97B950
    switch ( byJob )
    {
    case PARTY_JOB_DISBANDED:
    {
        WORD wReason = 0;                       // read, not used
        *pMsg >> wReason;
        CICUser::UpdateListedNameColorsAndReset();
        g_charDependentData.ClearPartyMembers();
        g_pCGInterface->GetMainPopup()->GetPartyWnd()->ClearParty();
        g_pCGInterface->ShowSystemMessageByType(4, g_TextStringManager.GetText(L"UIIT_MSG_PARTY_BROKEN")->c_str());   // 0xDDC088
        const DWORD dwRegId = pRegEntry->dwRegId;
        CIFPartyMatch* pPartyMatch = PartyMatchWnd();
        g_charDependentData.m_partyReg.SetEntry(NULL);
        if ( pPartyMatch && dwRegId )
        {
            pPartyMatch->RemovePartyId(dwRegId);
            pPartyMatch->RefreshMemberRows();
        }
        break;
    }
    case PARTY_JOB_MEMBER_JOINED:
    {
        SPartyMemberPacket member;
        member.Read(pMsg);
        g_charDependentData.AddPartyMember(member, PARTY_GAUGE_STEPS, PARTY_GAUGE_STEPS);
        g_charDependentData.FindPartyPlayerById(member.dwPlayerId)->dwModelId = member.dwModelId;
        g_pCGInterface->GetMainPopup()->GetPartyWnd()->RefreshParty();
        g_pCGInterface->m_by509 = 0;            // inline setter 0x777BD0
        LWString strName = MultiToLWString(member.strName);
        CICUser::UpdateNameColorByName(strName);
        CIFPartyMatch::ReRegisterOwnParty();
        BSDebugOutput("PARTY_JOB_ADD_MEMBER %X", member.dwPlayerId);
        g_pCGInterface->ShowSystemMessageByType(4, FormatToStaticWString(
            g_TextStringManager.GetText(L"UIIT_MSG_PARTY_JOIN")->c_str(), strName.c_str()));   // 0xDDC1A0
        CIFPartyMatch* pPartyMatch = PartyMatchWnd();
        if ( pPartyMatch && pRegEntry->dwRegId )
        {
            pRegEntry->byMemberCount = (BYTE)g_charDependentData.GetParty()->nMemberCount;
            pPartyMatch->UpdatePartySlot(pRegEntry->dwRegId);
        }
        break;
    }
    case PARTY_JOB_MEMBER_LEFT:
    {
        DWORD dwPlayerId = 0;
        BYTE byReason = 0;
        *pMsg >> dwPlayerId;
        *pMsg >> byReason;
        SPartyMember* pMember = g_charDependentData.FindPartyPlayerById(dwPlayerId);
        switch ( byReason )
        {
        case PARTY_LEAVE_LOGOUT:
            g_pCGInterface->ShowSystemMessageFormat(4, g_TextStringManager.GetText(L"UIIT_MSG_PARTY_LOGOUT")->c_str(),   // 0xDDC174
                                                    pMember->strName.c_str());
            BSDebugOutput("LEAVE_PARTY_LOGOUT %X", dwPlayerId);
            break;
        case PARTY_LEAVE_SECEDE:
            g_pCGInterface->ShowSystemMessageFormat(4, g_TextStringManager.GetText(L"UIIT_MSG_PARTY_SECEDE")->c_str(),   // 0xDDC130
                                                    pMember->strName.c_str());
            BSDebugOutput("LEAVE_PARTY_SECEDE %X", dwPlayerId);
            break;
        case PARTY_LEAVE_SERVER_MIGRATION:
            BSDebugOutput("LEAVE_PARTY_SERVER_MIGRATION %X", dwPlayerId);
            break;
        case PARTY_LEAVE_BOOTED:
            g_pCGInterface->ShowSystemMessageFormat(4, g_TextStringManager.GetText(L"UIIT_MSG_PARTY_BOOTED")->c_str(),   // 0xDDC0CC
                                                    pMember->strName.c_str());
            BSDebugOutput("LEAVE_PARTY_BOOTED %X", dwPlayerId);
            break;
        default:
            break;
        }
        if ( dwPlayerId == g_charDependentData.GetParty()->dw18 )
        {
            // The own character left: the party is gone.
            CICUser::UpdateListedNameColorsAndReset();
            g_charDependentData.ClearPartyMembers();
            g_pCGInterface->GetMainPopup()->GetPartyWnd()->ClearParty();
            g_charDependentData.m_partyReg.SetEntry(NULL);
        }
        else
        {
            LWString strName(g_charDependentData.FindPartyPlayerById(dwPlayerId)->strName.c_str());
            g_charDependentData.RemovePartyMember(dwPlayerId);
            g_pCGInterface->GetMainPopup()->GetPartyWnd()->RefreshParty();
            CICUser::UpdateNameColorByName(strName);
        }
        CIFPartyMatch* pPartyMatch = PartyMatchWnd();
        if ( pPartyMatch && pRegEntry->dwRegId )
        {
            if ( !g_charDependentData.IsPartyActive() )
            {
                const DWORD dwRegId = pRegEntry->dwRegId;
                g_charDependentData.m_partyReg.SetEntry(NULL);
                pPartyMatch->RemovePartyId(dwRegId);
                pPartyMatch->RefreshMemberRows();
            }
            else
            {
                pRegEntry->byMemberCount = (BYTE)g_charDependentData.GetParty()->nMemberCount;
                pPartyMatch->UpdatePartySlot(pRegEntry->dwRegId);
            }
        }
        break;
    }
    case PARTY_JOB_MEMBER_DATA:
    {
        DWORD dwPlayerId = 0;
        *pMsg >> dwPlayerId;
        SPartyMemberPacket member;
        const BYTE byMask = member.Read(pMsg);
        if ( byMask & SPartyMemberPacket::FIELD_NAME )
            g_charDependentData.SetPartyMemberModelId(dwPlayerId, member.dwModelId);
        if ( byMask & SPartyMemberPacket::FIELD_LEVEL )
            g_charDependentData.SetPartyMemberLevel(dwPlayerId, member.byLevel);
        if ( byMask & SPartyMemberPacket::FIELD_VITALS )
            g_charDependentData.SetPartyMemberVitals(dwPlayerId, member.byHealthMana & 0xF, PARTY_GAUGE_STEPS,
                                                     member.byHealthMana >> 4, PARTY_GAUGE_STEPS);
        if ( byMask & SPartyMemberPacket::FIELD_POSITION )
            g_charDependentData.SetPartyMemberPosition(dwPlayerId, (short)member.wRegionId, (short)member.nPosX,
                                                       (short)member.nPosY, (short)member.nPosZ, member.dwPositionExtra);
        if ( byMask & SPartyMemberPacket::FIELD_GUILD )
        {
            LWString strGuildName(MultiToLWString(member.strGuildName).c_str());
            g_charDependentData.SetPartyMemberGuildName(dwPlayerId, strGuildName);
        }
        if ( byMask & SPartyMemberPacket::FIELD_STATE )
            g_charDependentData.SetPartyMemberState(dwPlayerId, member.dwState1, member.dwState2);
        if ( byMask != SPartyMemberPacket::FIELD_POSITION )
            g_pCGInterface->GetMainPopup()->GetPartyWnd()->RefreshParty();
        break;
    }
    case PARTY_JOB_LEADER_CHANGED:
    {
        DWORD dwLeaderId = 0;
        *pMsg >> dwLeaderId;
        g_charDependentData.SetPartyLeader(dwLeaderId);
        SPartyMember* pLeader = g_charDependentData.FindPartyPlayerById(dwLeaderId);
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_PARTY_HOST_ROLE_DELEGATED")->c_str(),   // 0xDDC040
                   pLeader->strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(4, szText);
        g_pCGInterface->GetMainPopup()->GetPartyWnd()->RefreshParty();
        CIFPartyMatch* pPartyMatch = PartyMatchWnd();
        if ( pPartyMatch && pRegEntry->dwRegId )
        {
            pRegEntry->strTitle.assign(pLeader->strName, 0, LWString::npos);
            pPartyMatch->UpdatePartySlot(pRegEntry->dwRegId);
        }
        break;
    }
    default:
        break;
    }
    if ( CIFPartyMatch* pPartyMatch = PartyMatchWnd() )
        pPartyMatch->RefreshButtonStates();
}

// 0x8852C0 [0xB0F0]
void CNetProcessIn::OnGuildCreated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ReadGuildData(pMsg);
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowNpcMenu();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RefreshGuildInfo();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RebuildMemberList();
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_CREATE_RESULT")->c_str(),
                   g_charDependentData.GetGuild()->strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        LWString strNotice(szText, wcslen(szText));
        // inline 0x777BF0: the notify window (20) shows the text.
        static_cast<CIFNotify*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_NOTIFY, true))->ShowNotification(&strNotice);
        g_pCGInterface->GetMainPopup()->m_pPartyWnd->RefreshParty();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_GUILD_SECESSION_PENALTY )
        {
            // The remaining penalty time: days, hours, minutes.
            DWORD dwSeconds = 0;
            *pMsg >> dwSeconds;
            DWORD dwHours = dwSeconds / 60 / 60;
            wchar_t szText[256];
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_SECESSION_PENALTY")->c_str(),
                       dwHours / 24, dwHours % 24, dwSeconds / 60 % 60);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        else
        {
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
        }
    }
}

// 0x88B200 [0xB045]
void CNetProcessIn::OnNpcSelected(CMsgStreamBuffer* pMsg)
{
    BYTE byFlagWarKind = 0;
    m_uiEventInfo.Reset();
    BYTE bHasArena = 0;
    BYTE byResult = 0;
    *pMsg >> byResult;
    g_pCGInterface->m_bSelectRequested = 0;     // inline 0x7787B0
    if ( byResult == RESULT_ERROR_2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_CANT_SWAP_JOB_ITEM )
            g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(L"UIIT_MSG_STRGERR_CANT_SWAP_JOBITEM")->c_str());
        return;
    }
    if ( byResult != 1 )
        return;

    DWORD dwObjectId = 0;
    *pMsg >> dwObjectId;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwObjectId);
    if ( !pObject )
    {
        pMsg->m_nRead = pMsg->m_nWritten;       // the rest is skipped
        return;
    }
    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    CIF_NPCTalk* pTalk = pNpcWindow->GetTalk();
    pTalk->m_setNpcFunctions.clear();

    if ( pObject->IsKindOf(&g_CICharactorRuntimeClass) && dwObjectId != g_dwLocalPlayerGID )
    {
        CICharactor* pChar = static_cast<CICharactor*>(pObject);
        g_pCGInterface->SetSelectedTarget(pObject);
        if ( SObjectDefinition* pRef = pChar->GetEffectiveReferenceData() )
            g_GlobalDataManager.RequestTargetGuide(pRef->dwID);
        // A summoned COS of TypeID4 3 / 4 only becomes the target.
        if ( pObject->IsKindOf(&g_CICCosRuntimeClass) && STypeID(pChar->m_pCharRecord->wTypeBits).IsTypeId_1_2_3_Tier34() )
        {
            g_pCGInterface->OnTargetChanged(pObject->m_dwGID);
            g_pCGInterface->m_dwTalkNpcId = pObject->m_dwGID;     // inline 0x7789E0
            return;
        }
        if ( !pObject->IsKindOf(&g_CICUserRuntimeClass) )
        {
            BYTE byVitalMask = 0;
            *pMsg >> byVitalMask;
            if ( byVitalMask & VITAL_INFO_HP )
            {
                DWORD dwHealth = 0;
                *pMsg >> dwHealth;
                pChar->m_dwUnknown450 = dwHealth;   // inline setter 0x9C7870
                pChar->SetHealth(dwHealth);
            }
            if ( (byVitalMask & VITAL_INFO_MP) && !BSAssertDialog(ASSERT_LINE_VITAL_MP, kSourceFile, "!(byMask & VITAL_INFO_MP)") )
                __debugbreak();
            if ( (byVitalMask & VITAL_INFO_ABNORMAL)
                 && !BSAssertDialog(ASSERT_LINE_VITAL_ABNORMAL, kSourceFile, "!(byMask & VITAL_INFO_ABNORMAL)") )
                __debugbreak();
        }
        BYTE byFunctionCount = 0;
        *pMsg >> byFunctionCount;
        for ( int nLeft = byFunctionCount; nLeft > 0; --nLeft )
        {
            BYTE byFunction = 0;
            *pMsg >> byFunction;
            pTalk->m_setNpcFunctions.insert(byFunction);       // inline 0x6FCD00
            if ( byFunction == NPC_FUNCTION_ARENA )
                bHasArena = 1;
        }
        if ( pObject->IsKindOf(&g_CICUserRuntimeClass) )
        {
            BYTE byJobState = 0;
            *pMsg >> byJobState;
            if ( byJobState != JOB_STATE_NONE )
            {
                BYTE byJobLevel = 0;
                *pMsg >> byJobLevel;
                static_cast<CICUser*>(pObject)->SetJobLevel(byJobLevel);
            }
        }
    }
    else if ( pObject->IsKindOf(&g_CITeleportGateRuntimeClass) )
    {
        CIGIDObject* pGate = CIGIDObject::GetGidObjectChecked(dwObjectId, kSourceFile, ASSERT_LINE_NPC_GATE);
        if ( CTeleportBuilding* pBuilding = g_GlobalDataManager.FindTeleportBuilding(pGate->m_dwRefObjId) )
        {
            if ( pBuilding->GetRecord()->strCodeName == L"STORE_TOMB_GATE_IN" )
            {
                BYTE byEntry = 0;
                *pMsg >> byEntry;
                SDungeonEntry& entry = g_pLocalPlayer->m_aDungeon[0];
                entry.byUnknown0 = byEntry;
                entry.dwUnknown1 = 0;
                entry.byUnknown5 = 0;
            }
            if ( pBuilding->GetRecord()->strCodeName == L"STORE_DESERT_MERCHANT_HUNTER_GATE"
                 || pBuilding->GetRecord()->strCodeName == L"STORE_DESERT_THIEF_GATE" )
            {
                WORD wHunterSide = 0;
                WORD wThiefSide = 0;
                *pMsg >> wHunterSide;
                *pMsg >> wThiefSide;
                static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->SetGateUserCounts(wHunterSide, wThiefSide);
            }
            if ( pBuilding->GetRecord()->strCodeName == L"INS_TEMPLE_SETH_TELEPORT" )
            {
                BYTE byCurrent = 0;
                BYTE byNext = 0;
                *pMsg >> byCurrent;
                *pMsg >> byNext;
                static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->SetShrineEntrance(byCurrent, byNext);
            }
        }
        BYTE byFunctionCount = 0;
        *pMsg >> byFunctionCount;
        for ( int nLeft = byFunctionCount; nLeft > 0; --nLeft )
        {
            BYTE byFunction = 0;
            *pMsg >> byFunction;
            pTalk->m_setNpcFunctions.insert(byFunction);
        }
    }

    // The fortress / flag war / arena values of the NPC's functions.
    if ( pTalk->HasFunction(NPC_FUNCTION_FORTRESS) )
        *pMsg >> m_uiEventInfo.wFieldC2;
    if ( pObject->IsExactKindOf(&g_CICNPCRuntimeClass) )
        *pMsg >> byFlagWarKind;
    WORD wArena = 0;
    if ( pObject->IsExactKindOf(&g_CICNPCRuntimeClass) && bHasArena == 1 )
        *pMsg >> wArena;
    const DWORD dwRefObjId = CIGIDObject::GetGidObjectChecked(dwObjectId, kSourceFile, ASSERT_LINE_NPC_RECORD)->m_dwRefObjId;
    SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
    g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId);         // not used
    if ( pRecord->dwLinkID )
    {
        WORD wLinkValue = 0;
        *pMsg >> wLinkValue;
        m_uiEventInfo.dwSenderId = pRecord->dwLinkID;
        m_uiEventInfo.dwField00  = dwObjectId;
        m_uiEventInfo.wField0C   = wLinkValue;
    }
    if ( pTalk )
        pTalk->SetRequest(m_uiEventInfo);
    pNpcWindow->SetVisible(0);

    if ( pObject->IsKindOf(&g_CICNPCRuntimeClass) )
    {
        pNpcWindow->GetTalk()->ClearTalkLines();
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->SetWindowMode(1);
        pNpcWindow->SetNpcUniqueId(dwObjectId);
        // A job NPC tells a trader / hunter / thief the dungeon state.
        if ( pTalk->HasFunction(NPC_FUNCTION_JOB) && g_pLocalPlayer->GetJobType() == 1 )
        {
            BYTE byState = 0;
            *pMsg >> byState;
            if ( byState )
            {
                g_pLocalPlayer->SetDungeonState(byState, 0, 0);
            }
            else
            {
                BYTE byValue1 = 0;
                BYTE byValue2 = 0;
                *pMsg >> byValue1;
                *pMsg >> byValue2;
                g_pLocalPlayer->SetDungeonState(0, byValue1, byValue2);
            }
        }
        int nIndex = pTalk->BuildNpcMenu();
        if ( byFlagWarKind )
            nIndex = pTalk->AddFlagWarOption(nIndex, NPC_OPTION_FLAG_WAR, byFlagWarKind);
        pTalk->FinishMenu(nIndex);
        if ( bHasArena == 1 )
        {
            nIndex = pTalk->BuildNpcMenu();
            if ( wArena )
                nIndex = pTalk->AddArenaOption(nIndex, NPC_OPTION_ARENA, (short)wArena);
            pTalk->FinishMenu(nIndex);
        }
        const int bStore = pTalk->HasFunction(NPC_FUNCTION_STORE) ? 1 : 0;
        static_cast<CIFStoreForPackage*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true))->SetPurchaseButtonsVisible(0);
        static_cast<CIFStoreForPackage*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true))->SetPurchaseButtonsVisible(bStore);
    }
    else if ( (pObject->IsKindOf(&g_CICMonsterRuntimeClass) || pObject->IsKindOf(&g_CICCosRuntimeClass))
              && !pTalk->HasFunction(NPC_FUNCTION_5) && pTalk->HasFunction(NPC_FUNCTION_2) )
    {
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->SetWindowMode(1);
        pNpcWindow->SetNpcUniqueId(dwObjectId);
        pNpcWindow->GetTalk()->FinishMenu(pNpcWindow->GetTalk()->BuildNpcMenu());
    }
    else if ( pObject->IsKindOf(&g_CITeleportGateRuntimeClass) )
    {
        static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->SetWindowMode(1);
        pNpcWindow->SetNpcUniqueId(dwObjectId);
        const DWORD dwGateRefObjId =
            CIGIDObject::GetGidObjectChecked(dwObjectId, kSourceFile, ASSERT_LINE_NPC_GATE_TIP)->m_dwRefObjId;
        LWString strTip(L"");
        if ( SNPCChatRecord* pChat = g_GlobalDataManager.GetMessageTipData(dwGateRefObjId) )
            strTip.assign(*g_TextStringManager.GetText(pChat->strMsg1StrID), 0, LWString::npos);
        pNpcWindow->GetTalk()->SetDialogText(strTip);
        int nIndex = pNpcWindow->GetTalk()->BuildNpcMenu();
        if ( pTalk->HasFunction(NPC_FUNCTION_TELEPORT) )
            nIndex = pNpcWindow->GetTalk()->AppendTeleportOptions(pMsg, nIndex);
        pNpcWindow->GetTalk()->FinishMenu(nIndex);
    }

    pNpcWindow->RequestTailReorder();
    if ( pObject->IsKindOf(&g_CICharactorRuntimeClass) )
        g_pCGInterface->OnTargetChanged(pObject->m_dwGID);
    g_pCGInterface->m_dwTalkNpcId = pObject->m_dwGID;
}

// 0x88BF30 [0x3040]
void CNetProcessIn::OnItemChanged(CMsgStreamBuffer* pMsg)
{
    BYTE bySlot = 0;
    BYTE byMask = 0;
    *pMsg >> bySlot;
    *pMsg >> byMask;
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    CSOItem item;
    CIFGhaCha* pGhaCha = static_cast<CIFGhaCha*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_GHACHA, true));    // inlined 0x799660
    // Slots below 13 are the equipment, the others the inventory (slot - 13).
    const bool bInventory = bySlot >= EQUIPMENT_SLOT_COUNT;
    const int  nInventorySlot = (BYTE)(bySlot - EQUIPMENT_SLOT_COUNT);

    // A gacha exchange coupon (TypeID 3/3/14/2) of the slot: its prize (magic params 0 = item, 1 = count)
    // is announced and the params are dropped.
    if ( bInventory )
    {
        CSOItem* pSlotItem = pInventory->GetItemAt(nInventorySlot);
        if ( STypeID(pSlotItem->GetRefObjData()->wTypeBits).IsTypeId_3_3_14_2() )
        {
            CSOItem::MagicParamMap* pParams = pSlotItem->GetMagicParams();
            const DWORD dwPrizeItemId = pParams->find(0)->second;
            const DWORD dwPrizeCount  = pParams->find(1)->second;
            SItemRecord* pPrize = g_GlobalDataManager.FindItemDataOnDemand(dwPrizeItemId)->GetRecord();
            wchar_t szText[256];
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GACHA_EXCHANGE")->c_str(),
                       g_TextStringManager.GetText(pPrize->strNameStrID)->c_str(), dwPrizeCount);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
            pSlotItem->ClearMagicParams();
        }
    }
    if ( byMask & ITEM_CHANGE_REF_ID )
    {
        DWORD dwRefItemId = 0;
        *pMsg >> dwRefItemId;
        if ( bInventory )
        {
            item = *pInventory->GetItemAt(nInventorySlot);
            item.SetRefItemId(dwRefItemId);
            pInventory->RefreshSlot(nInventorySlot, &item);
            pInventory->FlashSlot2(nInventorySlot);
            if ( pGhaCha )
                pGhaCha->FlashInventorySlot(nInventorySlot);
            static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))
                ->RefreshItemShortcuts(nInventorySlot, dwRefItemId, 0);
        }
        else
        {
            item = *pEquipment->GetEquipSlotObject(bySlot);
            item.SetRefItemId(dwRefItemId);
            pEquipment->UpdateEquipSlot(bySlot, &item);
            pEquipment->StartSlotFlash2(bySlot);
        }
    }
    if ( byMask & ITEM_CHANGE_OPT_LEVEL )
    {
        BYTE byOptLevel = 0;
        *pMsg >> byOptLevel;
        item = bInventory ? *pInventory->GetItemAt(nInventorySlot) : *pEquipment->GetEquipSlotObject(bySlot);
        item.SetOptLevel(byOptLevel);
        item.ApplyAllStatRolls(item.GetRefObjData()->wTypeBits);
        if ( bInventory )
            pInventory->RefreshSlot(nInventorySlot, &item);
        else
            pEquipment->UpdateEquipSlot(bySlot, &item);
    }
    if ( byMask & ITEM_CHANGE_VARIANCE )
    {
        unsigned __int64 qwVariance = 0;
        *pMsg >> qwVariance;
        item = bInventory ? *pInventory->GetItemAt(nInventorySlot) : *pEquipment->GetEquipSlotObject(bySlot);
        item.SetVariance(qwVariance);
        item.ApplyAllStatRolls(item.GetRefObjData()->wTypeBits);
        if ( bInventory )
            pInventory->RefreshSlot(nInventorySlot, &item);
        else
            pEquipment->UpdateEquipSlot(bySlot, &item);
    }
    if ( byMask & ITEM_CHANGE_QUANTITY )
    {
        WORD wQuantity = 0;
        *pMsg >> wQuantity;
        if ( bInventory )
        {
            item = *pInventory->GetItemAt(nInventorySlot);
            const WORD wOldQuantity = (WORD)item.GetOverlapCount();
            if ( wQuantity > wOldQuantity )
            {
                // A gained consumable (TypeID 3/3/11 4 / 5 / 3) is announced with the gained count.
                SItemRecord* pRecord = g_GlobalDataManager.FindItemDataOnDemand(item.GetRefItemId())->GetRecord();
                const STypeID type(pRecord->wTypeBits);
                if ( type.IsTypeId_3_3_11_4() || type.IsTypeId_3_3_11_5() || type.IsTypeId_3_3_11_3() )
                {
                    wchar_t szText[256];
                    swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_STATE_GET_ITEM_EXPENDABLE")->c_str(),
                               g_TextStringManager.GetText(pRecord->strNameStrID)->c_str(), wQuantity - wOldQuantity);
                    g_pCGInterface->ShowSystemMessageByType(0, szText);
                }
            }
            item.SetQuantity(wQuantity);
            if ( !wQuantity )
                item.m_bValid = 0;
            pInventory->RefreshSlot(nInventorySlot, &item);
            static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_EVENT_WORD))->RebuildFromInventory();
        }
        else
        {
            item = *pEquipment->GetEquipSlotObject(bySlot);
            item.SetQuantity(wQuantity);
            if ( !wQuantity )
                item.m_bValid = 0;
            pEquipment->UpdateEquipSlot(bySlot, &item);
        }
    }
    if ( byMask & ITEM_CHANGE_DURABILITY )
    {
        DWORD dwDurability = 0;
        *pMsg >> dwDurability;
        item = bInventory ? *pInventory->GetItemAt(nInventorySlot) : *pEquipment->GetEquipSlotObject(bySlot);
        item.SetDurability(dwDurability);
        if ( bInventory )
            pInventory->RefreshSlot(nInventorySlot, &item);
        else
            pEquipment->UpdateEquipSlot(bySlot, &item);
    }
    if ( byMask & ITEM_CHANGE_MAGIC_PARAMS )
    {
        item = bInventory ? *pInventory->GetItemAt(nInventorySlot) : *pEquipment->GetEquipSlotObject(bySlot);
        item.ReadMagicParams(pMsg);
        item.ApplyAllStatRolls(item.GetRefObjData()->wTypeBits);
        if ( bInventory )
            pInventory->RefreshSlot(nInventorySlot, &item);
        else
            pEquipment->UpdateEquipSlot(bySlot, &item);
    }
    if ( byMask & ITEM_CHANGE_STATE )
    {
        BYTE byState = 0;
        *pMsg >> byState;
        if ( bInventory )
        {
            pInventory->ApplySlotStateAt(nInventorySlot, byState);
            item = *pInventory->GetItemAt(nInventorySlot);
            static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))
                ->RefreshShortcutsForSkill(nInventorySlot);
        }
    }
    if ( byMask & ITEM_CHANGE_REMAIN_TIME )
    {
        DWORD dwSeconds = 0;
        *pMsg >> dwSeconds;
        if ( bInventory )
        {
            item = *pInventory->GetItemAt(nInventorySlot);
            const __int64 n64RemainMs = 1000LL * dwSeconds;
            if ( item.GetRemainTime() > 0 && item.GetRemainTime() < n64RemainMs )
                pInventory->StartSlotTimer5(nInventorySlot);
            item.SetRemainTime(n64RemainMs);
            pInventory->RefreshSlot(nInventorySlot, &item);
        }
    }
}

// 0x880BE0 [0xB0A1]
void CNetProcessIn::OnSkillLearned(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwSkillId = 0;
        *pMsg >> dwSkillId;
        if ( g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.IsSkillOrHigherKnown(dwSkillId)
             && !BSAssertDialog(ASSERT_LINE_SKILL_LEARNED, kSourceFile,
                                "!m_pGInterface->GetMainPopup()->GetSkillAddress()->GetLearnedSkill()->IsLearnedSkill(dwSkillID)") )
            __debugbreak();
        g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.LearnSkill(dwSkillId);
        g_pCGInterface->RefreshHudAfterAction();
        g_pCGInterface->GetUnderMenuBar()->UpdateSkillShortcuts(dwSkillId, 1);     // inline 0x778840
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(5, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880CC0 [0xB0A2]
void CNetProcessIn::OnMasteryLevelUp(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwMasteryId = 0;
        BYTE  byLevel = 0;
        *pMsg >> dwMasteryId;
        *pMsg >> byLevel;
        if ( !g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.HasMastery(dwMasteryId)
             && !BSAssertDialog(ASSERT_LINE_MASTERY_LEVEL_UP, kSourceFile,
                                "m_pGInterface->GetMainPopup()->GetSkillAddress()->GetLearnedSkill()->IsLearnedMastery(dwMasteryID)") )
            __debugbreak();
        g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.FindMastery(dwMasteryId)->byLevel = byLevel;
        g_pCGInterface->RefreshHudAfterAction();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(7, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880DB0 [0xB202]
void CNetProcessIn::OnSkillWithdrawn(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        // The skill id of the answer is the level that stays (the withdrawn first level: the learned one).
        DWORD dwSkillId = 0;
        *pMsg >> dwSkillId;
        SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
        SPlayerSkillLists& lists = g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists;
        const DWORD dwLearnedSkillId = lists.FindSkillByGroup(pSkill->dwGroupID);
        if ( dwLearnedSkillId == dwSkillId )
            g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.ReplaceSkill(dwLearnedSkillId, 0);
        else
            g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.ReplaceSkill(dwLearnedSkillId, dwSkillId);
        g_pCGInterface->RefreshHudAfterAction();
        g_pCGInterface->GetUnderMenuBar()->UpdateSkillShortcuts(dwSkillId, 0);     // inline 0x778840
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(8, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880E90 [0xB203]
void CNetProcessIn::OnMasteryWithdrawn(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwMasteryId = 0;
        BYTE  byLevel = 0;
        *pMsg >> dwMasteryId;
        *pMsg >> byLevel;
        if ( !g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.HasMastery(dwMasteryId)
             && !BSAssertDialog(ASSERT_LINE_MASTERY_WITHDRAWN, kSourceFile,
                                "m_pGInterface->GetMainPopup()->GetSkillAddress()->GetLearnedSkill()->IsLearnedMastery(dwMasteryID)") )
            __debugbreak();
        g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.FindMastery(dwMasteryId)->byLevel = byLevel;
        g_pCGInterface->RefreshHudAfterAction();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(8, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8811E0 [0x30D6]
void CNetProcessIn::OnQuestStateChanged(CMsgStreamBuffer* pMsg)
{
    SQuestStateRecord record;
    memset(&record, 0, sizeof(record));
    DWORD dwQuestId = 0;
    *pMsg >> dwQuestId;
    *pMsg >> record.byFlags;
    *pMsg >> record.byState;
    *pMsg >> record.wValue;
    pMsg->ReadBytes(record.adwPosition, sizeof(record.adwPosition));
    if ( record.byFlags & SQuestStateRecord::FLAG_HAS_EXTRA )
        *pMsg >> record.dwExtra;
    g_pLocalPlayer->UpdateQuestState(QUEST_STATE_ADDED, dwQuestId, &record);
}

// 0x8812B0 [0x30D5]
void CNetProcessIn::OnQuestUpdate(CMsgStreamBuffer* pMsg)
{
    // The debug lines are the original's (EUC-KR): "quest add / change / delete request : %d".
    BYTE  byKind = 0;
    DWORD dwQuestId = 0;
    *pMsg >> byKind;
    *pMsg >> dwQuestId;
    switch ( byKind )
    {
    case QUEST_UPDATE_ADD:
    {
        BSDebugOutput("CNetProcessIn:\xc4\xf9\xbd\xba\xc6\xae \xc3\xdf\xb0\xa1 \xbf\xe4\xc3\xbb : %d", dwQuestId);
        SQuestInfo info;
        info.m_questId = dwQuestId;
        info.ReadFromPacket(pMsg);
        BSDebugOutput("CNetProcessIn:\xc4\xf9\xbd\xba\xc6\xae \xc3\xdf\xb0\xa1 \xbf\xe4\xc3\xbb : %d(PopData\xbc\xba\xb0\xf8)", dwQuestId);
        g_pCGInterface->AddQuest(&info);
        g_GlobalDataManager.RequestQuestGuide(dwQuestId);
        break;
    }
    case QUEST_UPDATE_CHANGE:
    {
        BSDebugOutput("CNetProcessIn:\xc4\xf9\xbd\xba\xc6\xae \xbc\xf6\xc1\xa4 \xbf\xe4\xc3\xbb : %d", dwQuestId);
        SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(dwQuestId);
        BSDebugOutput("CNetProcessIn:\xc4\xf9\xbd\xba\xc6\xae \xbc\xf6\xc1\xa4 \xbf\xe4\xc3\xbb : %d(\xb1\xe2\xc1\xb8 \xc1\xa4\xba\xb8 \xc8\xae\xc0\xce \xbc\xba\xb0\xf8)", dwQuestId);
        pQuest->ReadFromPacket(pMsg);
        BSDebugOutput("CNetProcessIn:\xc4\xf9\xbd\xba\xc6\xae \xbc\xf6\xc1\xa4 \xbf\xe4\xc3\xbb : %d(PopData\xbc\xba\xb0\xf8)", dwQuestId);
        g_pCGInterface->RefreshQuest(pQuest);
        break;
    }
    case QUEST_UPDATE_REMOVE:
    case QUEST_UPDATE_REMOVE_2:
        BSDebugOutput("CNetProcessIn:\xc4\xf9\xbd\xba\xc6\xae \xbb\xe8\xc1\xa6 \xbf\xe4\xc3\xbb : %d", dwQuestId);
        g_pCGInterface->RemoveQuest(dwQuestId);
        g_pLocalPlayer->GetQuestManager()->AddObjectiveId(dwQuestId);
        break;
    default:
        break;
    }
}

// 0x8821C0 [0xB0ED]
void CNetProcessIn::OnXmasEventResult(CMsgStreamBuffer* pMsg)
{
    CIFWnd* pNpcWindow = g_pCGInterface->GetNpcWindow();
    CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(pNpcWindow)->GetTalk();
    BYTE byResult = 0;
    *pMsg >> byResult;
    const LWString* pText = NULL;
    if ( byResult == 1 )
    {
        pTalk->m_setNpcFunctions.clear();
        pText = g_TextStringManager.GetText(L"UIIT_MSG_XMAS_EVENT_COMPENSATION");
    }
    else
    {
        if ( byResult != 2 )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == XMAS_ERROR_SOCKS )
        {
            pTalk->m_setNpcFunctions.clear();
            pText = g_TextStringManager.GetText(L"UIIT_MSG_XMAS_EVENT_ERROR_SOCKS");
        }
        else if ( wError == XMAS_ERROR_INVENTORY )
        {
            pTalk->m_setNpcFunctions.clear();
            pText = g_TextStringManager.GetText(L"UIIT_MSG_XMAS_EVENT_ERROR_INVENTORY");
        }
        else
        {
            return;
        }
    }
    pTalk->SetDialogText(*pText);
    pTalk->AddMenuOption(1, 0, 0);
    pTalk->m_pScroll->SetPos(0);                // inline 0x6F73B0
    pNpcWindow->SetVisible(1);
}

// 0x888DA0 [0x2000]
void CNetProcessIn::OnDumpSentOpcodes(CMsgStreamBuffer* /*pMsg*/)
{
    // The sent-message history as "opcode minutes:seconds:hundredths" (the time is in 1/10 s), then
    // an assert.
    const LList<SSentOpcode>::Type& history = GetSentOpcodeHistory();
    for ( LList<SSentOpcode>::Type::const_iterator it = history.begin(); it != history.end(); ++it )
    {
        const int nSeconds = it->wTime / 10;
        BSDebugOutput("SMSG[0x%04X] %02d:%02d:%02d", it->wOpcode, nSeconds / 60, nSeconds % 60, (it->wTime % 10) * 10);
    }
    if ( !BSAssertDialog(ASSERT_LINE_DUMP_SENT_OPCODES, kSourceFile, "0") )
        __debugbreak();
}

// --- alchemy / socket / item answers (0x86DB40 .. 0x873990) ---

namespace
{
    const int   SYSMSG_LOGOUT           = 15;       // CGInterface::ShowSystemMessage types
    const int   SYSMSG_ALCHEMY          = 18;
    const int   SYSMSG_ALCHEMY_COMPOUND = 23;
    const int   SYSMSG_SOCKET           = 33;
    const int   MESSAGE_TYPE_ERROR      = 0;        // CGInterface::ShowSystemMessageByType
    const int   MESSAGE_TYPE_PUNISHMENT = 5;
    const int   SYSMSG_FORMAT_OWN       = 1;        // CGInterface::ShowSystemMessageFormat
    const int   SYSMSG_FORMAT_PARTY     = 4;
    const DWORD NIF_ENCHANT             = 168;      // g_NInterfaceResource: CNIFEnchantWnd
    const int   INVENTORY_SLOT_BASE     = 13;       // the packets count the 13 equipment slots first
    const BYTE  ALCHEMY_CANCELLED       = 1;        // the alchemy answers' kind byte
    const BYTE  ALCHEMY_DONE            = 2;
    const BYTE  REINFORCE_SUCCESS       = 0x10;     // CNIFEnchantWnd::ShowReinforceResult flags
    const BYTE  REINFORCE_FAIL          = 0x20;
    const BYTE  REINFORCE_FAIL_OPT_DOWN = 0x01;
    const BYTE  REINFORCE_FAIL_DUR_DOWN = 0x02;
    const BYTE  REINFORCE_BROKEN        = 0x40;
    const BYTE  REINFORCE_ERROR         = 0x80;
    const WORD  ERROR_ELIXIR_FAIL       = 0x5423;   // OnElixirResult: shown by the alchemy pane
    const BYTE  SOCKET_RESULT_NONE      = 0xFF;     // CNIFSocketWnd::OnSocketResult: no slot
    const BYTE  PUNISHMENT_CHAT         = 0;        // OnGmPunishment kinds
    const BYTE  PUNISHMENT_TRADE        = 1;

    CNIFEnchantWnd* EnchantWnd()
    {
        return static_cast<CNIFEnchantWnd*>(g_NInterfaceResource.GetInterface(NIF_ENCHANT));   // 0x799580
    }

    // The alchemy tab page of the enchant window (0x5914E0), or NULL.
    CNIFAlchemyWnd* AlchemyPane()
    {
        CNIFEnchantWnd* pEnchant = EnchantWnd();
        return pEnchant ? pEnchant->m_pTabWnd : NULL;
    }

    // The reinforcement result goes to the alchemy pane when it exists, else to the system messages.
    void ReportReinforceResult(CNIFAlchemyWnd* pPane, BYTE bySlot, BYTE byFlags, int nPrevDurability, int nPrevOptLevel)
    {
        if ( pPane )
            pPane->OnAlchemyResult(bySlot, byFlags, nPrevDurability, nPrevOptLevel);   // 0x59EB20
        else
            CNIFEnchantWnd::ShowReinforceResult(bySlot, byFlags, nPrevDurability, nPrevOptLevel);    // 0x592650
    }

    // The alchemy answers' kind 1: the running compound is cancelled.
    void ReportAlchemyCancelled(CNIFAlchemyWnd* pPane)
    {
        if ( pPane )
            pPane->CancelAlchemyProgress();                                                       // 0x59C5D0
        g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_ERROR,
            g_TextStringManager.GetText(L"UIIT_MSG_ALCHEMY_CANCELED_COMPOUND")->c_str());
    }

    // Equipment TypeID3 14 (the timed avatar items whose remaining time 0x3078 updates).
    bool IsTimedEquipment(CSOItem* pItem)
    {
        const STypeID type(pItem->GetRefObjData()->wTypeBits);
        return type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 14;
    }
}

// 0x86DB40 [0xB005]
void CNetProcessIn::OnLogoutCountdown(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE bySeconds = 0;
        BYTE byMode = 0;
        *pMsg >> bySeconds >> byMode;
        g_pCGInterface->StartLogoutCountdown(byMode, bySeconds);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_LOGOUT, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x86E5B0 [0x3405]
void CNetProcessIn::OnGmPunishment(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    DWORD dwPackedTime = 0;
    *pMsg >> byKind >> dwPackedTime;
    // The end time: bits 0-5 year - 2000, 6-9 month, 10-14 day, 15-19 hour, 20-25 minute; shown on a
    // 12-hour clock (12 is afternoon, 13.. count from 1).
    DWORD dwTime = dwPackedTime;
    const DWORD dwHour = (dwPackedTime >> 15) & 0x1F;
    bool bForenoon = true;
    if ( dwHour >= 12 )
    {
        if ( dwHour > 12 )
            dwTime = (dwPackedTime & ~0xF8000u) | (((dwHour - 12) & 0x1F) << 15);
        bForenoon = false;
    }
    const wchar_t* pszFormat;
    if ( byKind == PUNISHMENT_CHAT )
        pszFormat = g_TextStringManager.GetText(L"UIIT_MSG_GM_PUNISHMENT_CHAT_BLOCK")->c_str();
    else if ( byKind == PUNISHMENT_TRADE )
        pszFormat = g_TextStringManager.GetText(L"UIIT_MSG_GM_PUNISHMENT_TRADE_BLOCK")->c_str();
    else
        return;
    const wchar_t* pszHalfDay = g_TextStringManager.GetText(bForenoon ? L"UIIT_STT_LETTER_FORENOON"
                                                                      : L"UIIT_STT_LETTER_AFTEMOON")->c_str();
    wchar_t szText[0x1FF];
    swprintf_s(szText, 0x1FF, pszFormat, (dwTime & 0x3F) + 2000, (dwTime >> 6) & 0xF, (dwTime >> 10) & 0x1F,
               pszHalfDay, (dwTime >> 15) & 0x1F, (dwTime >> 20) & 0x3F);
    const LWString strText(szText);
    g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
    g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_PUNISHMENT, szText);
}

// 0x872810 [0xB155, 0x3156]
void CNetProcessIn::OnAlchemyCompoundAnswer(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CNIFEnchantWnd* pEnchant = EnchantWnd();
    if ( byResult == 1 )
    {
        DWORD dwQuantity = 0;
        BYTE byKind = 0;
        *pMsg >> byKind;
        if ( byKind == ALCHEMY_CANCELLED )
        {
            if ( pEnchant )
            {
                g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_ERROR,
                    g_TextStringManager.GetText(L"UIIT_MSG_ALCHEMY_CANCELED_COMPOUND")->c_str());
                if ( CNIFAlchemyWnd* pPane = pEnchant->m_pTabWnd )
                    pPane->OnOperationResult();                                     // 0x59D350
            }
            return;
        }
        if ( byKind == ALCHEMY_DONE )
        {
            BYTE byUnused = 0;
            *pMsg >> byUnused >> dwQuantity;
        }
        if ( pEnchant )
        {
            if ( CNIFAlchemyWnd* pPane = pEnchant->m_pTabWnd )
                pPane->OnAlchemyStart(CNIFAlchemyWnd::RESULT_STARTED, (int)dwQuantity);   // 0x59C680
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( pEnchant )
        {
            if ( CNIFAlchemyWnd* pPane = pEnchant->m_pTabWnd )
                pPane->OnAlchemyStart(CNIFAlchemyWnd::RESULT_FAILED, 0);
        }
        g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY_COMPOUND, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x872940 [0xB157]
void CNetProcessIn::OnAlchemyReinforceAnswer(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CNIFEnchantWnd* pEnchant = EnchantWnd();
    if ( byResult == 1 )
    {
        if ( pEnchant )
        {
            if ( CNIFAlchemyWnd* pPane = pEnchant->m_pTabWnd )
                pPane->OnAlchemyStart(CNIFAlchemyWnd::RESULT_STARTED, 0);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( pEnchant )
        {
            if ( CNIFAlchemyWnd* pPane = pEnchant->m_pTabWnd )
                pPane->OnAlchemyStart(CNIFAlchemyWnd::RESULT_FAILED, 0);
        }
        g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY_COMPOUND, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8729E0 [0xB150]
void CNetProcessIn::OnReinforceResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CNIFAlchemyWnd* pPane = AlchemyPane();
    if ( byResult == 1 )
    {
        BYTE byKind = 0;
        *pMsg >> byKind;
        if ( byKind == ALCHEMY_DONE )
        {
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            BYTE bySuccess = 0;
            BYTE bySlot = 0;
            *pMsg >> bySuccess >> bySlot;
            const BYTE bySlotIndex = (BYTE)(bySlot - INVENTORY_SLOT_BASE);
            if ( bySuccess )
            {
                CSOItem item;
                item.Read(pMsg, 1);
                pInventory->RefreshSlot(bySlotIndex, &item);
                ReportReinforceResult(pPane, bySlotIndex, REINFORCE_SUCCESS, 0, 0);
                return;
            }
            BYTE byBroken = 0;
            *pMsg >> byBroken;
            if ( byBroken )
            {
                ReportReinforceResult(pPane, bySlotIndex, REINFORCE_BROKEN, 0, 0);
                return;
            }
            // A failure: the flags tell whether the plus level / the durability went down.
            CSOItem* pOld = pInventory->GetItemAt(bySlotIndex);
            const BYTE byPrevOptLevel = pOld->GetOptLevel();
            const int nPrevDurability = pInventory->GetItemAt(bySlotIndex)->GetStats()->nDurability;
            CSOItem item;
            item.Read(pMsg, 1);
            pInventory->RefreshSlot(bySlotIndex, &item);
            BYTE byFlags = REINFORCE_FAIL;
            if ( byPrevOptLevel != item.GetOptLevel() )
                byFlags = REINFORCE_FAIL | REINFORCE_FAIL_OPT_DOWN;
            if ( nPrevDurability != item.GetStats()->nDurability )
                byFlags |= REINFORCE_FAIL_DUR_DOWN;
            ReportReinforceResult(pPane, bySlotIndex, byFlags, nPrevDurability, byPrevOptLevel);
        }
        else if ( byKind == ALCHEMY_CANCELLED )
        {
            ReportAlchemyCancelled(pPane);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x872CD0 [0xB151]
void CNetProcessIn::OnElixirResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CNIFAlchemyWnd* pPane = AlchemyPane();
    if ( byResult == 1 )
    {
        BYTE byKind = 0;
        *pMsg >> byKind;
        if ( byKind == ALCHEMY_DONE )
        {
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            BYTE bySuccess = 0;
            BYTE bySlot = 0;
            *pMsg >> bySuccess >> bySlot;
            const BYTE bySlotIndex = (BYTE)(bySlot - INVENTORY_SLOT_BASE);
            if ( bySuccess )
            {
                void* pMemory = MemCacheAlloc(sizeof(CSOItem));
                CSOItem* pItem = pMemory ? new (pMemory) CSOItem : NULL;
                pItem->Read(pMsg, 1);                       // not checked for NULL (as original)
                pInventory->RefreshSlot(bySlotIndex, pItem);
                if ( pPane )
                {
                    pPane->OnAlchemyResult(bySlotIndex, REINFORCE_SUCCESS, 0, 0);   // 0x59EB20
                    CNIFEnchantWnd::ShowItemStatChangeMessages(pItem);                                              // 0x594F40
                    if ( pItem )
                    {
                        pItem->~CSOItem();
                        MemCacheFree(pItem);
                    }
                }
                else
                {
                    CNIFEnchantWnd::ShowReinforceResult(bySlotIndex, REINFORCE_SUCCESS, 0, 0);
                    CNIFEnchantWnd::ShowItemStatChangeMessages(pItem);
                    if ( pItem )
                    {
                        pItem->~CSOItem();
                        MemCacheFree(pItem);
                    }
                }
            }
            else
            {
                CSOItem item;
                item.Read(pMsg, 1);
                pInventory->RefreshSlot(bySlotIndex, &item);
                ReportReinforceResult(pPane, bySlotIndex, REINFORCE_FAIL, 0, 0);
            }
        }
        else if ( byKind == ALCHEMY_CANCELLED )
        {
            ReportAlchemyCancelled(pPane);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_ELIXIR_FAIL )
        {
            if ( pPane )
                pPane->OnAlchemyResult(0, REINFORCE_ERROR, 0, 0);
            else
                g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_ERROR,
                    g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL")->c_str());
            return;
        }
        if ( pPane )
            pPane->PlayFailEffect();                                                                // 0x593350
        g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x872FA0 [0xB16A]
void CNetProcessIn::OnSocketResult(CMsgStreamBuffer* pMsg)
{
    // The socket page, while it shows.
    CNIFSocketWnd* pSocket = NULL;
    if ( CNIFEnchantWnd* pEnchant = EnchantWnd() )
    {
        pSocket = static_cast<CNIFSocketWnd*>(pEnchant->m_pSocketWnd);
        if ( !pSocket->IsVisible() )
            pSocket = NULL;
    }
    BYTE byResult = 0;
    BYTE byKind = 0;
    *pMsg >> byResult >> byKind;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_SOCKET, wError, kSystemMessageColor, 0, 1);
        if ( pSocket && byKind != 1 )
            pSocket->OnSocketResult(SOCKET_RESULT_NONE);
        return;
    }
    if ( byKind == 1 )
    {
        BYTE byUnused = 0;
        *pMsg >> byUnused;
        if ( pSocket )
            pSocket->OnSocketResult(SOCKET_RESULT_NONE);
        return;
    }
    if ( byKind > 1 && byKind <= 4 )
    {
        BYTE bySlot = 0;
        *pMsg >> bySlot;
        CSOItem item;
        item.Read(pMsg, 1);
        g_pCGInterface->GetMainPopup()->GetInventory()->RefreshSlot(bySlot - INVENTORY_SLOT_BASE, &item);
        if ( pSocket )
            pSocket->OnSocketResult(bySlot);
    }
}

// 0x873140 [0x3078]
void CNetProcessIn::OnItemRemainTime(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    BYTE bySlot = byKind;
    DWORD dwSeconds = 0;   // another kind keeps the kind byte as the slot and 0 seconds
    switch ( byKind )
    {
    case 1:
        return;
    case 2:
        *pMsg >> bySlot >> dwSeconds;
        break;
    case 3:
        *pMsg >> bySlot;
        dwSeconds = 0;
        break;
    default:
        break;      // the kind byte is taken as the slot
    }
    const __int64 n64RemainMs = 1000 * (__int64)dwSeconds;
    CSOItem* pAvatar = g_pCGInterface->GetMainPopup()->GetEquipment()->GetAvatarSlotItem(bySlot);
    if ( pAvatar && IsTimedEquipment(pAvatar) )
    {
        pAvatar->SetRemainTime(n64RemainMs);
        return;
    }
    CSOItem* pItem = g_pCGInterface->GetMainPopup()->GetInventory()->GetItemAt(bySlot - INVENTORY_SLOT_BASE);
    if ( IsTimedEquipment(pItem) )      // not checked for NULL (as original)
        pItem->SetRemainTime(n64RemainMs);
}

// 0x8735D0 [0x305C]. The item effect table (CItemEffect category 2) wins; else a skill decoration
// with the built-in effect of the item kind (scroll, potion, cure) and / or the effect named like
// the item; particle items (TypeID 3/3/6) spawn a CIParticleObj instead of the named effect. A
// decoration that started nothing is deleted.
void CNetProcessIn::OnItemUseEffect(CMsgStreamBuffer* pMsg)
{
    const BYTE  ITEM_EFFECT_CATEGORY_USE     = 2;
    const DWORD EFFECT_SCROLL                = 0x80000004;   // built-in effect ids (StartSkillActionById)
    const DWORD EFFECT_POTION_HP             = 0x80000001;
    const DWORD EFFECT_POTION_MP             = 0x80000002;
    const DWORD EFFECT_POTION_VIGOR          = 0x80000003;
    const DWORD EFFECT_POTION_TID4_4         = 0x80000023;
    const DWORD EFFECT_POTION_TID4_5         = 0x80000024;
    const DWORD EFFECT_POTION_TID4_9         = 0x80000025;

    DWORD dwGid = 0;
    DWORD dwRefItemId = 0;
    *pMsg >> dwGid;
    *pMsg >> dwRefItemId;
    if ( dwRefItemId == g_dwAutoMobItemRefObjId )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGid);
    if ( !pObject )
        return;
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwRefItemId);
    const STypeID typeId(pItem->wTypeBits);
    if ( CItemEffect::GetInstance()->AttachEffect(ITEM_EFFECT_CATEGORY_USE, pItem->strCodeName, pItem->wTypeBits,
                                                  pCharacter) )
        return;

    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    bool  bBuiltin = false;
    DWORD dwBuiltinEffect = 0;
    if ( typeId.IsTypeId_3_3_3() )
    {
        bBuiltin = true;
        dwBuiltinEffect = EFFECT_SCROLL;
    }
    else if ( typeId.IsTypeId_3_3_1() )
    {
        bBuiltin = true;
        if ( typeId.IsTypeId_3_3_1_1() )
            dwBuiltinEffect = EFFECT_POTION_HP;
        else if ( typeId.IsTypeId_3_3_1_2() )
            dwBuiltinEffect = EFFECT_POTION_MP;
        else if ( typeId.IsTypeId_3_3_1_3() )
            dwBuiltinEffect = EFFECT_POTION_VIGOR;
        else if ( typeId.GetTID4() == 4 )
            dwBuiltinEffect = EFFECT_POTION_TID4_4;
        else if ( typeId.GetTID4() == 5 )
            dwBuiltinEffect = EFFECT_POTION_TID4_5;
        else if ( typeId.GetTID4() == 9 )
            dwBuiltinEffect = EFFECT_POTION_TID4_9;
        else
            bBuiltin = false;
    }
    else if ( typeId.IsTypeId_3_3_2() )
    {
        bBuiltin = true;
        if ( typeId.GetTID4() == 1 || typeId.GetTID4() == 6 )
            dwBuiltinEffect = (DWORD)ResolveNameToId(L"PARAM_CURE_ALL", NULL);
        else if ( typeId.GetTID4() == 7 )
            dwBuiltinEffect = (DWORD)ResolveNameToId(L"STATUS_CURE_COS", NULL);
        else
            bBuiltin = false;
    }
    if ( bBuiltin )
        pDeco->StartSkillActionById(0, pCharacter, dwBuiltinEffect, 0, 1, 0);

    if ( typeId.IsTypeId_3_3_6() )
    {
        SParticleObjCreateParam param;
        param.dwItemId = dwRefItemId;
        param.pSource = pCharacter;
        g_pEntityManager->CreateEntity(&g_CIParticleObjRuntimeClass, &param);
    }
    else
    {
        if ( pDeco->m_pEffectDef )
        {
            pCharacter->AddAttachedEntity(pDeco);
            return;
        }
        int nEffectId = ResolveNameToId(pItem->strCodeName.c_str(), NULL);
        if ( nEffectId )
            pDeco->StartSkillActionById(0, pCharacter, (DWORD)nEffectId, 0, 1, 0);
    }
    if ( pDeco->m_pEffectDef )
        pCharacter->AddAttachedEntity(pDeco);
    else
        delete pDeco;       // slot 2 (scalar deleting, flags 1)
}

// 0x873990 [0x3068]
void CNetProcessIn::OnPartyItemPickedUp(CMsgStreamBuffer* pMsg)
{
    DWORD dwPlayerId = 0;
    DWORD dwRefItemId = 0;
    *pMsg >> dwPlayerId >> dwRefItemId;
    // The party member who picked it up (not checked for NULL, as original).
    SPartyMember* pMember = g_charDependentData.FindPartyPlayerById(dwPlayerId);
    const SItemRecord* pRecord = g_GlobalDataManager.GetItemData(dwRefItemId);
    const STypeID type(pRecord->wTypeBits);
    if ( type.IsGold() )
    {
        unsigned __int64 n64Gold = 0;
        *pMsg >> n64Gold;
        g_pCGInterface->ShowSystemMessageFormat(SYSMSG_FORMAT_PARTY,
            g_TextStringManager.GetText(L"UIIT_MSG_PARTYGET_GOLD")->c_str(), n64Gold, pMember->strName.c_str());
        return;
    }
    // A consumable sends a WORD count, anything else a BYTE.
    WORD wCount = 1;
    if ( !type.Bionic() && type.IsItem() && type.GetTID2() == 3 )
    {
        *pMsg >> wCount;
    }
    else
    {
        BYTE byCount = 0;
        *pMsg >> byCount;
        wCount = byCount;
    }
    LWString strItemName;
    strItemName.assign(*g_TextStringManager.GetText(pRecord->strNameStrID), 0, LWString::npos);   // 0x8C9BB0
    if ( dwPlayerId == g_charDependentData.GetParty()->dw18 )
        g_pCGInterface->ShowSystemMessageFormat(SYSMSG_FORMAT_OWN,
            g_TextStringManager.GetText(L"UIIT_MSG_STATE_GET_ITEM_EXPENDABLE")->c_str(), strItemName.c_str(),
            (int)wCount);
    else
        g_pCGInterface->ShowSystemMessageFormat(SYSMSG_FORMAT_PARTY,
            g_TextStringManager.GetText(L"UIIT_MSG_PARTYGET_ITEM_EXPENDABLE")->c_str(), strItemName.c_str(),
            (int)wCount, pMember->strName.c_str());
}

// 0x8743A0 [0xB010]
void CNetProcessIn::OnGmCommandResult(CMsgStreamBuffer* pMsg)
{
    // The GM command kinds the answer reports on.
    const WORD GM_NOTICE         = 1;
    const WORD GM_OBJECT_COUNTS  = 4;
    const WORD GM_MOVE_TO_USER   = 25;
    const WORD GM_RECALL_USER    = 26;
    const WORD GM_SIEGE_MANAGER  = 32;
    const WORD GM_SIEGE_MANAGER2 = 33;
    const WORD GM_TRIGGER_ACTION = 55;
    const DWORD CONSOLE_COLOR    = 0xFFFFFFFF;

    if ( !g_pCGInterface || pMsg->m_nWritten - pMsg->m_nRead < 3 )
        return;
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        WORD wCommand = 0;
        *pMsg >> wCommand;
        switch ( wCommand )
        {
        case GM_NOTICE:
        {
            LString strTextNarrow;
            *pMsg >> strTextNarrow;
            LWString strText;
            MultiToWide(strTextNarrow.c_str(), &strText);
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
            break;
        }
        case GM_OBJECT_COUNTS:
        {
            if ( pMsg->m_nWritten - pMsg->m_nRead < 3 * sizeof(DWORD) )
                return;
            DWORD dwPlayers = 0;
            DWORD dwMonsters = 0;
            DWORD dwItems = 0;
            *pMsg >> dwPlayers >> dwMonsters >> dwItems;
            g_pCGInterface->ShowSystemMessageFormat(0, L"Player:%d, NPC_Mob:%d, DroppedItem:%d", dwPlayers,
                                                    dwMonsters, dwItems);
            break;
        }
        case GM_MOVE_TO_USER:
        case GM_RECALL_USER:
        {
            if ( pMsg->m_nWritten - pMsg->m_nRead < 2 * sizeof(WORD) )
                return;
            LString strNameNarrow;
            *pMsg >> strNameNarrow;
            LWString strName;
            MultiToWide(strNameNarrow.c_str(), &strName);
            ConsolePrintf(g_Game.m_pConsole, CONSOLE_COLOR,
                          wCommand == GM_MOVE_TO_USER ? L"-> %s" : L"-> *%s", strName.c_str());   // 0x4F9D60
            break;
        }
        case GM_SIEGE_MANAGER:
        case GM_SIEGE_MANAGER2:
            g_pCGInterface->ShowSystemMessageByType(0, L"SiegeManager MSG Result - Ok.");
            break;
        case 21:
            g_pCGInterface->ShowSystemMessageByType(0, L"Event started.");
            break;
        case 22:
            g_pCGInterface->ShowSystemMessageByType(0, L"Event stopped.");
            break;
        default:
            break;
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        switch ( wError )
        {
        case GM_MOVE_TO_USER:
        case GM_RECALL_USER:
        {
            LString strNameNarrow;
            WORD wUnused = 0;
            *pMsg >> strNameNarrow >> wUnused;
            LWString strName;
            MultiToWide(strNameNarrow.c_str(), &strName);
            ConsolePrintf(g_Game.m_pConsole, CONSOLE_COLOR, wError == GM_MOVE_TO_USER ? L"%s -> *%s" : L"%s -> %s",
                          g_TextStringManager.GetText(L"UIIT_STT_COSNEWUI_TITLE")->c_str(), strName.c_str());
            break;
        }
        case GM_SIEGE_MANAGER:
            g_pCGInterface->ShowSystemMessageByType(0, L"SiegeManager MSG Result - Fail.");
            break;
        case GM_TRIGGER_ACTION:
            g_pCGInterface->ShowSystemMessageByType(0, L"Trigger Action MSG Result - Fail.");
            break;
        case 21:
            g_pCGInterface->ShowSystemMessageByType(0, L"The event could not be started.");
            break;
        case 22:
            g_pCGInterface->ShowSystemMessageByType(0, L"The event is not running on this GameServer.");
            break;
        case 5:
            g_pCGInterface->ShowSystemMessageByType(0, L"Invalid arguments or unavailable GM command.");
            break;
        case 0x1402:
            g_pCGInterface->ShowSystemMessageByType(0, L"The destination is unavailable.");
            break;
        case 0x1403:
            g_pCGInterface->ShowSystemMessageByType(0, L"Your GM rank does not allow this command.");
            break;
        case 0x1404:
            g_pCGInterface->ShowSystemMessageByType(0, L"The target player is unavailable.");
            break;
        default:
            g_pCGInterface->ShowSystemMessage(0, wError, kSystemMessageColor, 0, 1);
            break;
        }
    }
}

// 0x872590 [0xB0C5]
void CNetProcessIn::OnCosCommandResult(CMsgStreamBuffer* pMsg)
{
    const BYTE COS_COMMAND_DISMISS = 2;     // the kinds the answer reports on
    const BYTE COS_COMMAND_PICKUP  = 8;
    const int  SYSMSG_COS          = 12;
    const int  SYSMSG_COS_DISMISS  = 4;

    BYTE byResult = 0;
    BYTE byKind = 0;
    WORD wError = 0;
    DWORD dwCosId = 0;
    *pMsg >> byResult >> byKind;
    if ( byResult == 2 )
        *pMsg >> wError;
    *pMsg >> dwCosId;
    if ( byResult == 2 && !wError )
    {
        pMsg->m_nRead = pMsg->m_nWritten;   // the rest is dropped
        return;
    }
    if ( byKind == COS_COMMAND_DISMISS )
    {
        if ( byResult == 2 )
        {
            g_pCGInterface->ShowSystemMessage(SYSMSG_COS_DISMISS, wError, kSystemMessageColor, 0, 1);
            if ( SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId) )
                pCos->dwField163CC = 0;
        }
        return;
    }
    if ( byKind == COS_COMMAND_PICKUP )
    {
        DWORD dwItemGid = 0;
        *pMsg >> dwItemGid;
        if ( byResult == 1 )
        {
            g_DropItemManager.HandlePickupResult(dwCosId, 1, dwItemGid);
            return;
        }
        g_DropItemManager.HandlePickupResult(dwCosId, (BYTE)wError, dwItemGid);
    }
    else if ( byResult != 2 )
    {
        return;
    }
    g_pCGInterface->ShowSystemMessage(SYSMSG_COS, wError, kSystemMessageColor, 0, 1);
}

// --- chat: 0x876810 ShowChatMessage, 0x877340 [0xB025], 0x877810 [0x3026] ---

namespace
{
    // The chat types (SChatMessage::byChatType).
    const BYTE  CHAT_ALL            = 1;
    const BYTE  CHAT_WHISPER        = 2;
    const BYTE  CHAT_GM             = 3;
    const BYTE  CHAT_PARTY          = 4;
    const BYTE  CHAT_GUILD          = 5;
    const BYTE  CHAT_GLOBAL         = 6;
    const BYTE  CHAT_NOTICE         = 7;
    const BYTE  CHAT_STALL          = 9;
    const BYTE  CHAT_ASK            = 10;
    const BYTE  CHAT_UNION          = 11;
    const BYTE  CHAT_TEXT_KEY       = 13;   // the message is a text key, the speaker a GID
    const BYTE  CHAT_TRAINING_CAMP  = 16;

    const BYTE  CHAT_RESULT_OK      = 1;    // OnChatAnswer results
    const BYTE  CHAT_RESULT_ERROR   = 2;
    const int   CHAT_SYSTEM_MESSAGE_TYPE = 0;   // CGInterface::ShowSystemMessageByType
    const int   CHAT_PRINT_ARG      = 1;    // CGInterface::PrintChat's last argument
    const BYTE  CHAT_REF_STALL      = 1;    // CGInterface::AppendWindowRefChat: the stall chat
    const int   CHAT_COMMUNITY_CONTROL_BLOCK = 0x3B;    // the block window in the community tab window
    const int   CHAT_CONTROL_CHAT_VIEWER = 1;           // CGInterface panel: CIFChatViewer
    const int   CHAT_CONTROL_NOTIFY = 20;               // CGInterface panel: CIFNotify (inline 0x777BF0)
    const int   GAME_OPTION_ACCEPT_WHISPERS = 4;        // SGameOptions::abOption00 (0x4F9D00 + 4)
    const int   CHAT_LIMIT_SECONDS  = 10;               // UIIT_STT_CANT_CHATTING's value

    // The chat errors of OnChatAnswer.
    const WORD  CHAT_ERROR_TARGET_NOT_FOUND = 3;
    const WORD  CHAT_ERROR_SQUELCHED        = 8198;
    const WORD  CHAT_ERROR_INVALID_COMMAND  = 8200;
    const WORD  CHAT_ERROR_NOT_IN_PARTY     = 8202;
    const WORD  CHAT_ERROR_ALLIANCE_DENIED  = 8203;
    const WORD  CHAT_ERROR_ALLIANCE_DENIED2 = 8204;
    const WORD  CHAT_ERROR_CANT_CHAT        = 8205;
    const WORD  CHAT_ERROR_UNION_LIMIT      = 8206;

    const wchar_t* ChatText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The CICharactor of a CClassLink<CICharactor> entry.
    CICharactor* ChatCharactorFromLink(CClassLink<CICharactor>* pLink)
    {
        return reinterpret_cast<CICharactor*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CICharactor, m_charLink));
    }

    // The colour of a chat type's lines.
    DWORD ChatColor(BYTE byChatType)
    {
        switch ( byChatType )
        {
        case CHAT_GM:
        case CHAT_NOTICE:           return 0xFFFFAEC3;
        case CHAT_PARTY:            return 0xFF9AFFD0;
        case CHAT_GUILD:            return 0xFFFFB541;
        case CHAT_GLOBAL:           return 0xFFFFFF00;
        case CHAT_WHISPER:
        case CHAT_ASK:              return 0xFF9FFFFE;
        case CHAT_UNION:            return 0xFFC2F573;
        case CHAT_TEXT_KEY:         return 0xFFDBADF8;
        case CHAT_TRAINING_CAMP:    return 0xFF64C7FF;
        default:                    return 0xFFFFFFFF;
        }
    }

    // "(" + the text of pszKey + "):"
    LWString ChatChannelLabel(const wchar_t* pszKey)
    {
        return LWString(L"(") + ChatText(pszKey) + L"):";
    }
}

// 0x876810
void CNetProcessIn::ShowChatMessage(BYTE byChatType, const LWString* pSender, DWORD dwGid, const LWString* pText,
                                    BYTE bOwn)
{
    LWString strSender(*pSender);
    LWString strText(*pText);

    // A permanently blocked sender: the private channels drop the line.
    CNIFWnd* pCommunityTab = static_cast<CNIFWnd*>(g_pCGInterface->GetCommunityTabWnd());
    CNIFBlockWnd* pBlockWnd = static_cast<CNIFBlockWnd*>(pCommunityTab->FindChildById(CHAT_COMMUNITY_CONTROL_BLOCK));
    if ( !bOwn && pBlockWnd->IsPermanentlyBlocked(strSender) )
    {
        switch ( byChatType )
        {
        case CHAT_ALL: case CHAT_WHISPER: case CHAT_GM: case CHAT_PARTY: case CHAT_GUILD: case CHAT_UNION:
        case CHAT_TRAINING_CAMP:
            return;
        default:
            break;
        }
    }

    // The two-character sequences backslash-n and the line feeds are removed.
    for ( ;; )
    {
        const LWString::size_type nEscape = strText.find(L"\\n", 0, 2);
        if ( nEscape != LWString::npos )
            strText = strText.substr(0, nEscape) + strText.substr(nEscape + 2, strText.size());
        const LWString::size_type nLineFeed = strText.find(L"\n", 0, 1);
        if ( nLineFeed != LWString::npos )
        {
            strText.erase(nLineFeed, 1);
            continue;
        }
        if ( nEscape == LWString::npos )
            break;
    }

    // Whispers only while the option accepts them.
    if ( byChatType == CHAT_WHISPER && !g_Game.m_gameOptions.abOption00[GAME_OPTION_ACCEPT_WHISPERS] )
        return;
    DWORD dwColor = ChatColor(byChatType);

    // The label between the sender and the text.
    LWString strLabel;
    switch ( byChatType )
    {
    case CHAT_ALL:
    case CHAT_GLOBAL:
    case CHAT_STALL:
    case CHAT_TEXT_KEY:
        strLabel = L":";
        break;
    case CHAT_WHISPER:
    {
        LWString strDirection(ChatText(bOwn ? L"UIIT_CHATERR_WHISPER_TO_MESSAGE" : L"UIIT_CHATERR_WHISPER_FROM_MESSAGE"));
        strLabel = LWString(L"(") + strDirection + L")" + L":";
        break;
    }
    case CHAT_GM:
        // A GM line starting with ';' is shown as a white "all" line without the ';'.
        strLabel = L":";
        if ( !strText.empty() && strText[0] == L';' )
        {
            strText = strText.substr(1, strText.size() - 1);
            dwColor = 0xFFFFFFFF;
            byChatType = CHAT_ALL;
        }
        break;
    case CHAT_PARTY:
        strLabel = ChatChannelLabel(L"UIIT_CTL_PARTY");
        break;
    case CHAT_GUILD:
        strLabel = ChatChannelLabel(L"UIIT_CTL_GUILD");
        break;
    case CHAT_NOTICE:
    {
        // A notice: the notification window and a GM-coloured line, no sender, no bubble.
        static_cast<CIFNotify*>(g_pCGInterface->m_windows.FindValueByKey(CHAT_CONTROL_NOTIFY, true))->ShowNotification(&strText);
        strText = ChatChannelLabel(L"UIIT_MSG_NOTIFY") + strText;
        g_pCGInterface->PrintChat(CHAT_GM, strText.c_str(), dwColor, CHAT_PRINT_ARG);
        return;
    }
    case CHAT_ASK:
        strLabel = L"(ASK):";       // 0xDDA390
        break;
    case CHAT_UNION:
        strLabel = LWString(L"(") + ChatText(L"UIIT_STT_GUILD_RESPECT_ALLY");
        break;
    case CHAT_TRAINING_CAMP:
        strLabel = ChatChannelLabel(L"UIIT_CTL_TC_TRAININGCAMP");
        break;
    default:
        return;
    }

    const LWString strLine = strSender + strLabel + strText;
    if ( byChatType == CHAT_STALL )
    {
        g_pCGInterface->AppendWindowRefChat(CHAT_REF_STALL, strLine.c_str(), dwColor);
        return;
    }
    g_pCGInterface->PrintChat(byChatType, strLine.c_str(), dwColor, CHAT_PRINT_ARG);
    if ( byChatType == CHAT_WHISPER )
    {
        // inline 0x777CF0: the whisper partner is remembered by the chat viewer.
        static_cast<CIFChatViewer*>(g_pCGInterface->m_windows.FindValueByKey(CHAT_CONTROL_CHAT_VIEWER, true))
            ->RememberWhisperTarget(pSender);
        return;
    }
    if ( byChatType != CHAT_ALL && byChatType != CHAT_GM && byChatType != CHAT_GLOBAL && byChatType != CHAT_TEXT_KEY )
        return;

    // The speaker shows the line as a bubble: the object dwGid, else the first character (not a pet)
    // carrying the sender's name.
    CICharactor* pSpeaker = NULL;
    if ( dwGid )
    {
        pSpeaker = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGid));
    }
    else
    {
        for ( CClassLink<CICharactor>* pLink = CClassLink<CICharactor>::IterFirst(); pLink;
              pLink = CClassLink<CICharactor>::IterNext() )
        {
            CICharactor* pCharacter = ChatCharactorFromLink(pLink);
            if ( !pCharacter->IsKindOf(&g_CICCosRuntimeClass) && pCharacter->m_strName == strSender )
            {
                pSpeaker = pCharacter;
                break;
            }
        }
    }
    if ( pSpeaker )
        pSpeaker->ShowChatMessage(&strText, dwColor);
}

// 0x877340 [0xB025]
void CNetProcessIn::OnChatAnswer(CMsgStreamBuffer* pMsg)
{
    BYTE byResult;
    *pMsg >> byResult;
    if ( byResult == CHAT_RESULT_OK )
    {
        BYTE byChatType;
        BYTE bySequence;
        *pMsg >> byChatType;
        *pMsg >> bySequence;
        SChatMessage chat = g_pCGInterface->TakePendingChat(byChatType, bySequence);
        if ( chat.byChatType == CHAT_NOTICE )
            return;
        // The sender shown: the whisper partner, else the local player ("*" + name while his object kind
        // is not the default one on the public channels).
        LWString strSender;
        if ( !chat.strReceiver.empty() )
        {
            strSender.assign(chat.strReceiver, 0, LWString::npos);
        }
        else
        {
            switch ( byChatType )
            {
            case CHAT_ALL:
            case CHAT_GM:
            case CHAT_PARTY:
            case CHAT_STALL:
                strSender.assign(g_pLocalPlayer->m_strName, 0, LWString::npos);
                if ( g_pLocalPlayer->GetObjectKind() != CICharactor::KIND_DEFAULT )
                    strSender.assign(LWString(L"*") + strSender, 0, LWString::npos);
                break;
            default:
                strSender.assign(g_pLocalPlayer->GetCharName(), 0, LWString::npos);
                break;
            }
        }
        ShowChatMessage(chat.byChatType, &strSender, 0, &chat.strMessage, 1);
        return;
    }
    if ( byResult != CHAT_RESULT_ERROR )
        return;

    WORD wError;
    BYTE byChatType;
    BYTE bySequence;
    *pMsg >> wError;
    // (the original logs "Chatting Error : %d" through an empty debug function)
    *pMsg >> byChatType;
    *pMsg >> bySequence;
    SChatMessage chat = g_pCGInterface->TakePendingChat(byChatType, bySequence);
    wchar_t szText[256];
    switch ( wError )
    {
    case CHAT_ERROR_TARGET_NOT_FOUND:
        swprintf_s(szText, 256, ChatText(L"UIIT_CHATERR_CANT_FIND_TARGET"), chat.strReceiver.c_str());
        break;
    case CHAT_ERROR_SQUELCHED:
        swprintf_s(szText, 256, ChatText(L"UIIT_CHATERR_YOU_ARE_SQUELCHED"), chat.strReceiver.c_str());
        break;
    case CHAT_ERROR_INVALID_COMMAND:
        swprintf_s(szText, 256, ChatText(L"UIIT_CHATERR_INVALID_COMMAND"));
        break;
    case CHAT_ERROR_NOT_IN_PARTY:
        swprintf_s(szText, 256, ChatText(L"UIIT_CHATERR_NOT_A_PARTY_MEMBER"));
        break;
    case CHAT_ERROR_ALLIANCE_DENIED:
    case CHAT_ERROR_ALLIANCE_DENIED2:
        swprintf_s(szText, 256, ChatText(L"UIIT_CHATERR_ALLIANCE_PERMISSION_DENIED"));
        break;
    case CHAT_ERROR_CANT_CHAT:
        swprintf_s(szText, 256, ChatText(L"UIIT_STT_CANT_CHATTING"), CHAT_LIMIT_SECONDS);
        break;
    case CHAT_ERROR_UNION_LIMIT:
        swprintf_s(szText, 256, ChatText(L"UIIT_MSG_GUILD_UNION_CHAT_LIMIT"));
        break;
    default:
        swprintf_s(szText, 256, L"");
        break;
    }
    g_pCGInterface->ShowSystemMessageByType(CHAT_SYSTEM_MESSAGE_TYPE, szText);
}

// 0x877810 [0x3026]
void CNetProcessIn::OnChatMessage(CMsgStreamBuffer* pMsg)
{
    BYTE byChatType = 0;
    DWORD dwSpeakerGid = 0;
    DWORD dwBubbleGid = 0;          // only a text-key line names its speaker by GID for the bubble
    BYTE bOwn = 0;
    LString strSender;
    LString strMessage;
    LWString strWideSender;
    LWString strWideText;
    *pMsg >> byChatType;

    switch ( byChatType )
    {
    case CHAT_ALL:
    case CHAT_GM:
    {
        // A character in sight: its name ("*" + name for a player whose object kind is not the default
        // one); the local player's own line was shown by OnChatAnswer.
        *pMsg >> dwSpeakerGid;
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        CIGIDObject* pSpeaker = CIGIDObject::GetGidObject(dwSpeakerGid);
        if ( pSpeaker )
        {
            if ( pSpeaker->IsExactKindOf(&g_CICPlayerRuntimeClass) )
                return;
            strWideSender.assign(pSpeaker->m_strName, 0, LWString::npos);
            if ( pSpeaker->IsKindOf(&g_CICUserRuntimeClass)
                 && static_cast<CICharactor*>(pSpeaker)->GetObjectKind() != CICharactor::KIND_DEFAULT )
                strWideSender.assign(LWString(L"*") + strWideSender, 0, LWString::npos);
        }
        else
        {
            strWideSender.assign(L"???");
        }
        break;
    }
    case CHAT_PARTY:
        *pMsg >> strSender;
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        MultiToWide(strSender.c_str(), &strWideSender);
        if ( g_pLocalPlayer->m_strName == strWideSender )        // 0x4E9530
            return;
        if ( g_charDependentData.GetParty()->by0C )
            strWideSender.assign(LWString(L"*") + strWideSender, 0, LWString::npos);
        break;
    case CHAT_GLOBAL:
        *pMsg >> strSender;
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        MultiToWide(strSender.c_str(), &strWideSender);
        if ( strWideSender.empty() )
            strWideSender.assign(L"???");
        if ( g_pLocalPlayer->GetCharName() == strWideSender )
            bOwn = 1;
        break;
    case CHAT_NOTICE:
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        bOwn = 0;
        break;
    case CHAT_STALL:
        *pMsg >> strSender;
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        MultiToWide(strSender.c_str(), &strWideSender);
        if ( g_pLocalPlayer->m_strName == strWideSender )
            return;
        break;
    case CHAT_TEXT_KEY:
    {
        *pMsg >> dwSpeakerGid;
        *pMsg >> strMessage;
        dwBubbleGid = dwSpeakerGid;
        CIGIDObject* pSpeaker = CIGIDObject::GetGidObject(dwSpeakerGid);
        if ( pSpeaker )
        {
            if ( pSpeaker->IsExactKindOf(&g_CICPlayerRuntimeClass) )
            {
                strWideSender.assign(g_pLocalPlayer->GetCharName(), 0, LWString::npos);
                bOwn = 1;
            }
            else
            {
                strWideSender.assign(pSpeaker->m_strName, 0, LWString::npos);
            }
        }
        else
        {
            strWideSender.assign(L"???");
        }
        // The message is a text key.
        MultiToWide(strMessage.c_str(), &strWideText);
        strWideText.assign(*g_TextStringManager.GetText(strWideText), 0, LWString::npos);
        // A player's text-key line is shown as an "all" line.
        // Only a speaker in sight is asked (the original asks a missing one too, through NULL).
        if ( pSpeaker && pSpeaker->IsKindOf(&g_CICUserRuntimeClass) )
            byChatType = CHAT_ALL;
        break;
    }
    case CHAT_TRAINING_CAMP:
        *pMsg >> strSender;
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        MultiToWide(strSender.c_str(), &strWideSender);
        if ( g_pLocalPlayer->GetCharName() == strWideSender )
            return;
        break;
    default:
        // Whisper, guild, union, ask...: the sender's name; the local player's own line is dropped.
        *pMsg >> strSender;
        *pMsg >> strMessage;
        MultiToWide(strMessage.c_str(), &strWideText);
        MultiToWide(strSender.c_str(), &strWideSender);
        if ( g_pLocalPlayer->GetCharName() == strWideSender )
            return;
        break;
    }

    if ( !g_pLocalPlayer )
        return;
    if ( strWideSender.empty() )
        MultiToWide(strSender.c_str(), &strWideSender);
    if ( strWideText.empty() )
        MultiToWide(strMessage.c_str(), &strWideText);
    ShowChatMessage(byChatType, &strWideSender, dwBubbleGid, &strWideText, bOwn);
}

// 0x87FDD0 [0x3305]
void CNetProcessIn::OnFriendList(CMsgStreamBuffer* pMsg)
{
    g_charDependentData.ClearFriends();
    g_charDependentData.ReadFriends(pMsg);
    FriendWnd()->RebuildFriendList();
}

// 0x87FE00 [0x3204]
void CNetProcessIn::OnSkillWithdrawalPotion(CMsgStreamBuffer* /*pMsg*/)
{
    const int WITHDRAWAL_TYPE_POTION = 2;
    g_pCGInterface->LoadPendingResource(L"ITEM_QSP_ALL_POTION_1_01");
    g_pCGInterface->GetNpcWindow()->SetVisible(0);
    g_pCGInterface->ToggleSkillWithdrawalWnd(1, WITHDRAWAL_TYPE_POTION);
}

// 0x87FFD0 [0xB0C0]
void CNetProcessIn::OnResultSkipError(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
}

// 0x88BB50 [0x3087]
void CNetProcessIn::OnExchangeCompleted(CMsgStreamBuffer* /*pMsg*/)
{
    const int EXCHANGE_SLOT_COUNT = 12;
    CIFExchange* pExchange = GetExchangeWnd();
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    CNIFEventWord* pEventWord = static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_EVENT_WORD));

    // The partner's items come into the inventory (a free slot each) with their letters.
    for ( int i = 0; i < EXCHANGE_SLOT_COUNT; ++i )
    {
        CSOItem* pOffered = pExchange->GetItem(false, i);
        if ( !pOffered->m_bValid )
            continue;
        CSOItem item(*pOffered);
        item.m_bValid = 1;
        pInventory->RefreshSlot(-1, &item);
        if (pEventWord && item.GetRefObjData())
            pEventWord->AddLetterByCodeName(item.GetRefObjData()->strCodeName);
    }

    // The own items leave the inventory: a stack keeps what was not given, anything else empties its
    // slot; the shortcuts follow and the letters go.
    for ( int i = 0; i < EXCHANGE_SLOT_COUNT; ++i )
    {
        CSOItem* pGiven = pExchange->GetItem(true, i);
        if ( !pGiven->m_bValid )
            continue;
        const int nSlot = (int)pGiven->GetSlot();
        if ( STypeID(pGiven->GetRefObjData()->wTypeBits).IsExpendable()
             && pInventory->GetItemAt(nSlot)->GetOverlapCount() != pGiven->GetOverlapCount() )
        {
            CSOItem* pStack = pInventory->GetItemAt(nSlot);
            pStack->SetQuantity(pStack->GetOverlapCount() - pGiven->GetOverlapCount());
        }
        else
        {
            CSOItem empty;
            empty.m_bValid = 0;
            pInventory->RefreshSlot(nSlot, &empty);
        }
        static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))
            ->RefreshItemShortcuts(nSlot, pGiven->GetRefItemId(), 0);
        if (pEventWord)
            pEventWord->RemoveLetterByCodeName(pGiven->GetRefObjData()->strCodeName);
    }

    // The window closes (kept for the partner's name meanwhile); the end message and notice.
    if ( g_pCGInterface->m_bHideStatusBars )        // +0x71C, the hide-all-windows mode (inline 0x798DA0)
        CGInterface::ForgetHiddenWindow(GetExchangeWnd()->GetWindowId());
    if ( !GetExchangeWnd()->IsKeepWhileHidden() )
        GetExchangeWnd()->SetKeepWhileHidden(1);
    g_pCGInterface->ToggleExchangeWnd(0);
    wchar_t szText[128];
    {
        LWString strPartner;
        GetExchangeWnd()->GetPartnerName(&strPartner);
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_EXCHANGE_END")->c_str(), strPartner.c_str());
    }
    g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_STGRERR_ITEM_EXCHANGE_SUCCEED"));
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    GetExchangeWnd()->SetKeepWhileHidden(0);
}
