#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CGame.h"                      // BeginNetRequest / SendNetMessage
#include "CGInterface.h"                // g_pCGInterface
#include "CGWnd.h"                      // SetDragWindow
#include "CPSMission.h"                 // g_pGameProcess
#include "BSLib/BSDebug.h"              // BSDebugOutput

namespace
{
    const WORD  MSG_RESET_CLIENT_ACK = 0x34B6;   // the answer of OnResetClientRequest
    const DWORD kSystemMessageColor  = 0xFFDBC99B;

    // RegisterPacketHandlers: the table of the original, in its insert order (a NULL handler is one of
    // the original's handlers not ported yet; its address follows).
    struct SPacketHandlerEntry
    {
        WORD wOpcode;
        CNetProcessIn::PFN_PACKET_HANDLER pfnHandler;
    };
    const SPacketHandlerEntry kPacketHandlers[] =
    {
        { 0x3027, &CNetProcessIn::OnLocalTime },
        { 0x3809, &CNetProcessIn::OnWeather },
        { 0x3055, &CNetProcessIn::OnResetClient },
        { 0xB005, &CNetProcessIn::OnLogoutCountdown },
        { 0xB006, &CNetProcessIn::OnActionCancelAck },  // 0x86DBD0
        { 0x300A, &CNetProcessIn::OnLeaveGame },
        { 0x3405, &CNetProcessIn::OnGmPunishment },
        { 0x34B5, &CNetProcessIn::OnResetClientRequest },
        { 0x300C, &CNetProcessIn::OnGameNotify },
        { 0x34A5, &CNetProcessIn::OnCharacterDataBegin },
        { 0x3013, &CNetProcessIn::OnAppendChunk },
        { 0x34A6, &CNetProcessIn::OnCharacterDataEnd },
        { 0x3020, &CNetProcessIn::OnPlayerGidAndLocalTime },
        { 0x3017, &CNetProcessIn::OnGroupSpawnBegin },
        { 0x3019, &CNetProcessIn::OnGroupSpawnData },
        { 0x3018, &CNetProcessIn::OnGroupSpawnEnd },
        { 0x3047, &CNetProcessIn::OnStorageBegin },
        { 0x3049, &CNetProcessIn::OnAppendChunk },
        { 0x3048, &CNetProcessIn::OnStorageEnd },
        { 0x3015, &CNetProcessIn::OnObjectSpawn },
        { 0x3016, &CNetProcessIn::OnObjectDespawn },
        { 0x3076, &CNetProcessIn::OnIgnore },  // nullsub_8
        { 0x30BF, &CNetProcessIn::OnCharacterStateRefresh },
        { 0xB0CB, &CNetProcessIn::OnRideStateResult },
        { 0xB03C, &CNetProcessIn::OnTargetRequestError },
        { 0x3092, &CNetProcessIn::OnSlotCount },
        { 0x30DF, &CNetProcessIn::OnHwanMode },
        { 0x30CD, &CNetProcessIn::OnPkPenaltyPoint },
        { 0x30CE, &CNetProcessIn::OnDailyPkCount },
        { 0x30D3, &CNetProcessIn::OnTotalPkCount },
        { 0x30C1, &CNetProcessIn::OnNpcRecordsBegin },
        { 0x30C2, &CNetProcessIn::OnAppendChunk },
        { 0x30C3, &CNetProcessIn::OnNpcRecordsEnd },
        { 0x30C8, &CNetProcessIn::OnCosAdded },
        { 0xB0C6, &CNetProcessIn::OnResultError12 },
        { 0x30C9, &CNetProcessIn::OnCosUpdate },
        { 0x30E7, &CNetProcessIn::OnTooFarError },
        { 0xB0C7, &CNetProcessIn::OnSlotAlphaResult },
        { 0x30CA, &CNetProcessIn::OnObjectKindAndPk },
        { 0xB116, &CNetProcessIn::OnResultError12Only2 },
        { 0xB117, &CNetProcessIn::OnResultError12Only2 },  // 0x8A7B80 (a copy of 0x8A7B30)
        { 0xB420, &CNetProcessIn::OnPetStateUpdate },
        { 0x30D4, &CNetProcessIn::OnQuestTalk },  // 0x889D90
        { 0x3054, &CNetProcessIn::OnLevelUpEffect },
        { 0x3056, &CNetProcessIn::OnExperienceGain },
        { 0x304E, &CNetProcessIn::OnCharacterPoints },
        { 0x3052, &CNetProcessIn::OnItemDurability },
        { 0x3057, &CNetProcessIn::OnHealthManaUpdate },
        { 0xB045, &CNetProcessIn::OnNpcSelected },
        { 0x303D, &CNetProcessIn::OnDerivedStats },
        { 0x30D2, &CNetProcessIn::OnOwnAbnormalStates },
        { 0x30CF, &CNetProcessIn::OnSkipDwordByte },
        { 0x3011, &CNetProcessIn::OnInterfaceByte648 },
        { 0x3058, &CNetProcessIn::OnHealthChange },
        { 0xB025, &CNetProcessIn::OnChatAnswer },  // 0x877340
        { 0x3026, &CNetProcessIn::OnChatMessage },  // 0x877810
        { 0x3091, &CNetProcessIn::OnObjectActionState },
        { 0x302D, &CNetProcessIn::OnChatCooldown },
        { 0xB021, &CNetProcessIn::OnObjectMove },
        { 0xB024, &CNetProcessIn::OnObjectTurn },
        { 0xB023, &CNetProcessIn::OnObjectStop },
        { 0x3028, &CNetProcessIn::OnSkillObjectPosition },
        { 0xB04F, &CNetProcessIn::OnResultError14 },
        { 0x30D0, &CNetProcessIn::OnObjectSpeed },
        { 0x3200, &CNetProcessIn::OnObjectHwanSpeed },
        { 0xB070, &CNetProcessIn::OnSkillActionResult },
        { 0xB071, &CNetProcessIn::OnSkillAction },
        { 0xB0BD, &CNetProcessIn::OnSkillCast },
        { 0x330F, &CNetProcessIn::OnMonsterCapture },
        { 0xB0BE, &CNetProcessIn::OnOwnBuffStarted },
        { 0xB0BC, &CNetProcessIn::OnSkillEvent },
        { 0xB072, &CNetProcessIn::OnBuffsEnded },
        { 0x30A6, &CNetProcessIn::OnIgnore },  // nullsub_7
        { 0x30D1, &CNetProcessIn::OnSkillActionUpdate },
        { 0x3206, &CNetProcessIn::OnBuffStateUpdate },
        { 0xB0A1, &CNetProcessIn::OnSkillLearned },
        { 0xB0A2, &CNetProcessIn::OnMasteryLevelUp },
        { 0xB203, &CNetProcessIn::OnMasteryWithdrawn },
        { 0xB202, &CNetProcessIn::OnSkillWithdrawn },
        { 0xB034, &CNetProcessIn::OnItemMoveResult },
        { 0x3038, &CNetProcessIn::OnItemEquipped },
        { 0x3039, &CNetProcessIn::OnItemUnequipped },
        { 0x3036, &CNetProcessIn::OnObjectHeadingByte },
        { 0xB03E, &CNetProcessIn::OnResultError13 },  // 0x880A20 (a copy)
        { 0xB03F, &CNetProcessIn::OnResultError13 },
        { 0x304D, &CNetProcessIn::OnItemOwnerReleased },
        { 0xB04C, &CNetProcessIn::OnItemUseResult },
        { 0x3068, &CNetProcessIn::OnPartyItemPickedUp },
        { 0x305C, &CNetProcessIn::OnItemUseEffect },
        { 0x30E0, &CNetProcessIn::OnSpecialtyPrices },
        { 0x3040, &CNetProcessIn::OnItemChanged },
        { 0x3201, &CNetProcessIn::OnEquipmentSlot7 },
        { 0x3041, &CNetProcessIn::OnEquipCooldown },  // 0x8822C0
        { 0x3042, &CNetProcessIn::OnEquipCooldownCancelled },  // 0x8825D0
        { 0x3153, &CNetProcessIn::OnInterfaceValues4AC },
        { 0x3154, &CNetProcessIn::OnSilkResult },
        { 0xB046, &CNetProcessIn::OnNpcFunctionOpened },  // 0x888E30
        { 0xB04B, &CNetProcessIn::OnEscapeResult },
        { 0xB0C0, &CNetProcessIn::OnResultSkipError },  // 0x87FFD0
        { 0xB050, &CNetProcessIn::OnStatPointUsed },
        { 0xB051, &CNetProcessIn::OnStatPointReturned },
        { 0xB0C5, &CNetProcessIn::OnCosCommandResult },
        { 0xB059, &CNetProcessIn::OnRebirthPointSet },
        { 0xB05A, &CNetProcessIn::OnResult2Error13 },
        { 0xB074, &CNetProcessIn::OnActionLockMode },
        { 0x30EB, &CNetProcessIn::OnSkipDword },
        { 0xB0EA, &CNetProcessIn::OnControllerFlags },
        { 0xB05B, &CNetProcessIn::OnTransitionCancelResult },
        { 0x34B1, &CNetProcessIn::OnStatusMessage },  // 0x871D50
        { 0xB060, &CNetProcessIn::OnCreatePartyAck },
        { 0x3864, &CNetProcessIn::OnPartyUpdate },  // 0x886B10
        { 0x3065, &CNetProcessIn::OnPartyInfo },  // 0x883CC0
        { 0xB062, &CNetProcessIn::OnInvitePartyMemberAck },
        { 0xB067, &CNetProcessIn::OnJoinPartyAck },
        { 0xB069, &CNetProcessIn::OnPartyMatchRegistered },  // 0x883F90
        { 0xB06A, &CNetProcessIn::OnPartyMatchModified },  // 0x8840D0
        { 0xB06B, &CNetProcessIn::OnPartyMatchDeleted },  // 0x8801E0
        { 0xB06C, &CNetProcessIn::OnPartyMatchList },  // 0x8841F0
        { 0x706D, &CNetProcessIn::OnPartyMatchJoinRequest },  // 0x884660
        { 0xB06D, &CNetProcessIn::OnPartyMatchJoinAnswer },  // 0x8847D0
        { 0xB081, &CNetProcessIn::OnExchangeStarted },
        { 0x3080, &CNetProcessIn::OnQuestionRequest },  // 0x88AA60
        { 0x3085, &CNetProcessIn::OnExchangeRequested },
        { 0xB082, &CNetProcessIn::OnExchangePartnerLocked },
        { 0xB083, &CNetProcessIn::OnExchangeConfirmed },
        { 0xB084, &CNetProcessIn::OnExchangeClosed },
        { 0x3089, &CNetProcessIn::OnExchangeOwnOffer },
        { 0x3086, &CNetProcessIn::OnExchangeSelfLocked },  // 0x87FCB0
        { 0x3087, &CNetProcessIn::OnExchangeCompleted },  // 0x88BB50
        { 0x3088, &CNetProcessIn::OnExchangeFailed },
        { 0x30E8, &CNetProcessIn::OnCosGrade },
        { 0x308C, &CNetProcessIn::OnExchangeItems },
        { 0xB0B1, &CNetProcessIn::OnStallOpenResult },  // 0x872040
        { 0x30B8, &CNetProcessIn::OnStallOpened },  // 0x873C10
        { 0xB0B2, &CNetProcessIn::OnStallCloseResult },  // 0x8720F0
        { 0x30B9, &CNetProcessIn::OnStallClosed },  // 0x8721B0
        { 0x30B7, &CNetProcessIn::OnStallEvent },
        { 0xB0B3, &CNetProcessIn::OnStallEntered },
        { 0xB0B5, &CNetProcessIn::OnStallLeaveResult },  // 0x872450
        { 0xB0B4, &CNetProcessIn::OnStallBuyResult },
        { 0xB0BA, &CNetProcessIn::OnStallUpdateResult },
        { 0x30BB, &CNetProcessIn::OnStallRenamed },  // 0x873D60
        { 0xB0A7, &CNetProcessIn::OnResultError26 },
        { 0xB010, &CNetProcessIn::OnGmCommandResult },
        { 0x30D6, &CNetProcessIn::OnQuestStateChanged },
        { 0x30D7, &CNetProcessIn::OnQuestRemoved },
        { 0x30D5, &CNetProcessIn::OnQuestUpdate },
        { 0xB0D8, &CNetProcessIn::OnQuestStarted },
        { 0xB0D9, &CNetProcessIn::OnQuestAbortResult },
        { 0x30EC, &CNetProcessIn::OnQuestTalkNotice },
        { 0x30DC, &CNetProcessIn::OnSelectedObjectEffect },
        { 0xB515, &CNetProcessIn::OnQuestRewardResult },
        { 0x3514, &CNetProcessIn::OnQuestRewardWindow },
        { 0x3CA2, &CNetProcessIn::OnQuestScript },
        { 0x30E6, &CNetProcessIn::OnJobExpUpdate },
        { 0xB582, &CNetProcessIn::OnCrestPicture },      // not in the original
        { 0xB0E1, &CNetProcessIn::OnJobGuildJoined },
        { 0xB0E2, &CNetProcessIn::OnJobGuildLeft },
        { 0xB0E3, &CNetProcessIn::OnJobAliasResult },  // 0x889370
        { 0xB0E4, &CNetProcessIn::OnJobRanking },  // 0x88A130
        { 0xB0E5, &CNetProcessIn::OnJobDonationResult },
        { 0xB0E6, &CNetProcessIn::OnPrevJobInfo },
        { 0xB0F0, &CNetProcessIn::OnGuildCreated },
        { 0x38F5, &CNetProcessIn::OnGuildNotice },
        { 0xB0F1, &CNetProcessIn::OnGuildNpcMenuResult },
        { 0xB0F8, &CNetProcessIn::OnGuildDataRefresh },
        { 0xB0F3, &CNetProcessIn::OnResult2Error16ClearWait },
        { 0x30FF, &CNetProcessIn::OnUserGuildInfo },  // 0x88A420
        { 0x3100, &CNetProcessIn::OnGuildDataReleased },
        { 0xB0F2, &CNetProcessIn::OnGuildNpcMenuResultChecked },
        { 0xB0F4, &CNetProcessIn::OnResult2Error16 },  // 0x881C60 (a copy)
        { 0x34B3, &CNetProcessIn::OnGuildInfoBegin },
        { 0x3101, &CNetProcessIn::OnAppendChunk },
        { 0x34B4, &CNetProcessIn::OnGuildInfoEnd },
        { 0xB0F9, &CNetProcessIn::OnGuildNoticeUpdated },
        { 0xB0F6, &CNetProcessIn::OnGuildPointsDonated },
        { 0xB0FA, &CNetProcessIn::OnGuildNpcMenuResultChecked },  // 0x881BD0 (a copy)
        { 0xB103, &CNetProcessIn::OnGuildLeft },
        { 0xB104, &CNetProcessIn::OnResult2Error16 },  // 0x881CB0 (a copy)
        { 0xB105, &CNetProcessIn::OnMasterReleaseVote },
        { 0xB106, &CNetProcessIn::OnGuildVoteResult },
        { 0x3908, &CNetProcessIn::OnGuildVote },  // 0x8897C0
        { 0xB107, &CNetProcessIn::OnResult2Error21 },
        { 0xB0FB, &CNetProcessIn::OnResult2Error16 },  // 0x881DD0 (a copy)
        { 0x3102, &CNetProcessIn::OnAllianceGuilds },  // 0x87FD00
        { 0xB0FC, &CNetProcessIn::OnResult2Error16 },  // 0x881E20 (a copy)
        { 0xB0FD, &CNetProcessIn::OnResult2Error16 },  // 0x881E70 (a copy)
        { 0x3109, &CNetProcessIn::OnHostileGuilds },  // 0x87FD90
        { 0x7110, &CNetProcessIn::OnGuildWarRequest },
        { 0xB110, &CNetProcessIn::OnHostileGuildResult },
        { 0xB112, &CNetProcessIn::OnResult2Error16 },
        { 0xB114, &CNetProcessIn::OnGuildWarCompensation },
        { 0xB113, &CNetProcessIn::OnResult2Error16 },  // 0x881F80 (a copy)
        { 0xB501, &CNetProcessIn::OnGuildPointHistory },
        { 0x30EF, &CNetProcessIn::OnGuildWarListChange },
        { 0x3305, &CNetProcessIn::OnFriendList },  // 0x87FDD0
        { 0xB302, &CNetProcessIn::OnFriendRequestResult },
        { 0xB304, &CNetProcessIn::OnResultDwordError19 },
        { 0x7302, &CNetProcessIn::OnFriendRequestReceived },  // 0x886000
        { 0xB30B, &CNetProcessIn::OnLetterList },
        { 0xB308, &CNetProcessIn::OnLetterText },  // 0x886170
        { 0xB309, &CNetProcessIn::OnLetterSent },
        { 0xB30A, &CNetProcessIn::OnLetterDeleted },
        { 0x3B07, &CNetProcessIn::OnMessengerNotice },  // 0x886310
        { 0x3204, &CNetProcessIn::OnSkillWithdrawalPotion },  // 0x87FE00
        { 0xB155, &CNetProcessIn::OnAlchemyCompoundAnswer },  // 0x872810
        { 0x3156, &CNetProcessIn::OnAlchemyCompoundAnswer },  // 0x872810
        { 0xB157, &CNetProcessIn::OnAlchemyReinforceAnswer },  // 0x872940
        { 0xB150, &CNetProcessIn::OnReinforceResult },
        { 0xB151, &CNetProcessIn::OnElixirResult },
        { 0xB16A, &CNetProcessIn::OnSocketResult },
        { 0x3207, &CNetProcessIn::OnObjectTransform },  // 0x88A820
        { 0xB0ED, &CNetProcessIn::OnXmasEventResult },
        { 0x34BA, &CNetProcessIn::OnEventState },  // 0x8867A0
        { 0xB402, &CNetProcessIn::OnUserNameFlags },
        { 0x0FFC, &CNetProcessIn::OnServerNotice },
        { 0x2000, &CNetProcessIn::OnDumpSentOpcodes },
        { 0x0FFD, &CNetProcessIn::OnIgnore },  // nullsub_6
        { 0xB05E, &CNetProcessIn::OnFortressAnswer },
        { 0x3078, &CNetProcessIn::OnItemRemainTime },
    };
    static_assert(sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]) == 220, "entries of the original table and 0xB582");
}

// 0x871800
CNetProcessIn::CNetProcessIn()
    : m_pChunkStream(NULL)
{
    m_pChunkStream = new CMsgStreamBuffer();
    m_uiEventInfo.Reset();
}

// 0x86F270 (deleting 0x86F5E0)
CNetProcessIn::~CNetProcessIn()
{
    ClearObjectLists();
    delete m_pChunkStream;
}

// 0x86FBB0
void CNetProcessIn::RegisterPacketHandlers()
{
    for ( size_t i = 0; i < sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]); ++i )
    {
        if ( !kPacketHandlers[i].pfnHandler )
            continue;
        m_hashHandlers.insert(LHashMap<WORD, PFN_PACKET_HANDLER>::Type::value_type(kPacketHandlers[i].wOpcode,
                                                                                   kPacketHandlers[i].pfnHandler));
    }
}

// 0x84C860
BOOL CNetProcessIn::Dispatch(WORD wOpcode, CMsgStreamBuffer* pMsg)
{
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type::iterator it = m_hashHandlers.find(wOpcode);
    if ( it == m_hashHandlers.end() )
        return FALSE;
    (this->*(it->second))(pMsg);
    return TRUE;
}

// (inline in each result handler)
void CNetProcessIn::ShowResultError(CMsgStreamBuffer* pMsg, int nType)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
        return;
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
}

// nullsub_6 / nullsub_7 / nullsub_8
void CNetProcessIn::OnIgnore(CMsgStreamBuffer* /*pMsg*/)
{
}

// 0x86D550
void CNetProcessIn::OnLeaveGame(CMsgStreamBuffer* /*pMsg*/)
{
    g_pCGInterface->LeaveGame();
}

// 0x86DAB0
void CNetProcessIn::OnResetClient(CMsgStreamBuffer* pMsg)
{
    WORD wRegionId = 0;
    *pMsg >> wRegionId;
    CGWnd::SetDragWindow(NULL);
    BSDebugOutput("OnResetClient : %d", wRegionId);
    g_pCGInterface->CloseInteractionWindows();
    g_pCGInterface->CloseInterfaceWindows();
    g_pGameProcess->ShowRegionLoadingScreen(wRegionId);
    ClearObjectLists();
    m_pChunkStream->ResetCursors();
    BSDebugOutput("OnResetClient - End");
}

// 0x86E100
void CNetProcessIn::OnResetClientRequest(CMsgStreamBuffer* pMsg)
{
    if ( BeginNetRequest(MSG_RESET_CLIENT_ACK, FALSE) )
    {
        CMsgStreamBuffer msgAck(MSG_RESET_CLIENT_ACK);
        msgAck.BeginWrite();
        msgAck.BeginRead();
        SendNetMessage(&msgAck);
    }
    OnResetClient(pMsg);
}
