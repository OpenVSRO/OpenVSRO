// NetProcessInNavAndSkill.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInNavAndSkill.cpp): the CNetProcessIn
// handlers of the movement, the speeds and the skill actions.
#include "CNetProcessIn.h"
#include "Client/Skill/CIFMagicStateBoard.h"
#include "MsgStreamBuffer.h"
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/Character/CICUser.h"
#include "Client/Object/Character/CICPlayer.h"                  // g_pLocalPlayer: the COS data
#include "Client/Object/Character/CICCos.h"                     // g_CICCosRuntimeClass
#include "Client/Object/Character/CICMonster.h"                 // g_CICMonsterRuntimeClass
#include "Client/COS/CCOSDataMgr.h"
#include "Client/World/Navigation/SMovementCtl.h"               // g_pLocalMovementOwner
#include "Client/Interface/CGInterface.h"                // g_pCGInterface: the system messages
#include "Client/Object/CISkillObj.h"
#include "Client/Object/CIEntity.h"
#include "Client/Object/Deco/CIDecoSkill.h"
#include "Client/Effect/GlobalEffectManager.h"        // g_GlobalEffectManager
#include "Client/Skill/SSkillEffectDef.h"
#include "Client/CGlobalDataManager.h"         // g_GlobalDataManager: the skills
#include "Client/Data/CSkillData.h"
#include "Client/Item/CIFInventory.h"
#include "Client/Interface/CIFMainPopup.h"
#include "Client/Skill/CSkillRunTimeManager.h"
#include "Client/Interface/Controls/CIFSlotWithHelp.h"
#include "Client/COS/CIFCOS.h"
#include "Client/Item/CSOItem.h"
#include "BSLib/BSDebug.h"              // BSDebugOutput / BSAssertDialog
#include "Client/CTextStringManager.h"         // g_TextStringManager
#include "Client/CGame.h"                      // BeginNetRequest / SendNetMessage
#include "Client/Data/CCharacterDependentData.h"     // g_charDependentData
#include "Client/Object/CIODecal.h"                   // the selection marker
#include "Client/Object/Character/SICharInfo.h"                 // SMoveDestination
#include "Client/World/SSpawnPositionBlock.h"        // the 14-byte position block of the messages
#include <stdio.h>                      // swprintf_s
#include <wchar.h>                      // wcslen
#include "Client/World/Navigation/NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)
#include "Client/Skill/SkillManager.h"                // the skill action handlers (0xA56600 .. 0xA56720)
#include "Client/Skill/CIFDelayGaugeBoard.h"   // the delay gauges (panel 40)
#include "Client/Target/CIFTargetWindow.h"      // the target window (16)

// 0x0110A7D0: a skill action message arrived (set by OnSkillAction; read by the skill deco code).
BYTE g_bSkillActionReceived = 0;

namespace
{
    const char  kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInNavAndSkill.cpp";

    const double kAngleUnits       = 65535.0;               // the 16-bit heading of the messages
    const double kDegreesPerCircle = 360.0;
    const double kDegreesToRadians = 0.01745329238474369;
    const DWORD  kCosMoveDelayMs   = 3000;                  // SCOSInfo::dwField163D0 after a move
    const BYTE   LIFE_STATE_DEAD   = 2;                     // SICharInfo::lifeState
    const BYTE  SKILL_EVENT_HEALTH      = 1;     // OnSkillEvent kinds
    const BYTE  SKILL_EVENT_EFFECT      = 2;
    const BYTE  SKILL_EVENT_SKILL_OBJECT = 3;
    const BYTE  SKILL_EVENT_BLOOD_EXPLOSION = 4;
    const BYTE  SKILL_EVENT_FLAG_KNOCKED = 0x80;   // the character falls (state 1) and stops
    const BYTE  STATE_KNOCKED           = 1;     // CICharactor::TryEnterState
    const BYTE  STATE_MOVING            = 9;
    const int   ASSERT_LINE_MOVE        = 708;   // OnObjectMove: GetGidObjectChecked
    const WORD  REGION_DUNGEON_BIT      = 0x8000;
    const BYTE  MOVE_BY_HEADING         = 0;     // SMoveDestination::moveDestMode
    const BYTE  MOVE_TO_POSITION        = 1;
    const double MOVE_START_DISTANCE_SQ = 25.0;
    const DWORD TIMER_INTERFACE_TURN    = 7;     // CGInterface timer (0x777B90 / 0x777BA0)
    const DWORD TIMER_INTERFACE_TURN_MS = 500;
    const int   SKILL_PHASE_TARGET      = 2;     // CIDecoSkill::PlaySkillPhase
    const int   SKILL_PHASE_END         = 9;
    const int   EFFECT_PHASE_TARGET     = 2;     // SSkillEffectDef::apPhaseTables
    const int   ASSERT_LINE_SKILL_HEALTH = 450;  // the GetGidObjectChecked lines of OnSkillEvent
    const int   ASSERT_LINE_BLOOD_EXPLOSION = 552;
    const DWORD BUFF_RESULT_SHOWN       = 2;     // FinishSkillActionById: the action was the local player's (3)
    const int   CONTROL_MAGIC_STATE_BOARD = 22;  // CGInterface panels (0x799860 / 0x7994D0)
    const int   CONTROL_DELAY_GAUGE_BOARD = 40;
    const BYTE  DELAY_KIND_BUFF         = 4;     // CIFDelayGaugeBoard::RemoveDelay
    const BYTE  BUFF_UPDATE_PREMIUM     = 3;     // OnBuffStateUpdate kinds (others: a buff's remaining time)
    const BYTE  BUFF_UPDATE_COS_SKILL   = 8;
    const BYTE  BUFF_UPDATE_PREMIUM_2   = 9;
    const BYTE  BUFF_PREMIUM_STATE      = 1;     // the sub kinds of 3 / 9
    const BYTE  BUFF_PREMIUM_ERROR      = 2;
    const int   INTERFACE_MESSAGE_PREMIUM = 3;   // CGInterface::SendMessageByType
    const BYTE  COS_TYPE_TIMED_SKILL    = 3;     // SCOSInfo::byType whose object gets the skill timer
    const DWORD TIMER_COS_SKILL         = 1001;  // CObjChild::AddTimer ids
    const DWORD TIMER_SLOT_REFRESH      = 16;
    const DWORD kOneSecondMs            = 1000;
    const UINT  CONTROL_COS             = 120;   // CGInterface panel: CIFCOS (0x799350)
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
    const BYTE  CAST_KIND_DEFAULT       = 2;     // OnSkillCast: the cast kind of a skill without 'efta'
    const DWORD EFFECT_SKILL_EXECUTE    = 0x80000029;   // the system effect on the target of an own skill
    const DWORD REFOBJ_ID_NONE          = 0xFFFFFFFF;   // CIGIDObject::m_dwRefObjId of an object without record
    const int   ASSERT_LINE_CAST_TARGET = 301;   // OnSkillCast: GetGidObjectChecked / the asserts after it
    const int   ASSERT_LINE_CAST_CASTER = 332;
    const int   WND_TARGET_VALUE        = 16;    // the window whose value is the selected target (0x778140)

    const WORD  ACTION_RESULT_BEGIN     = 0x3000;   // OnSkillActionResult: the results it handles
    const WORD  ACTION_RESULT_CHAIN     = 0x3002;
    const int   ASSERT_LINE_RESULT_CASTER = 82;
    const int   ASSERT_LINE_RESULT_KIND = 240;
    const int   ASSERT_LINE_RESULT_LEFT = 246;
    const DWORD TIMER_LAST_ATTACKED_USER = 6;       // CGInterface timer (SetLocalName's user)
    const DWORD LAST_ATTACKED_USER_MS   = 20000;
    const WORD  MSG_COS_COMMAND         = 0x70C5;   // the COS command request
    const BYTE  COS_COMMAND_ATTACK      = 2;
    const WORD  STATES_NO_COS_COMMAND   = 0x476;    // CICharactor::m_wActiveStates that refuse a command
    const BYTE  COS_TYPE_ATTACK_PET     = 3;        // SCOSInfo::byType (inline test 0x99DD70)

    // 0x8A4920 (cdecl): the first skill of dwSkillId's chain when that is another skill, else 0.
    DWORD GetChainRootSkillId(DWORD dwSkillId)
    {
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
        DWORD dwRootId = pSkill->GetRecord()->dwChainRootID;
        if ( !dwRootId )
            return 0;
        return dwSkillId != dwRootId ? dwRootId : 0;
    }

    // (inline in OnSkillActionResult) every own COS without an order that can take one (no COS record, or
    // an attack pet in attack mode) is sent to attack dwTargetGID (0x70C5) and remembers the target.
    void CommandPetsToAttack(DWORD dwTargetGID)
    {
        CCOSDataMgr::CosMap& mapCos = g_pLocalPlayer->GetCosDataMgr()->m_mapCos;
        for ( CCOSDataMgr::CosMap::iterator it = mapCos.begin(); it != mapCos.end(); ++it )
        {
            SCOSInfo* pCos = it->second;
            if ( pCos && !(pCos->byType == COS_TYPE_ATTACK_PET && pCos->dwField163A8 == 1) )
                continue;
            DWORD dwCosGID = it->first;
            CICharactor* pCosObject = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwCosGID));
            if ( !pCosObject || (pCosObject->m_wActiveStates & STATES_NO_COS_COMMAND) )
                continue;
            if ( pCos && pCos->dwField163CC )
                continue;
            if ( BeginNetRequest(MSG_COS_COMMAND, FALSE) )
            {
                CMsgStreamBuffer msgCommand(MSG_COS_COMMAND);
                msgCommand.BeginWrite();
                BYTE byCommand = COS_COMMAND_ATTACK;
                msgCommand << dwCosGID;
                msgCommand << byCommand;
                msgCommand << dwTargetGID;
                msgCommand.BeginRead();
                SendNetMessage(&msgCommand);
            }
            if ( pCos )
                pCos->dwField163CC = dwTargetGID;
        }
    }

    // The selected target of the target window (interface window 16; inline 0x778140).
    DWORD GetTargetWndValue()
    {
        return static_cast<CIFTargetWindow*>(
            g_pCGInterface->m_windows.FindValueByKey(WND_TARGET_VALUE, true))->m_dwTargetId;
    }

    // Delete a decoration that was not attached (its deleting destructor, vtable slot 2).
    void DeleteDeco(CIEntity* pDeco)
    {
        if ( pDeco )
            delete pDeco;
    }

    // The message heading (0 .. 65535 for a full turn) in radians, as the objects keep it.
    float HeadingFromMessage(WORD wAngle)
    {
        const float fRadians = (float)((double)wAngle / kAngleUnits * kDegreesPerCircle * kDegreesToRadians);
        return CIGIDObject::NormalizeAnglePlusHalfPi(fRadians);
    }
}

// 0x8A4960 [0xB071]
void CNetProcessIn::OnSkillAction(CMsgStreamBuffer* pMsg)
{
    g_bSkillActionReceived = 1;
    HandleSkillActionPacket(pMsg);
}

// 0x8A4EC0 [0xB024]
void CNetProcessIn::OnObjectTurn(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    WORD  wAngle = 0;
    *pMsg >> dwGID;
    *pMsg >> wAngle;
    if ( dwGID == g_pLocalMovementOwner->m_dwGID )
        return;
    const float fHeading = HeadingFromMessage(wAngle);
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 836));
    CICharactor* pDisplay = pCharactor->GetDisplayCharacter();
    if ( !pDisplay->m_movement.bCorrecting )
        pDisplay->m_movement.TurnTowards(fHeading, 0);
    pDisplay->m_movement.SetTargetHeading(fHeading);
}

// 0x8A4F80 [0xB023]
void CNetProcessIn::OnObjectStop(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    WORD  wRegionId = 0;
    SSpawnPositionBlock position;
    *pMsg >> dwGID;
    *pMsg >> wRegionId;
    pMsg->ReadBytes(&position, SSpawnPositionBlock::PACKET_SIZE);
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 855));
    if ( pCharactor->m_bMovementFrozen )
        return;
    CICharactor* pDisplay = pCharactor->GetDisplayCharacter();
    if ( pDisplay->IsKindOf(&g_CICCosRuntimeClass) )
    {
        // An own COS whose move delay ran out waits 3 s again.
        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwGID);
        if ( pCos && pCos->dwField163CC && (int)pCos->dwField163D0 < 0 )
            pCos->dwField163D0 = kCosMoveDelayMs;
    }
    if ( (pDisplay->IsKindOf(&g_CICMonsterRuntimeClass) || pDisplay->IsKindOf(&g_CICCosRuntimeClass))
         && pDisplay->lifeState == LIFE_STATE_DEAD )
        return;
    SMovementCtl* pMovement = &pDisplay->GetDisplayCharacter()->m_movement;
    const float fHeading = HeadingFromMessage(position.wHeading);
    pMovement->ResetMovement(wRegionId, 0, fHeading);     // the first two arguments are not read
    pMovement->ReconcilePosition(&wRegionId, &position.vPos, 0);
}

// 0x8A5750 [0xB021]
void CNetProcessIn::OnObjectMove(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    SMoveDestination dest;
    dest.destX = 0;
    dest.destY = 0;
    dest.destZ = 0;
    BYTE bHasSource = 0;
    *pMsg >> dwGID;
    dest.Read(pMsg, FALSE);
    *pMsg >> bHasSource;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_MOVE));
    if ( pCharactor->m_bMovementFrozen )
    {
        pMsg->m_nRead = pMsg->m_nWritten;       // the rest is skipped
        return;
    }
    CICharactor* pDisplay = pCharactor->GetDisplayCharacter();
    if ( bHasSource == 1 )
    {
        // The place the move starts from (the server's position of the object): in a dungeon region
        // of the local player the coordinates are DWORDs, else WORDs (x / z in 1/10 units).
        WORD wRegionId = 0;
        *pMsg >> wRegionId;
        if ( pDisplay->IsKindOf(&g_CICPlayerRuntimeClass) == true )
        {
            g_GlobalDataManager.RequestMoveGuide();
            g_GlobalDataManager.RequestMoveGuide2();
        }
        int   nX = 0;
        float fY = 0.0f;
        int   nZ = 0;
        if ( g_pLocalPlayer->m_wRegionId & REGION_DUNGEON_BIT )
        {
            *pMsg >> nX;
            *pMsg >> fY;
            *pMsg >> nZ;
        }
        else
        {
            pMsg->ReadBytes(&nX, sizeof(WORD));
            *pMsg >> fY;
            pMsg->ReadBytes(&nZ, sizeof(WORD));
        }
        D3DXVECTOR3 vSource((float)(nX / 10.0), fY, (float)(nZ / 10.0));
        SMovementCtl* pMovement = &pDisplay->m_movement;
        pMovement->ReconcilePosition(&wRegionId, &vSource, 1);
        if ( !dest.moveDestMode )
            pMovement->BeginMoveWithHeading(wRegionId, &vSource, CIGIDObject::NormalizeAnglePlusHalfPi(dest.destAngle));
    }
    if ( dest.moveDestMode == MOVE_TO_POSITION )
    {
        WORD wDestRegion = dest.destRegion;
        D3DXVECTOR3 vDest((float)dest.destX, (float)dest.destY, (float)dest.destZ);
        SMovementCtl* pMovement = &pDisplay->m_movement;
        // A standing object far enough (more than 5 units) from the target starts moving; a moving one
        // always turns to it.
        if ( pMovement->bAdvancing )
            pMovement->BeginMoveToPosition(wDestRegion, &vDest);
        else if ( ComputeRegionDistanceSquared(&pMovement->serverPos.place.wRegionID, &pMovement->serverPos.place.x,
                                               &wDestRegion, &vDest.x, NULL) > MOVE_START_DISTANCE_SQ )
            pMovement->BeginMoveToPosition(wDestRegion, &vDest);
        pDisplay->TryEnterState(STATE_MOVING, 0);
    }
    else if ( dest.moveDestMode == MOVE_BY_HEADING )
    {
        pDisplay->TryEnterState(STATE_MOVING, 0);
        if ( dwGID == g_pLocalMovementOwner->m_dwGID )
        {
            // The own controlled character: the interface's turn timer follows the mouse-move controller.
            if ( g_pCGInterface->m_navDeadreckon.ComputeApproachDirection() )
                g_pCGInterface->AddTimer(TIMER_INTERFACE_TURN, TIMER_INTERFACE_TURN_MS);     // inline 0x777B90
            else
                g_pCGInterface->KillTimer(TIMER_INTERFACE_TURN);                            // inline 0x777BA0
            g_pCGInterface->m_pSelectionDecal->m_bShown = 0;
            g_pCGInterface->m_pSelectionDecal->m_dwTrackedGID = 0;
        }
    }
}

// 0x8A51E0 [0xB04F]
void CNetProcessIn::OnResultError14(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 14);
}

// 0x8A5230 [0xB402]
void CNetProcessIn::OnUserNameFlags(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byFlags = 0;
    *pMsg >> dwGID;
    *pMsg >> byFlags;
    CICUser* pUser = static_cast<CICUser*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 957));
    pUser->ApplyHostileAndNameFlags(byFlags);
}

// 0x8A5280 [0x30D0]
void CNetProcessIn::OnObjectSpeed(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    float fWalkSpeed = 0.0f;
    float fRunSpeed = 0.0f;
    *pMsg >> dwGID;
    *pMsg >> fWalkSpeed;
    *pMsg >> fRunSpeed;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 969));
    SMovementCtl& movement = pCharactor->GetDisplayCharacter()->m_movement;
    movement.SetSpeed(0, fWalkSpeed, 0.0f, 0.0f);
    movement.SetSpeed(1, fRunSpeed, 0.0f, 0.0f);
}

// 0x8A52F0 [0x3200]
void CNetProcessIn::OnObjectHwanSpeed(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    float fHwanSpeed = 0.0f;
    *pMsg >> dwGID;
    *pMsg >> fHwanSpeed;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 983));
    const float fRatio = 100.0f / fHwanSpeed;
    pCharactor->GetDisplayCharacter()->m_fHwanSpeedRatio = fRatio;
}

// 0x8A4990 [0x30D1]
void CNetProcessIn::OnSkillActionUpdate(CMsgStreamBuffer* pMsg)
{
    HandleSkillActionPacket2(pMsg);
}

// 0x8A4A30 [0x330F]
void CNetProcessIn::OnMonsterCapture(CMsgStreamBuffer* pMsg)
{
    DWORD dwSkillObjectGID = 0;
    DWORD dwCasterGID = 0;
    *pMsg >> dwSkillObjectGID;
    *pMsg >> dwCasterGID;
    CICharactor* pCaster = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwCasterGID));
    if ( pCaster )
        pCaster->m_movement.ClearPendingAction();
    CISkillObj* pSkillObject = static_cast<CISkillObj*>(CIGIDObject::GetGidObject(dwSkillObjectGID));
    if ( pSkillObject )
    {
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        pDeco->StartSkillActionById(0, pCaster, pSkillObject->m_dwSkillId, 0, 1, 0);
        // BUG(CL-1928): the effect of the trap skill is deleted right after it starts (never attached).
        DeleteDeco(pDeco);
    }
    else if ( pCaster )
    {
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        pDeco->StartSkillActionById(0, pCaster, ResolveNameToId(L"SYSTEM_MONSTER_CAPTURE", NULL), 0, 1, 0);
        pCaster->AddAttachedEntity(pDeco);
    }
}

// 0x8A4B00 [0xB0BC]
void CNetProcessIn::OnSkillEvent(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    switch ( byKind )
    {
    case SKILL_EVENT_HEALTH:
    {
        DWORD dwUnused = 0;
        BYTE  byFlags = 0;
        DWORD dwGID = 0;
        BYTE  byCount = 0;
        *pMsg >> dwUnused;
        *pMsg >> byFlags;
        *pMsg >> dwGID;
        *pMsg >> byCount;
        CICharactor* pCharactor = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_SKILL_HEALTH));
        for ( int nLeft = byCount; nLeft > 0; --nLeft )
        {
            DWORD dwDelta = 0;
            pMsg->ReadBytes(&dwDelta, 3);         // a 24-bit value
            if ( pCharactor )
                AttachHandleToActorActions(pCharactor, pCharactor->m_dwUnknown450, dwDelta);
        }
        if ( (byFlags & SKILL_EVENT_FLAG_KNOCKED) && pCharactor )
        {
            pCharactor->TryEnterState(STATE_KNOCKED, 0);
            pCharactor->m_movement.ClearMovementState();
        }
        break;
    }
    case SKILL_EVENT_EFFECT:
    {
        DWORD dwTargetGID = 0;
        DWORD dwSkillId = 0;
        *pMsg >> dwTargetGID;
        *pMsg >> dwSkillId;
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        SSkillEffectDef* pEffect = g_GlobalEffectManager.FindSkillEffectDef(dwSkillId);
        if ( pEffect && pEffect->apPhaseTables[EFFECT_PHASE_TARGET] && pEffect->byKeyEntryCount )
        {
            CICharactor* pTarget = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwTargetGID));
            pDeco->m_pCaster = pTarget;
            pDeco->ReadSkillResults(pMsg, dwSkillId, 1);
            pDeco->PlaySkillPhase(dwSkillId, SKILL_PHASE_TARGET);
            pTarget->AddAttachedEntity(pDeco);
        }
        else
        {
            pDeco->m_pCaster = g_pLocalPlayer;
            pDeco->ReadSkillResults(pMsg, dwSkillId, 1);
            pDeco->PlaySkillPhase(dwSkillId, SKILL_PHASE_END);
            delete pDeco;
        }
        break;
    }
    case SKILL_EVENT_SKILL_OBJECT:
    {
        DWORD dwGID = 0;
        *pMsg >> dwGID;
        CISkillObj* pSkillObject = static_cast<CISkillObj*>(CIGIDObject::GetGidObject(dwGID));
        if ( !pSkillObject )
        {
            pMsg->m_nRead = pMsg->m_nWritten;      // skip the rest of the message
            break;
        }
        DWORD dwSkillId = pSkillObject->m_dwSkillId;
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        pDeco->ReadSkillResults(pMsg, dwSkillId, 1);
        pDeco->SetOptionalPosition(&pSkillObject->m_vWorldPos);
        pDeco->PlaySkillPhase(dwSkillId, SKILL_PHASE_END);
        DeleteDeco(pDeco);
        break;
    }
    case SKILL_EVENT_BLOOD_EXPLOSION:
    {
        BYTE  byFlags = 0;
        DWORD dwGID = 0;
        WORD  wDelta = 0;
        *pMsg >> byFlags;
        *pMsg >> dwGID;
        *pMsg >> wDelta;
        CICharactor* pCharactor = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_BLOOD_EXPLOSION));
        AttachHandleToActorActions(pCharactor, pCharactor->m_dwUnknown450, wDelta);
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        DWORD dwEffectId = ResolveNameToId(L"SKILL_EU_WARLOCK_BLOODA_EXPLOSION_A", NULL);
        pDeco->m_pCaster = pCharactor;
        pDeco->PlaySkillPhase(dwEffectId, SKILL_PHASE_END);
        pCharactor->AddAttachedEntity(pDeco);
        if ( byFlags & SKILL_EVENT_FLAG_KNOCKED )
        {
            pCharactor->TryEnterState(STATE_KNOCKED, 0);
            pCharactor->m_movement.ClearMovementState();
        }
        break;
    }
    default:
        break;
    }
}

// 0x8A4DE0 [0xB072]
void CNetProcessIn::OnBuffsEnded(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    while ( byCount )
    {
        --byCount;
        DWORD dwToken = 0;
        *pMsg >> dwToken;
        DWORD dwSkillId = 0;
        if ( !(FinishSkillActionById(dwToken, &dwSkillId) & BUFF_RESULT_SHOWN) )
            continue;
        static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true))->RemoveSkillState(dwSkillId, dwToken);
        g_pCGInterface->m_pSkillRunTime->RefreshSkillCount(dwSkillId);   // getter 0x778BD0
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
        if ( pSkill->m_params.pHntp )
            g_pCGInterface->m_pSkillRunTime->RemoveSkillById(dwToken);
        if ( pSkill->m_params.pRpkt )
        {
            if ( CIFWnd* pBoard = g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true) )
                static_cast<CIFDelayGaugeBoard*>(pBoard)->RemoveDelay(DELAY_KIND_BUFF);
        }
    }
}

// 0x8A50E0 [0x3028]
void CNetProcessIn::OnSkillObjectPosition(CMsgStreamBuffer* pMsg)
{
    WORD wRegionId = 0;
    SSpawnPositionBlock position;
    DWORD dwGID = 0;
    *pMsg >> wRegionId;
    pMsg->ReadBytes(&position, SSpawnPositionBlock::PACKET_SIZE);
    *pMsg >> dwGID;
    D3DXVECTOR3 vPos = position.vPos;
    float fAngle = HeadingFromMessage(position.wHeading);
    if ( CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID)) )
    {
        if ( pCharactor->m_bMovementFrozen )
            return;
        pCharactor->GetDisplayCharacter()->m_movement.ReconcilePosition(&wRegionId, &vPos, 0);
    }
    g_pCGInterface->m_pSkillRunTime->SetSkillPosition(dwGID, wRegionId, vPos, fAngle);
}

// 0x8A5360 [0x3206]
void CNetProcessIn::OnBuffStateUpdate(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == BUFF_UPDATE_PREMIUM || byKind == BUFF_UPDATE_PREMIUM_2 )
    {
        BYTE bySubKind = 0;
        *pMsg >> bySubKind;
        if ( bySubKind == BUFF_PREMIUM_STATE )
        {
            DWORD dwId = 0;
            DWORD dwValue1 = 0;
            DWORD dwValue2 = 0;
            *pMsg >> dwId;
            *pMsg >> dwValue1;
            *pMsg >> dwValue2;
            if ( dwValue1 || dwValue2 )
            {
                BYTE byValue = 0;
                *pMsg >> byValue;
                g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_PREMIUM, dwId, 1, dwValue1, dwValue2,
                                              byValue, byKind);
            }
            else
            {
                g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_PREMIUM, dwId, 0, 0, 0, 1, 0);
            }
        }
        else if ( bySubKind == BUFF_PREMIUM_ERROR )
        {
            WORD wError = 0;
            *pMsg >> wError;
            g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
            DWORD dwFlag = 0;
            *pMsg >> dwFlag;
            static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true))
                ->SetPremiumStateFlag(byKind, dwFlag, 0);
        }
        return;
    }
    if ( byKind == BUFF_UPDATE_COS_SKILL )
    {
        DWORD dwCosGID = 0;
        DWORD dwToken = 0;
        DWORD dwRemainMs = 0;
        *pMsg >> dwCosGID;
        *pMsg >> dwToken;
        *pMsg >> dwRemainMs;
        CIGIDObject* pCosObject = CIGIDObject::GetGidObject(dwCosGID);
        if ( !pCosObject )
            return;
        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosGID);
        if ( !pCos )
            return;
        pCos->SetCooldown(GetSkillActionSkillId(dwToken), dwRemainMs);
        if ( pCos->byType == COS_TYPE_ATTACK_PET )                     // inline 0x99DD70
            pCosObject->AddTimer(TIMER_COS_SKILL, kOneSecondMs);
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        if ( CSOItem* pItem = pInventory->FindItemByCosUniqueId(dwCosGID) )
        {
            pItem->SetTimedEffect(0, dwToken, dwRemainMs, 0, 0);
            if ( CIFSlotWithHelp* pSlot = pInventory->GetSlotWnd(pItem->GetSlot()) )
                pSlot->AddTimer(TIMER_SLOT_REFRESH, kOneSecondMs);
        }
        CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
        if ( !pCosWnd )
            return;
        DWORD dwShownCosId = 0;
        if ( *pCosWnd->GetCosId(&dwShownCosId) == dwCosGID && pCosWnd->GetInfoWnd() )
            pCosWnd->GetInfoWnd()->BuildStatusSlots();
        return;
    }
    // The remaining time of a buff.
    DWORD dwToken = 0;
    DWORD dwRemainMs = 0;
    *pMsg >> dwToken;
    *pMsg >> dwRemainMs;
    if ( DWORD dwSkillId = GetSkillActionSkillId(dwToken) )
        static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true))->UpdateSkillStateTime(dwSkillId, dwToken, dwRemainMs);
    else
        BSDebugOutput("OnRefreshBuffRemaintime:%d", dwToken);
}

// 0x8A59E0 [0xB0BD]
void CNetProcessIn::OnSkillCast(CMsgStreamBuffer* pMsg)
{
    DWORD dwCasterGID = 0;
    DWORD dwSkillId = 0;
    DWORD dwToken = 0;
    DWORD dwStateFlag = 0;
    // BUG(CL-1929): the original leaves the target id uninitialised when the skill has no target ('hitm')
    // and still stores it into the decoration (+0x18C); 0 here.
    DWORD dwTargetGID = 0;
    *pMsg >> dwCasterGID;
    *pMsg >> dwSkillId;
    *pMsg >> dwToken;
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    BYTE byCastKind = CAST_KIND_DEFAULT;
    if ( pSkill->m_params.pEfta )
        *pMsg >> byCastKind;
    BOOL bCastKindOne = (byCastKind == 1);
    if ( pSkill->m_params.pGetvRPBU || pSkill->m_params.pGetvSTDU || pSkill->m_params.pGetvDTDR )
        *pMsg >> dwStateFlag;

    bool bAddState = true;
    if ( pSkill->m_params.pHitm )
    {
        *pMsg >> dwTargetGID;
        if ( dwCasterGID != g_dwLocalPlayerGID )
        {
            bAddState = false;
        }
        else
        {
            // The own skill on a target: select it, turn to it and announce the skill.
            if ( GetTargetWndValue() != dwTargetGID )
                g_pCGInterface->OnTargetChanged(0);
            g_pCGInterface->TurnCameraToTarget(dwTargetGID);
            CICharactor* pTarget = static_cast<CICharactor*>(
                CIGIDObject::GetGidObjectChecked(dwTargetGID, kSourceFile, ASSERT_LINE_CAST_TARGET));
            if ( !pTarget && !BSAssertDialog(ASSERT_LINE_CAST_TARGET + 1, kSourceFile, "pSendChar") )
                __debugbreak();
            CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
            pDeco->StartSkillActionById(0, pTarget, EFFECT_SKILL_EXECUTE, 0, 0, 0);
            LWString strNotice;
            const wchar_t* pszSkillName = g_TextStringManager.GetText(pSkill->GetRecord()->strUISkillName)->c_str();
            wchar_t szText[256];
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_SKILL_EXECUTE")->c_str(),
                       pTarget->m_strName.c_str(), pszSkillName);
            strNotice.assign(szText, wcslen(szText));
            g_pCGInterface->ShowNotificationIfNonEmpty(&strNotice);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
            if ( pTarget->m_dwRefObjId == REFOBJ_ID_NONE )
                DeleteDeco(pDeco);
            else
                pTarget->AddAttachedEntity(pDeco);
        }
    }
    if ( bAddState && dwCasterGID == g_dwLocalPlayerGID && dwToken )
    {
        static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true))->AddSkillState(dwSkillId, dwToken, 0, dwStateFlag, 0, LString(""), 0);
    }

    // The cast of the caster.
    CICharactor* pCaster = static_cast<CICharactor*>(
        CIGIDObject::GetGidObjectChecked(dwCasterGID, kSourceFile, ASSERT_LINE_CAST_CASTER));
    if ( !pCaster && !BSAssertDialog(ASSERT_LINE_CAST_CASTER + 1, kSourceFile, "pChar") )
        __debugbreak();
    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    pDeco->StartSkillActionById(dwToken, pCaster, dwSkillId, 0, dwToken == 0, bCastKindOne);
    pDeco->m_dwCastTargetGID = dwTargetGID;
    if ( pCaster->m_dwRefObjId == REFOBJ_ID_NONE )
        delete pDeco;
    else
        pCaster->AddAttachedEntity(pDeco);
}

// 0x8A5DA0 [0xB0BE]
void CNetProcessIn::OnOwnBuffStarted(CMsgStreamBuffer* pMsg)
{
    DWORD dwSkillId = 0;
    DWORD dwToken = 0;
    DWORD dwParam = 0;
    DWORD dwStateFlag = 0;
    LString strExtra;
    *pMsg >> dwSkillId;
    *pMsg >> dwToken;
    *pMsg >> dwParam;
    *pMsg >> strExtra;
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( pSkill->m_params.pGetvRPBU || pSkill->m_params.pGetvSTDU )
        *pMsg >> dwStateFlag;

    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    pDeco->InitializeSkill(dwToken, g_pLocalPlayer, dwSkillId, 0, dwToken == 0, 0, &strExtra);
    pDeco->m_dwParamC8 = dwParam;
    g_pLocalPlayer->AddAttachedEntity(pDeco);

    // A linked skill whose fourth 'lnks' value is 0 shows its state with the link mark.
    const DWORD* pLinks = pSkill->m_params.pLnks;
    BYTE byLinked = (pLinks && !pLinks[3]) ? 1 : 0;
    static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true))->AddSkillState(dwSkillId, dwToken, 1, dwStateFlag, 0, strExtra, byLinked);
    CSkillRunTimeManager* pRunTime = g_pCGInterface->m_pSkillRunTime;           // getter 0x778BD0
    if ( pRunTime->HasSkill(dwSkillId) )
        pRunTime->RefreshSkillCount(dwSkillId);
    else
        pRunTime->RegisterSkillUsage(dwSkillId);
    if ( pSkill->m_params.pHntp )
        pRunTime->RegisterSkillEntry(dwParam, dwToken, &strExtra);
}

// 0x8A5FD0 [0xB070]
void CNetProcessIn::OnSkillActionResult(CMsgStreamBuffer* pMsg)
{
    g_bSkillActionReceived = 0;
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 1 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(4, wError, kSystemMessageColor, 0, 1);
        pMsg->m_nRead = pMsg->m_nWritten;          // skip the rest of the message
        return;
    }

    WORD  wActionResult = 0;
    DWORD dwSkillId = 0;
    DWORD dwCasterGID = 0;
    DWORD dwToken = 0;
    *pMsg >> wActionResult;
    *pMsg >> dwSkillId;
    *pMsg >> dwCasterGID;
    *pMsg >> dwToken;
    CICharactor* pCaster = static_cast<CICharactor*>(
        CIGIDObject::GetGidObjectChecked(dwCasterGID, kSourceFile, ASSERT_LINE_RESULT_CASTER));
    if ( !pCaster && !BSAssertDialog(ASSERT_LINE_RESULT_CASTER + 1, kSourceFile, "pChar") )
        __debugbreak();

    if ( wActionResult == ACTION_RESULT_BEGIN || wActionResult == ACTION_RESULT_CHAIN )
    {
        CIDecoSkill* pDeco = NULL;
        if ( DWORD dwChainRootId = GetChainRootSkillId(dwSkillId) )
        {
            // A later skill of a chain continues the running decoration of its first skill.
            pDeco = static_cast<CIDecoSkill*>(pCaster->FindEffectById(dwChainRootId));
            if ( !pDeco )
            {
                CIDecoSkill* pTemp = CIDecoSkill::CreateObject();
                pTemp->m_pCaster = pCaster;
                pTemp->ApplyActionPacketState(pMsg, dwSkillId, 1);
                delete pTemp;
                return;
            }
            pDeco->ApplyActionPacketState(pMsg, dwSkillId, 0);
        }
        else
        {
            pDeco = CIDecoSkill::CreateObject();
            if ( !pDeco->BeginSkillAction(dwToken, pCaster, dwSkillId, pMsg, NULL) )
                pDeco = NULL;
        }

        if ( g_pLocalPlayer )
        {
            if ( SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCasterGID) )
                pCos->dwField163D0 = 0xFFFFFFFF;
        }
        if ( dwCasterGID == g_dwLocalPlayerGID )
        {
            g_pCGInterface->ApplySkillReuseDelay(dwSkillId);
            if ( pDeco )
            {
                // An attack on a user: remember the name and restart the 20 s timer 6 of the interface.
                CIGIDObject* pUser = pDeco->FindUserTarget();
                if ( pUser && g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId)->HasActiveEffects() )
                {
                    g_charDependentData.SetLocalName(pUser->m_strName.c_str());
                    g_pCGInterface->KillTimer(TIMER_LAST_ATTACKED_USER);
                    g_pCGInterface->AddTimer(TIMER_LAST_ATTACKED_USER, LAST_ATTACKED_USER_MS);
                }
                // The skill orders the attack pets to the target.
                CIGIDObject* pTarget = pDeco->GetTarget();
                if ( pTarget && g_GlobalEffectManager.FindSkillEffectDef(dwSkillId)->bColumnF9 )
                    CommandPetsToAttack(pTarget->m_dwGID);
            }
        }
    }
    else if ( !BSAssertDialog(ASSERT_LINE_RESULT_KIND, kSourceFile, "wResult(%d,%d)", wActionResult, dwSkillId) )
    {
        __debugbreak();
    }
    if ( pMsg->m_nWritten != pMsg->m_nRead && !BSAssertDialog(ASSERT_LINE_RESULT_LEFT, kSourceFile, "0") )
        __debugbreak();
}
