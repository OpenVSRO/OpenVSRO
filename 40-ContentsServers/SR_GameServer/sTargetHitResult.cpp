#include "SR_GameServer/Skill/SkillData.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg/Msg.h"
#include "ServerFramework/ServerDataExtern.h"

#include "SR_GameServer/Char/GCharAbnormalStatusMgr.h"
#include "ZoeZoeRnd.h"
#include "SR_GameServer/Object/GObjChar.h"                // Skill::sTargetHitResult::ApplyStatus
#include "SR_GameServer/Skill/GSkillObject.h"
#include "SR_GameServer/Skill/SkillGlobal.h"

// SkillData.cpp: the New / Delete helpers of the skill data pools, the slot index of an abnormal
// status and the first fill of a target block (skill\SkillData.cpp of the original tree).

// 0xC63EC8: the mask bit of every abnormal status index. Indexes 2 and 3 have their bits swapped.
const DWORD g_adwAbnormalStatusMask[32] =
{
    0x00000001, 0x00000002, 0x00000008, 0x00000004,
    0x00000010, 0x00000020, 0x00000040, 0x00000080,
    0x00000100, 0x00000200, 0x00000400, 0x00000800,
    0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000,
    0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000,
};

namespace
{

// The Delete helpers: the block goes back only while its in-use byte is set; the pointer is
// cleared either way.
template <class T>
inline void SkillData_Delete(CChunkAllocatorST<T>& pool, T** ppData)
{
    T* pData = *ppData;
    if (!pData)
        return;
    if (Skill::Data_InUse(pData))
    {
        Skill::Data_InUse(pData) = 0;
        pool.Free(*ppData);
    }
    *ppData = NULL;
}

// The 12 bytes of a target position (CMsg::Read / PopBack of a 12-byte block).
struct SKILL_POS12
{
    float x;
    float y;
    float z;
};

}  // namespace

// sub_5A9C40
Skill::sDamageReturnData* SkillDamageReturnData_New()
{
    Skill::sDamageReturnData* pData = g_SkillDamageReturnDataPool.Alloc();
    pData->dwTargetID = 0;
    pData->dwDamage = 0;
    pData->listDamage.clear();
    pData->listJID.clear();
    pData->byInUse = 1;
    return pData;
}

// sub_5A9CC0
Skill::sParasiteData* SkillParasiteData_New()
{
    Skill::sParasiteData* pData = g_SkillParasiteDataPool.Alloc();
    pData->dw0C = 0;
    pData->dw08 = 0;
    pData->dw10 = 0;
    pData->setTarget.clear();
    pData->byInUse = 1;
    return pData;
}

// sub_5A9D60
Skill::sLinkSkillData* SkillLinkData_New()
{
    Skill::sLinkSkillData* pData = g_SkillLinkSkillDataPool.Alloc();
    pData->dw08 = 0;
    pData->dw0C = 0;
    pData->dw10 = 0;
    pData->dw14 = 0;
    pData->dw18 = 0;
    pData->dw38 = 0;
    pData->dw3C = 0;
    pData->dw40 = 0;
    pData->dw44 = 0;
    pData->dw48 = 0;
    pData->dw4C = 0;
    pData->strName.clear();
    pData->byInUse = 1;
    return pData;
}

// sub_5A9DF0
BYTE* SkillHealData_New()
{
    Skill::sHealData* pData = g_SkillHealDataPool.Alloc();
    pData->dw08 = 0;
    pData->nHP = 0;
    pData->nMP = 0;
    pData->byInUse = 1;
    return (BYTE*)pData;
}

// sub_5A9E60
CSkillAction* SkillAction_New()
{
    Skill::sSkillActor* pActor = g_SkillActorPool.Alloc();
    pActor->dw10 = 1;
    pActor->byInUse = 1;
    return (CSkillAction*)pActor;
}

// sub_5A9E80 (pointer in esi). eax is the Free result, the action or 0; the callers ignore it.
void SkillAction_Delete(CSkillAction** ppAction)
{
    Skill::sSkillActor* pActor = (Skill::sSkillActor*)*ppAction;
    if (!pActor)
        return;
    if (pActor->byInUse)
    {
        pActor->byInUse = 0;
        ((Skill::sSkillActor*)*ppAction)->ReleaseData();
        g_SkillActorPool.Free((Skill::sSkillActor*)*ppAction);
    }
    *ppAction = NULL;
}

// sub_5A9F20
Skill::sTargetHitResult* SkillTargetHitResult_New()
{
    Skill::sTargetHitResult* pData = g_SkillTargetHitResultPool.Alloc();
    pData->by05 = 0;
    pData->dw38 = 0;
    pData->dw3C = 0;
    pData->dw24 = 0;
    pData->dw40 = 0;
    pData->pDamageReturn = NULL;
    pData->pLinkShare = NULL;
    pData->pPartySplit = NULL;
    pData->dw1C = 0;
    pData->byInUse = 1;
    return pData;
}

// sub_5AA0C0
void SkillTargetBlock_Delete(BYTE** ppBlock)
{
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)*ppBlock;
    if (!pBlock)
        return;
    if (pBlock->byInUse)
    {
        pBlock->byInUse = 0;
        ((Skill::sSkillPreEngageData*)*ppBlock)->Clear();
        g_SkillPreEngageDataPool.Free((Skill::sSkillPreEngageData*)*ppBlock);
    }
    *ppBlock = NULL;
}

// sub_5AA480: the vectors are emptied with erase(begin, end) (sub_48E200 / sub_5ADB00).
void Skill::sSkillPreEngageData::Read(CMsg* pMsg, BOOL bFromRequest)
{
    if (!bFromRequest)
        pMsg->Read(dwSkillID);
    pMsg->Read(byFlag);
    dw14 = 0;
    dwTargetID = 0;
    if (byFlag & 1)
    {
        vecTargets.erase(vecTargets.begin(), vecTargets.end());
        SKILLOBJ_TARGET target;
        target.dwGameID = 0;
        pMsg->Read(target.dwGameID);
        target.by04 = 0;
        target.by05 = 100;
        vecTargets.push_back(target);
        if (!dwTargetID)
            dwTargetID = target.dwGameID;
        if (!dw14)
            dw14 = target.dwGameID;
    }
    if (byFlag & 2)
    {
        vecPos.erase(vecPos.begin(), vecPos.end());
        SKILL_TARGET_POS pos;
        pos.wRegionID = 0;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        pMsg->Read(pos.wRegionID);
        pMsg->Read(*(SKILL_POS12*)&pos.x);
        vecPos.push_back(pos);
    }
}

// sub_5AA630: the first elements through checked iterators (Xran on an empty range).
void Skill::sSkillPreEngageData::Write(CMsg* pMsg)
{
    pMsg->WriteBytes(&dwSkillID, 4);
    pMsg->WriteBytes(&byFlag, 1);
    if ((byFlag & 1) && !vecTargets.empty())
        pMsg->WriteBytes(&vecTargets[0], 4);
    if ((byFlag & 2) && !vecPos.empty())
    {
        pMsg->WriteBytes(&vecPos[0].wRegionID, 2);
        pMsg->WriteBytes(&vecPos[0].x, 12);
    }
}

// sub_5A9BF0
void SkillParamStatus_Delete(Skill::sAfterEngageSkillActor** ppData)
{
    SkillData_Delete(g_SkillParamStatusPool, ppData);
}

// sub_5A9C70
void SkillDamageReturnData_Delete(Skill::sDamageReturnData** ppData)
{
    SkillData_Delete(g_SkillDamageReturnDataPool, ppData);
}

// sub_5A9F50: the two lists are released before the block goes back.
void SkillTargetHitResult_Delete(Skill::sTargetHitResult** ppResult)
{
    Skill::sTargetHitResult* pResult = *ppResult;
    if (!pResult)
        return;
    if (pResult->byInUse)
    {
        pResult->byInUse = 0;
        pResult->ClearHits();
        pResult->ClearStatus();
        g_SkillTargetHitResultPool.Free(*ppResult);
    }
    *ppResult = NULL;
}

// sub_5A9BC0
Skill::sAfterEngageSkillActor* SkillParamStatus_New()
{
    Skill::sAfterEngageSkillActor* pData = g_SkillParamStatusPool.Alloc();
    pData->dwTick = 0;
    pData->pSkill = NULL;
    pData->dw10 = 0;
    pData->apParam[0] = NULL;
    pData->apParam[1] = NULL;
    pData->apParam[2] = NULL;
    pData->apParam[4] = NULL;
    pData->apParam[5] = NULL;
    pData->apParam[6] = NULL;
    pData->apParam[7] = NULL;
    pData->byInUse = 1;
    return pData;
}

// sub_5A9420. The binary compares (double)dwGrowCount * 0.2000000029802322 (the float 0.2)
// with the size.
DWORD SkillActionIDPool_Pop()
{
    std::deque<DWORD>& deq = g_SkillActionIDPool.deqFree;
    if (deq.empty() || (double)g_SkillActionIDPool.dwGrowCount * 0.2000000029802322 > (double)deq.size())
        SkillActionIDPool_Grow(g_SkillActionIDPool.dwGrowCount);
    if (deq.empty())
        BSAssertFail();
    DWORD dwID = deq.at(0);
    if (!deq.empty())
        deq.pop_front();
    if (!dwID)
        BSAssertFail();
    return dwID;
}

// sub_5A9510
Skill::sSkillRecoveryStatus::sSkillRecoveryStatus()
{
    mapValue.clear();
}

// sub_5A9FF0
Skill::sSkillRecoveryStatus* SkillRecoveryStatus_New()
{
    Skill::sSkillRecoveryStatus* pEntry = g_SkillRecoveryStatusPool.Alloc();
    pEntry->byInUse = 1;
    return pEntry;
}

// sub_5AA000 (pointer in esi). eax is the Free result or the entry; the callers ignore it.
void SkillRecoveryStatus_Delete(Skill::sSkillRecoveryStatus** ppEntry)
{
    SkillData_Delete(g_SkillRecoveryStatusPool, ppEntry);
}

// sub_5A9AE0. The stores follow the order of the binary.
BYTE* SkillParamBlock_New()
{
    Skill::sSkillActorData* pData = g_SkillActorDataPool.Alloc();
    pData->dw10 = 0;
    pData->dw14 = 0;
    pData->by18 = 0;
    pData->by4C = 0;
    pData->dwActionID = SkillActionIDPool_Pop();
    pData->by20 = 1;
    pData->byInUse = 1;
    pData->dw78 = 0;
    for (int i = 0; i < 8; ++i)
        pData->adw24[i] = 0;
    pData->pHitResult = NULL;
    pData->pMoveResult = NULL;
    pData->pBowShotResult = NULL;
    pData->pProtectionWall = NULL;
    pData->pBuffOnOff = NULL;
    pData->pHawkAttack = NULL;
    pData->pLinkSkill = NULL;
    pData->pParasite = NULL;
    pData->pHeal = NULL;
    pData->pStone = NULL;
    return (BYTE*)pData;
}

// sub_5AA0B0
BYTE* SkillTargetBlock_New()
{
    Skill::sSkillPreEngageData* pBlock = g_SkillPreEngageDataPool.Alloc();
    pBlock->byInUse = 1;
    return (BYTE*)pBlock;
}

// sub_5AA050 / sub_5AA330 / sub_5AA390 / sub_5AA3F0 (one template body with 0x5E3400): a block
// from its pool (CChunkAllocatorST::Alloc), the in-use byte +4 set.
BYTE* SkillStoneData_New()
{
    Skill::sStoneData* pData = g_SkillStoneDataPool.Alloc();
    pData->byInUse = 1;
    return (BYTE*)pData;
}

BYTE* SkillProtectionWallData_New()
{
    Skill::sProtectionWallData* pData = g_SkillProtectionWallDataPool.Alloc();
    pData->byInUse = 1;
    return (BYTE*)pData;
}

BYTE* SkillBuffOnOffData_New()
{
    Skill::sBuffOnOffData* pData = g_SkillBuffOnOffDataPool.Alloc();
    pData->byInUse = 1;
    return (BYTE*)pData;
}

BYTE* SkillHawkAttackData_New()
{
    Skill::sHawkAttackData* pData = g_SkillHawkAttackDataPool.Alloc();
    pData->byInUse = 1;
    return (BYTE*)pData;
}

// sub_5AA140
void SkillSingleHitResult_Delete(Skill::sSingleHitResult** ppResult)
{
    SkillData_Delete(g_SkillSingleHitResultPool, ppResult);
}

// sub_5AA1A0
void SkillAbnormalStatus_Delete(Skill::sAbnormalStatus** ppStatus)
{
    SkillData_Delete(g_SkillAbnormalStatusPool, ppStatus);
}

// sub_5AA270
BYTE* SkillPlace_New()
{
    Skill::sMoveResult* pPlace = g_SkillMoveResultPool.Alloc();
    pPlace->byInUse = 1;
    return (BYTE*)pPlace;
}

// sub_5AA2D0
BYTE* SkillFlight_New()
{
    Skill::sBowShotResult* pFlight = g_SkillBowShotResultPool.Alloc();
    pFlight->byInUse = 1;
    return (BYTE*)pFlight;
}

// sub_5AA450: the binary leaves the status in eax (the callers ignore it).
void AbnormalStatus_SetIndex(Skill::sAbnormalStatus* pStatus, BYTE byIndex)
{
    pStatus->byIndex = byIndex;
    DWORD dwMask = g_adwAbnormalStatusMask[byIndex];
    pStatus->dwMask = dwMask;
    pStatus->byKind = 0;
    if (dwMask & 0x3F)
        pStatus->byKind = 1;
    else if (dwMask & 0x17FEFC0)
        pStatus->byKind = 2;
}

// sub_5AA600: the binary leaves the target ID or the eax of the push_back in eax (the callers
// ignore it).
void SkillTargetBlock_Init(BYTE* pBlock, DWORD dwSkillID, DWORD dwTargetID, BYTE bTarget)
{
    Skill::sSkillPreEngageData* pData = (Skill::sSkillPreEngageData*)pBlock;
    if (bTarget == 1 && dwTargetID)
    {
        SKILLOBJ_TARGET target;
        target.dwGameID = dwTargetID;
        target.by04 = 0;
        target.by05 = 100;
        pData->vecTargets.push_back(target);
    }
    pData->dwSkillID = dwSkillID;
    pData->byFlag = bTarget;
}

// ---------------------------------------------------------------------------------------------
// Chunk 60 / LINKGAP: the skill block pools of this file in the order of their dynamic
// initializers (0x5AA860 .. 0x5AD560, 0x280 apart; the atexit destructor follows each one).
// Each constructs its pool without an init function, 500 per block, and names it (the name is
// the immediate of the pool's SetName instance, read from the exe).
CChunkAllocatorST<Skill::sSkillActorData> g_SkillActorDataPool(NULL, 0, 500, "sSkillActorData");
CChunkAllocatorST<Skill::sAfterEngageSkillActor> g_SkillParamStatusPool(NULL, 0, 500,     // 0x5AAAE0
                                                                       "sAfterEngageSkillActor");
CChunkAllocatorST<Skill::sDamageReturnData> g_SkillDamageReturnDataPool(NULL, 0, 500,     // 0x5AAD60
                                                                        "sDamageReturnData");
CChunkAllocatorST<Skill::sParasiteData> g_SkillParasiteDataPool(NULL, 0, 500, "sParasiteData");
CChunkAllocatorST<Skill::sLinkSkillData> g_SkillLinkSkillDataPool(NULL, 0, 500,           // 0x5AB260
                                                                  "sLinkSkillData");
CChunkAllocatorST<Skill::sHealData> g_SkillHealDataPool(NULL, 0, 500, "sHealData");     // 0x5AB4E0
CChunkAllocatorST<Skill::sSkillActor> g_SkillActorPool(NULL, 0, 500, "sSkillActor");    // 0x5AB760
CChunkAllocatorST<Skill::sTargetHitResult> g_SkillTargetHitResultPool(NULL, 0, 500,       // 0x5AB9E0
                                                                      "sTargetHitResult");
CChunkAllocatorST<Skill::sSkillRecoveryStatus> g_SkillRecoveryStatusPool(NULL, 0, 500,      // 0x5ABC60
                                                                       "sSkillRecoveryStatus");
CChunkAllocatorST<Skill::sStoneData> g_SkillStoneDataPool(NULL, 0, 500, "sStoneData");
CChunkAllocatorST<Skill::sSkillPreEngageData> g_SkillPreEngageDataPool(NULL, 0, 500,      // 0x5AC160
                                                                       "sSkillPreEngageData");
CChunkAllocatorST<Skill::sSingleHitResult> g_SkillSingleHitResultPool(NULL, 0, 500,       // 0x5AC3E0
                                                                      "sSingleHitResult");
CChunkAllocatorST<Skill::sAbnormalStatus> g_SkillAbnormalStatusPool(NULL, 0, 500,         // 0x5AC660
                                                                    "sAbnormalStatus");
CChunkAllocatorST<Skill::sHitResult> g_SkillHitResultPool(NULL, 0, 500, "sHitResult");  // 0x5AC8E0
CChunkAllocatorST<Skill::sMoveResult> g_SkillMoveResultPool(NULL, 0, 500, "sMoveResult"); // 0x5ACB60
CChunkAllocatorST<Skill::sBowShotResult> g_SkillBowShotResultPool(NULL, 0, 500,           // 0x5ACDE0
                                                                  "sBowShotResult");
CChunkAllocatorST<Skill::sProtectionWallData> g_SkillProtectionWallDataPool(NULL, 0, 500,
                                                                            "sProtectionWallData");
CChunkAllocatorST<Skill::sBuffOnOffData> g_SkillBuffOnOffDataPool(NULL, 0, 500, "sBuffOnOffData");
CChunkAllocatorST<Skill::sHawkAttackData> g_SkillHawkAttackDataPool(NULL, 0, 500,
                                                                    "sHawkAttackData");

// Chunk 59: the parameter block (Skill::sSkillActorData) and the Delete helpers of its blocks.

// sub_5A9D10 (pointer in esi)
void SkillParasiteData_Delete(Skill::sParasiteData** ppData)
{
    SkillData_Delete(g_SkillParasiteDataPool, ppData);
}

// sub_5A9DA0 (pointer in esi)
void SkillLinkSkillData_Delete(Skill::sLinkSkillData** ppData)
{
    SkillData_Delete(g_SkillLinkSkillDataPool, ppData);
}

// sub_5A9E10 (pointer in esi)
void SkillHealData_Delete(Skill::sHealData** ppData)
{
    SkillData_Delete(g_SkillHealDataPool, ppData);
}

// Skill::sStoneData::vf00 (0x5AA080, chunk 79). eax (the Free result or the assert's) is not
// read by the callers.
void Skill::sStoneData::Release()
{
    if (byInUse)
    {
        byInUse = 0;
        g_SkillStoneDataPool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", "sStoneData");
        BSAssertFail();
    }
}

// Skill::sTargetHitResult::vf00 (0x5A9F90)
void Skill::sTargetHitResult::Release()
{
    if (!byInUse)
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "sTargetHitResult");
        BSAssertFail();
        return;
    }
    byInUse = 0;
    ClearHits();
    ClearStatus();
    g_SkillTargetHitResultPool.Free(this);
}

// sub_5AA7A0. The binary checks the iterators (_Xran).
void Skill::sTargetHitResult::ClearHits()
{
    for (std::list<sSingleHitResult*>::iterator it = listHit.begin(); it != listHit.end(); ++it)
        SkillSingleHitResult_Delete(&*it);
    listHit.clear();
}

// sub_5AA800
void Skill::sTargetHitResult::ClearStatus()
{
    for (std::list<sAbnormalStatus*>::iterator it = listStatus.begin(); it != listStatus.end();
         ++it)
    {
        SkillAbnormalStatus_Delete(&*it);
    }
    listStatus.clear();
}

// sub_5A97D0: the vftable, the two lists, then the in-use byte.
Skill::sTargetHitResult::sTargetHitResult()
{
    byInUse = 0;
}

// sub_5A99C0: the vftable, the list +8, then the in-use byte.
Skill::sHitResult::sHitResult()
{
    byInUse = 0;
}

// Chunks 85 / 86: the slot 0 of the other blocks (SkillData_Release, SkillData.h).

// Skill::sAfterEngageSkillActor::vf00 (0x5A9C10)
void Skill::sAfterEngageSkillActor::Release()
{
    SkillData_Release(g_SkillParamStatusPool, this, "sAfterEngageSkillActor");
}

// Skill::sHealData::vf00 (0x5A9E30)
void Skill::sHealData::Release()
{
    SkillData_Release(g_SkillHealDataPool, this, "sHealData");
}

// Skill::sBowShotResult::vf00 (0x5AA300)
void Skill::sBowShotResult::Release()
{
    SkillData_Release(g_SkillBowShotResultPool, this, "sBowShotResult");
}

// Skill::sProtectionWallData::vf00 (0x5AA360)
void Skill::sProtectionWallData::Release()
{
    SkillData_Release(g_SkillProtectionWallDataPool, this, "sProtectionWallData");
}

// Skill::sBuffOnOffData::vf00 (0x5AA3C0)
void Skill::sBuffOnOffData::Release()
{
    SkillData_Release(g_SkillBuffOnOffDataPool, this, "sBuffOnOffData");
}

// Skill::sHawkAttackData::vf00 (0x5AA420)
void Skill::sHawkAttackData::Release()
{
    SkillData_Release(g_SkillHawkAttackDataPool, this, "sHawkAttackData");
}

// sub_5AA060 (pointer in esi)
void SkillStoneData_Delete(Skill::sStoneData** ppData)
{
    SkillData_Delete(g_SkillStoneDataPool, ppData);
}

// sub_5AA200 (pointer in edi): the targets go back before the result (the list +8 in esi).
void SkillHitResult_Delete(Skill::sHitResult** ppResult)
{
    Skill::sHitResult* pResult = *ppResult;
    if (!pResult)
        return;
    if (pResult->byInUse)
    {
        pResult->byInUse = 0;
        (*ppResult)->ClearTargets();
        g_SkillHitResultPool.Free(*ppResult);
    }
    *ppResult = NULL;
}

// sub_5AA280 (pointer in esi)
void SkillPlace_Delete(Skill::sMoveResult** ppPlace)
{
    SkillData_Delete(g_SkillMoveResultPool, ppPlace);
}

// sub_5AA2E0 (pointer in esi)
void SkillFlight_Delete(Skill::sBowShotResult** ppFlight)
{
    SkillData_Delete(g_SkillBowShotResultPool, ppFlight);
}

// sub_5AA340 (pointer in esi)
void SkillProtectionWallData_Delete(Skill::sProtectionWallData** ppData)
{
    SkillData_Delete(g_SkillProtectionWallDataPool, ppData);
}

// sub_5AA3A0 (pointer in esi)
void SkillBuffOnOffData_Delete(Skill::sBuffOnOffData** ppData)
{
    SkillData_Delete(g_SkillBuffOnOffDataPool, ppData);
}

// sub_5AA400 (pointer in esi)
void SkillHawkAttackData_Delete(Skill::sHawkAttackData** ppData)
{
    SkillData_Delete(g_SkillHawkAttackDataPool, ppData);
}

// sub_5A9A20 (block in eax). The link and parasite blocks go back only when +0x20 is 1. A set
// action ID goes back to the free IDs (std::deque<DWORD>::push_back, sub_599490). The binary
// leaves the eax of the last Delete or of the push_back; no caller reads it.
void Skill::sSkillActorData::ReleaseBlocks()
{
    SkillHitResult_Delete(&pHitResult);
    SkillPlace_Delete(&pMoveResult);
    SkillFlight_Delete(&pBowShotResult);
    SkillProtectionWallData_Delete(&pProtectionWall);
    SkillBuffOnOffData_Delete(&pBuffOnOff);
    SkillHawkAttackData_Delete(&pHawkAttack);
    if (by20 == 1)
    {
        SkillLinkSkillData_Delete(&pLinkSkill);
        SkillParasiteData_Delete(&pParasite);
    }
    SkillHealData_Delete(&pHeal);
    SkillStoneData_Delete(&pStone);
    DWORD dwID = dwActionID;
    if (dwID)
        g_SkillActionIDPool.deqFree.push_back(dwID);
}

// sub_5A9B50 (pointer in esi)
void SkillActorData_Delete(Skill::sSkillActorData** ppData)
{
    Skill::sSkillActorData* pData = *ppData;
    if (!pData)
        return;
    if (pData->byInUse)
    {
        pData->byInUse = 0;
        (*ppData)->ReleaseBlocks();
        g_SkillActorDataPool.Free(*ppData);
    }
    *ppData = NULL;
}

// sub_5A9AA0 (actor in edi): the first pair always, the second pair only when set.
void Skill::sSkillActor::ReleaseData()
{
    SkillTargetBlock_Delete(&pTargetBlock);
    SkillActorData_Delete(&pData);
    if (pTargetBlock2)
        SkillTargetBlock_Delete(&pTargetBlock2);
    if (pData2)
        SkillActorData_Delete(&pData2);
    dw10 = 0;
}

// Skill::sSkillActorData::vf00 (0x5A9B80)
void Skill::sSkillActorData::Release()
{
    if (byInUse)
    {
        byInUse = 0;
        ReleaseBlocks();
        g_SkillActorDataPool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "sSkillActorData");
        BSAssertFail();
    }
}

// Chunk 107: the slot 0 of the remaining blocks (SkillData_Release, SkillData.h; the Free calls
// are tail jumps, eax is not read by the callers).

// Skill::sDamageReturnData::vf00 (0x5A9C90)
void Skill::sDamageReturnData::Release()
{
    SkillData_Release(g_SkillDamageReturnDataPool, this, "sDamageReturnData");
}

// Skill::sParasiteData::vf00 (0x5A9D30)
void Skill::sParasiteData::Release()
{
    SkillData_Release(g_SkillParasiteDataPool, this, "sParasiteData");
}

// Skill::sLinkSkillData::vf00 (0x5A9DC0)
void Skill::sLinkSkillData::Release()
{
    SkillData_Release(g_SkillLinkSkillDataPool, this, "sLinkSkillData");
}

// Skill::sSkillRecoveryStatus::vf00 (0x5AA020): the slot 0 of the resistance entries.
void Skill::sSkillRecoveryStatus::Release()
{
    SkillData_Release(g_SkillRecoveryStatusPool, this, "sSkillRecoveryStatus");
}

// Skill::sSingleHitResult::vf00 (0x5AA160)
void Skill::sSingleHitResult::Release()
{
    SkillData_Release(g_SkillSingleHitResultPool, this, "sSingleHitResult");
}

// Skill::sAbnormalStatus::vf00 (0x5AA1C0; sGCharAbnormalStatus inherits it unchanged)
void Skill::sAbnormalStatus::Release()
{
    SkillData_Release(g_SkillAbnormalStatusPool, this, "sAbnormalStatus");
}

// Skill::sMoveResult::vf00 (0x5AA2A0)
void Skill::sMoveResult::Release()
{
    SkillData_Release(g_SkillMoveResultPool, this, "sMoveResult");
}

// Skill::sHitResult::vf00 (0x5AA230): the targets go back first (ClearTargets).
void Skill::sHitResult::Release()
{
    if (byInUse)
    {
        byInUse = 0;
        ClearTargets();
        g_SkillHitResultPool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", "sHitResult");
        BSAssertFail();
    }
}

// Skill::sSkillActor::vf00 (0x5A9EB0): ReleaseData inlined (both pairs, +0x10 cleared), then
// back to g_SkillActorPool.
void Skill::sSkillActor::Release()
{
    if (byInUse)
    {
        byInUse = 0;
        ReleaseData();
        g_SkillActorPool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", "sSkillActor");
        BSAssertFail();
    }
}

// sub_5A95A0 (block in edi): both vectors are emptied with erase(begin, end) (sub_48E200 /
// sub_5ADB00, the STL instances), the flags and the position +18 .. +20 cleared. eax: the
// erase's leftover; the callers ignore it.
void Skill::sSkillPreEngageData::Clear()
{
    vecTargets.erase(vecTargets.begin(), vecTargets.end());
    vecPos.erase(vecPos.begin(), vecPos.end());
    byFlag = 0;
    fX = 0.0f;
    fY = 0.0f;
    fZ = 0.0f;
}

// Skill::sSkillPreEngageData::vf00 (0x5AA0F0)
void Skill::sSkillPreEngageData::Release()
{
    if (byInUse)
    {
        byInUse = 0;
        Clear();
        g_SkillPreEngageDataPool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "sSkillPreEngageData");
        BSAssertFail();
    }
}
