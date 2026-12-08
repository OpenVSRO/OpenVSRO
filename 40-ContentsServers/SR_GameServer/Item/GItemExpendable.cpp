#include "GItemExpendable.h"

#include <math.h>
#include <time.h>

#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "ClientNet/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/RefData/ReferenceData.h"
#include "ServerCommon/RefData/RefDataObj.h"
#include "ServerCommon/RefData/RefDataMisc.h"
#include "ServerCommon/Community/GuildCommon.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"
#include "InstanceItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/Object/GObjExtern.h"
#include "SR_GameServer/Guild/Guild.h"
#include "SR_GameServer/Object/GObjFactory.h"
#include "SR_GameServer/Shop/OpenMarketAgent.h"
#include "SR_GameServer/Shop/OpenMarketMgr.h"
#include "SR_GameServer/AsyncQuery/AsyncJobMgr.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Siege.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_CharDataLoader.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/Char/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/Event/EventHandlers.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_LogWriter.h"
#include "NavMesh_New/RegionManagerBody.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Storage.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_TimedJob.h"
#include "SR_GameServer/Shop/FleaMarket.h"
#include "SR_GameServer/Shop/FMarketManager.h"
#include "GItemCOSSummoner.h"
#include "GItemEquip.h"
#include "GItemMonsterCapsule.h"
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/SiegeFortress/GObjSiegeObject.h"
#include "SR_GameServer/SiegeFortress/GObjSiegeStruct.h"
#include "SR_GameServer/Skill/GSkillObject.h"
#include "SR_GameServer/Storage/GStorageOP.h"

#include <stdlib.h>
#include <string>
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/GameWorldCommon.h"
#include "ServerCommon/Community/TrainingCampCommon.h"
#include "SR_GameServer/GameWorld/GameWorld.h"
#include "SR_GameServer/SiegeFortress/GameWorld_Siege.h"
#include "GItem.h"
#include "SR_GameServer/Game.h"
#include <set>
#include "ServerCommon/RefData/RefDataDrop.h"
#include "SR_GameServer/Object/GObjPCTokenMap.h"
#include "SR_GameServer/GameWorld/MapFind.h"
#include "SR_GameServer/Char/PotionRecovery.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_Quest/QuestManager.h"
#include "NavMesh_New/RegionID.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/Community/TrainingCamp.h"           // CTrainingCamp::RefreshLeaderHonorBuffs
#include "SR_GameServer/TimedJob/TJ_CharParamKeeper.h"
#include "SR_GameServer/Event/EventArg.h"
#include "SR_GameServer/SiegeFortress/SiegeFortressMgr.h"

namespace
{

const char s_szGItemExpendableFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GItemExpendable.cpp";

}  // namespace

// TypeID 3-3-13-15 (bit 1 clear).
BOOL CGItemExpendable::Is3_3_13_15(WORD wTypeID)
{
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x60 &&
           (wTypeID & 0x780) == 0x680 && (wTypeID & 0xF800) == 0x7800;
}

// sub_4A0B50: the member pointer and its parameter (8 bytes in this build) are NULL / 0.
CChunkAllocatorST<CGItemExpendable> g_GItemExpendablePool(NULL, 0, 500, "CGItemExpendable");

// The target of a siege guard / object item: fortress ID, region, position (outside the
// anonymous namespace: CGItemExpendable::ReadSiegeTarget / CheckSiegeTarget take it).
struct SIEGE_ITEM_TARGET
{
    DWORD   dwFortressID;
    WORD    wRegionID;
    Vector3 vPos;
};

namespace
{

// ---------------------------------------------------------------------------------------------
// The scrolls (slot 307) and the siege items


// ---------------------------------------------------------------------------------------------
// The checks of the data stream items (the helpers of sub_49F590, GS24)


// The tags of the data streams (sDataStream::m_dw04, RefObjItemLinkTables::ParseDataStreams).
enum
{
    DATA_STREAM_BCS1 = 0x42435331,      // BUF_CHARACTER_STATUS
    DATA_STREAM_BFI1 = 0x42464931,      // BUFF_ITEM
    DATA_STREAM_PSU1 = 0x50535531,      // PSU
    DATA_STREAM_UIL1 = 0x55494C31,      // UIL
    DATA_STREAM_UIU1 = 0x55495531,      // UIU
    DATA_STREAM_UQL1 = 0x55514C31,      // UQL
    DATA_STREAM_USU1 = 0x55535531,      // USU
};

typedef std::map<std::string, const BYTE*> RefByNameMap;

typedef std::map<DWORD, const BYTE*> RefByIDMap;

typedef std::multimap<DWORD, const BYTE*> RefByIDMultiMap;

typedef std::map<int, std::vector<DWORD>*> RefListByIDMap;

typedef std::vector<const BYTE*> RefVector;

// The parameters of the world references: group name -> parameter record (std::string name
// +0x20, value +0x3C, type +0x58).
typedef std::multimap<std::string, const BYTE*> RefParamMap;

template <class T>
inline T& RefData_Member(CGameReferenceData* pRef, DWORD dwOffset)
{
    return *(T*)((BYTE*)pRef + dwOffset);
}

inline const std::string& RefData_String(const BYTE* p, DWORD dwOffset)
{
    return *(const std::string*)(p + dwOffset);
}

// CompareStringA(0x400, dwFlags) == CSTR_EQUAL, the length of psz2 taken first.
inline BOOL IsSameString(const char* psz1, const char* psz2, DWORD dwFlags)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, dwFlags, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

}  // namespace

// The duration of a skill in seconds: the DWORD (ms) its +0x280 points to, / 1000.
DWORD RefSkill::GetDurationSec() const
{
    return **(const DWORD* const*)((const BYTE*)this + 0x280) / 1000;
}

// The ID of a skill (+4).
DWORD RefSkill::GetID() const
{
    return *(const DWORD*)((const BYTE*)this + 4);
}

// The rent end time of a pet record (+0x70) as a CDateTime.
CDateTime CGItemExpendable::RentEnd(CGObj* pCOSObj)
{
    const TIMESTAMP_STRUCT& ts = static_cast<CInstanceCOS*>(pCOSObj->m_pRecord)->RentEndTime;
    return CDateTime(ts.year, ts.month, ts.day, ts.hour, ts.minute, ts.second);
}

// The object of Params[0].Desc: NULL (5) for an empty or "xxx" name.
const BYTE* CGItemExpendable::FindParamObj(const RefObjItem* pRef, WORD* pwResult)
{
    const std::string& strCodeName = pRef->Params[0].Desc;
    if (strCodeName.size())
    {
        if (!Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
        {
            *pwResult = 5;
            return NULL;
        }
        const BYTE* pObj =
            GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
        if (pObj)
            return pObj;
    }
    *pwResult = 5;
    return NULL;
}

// sub_49DC80 / sub_49E0B0: 0x18D8 out of the item's Range, 0x18D9 when the position is refused.
BOOL CGItemExpendable::CheckSiegeTarget(CGObj* pOwner, const SIEGE_ITEM_TARGET& target,
                                        const RefObjItem* pRef, WORD* pwResult)
{
    Vector3 vPos;
    vPos.x = target.vPos.x;
    vPos.y = target.vPos.y;
    vPos.z = target.vPos.z;
    WORD wRegion = target.wRegionID;
    if (!CGItemExpendable::IsInRange(pOwner, &vPos, &wRegion, pRef->Range))
    {
        *pwResult = 0x18D8;
        return FALSE;
    }
    GOBJ_PLACE place;
    place.wRegionID = target.wRegionID;
    place.x = vPos.x;
    place.y = vPos.y;
    place.dw00 = 0;
    place.dw04 = 0;
    place.z = vPos.z;
    DWORD dwResult = g_pRegionManager->ResolveMove(
        0, 1, (GOBJ_PLACE*)CGItemExpendable::Place(pOwner), &place, 0, NULL);
    if ((dwResult & 0x10000000) || (dwResult & 1))
    {
        *pwResult = 0x18D9;
        return FALSE;
    }
    return TRUE;
}

// The distance from the owner to pPos in *pwRegion is not over wRange.
BOOL CGItemExpendable::IsInRange(CGObj* pOwner, const Vector3* pPos, const WORD* pwRegion,
                                 WORD wRange)
{
    const GOBJ_PLACE* pPlace = CGItemExpendable::Place(pOwner);
    Vector3 vFrom;
    vFrom.x = pPlace->x;
    vFrom.y = pPlace->y;
    vFrom.z = pPlace->z;
    WORD wOwnerRegion;
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &vFrom, pPos, pOwner->GetRegionID(&wOwnerRegion), pwRegion);
    float fSquare = vOffset.y * vOffset.y + vOffset.x * vOffset.x +
                    vOffset.z * vOffset.z;
    double dDistance = sqrt(fSquare);
    return !((double)(int)wRange < dDistance);
}

void CGItemExpendable::ReadSiegeTarget(CMsg* pMsg, SIEGE_ITEM_TARGET* pTarget)
{
    pTarget->vPos.x = 0.0f;
    pTarget->vPos.y = 0.0f;
    pTarget->vPos.z = 0.0f;
    pTarget->dwFortressID = 0;
    pTarget->wRegionID = 0;
    pMsg->Read(pTarget->dwFortressID);
    pMsg->Read(pTarget->wRegionID);
    pMsg->Read(pTarget->vPos.x);
    pMsg->Read(pTarget->vPos.y);
    pMsg->Read(pTarget->vPos.z);
}

// +0x7C
const GOBJ_PLACE* CGItemExpendable::Place(CGObj* pObj)
{
    return &pObj->GetPlace();
}

// The first DWORD of the world position of an object (slot 5), as the world manager takes it.
DWORD CGItemExpendable::WorldRegion(CGObj* pObj)
{
    GOBJ_POSITION pos;
    return *(const DWORD*)pObj->GetWorldID(&pos);
}

// The notice of a tag to the timed job manager: the reference object ID of the item, its
// inventory slot (from 13 on), then slot 5 of the manager.
void CGItem::NotifyTimedJob(CGObjPC* pPC, DWORD dwOp, DWORD dwTag, BYTE byValue, DWORD dwID)
{
    CTimedJobManager* pMgr = pPC->vf374();
    DWORD dwRefObjID = GObj_Cast(this)->GetRefObjID();
    BYTE bySlot = ((CGStorage*)((BYTE*)pPC + 0x1C10))->FindItemSlotFrom(this, 13);
    pMgr->LogItem((BYTE)dwOp, bySlot, byValue, dwRefObjID, (int)dwTag, NULL, (CGItem*)dwID, NULL);
}

// sub_49A390 with the 64-bit ID of the item (CGItem slot 319) and 0 as the last argument.
int CGItem::RegisterTimedJob(CGObjPC* pPC, int nKind, DWORD dwRefID, DWORD dwEndTime,
                             int nArg5, int nArg6, int nArg7, int nArg8, int nArg9)
{
    __int64 nItemID = GetSerial();
    return pPC->RegisterTimedJob(nKind, dwRefID, dwEndTime, nArg5, nArg6, nArg7, nArg8,
                                   nArg9, nItemID, 0);
}

// The TypeID test of the time limited items of sub_49F590: 3-3-13-15 and the flag of Params[5].
BOOL CGItem::IsTimeLimitItem(const RefObjItem* pRef, BYTE byFlag)
{
    WORD wTypeID;
    return TypeID_Is3_3_13_15(GObj_Cast(this)->GetTID(&wTypeID)) &&
           ((BYTE)pRef->Params[5].Param & byFlag);
}

// The owner of an item (+0x14C, CGItem::m_pOwner).
CGObjChar* CGItem::GetOwner()
{
    return (CGObjChar*)m_pOwner;
}

const RefObjItem* CGItem::GetRefItem()
{
    return (const RefObjItem*)GetRecordObj()->m_pRefObj;
}

CInstanceObj* CGItem::GetRecordObj()
{
    return GObj_Cast(this)->m_pRecord;
}

void CPotionRecovery::Init(CGObjChar* pOwner)
{
    Clear();
    m_pOwner = pOwner;
}

void CPotionRecovery::Clear()
{
    for (int i = 0; i < 2; ++i)
        m_list[i].clear();
}

void CPotionRecovery::Tick()
{
    int nHP = 0;
    int nMP = 0;
    for (int i = 0; i < 2; ++i)
    {
        RecoveryList& list = m_list[i];
        if (!list.size())
            continue;
        POTION_RECOVERY& entry = list.front();
        if (entry.nTicks <= 0)
            BSAssertFail();
        if (i == 0)
            nHP = entry.nAmount;
        else
            nMP = entry.nAmount;
        if (--entry.nTicks <= 0)
            list.erase(list.begin());
    }
    if (nHP > 0 || nMP > 0)
        m_pOwner->Recover(nHP, nMP, (WORD)0x20);
}

void CPotionRecovery::Add(BOOL bOverTime, int nHP, int nMP)
{
    CGObj* pOwner = GObj_Cast(m_pOwner);
    if (!bOverTime)
    {
        int nGiveHP = 0;
        int nGiveMP = 0;
        for (int i = 0; i < 2; ++i)
        {
            int nAmount = i ? nMP : nHP;
            if (!nAmount)
                continue;
            int nCur = i ? pOwner->GetCurMP() : pOwner->GetCurHP();
            int nMax = i ? pOwner->GetMaxMP() : pOwner->GetMaxHP();
            int nOver = nCur + nAmount - nMax;
            RecoveryList& list = m_list[i];
            if (nOver > 0)
            {
                list.clear();
            }
            else
            {
                // Keep the entries up to the one that overflows the maximum.
                for (RecoveryList::iterator it = list.begin(); it != list.end(); ++it)
                {
                    nOver += it->nTicks * it->nAmount;
                    if (nOver > 0)
                    {
                        ++it;
                        while (it != list.end())
                            it = list.erase(it);
                        break;
                    }
                }
            }
            if (i == 0)
                nGiveHP = nHP;
            else
                nGiveMP = nMP;
        }
        m_pOwner->Recover(nGiveHP, nGiveMP, (WORD)0x20);
        return;
    }

    int nGiveHP = 0;
    int nGiveMP = 0;
    if (nHP > 0)
    {
        int nMaxHP = pOwner->GetMaxHP();
        int nCurHP = pOwner->GetCurHP();
        if (nCurHP + GetQueued(0) <= nMaxHP)
        {
            POTION_RECOVERY entry(nHP);
            nGiveHP = entry.nAmount;
            m_list[0].push_back(entry);
        }
    }
    if (nMP > 0)
    {
        int nMaxMP = pOwner->GetMaxMP();
        int nCurMP = pOwner->GetCurMP();
        // BUG(GS-450): MP is queued only below the maximum, HP up to and at it.
        if (nCurMP + GetQueued(1) < nMaxMP)
        {
            POTION_RECOVERY entry(nMP);
            nGiveMP = entry.nAmount;
            m_list[1].push_back(entry);
        }
    }
    if (nGiveHP > 0 || nGiveMP > 0)
        m_pOwner->Recover(nGiveHP, nGiveMP, (WORD)0x20);
}

// sub_49A840
CGObj* GObjPool_New3_3()
{
    CGItemExpendable* pItem = g_GItemExpendablePool.Alloc();
    pItem->Reset();
    pItem->m_byInUse = 1;
    return pItem;
}

CGItemExpendable::CGItemExpendable()
{
}

CGItemExpendable::~CGItemExpendable()
{
}

void CGItemExpendable::Reset()
{
    CGItem::Reset();
}

void CGItemExpendable::FreeToPool(CGObj** ppObj)
{
    if (!*ppObj)
        return;
    if ((*ppObj)->m_byInUse)
    {
        (*ppObj)->m_byInUse = 0;
        (*ppObj)->Release();
        g_GItemExpendablePool.Free(static_cast<CGItemExpendable*>(*ppObj));
        *ppObj = NULL;
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
              "CGItemExpendable");
    BSAssertFail();
    *ppObj = NULL;
}

void CGItemExpendable::Release()
{
    CGItem::Release();
}

int CGItemExpendable::CheckUnequip(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

int CGItemExpendable::CheckEquip(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

CGItem* CGItemExpendable::SplitStack(int nCount)
{
    WORD wTypeID;
    if (Is3_3_13_15(*GetTID(&wTypeID)))
    {
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        if (pRef->Params[5].Param & 2)
            return NULL;
    }
    int nCurCount = GetStockCount();
    if (nCurCount <= nCount)
    {
        BSAssertFail();
        if (nCount >= nCurCount)
            return NULL;
    }
    SetStockCount(nCurCount - nCount);
    CGItem* pNew = static_cast<CGItem*>(CloneItem(NULL));
    if (!pNew)
    {
        BSAssertFail();
        return NULL;
    }
    pNew->SetStockCount(nCount);
    return pNew;
}

int CGItemExpendable::DecStockCount(int nCount)
{
    int nCurCount = GetStockCount();
    if (nCurCount <= nCount &&
        !BSAssertDialog(3619, s_szGItemExpendableFile, "cur_stock_count > count_to_dec"))
    {
        DebugBreak();
    }
    nCurCount -= nCount;
    SetStockCount(nCurCount);
    return nCurCount;
}

int CGItemExpendable::GetStockCount()
{
    return GetRecord()->Data;
}

int CGItemExpendable::SetStockCount(int nCount)
{
    if (nCount < 0)
    {
        BSAssertFail();
        nCount = 0;
    }
    GetRecord()->SetColumn(&InstanceItemData::Data, nCount);
    return nCount;
}

int CGItemExpendable::AddStockCount(int nDelta)
{
    CInstanceItem* pRecord = GetRecord();
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    // Compared unsigned against MaxStack (the sum is not negative there).
    unsigned int nMaxStack = (unsigned int)static_cast<RefObjItem*>(pRecord->m_pRefObj)->MaxStack;
    int nCount = GetRecord()->Data + nDelta;
    if (nCount < 0)
        GetRecord()->SetColumn(&InstanceItemData::Data, 0);
    else if ((unsigned int)nCount > nMaxStack)
        GetRecord()->SetColumn(&InstanceItemData::Data, (int)nMaxStack);
    else
        GetRecord()->SetColumn(&InstanceItemData::Data, nCount);
    return GetRecord()->Data;
}

// 0x4A0740 (slot 325): the item's record Data equals the MaxStack of its reference item (both
// asserted).
int CGItemExpendable::IsFullStack()
{
    CInstanceObj* pRecord = GetRecordObj();
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    int nMaxStack = ((const RefObjItem*)pRecord->m_pRefObj)->MaxStack;
    if (!nMaxStack)
        BSAssertFail();
    return ((CInstanceItem*)GetRecordObj())->Data == nMaxStack;
}

WORD CGItemExpendable::CheckEquipSlot(CGObjPC* pPC, BYTE bySlot)
{
    if (IsBullet() == 1 && bySlot == 7)
        return 1;
    return 0x180E;
}

// ---------------------------------------------------------------------------------------------
// Searches of the service set

BOOL GObjServiceSet_HasOtherKind11(CTimedJobManager* pSet, int nValue)
{
    for (std::set<CTimedJob*>::iterator it = pSet->m_setJobs.begin();
         it != pSet->m_setJobs.end(); ++it)
    {
        ITimedJobCommonData* pItem = (*it)->GetRecord();
        if (pItem->GetCategory() == 11 && pItem->GetJobID() != nValue)
            return TRUE;
    }
    return FALSE;
}

BOOL GObjServiceSet_HasKind10(CTimedJobManager* pSet, int nValue)
{
    for (std::set<CTimedJob*>::iterator it = pSet->m_setJobs.begin();
         it != pSet->m_setJobs.end(); ++it)
    {
        ITimedJobCommonData* pItem = (*it)->GetRecord();
        if (pItem->GetCategory() == 10 && pItem->GetData1() == nValue)
            return TRUE;
    }
    return FALSE;
}

CTimedJob* GObjServiceSet_FindKind5(CTimedJobManager* pSet, int nValue29, int nValue30)
{
    for (std::set<CTimedJob*>::iterator it = pSet->m_setJobs.begin();
         it != pSet->m_setJobs.end(); ++it)
    {
        CTimedJob* pEntry = *it;
        if (pEntry->GetRecord()->GetCategory() == 5 &&
            pEntry->GetRecord()->GetData1() == nValue29 &&
            pEntry->GetRecord()->GetData2() == nValue30)
        {
            return pEntry;
        }
    }
    return NULL;
}

int CGObjPC::RegisterTimedJob(int nKind, DWORD dwRefID, DWORD dwEndTime, int nArg5, int nArg6,
                              int nArg7, int nArg8, int nArg9, __int64 nItemID, int nArg12)
{
    if (!vf374())
        return 0;
    return ((CTimedJobManager*)vf374())->AddJob(
        nKind, (int)dwRefID, (int)dwEndTime, nArg5, nArg6, nArg7, nArg8, nArg9, nItemID, nArg12);
}

// sub_49A400
int CGObjPC::HasServiceOfKind(BYTE byKind)
{
    if (!vf374())
        return 0;
    CTimedJobManager* pMgr = reinterpret_cast<CTimedJobManager*>(vf374());
    return pMgr->HasJobOfCategory(byKind);
}

BOOL CGObjPC::HasServiceKind10(int nValue)
{
    if (!vf374())
        return FALSE;
    return GObjServiceSet_HasKind10(vf374(), nValue);
}

BOOL CGObjPC::HasServiceKind5(int nValue29, int nValue30)
{
    if (!vf374())
        return FALSE;
    return GObjServiceSet_FindKind5(vf374(), nValue29, nValue30) != NULL;
}

DWORD CGCharSkillBlock::Sub49A1B0() const
{
    const BYTE* pObj = (const BYTE*)m_pTransformBuff;
    if (!pObj)
        return 0;
    const BYTE* pRef = *(const BYTE* const*)(pObj + 0x18);
    if (!pRef)
        return 0;
    const BYTE* p8 = *(const BYTE* const*)(pRef + 8);
    return **(const DWORD* const*)(p8 + 0x4A4);
}

// ---------------------------------------------------------------------------------------------
// The use of the expendables

WORD CGItemExpendable::DoJob(int* pnCount, CMsg* pMsg, DWORD dwArg3)
{
    if (!OwnerPC() || !GObj_Cast(OwnerPC())->IsPC())
    {
        BSAssertFail();
        return 2;
    }
    WORD wResult = 0x183E;
    int nCount = GetStockCount();
    *pnCount = nCount;
    if (!nCount)
    {
        BSAssertFail();
        return 1;
    }
    int nUsed = 1;
    WORD wTypeID;
    switch ((*GetTID(&wTypeID) >> 7) & 0xF)
    {
    case 1:
        switch (*GetTID(&wTypeID) >> 11)
        {
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
            UsePetItem(pMsg, &wResult, dwArg3);
            break;
        case 10:
            UseSiegeSkillOnStruct(pMsg, &wResult, dwArg3);
            break;
        default:
            UsePotion(pMsg, &wResult, dwArg3);
            break;
        }
        break;
    case 2:
        if ((*GetTID(&wTypeID) & 0xF800) == 0x3800)
            UsePetItem(pMsg, &wResult, dwArg3);
        else
            UsePotion(pMsg, &wResult, dwArg3);
        break;
    case 3:
        UseSummonOrScroll(pMsg, &wResult, dwArg3);
        break;
    case 6:
        if ((*GetTID(&wTypeID) >> 11) == 2)
        {
            UseSiegeSkillOnEnemy(pMsg, &wResult, dwArg3);
            break;
        }
        if (GObj_Cast(OwnerPC())->m_pLifeState[0x11] != 1)
            return 0x186B;
        wResult = 1;
        break;
    case 9:
    case 15:
        wResult = 1;
        break;
    case 12:
        switch (*GetTID(&wTypeID) >> 11)
        {
        case 1:
        case 2:
        case 3:
            UseGuildItem(&wResult, pMsg);
            break;
        case 5:
            RegisterCollectionBook((CGObjChar*)OwnerPC(), this, &wResult);
            break;
        case 7:
            EnterInstanceWorld(this, (CGObjChar*)OwnerPC(), &wResult);
            break;
        }
        break;
    case 13:
        if ((*GetTID(&wTypeID) & 0xF800) == 0x6000)
            ExtendPetRentTime(pMsg, &wResult, &nUsed, dwArg3);
        else
            UseMiscItem(pMsg, &wResult, &nUsed, dwArg3);
        break;
    }
    if (wResult != 1)
        return wResult;
    *pnCount = nCount - nUsed;
    if (*pnCount < 0)
        BSAssertFail();
    return 1;
}

void CGItemExpendable::GetPotionAmounts(int* pnHP, BOOL* pbOverTime, int* pnMP)
{
    *pnMP = 0;
    *pnHP = 0;
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    if (!pRef)
        BSAssertFail();
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (pRef->Params[0].Param || pRef->Params[2].Param)
    {
        if (pRef->Params[0].Param)
            *pnHP = pRef->Params[0].Param;
        if (pRef->Params[2].Param)
            *pnMP = pRef->Params[2].Param;
        int nLevel = pOwner->GetLevel() - 1;
        double dScale = pow(1.02, nLevel);
        *pnHP = (int)((pOwner->GetParam(1) / 416.0 + 1.0) * dScale * *pnHP);
        dScale = pow(1.02, nLevel);
        *pnMP = (int)((pOwner->GetParam(2) / 416.0 + 1.0) * dScale * *pnMP);
        *pbOverTime = 1;
        return;
    }
    if (!pRef->Params[1].Param && !pRef->Params[3].Param)
        return;
    if (pRef->Params[1].Param)
    {
        int nMaxHP = pOwner->GetMaxHP();
        float fRate = (float)(pRef->Params[1].Param / 100.0);
        *pnHP = (int)((double)nMaxHP * fRate);
    }
    if (pRef->Params[3].Param)
    {
        int nMaxMP = pOwner->GetMaxMP();
        float fRate = (float)(pRef->Params[3].Param / 100.0);
        *pnMP = (int)((double)nMaxMP * fRate);
    }
    *pbOverTime = 0;
}

void CGItemExpendable::GetParams6(int* pnParams)
{
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    if (!pRef)
        BSAssertFail();
    for (int i = 0; i < 6; ++i)
        pnParams[i] = pRef->Params[i].Param;
}

void CGItemExpendable::UsePotion(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    WORD wTypeID;
    BYTE byTID3 = (BYTE)((*GetTID(&wTypeID) >> 7) & 0xF);
    BYTE byTID4 = (BYTE)((*GetTID(&wTypeID) >> 11) & 0x1F);
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (byTID3 == 1)
    {
        if (byTID4 == 8)
        {
            if (pOwner->GetBodyMode() == 1)
            {
                *pwResult = 0x18CE;
                return;
            }
            static_cast<CGObjPC*>((CGObjChar*)OwnerPC())->AddHwanCount(5, 0);
            *pwResult = 1;
            return;
        }
        int nCoolID = 0;
        if (!OwnerPC()->CheckItemCooldown(&nCoolID, this))
        {
            *pwResult = 0x185B;
            return;
        }
        int nHP = 0;
        int nMP = 0;
        BOOL bOverTime;
        GetPotionAmounts(&nHP, &bOverTime, &nMP);
        if (nHP <= 0 && nMP <= 0)
        {
            *pwResult = 2;
            return;
        }
        if (GObjPC_GetStatusBlock(OwnerPC())[4] & 0x20)
        {
            // The owner's HP potion takes HP in this state; the MP comes back at once.
            pOwner->ConsumeHpMp(nHP, 0, 0x20);
            ((CGObjChar*)OwnerPC())->Recover(0, nMP, (WORD)0x20);
        }
        else
        {
            OwnerPC()->AddPotionRecovery(nHP, nMP, bOverTime);
        }
        float fDelay;
        const RefObjCommonRow* pOwnerRef = GObj_Cast(OwnerPC())->m_pRecord->m_pRefObj;
        if (pOwnerRef->Country)
            fDelay = bOverTime ? 15.1f : 4.0999999f;
        else
            fDelay = bOverTime ? 1.1f : 4.0999999f;
        OwnerPC()->StartItemCooldown(nCoolID, fDelay);
        *pwResult = 1;
        return;
    }
    if (byTID3 != 2)
        return;
    int nCoolID = 0;
    if (!OwnerPC()->CheckItemCooldown(&nCoolID, this))
    {
        *pwResult = 0x185B;
        return;
    }
    float fDelay;
    if (byTID4 == 1)
    {
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        if (!pRef)
            BSAssertFail();
        int anParams[3];
        anParams[0] = pRef ? pRef->Params[0].Param : 0;
        anParams[2] = pRef ? pRef->Params[1].Param : 0;
        anParams[1] = pRef ? pRef->Params[2].Param : 0;
        int nFlag = 1;
        OwnerPC()->m_AbnormalStatus.CureStatus(
            NULL, NULL, (const ABNORMAL_CURE_CHANCE*)anParams, (const DWORD*)&nFlag);
        fDelay = 20.1f;
    }
    else
    {
        int anParams[6] = { 0, 0, 0, 0, 0, 0 };
        GetParams6(anParams);
        OwnerPC()->m_AbnormalStatus.CureStatus((const DWORD*)anParams, NULL, NULL, NULL);
        fDelay = 1.1f;
    }
    OwnerPC()->StartItemCooldown(nCoolID, fDelay);
    *pwResult = 1;
}

void CGItemExpendable::UseGuildItem(WORD* pwResult, CMsg* pMsg)
{
    if (!OwnerPC())
        BSAssertFail();
    CGObjPC* pPC = OwnerPC();
    CGObj* pOwner = GObj_Cast(pPC);
    WORD wTypeID;
    switch ((*GetTID(&wTypeID) >> 11) & 0x1F)
    {
    case 1:
    {
        if (pOwner->QB_IsBlocked(0x10000))
        {
            *pwResult = 0x185F;
            return;
        }
        if (pOwner->GetTeleportState() == 1)
        {
            *pwResult = 0x1869;
            return;
        }
        if (pOwner->GetMotionState() == 4)
        {
            *pwResult = 5;
            return;
        }
        BYTE byState = pOwner->m_pLifeState[0x13];
        if (byState)
        {
            *pwResult = (byState == 2) ? 0x18AD : 0x189D;
            return;
        }
        if (pPC->IsInFreeBattleTeam() == 1)
        {
            *pwResult = 0x18C8;
            return;
        }
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        const std::string& strCodeName = pRef->Params[0].Desc;
        if (!strCodeName.size() || !Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
        {
            *pwResult = 5;
            return;
        }
        const BYTE* pObj =
            GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
        if (!pObj)
        {
            *pwResult = 5;
            return;
        }
        if (pOwner->GetMotionState() == 0x11 || pOwner->GetMotionState() == 0xF)
        {
            *pwResult = 5;
            return;
        }
        if (pPC->IsCasting() || pPC->GetC0C())
        {
            *pwResult = 5;
            return;
        }
        WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (RefTypeID_Is(wObjTypeID, 1, 1, 2, 3) != 1)
            BSAssertFail();
        WORD wResult = pPC->CanSummonCOS((const RefObjCommon*)pObj);
        *pwResult = wResult;
        if (wResult != 1)
            return;
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if ((wObjTypeID & 0xF800) != 0x2800)
        {
            BSAssertFail();
            *pwResult = 2;
            return;
        }
        if (GObjChar_HasEntry(pPC, 2, 4) == 1)
        {
            *pwResult = 0x18BF;
            return;
        }
        if (pOwner->m_pRecord->m_pRefObj->Country != pObj[0x88])
        {
            *pwResult = 0x18D2;
            return;
        }
        BYTE byLevel = pOwner->GetLevel();
        const BYTE* pMercenary = (const BYTE*)RefValueListMap_Get(
            strCodeName,
            (RefValueListMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0x8DC), byLevel);
        if (!pMercenary)
        {
            *pwResult = 0x1811;
            LogPrintf(0x2000001, "Trying to summon unknown mernacery codename[%s] level[%d]",
                      strCodeName.c_str(), byLevel);
            return;
        }
        AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
        if (!pJob->Init((DWORD_PTR)this, COS_OP_ADD_NEW, pPC, (DWORD_PTR)pMercenary))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        *pwResult = GameDBJob_Post(pJob, 1) ? 1 : 0x1811;
        return;
    }
    case 2:
    {
        const RefObjCommonRow* pRefRow = GetRecord()->m_pRefObj;
        const RefObjItem* pRef = static_cast<const RefObjItem*>(pRefRow);
        int nOp1 = pRef ? pRef->Params[0].Param : 0;
        int nOp2 = pRef ? pRef->Params[1].Param : 0;
        if (!((nOp1 == 1 || nOp1 == 2) && (nOp2 == 1 || nOp2 == 2)))
        {
            *pwResult = 5;
            return;
        }
        WORD wResult = 2;
        // The 0x104-byte block of the packet (CMsg::Read<CDE_ITEM>, 0x4A1B20).
        struct CDE_ITEM { BYTE ab[0x104]; };
        BYTE abBlock[0x104];
        if (nOp1 == 1)
        {
            if (nOp2 == 1)
            {
                pMsg->Read(*(CDE_ITEM*)abBlock);
                wResult = GetSingleton_CGuildManager()->RegisterGuildCrest(pPC, abBlock);
            }
            else if (nOp2 == 2)
            {
                wResult = GetSingleton_CGuildManager()->UnregisterGuildCrest(pPC);
            }
        }
        else if (nOp1 == 2)
        {
            if (nOp2 == 1)
            {
                pMsg->Read(*(CDE_ITEM*)abBlock);
                wResult = GetSingleton_CGuildManager()->RegisterAllianceCrest(pPC, abBlock);
            }
            else if (nOp2 == 2)
            {
                wResult = GetSingleton_CGuildManager()->UnregisterAllianceCrest(pPC);
            }
        }
        GetSingleton_CGuildManager()->ToItemResult(wResult, pwResult);
        return;
    }
    case 3:
    {
        *pwResult = 2;
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        if (!GObjPC_GetGuild(pPC))
        {
            *pwResult = 0x4C0D;
            return;
        }
        if (!g_pGameWorldMgr)
            BSAssertFail();
        GOBJ_POSITION pos;
        if (!g_pGameWorldMgr->CanReturnTo(pOwner->GetWorldID(&pos)->wGameWorldID))
        {
            *pwResult = 0x18C1;
            return;
        }
        if (!GObjPC_GetGuild(pPC)->IsMemberMaster(pPC->GetCharID()))
        {
            *pwResult = 0x18BC;
            return;
        }
        if (CGuild::GetLevelChecked(GObjPC_GetGuild(pPC)) < pRef->Params[2].Param)
        {
            *pwResult = 0x18BC;
            return;
        }
        const BYTE* pRegionData = *(const BYTE* const*)((const BYTE*)pOwner->m_pRegion + 0x10);
        if (pRegionData[2])
        {
            *pwResult = 0x18C2;
            return;
        }
        if (*(const WORD*)pRegionData == 0x60B6)
        {
            *pwResult = 0x18C7;
            return;
        }
        int nValue = pRef->Params[0].Param / 1000;
        if (GObjChar_HasEntry(pPC, 2, 3))
        {
            *pwResult = 0x185B;
            return;
        }
        __int64 nID64 = GetSerial();
        if (pPC->RegisterTimedJob(2, 3, nValue, pRef->ID, 0, 0, 0, 0, nID64, 0) == 1 &&
            (GetSingleton_CCallUserMgr(), pPC->RequestGuildRecall()))
        {
            *pwResult = 1;
            GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x51, 0, 0);
        }
        return;
    }
    }
}

DWORD CGItemExpendable::FindSummonerItem(BYTE bySlot, CGItem** ppItem, WORD* pwResult)
{
    if ((BYTE)(bySlot - 13) > 0x62)
    {
        *pwResult = 3;
        return 0;
    }
    CGItem* pItem = ((CGObjChar*)OwnerPC())->GetInventoryItem(bySlot);
    *ppItem = pItem;
    if (pItem && pItem->IsContainerSummonerItem())
    {
        DWORD dwValue = *(const DWORD*)((const BYTE*)pItem->GetCharData() + 4);
        if (dwValue)
        {
            *pwResult = 1;
            return dwValue;
        }
    }
    *pwResult = 0x18B8;
    return 0;
}

BOOL CGItemExpendable::CheckSiegeAuthority(BYTE byMode, WORD* pwResult, const RefObjItem* pRef)
{
    CGObjPC* pPC = OwnerPC();
    CGuildCommon* pGuild = GObjPC_GetGuild(pPC);
    if (!pGuild)
    {
        *pwResult = 2;
        return FALSE;
    }
    if (byMode == 1)
    {
        if (!CGuild::HasFortress(pGuild))
        {
            *pwResult = 0x18E5;
            return FALSE;
        }
    }
    else if (byMode == 2)
    {
        if (CGuild::HasFortress(pGuild))
        {
            *pwResult = 0x18E3;
            return FALSE;
        }
    }
    GuildMember* pMember = pGuild->FindMember(pPC->GetCharID());
    if (!pMember)
    {
        *pwResult = 2;
        return FALSE;
    }
    if (!(*(const BYTE*)&pRef->Params[4].Param & pMember->GetSiegeAuthority()))
    {
        *pwResult = 0x18E6;
        return FALSE;
    }
    return TRUE;
}

void CGItemExpendable::UseSummonOrScroll(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (pOwner->m_pLifeState[0x11] != 1)
    {
        *pwResult = 0x186B;
        return;
    }
    const RefObjItem* pRef;
    WORD wTypeID;
    switch (*GetTID(&wTypeID) >> 11)
    {
    case 1:
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        *pwResult = UseResurrectScroll(OwnerPC(), pRef->Params[0].Param,
                                                       pRef->Params[1].Param,
                                                       &pRef->Params[2].Desc,
                                                       &pRef->Params[3].Desc);
        return;
    case 2:
        break;
    case 3:
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        *pwResult = UseReturnScroll(pMsg, OwnerPC(), pRef->Params[0].Param,
                                                    pRef->Params[1].Param);
        return;
    case 4:
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        *pwResult = OwnerPC()->m_StaticAvatar.SetParam(pRef->ID) ? 1 : 2;
        return;
    case 5:
    {
        if (OwnerPC()->NotifyIfBlocked(0) == 1)
        {
            *pwResult = 2;
            pMsg->SkipRemaining();
            return;
        }
        std::string strText;
        CGObjChar::ReadChatText(pMsg, strText);
        CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
        pOut->SetOpcode(0x7808);
        BYTE byKind = 6;
        WORD wOpcode = 0x7025;
        pOut->WriteBytes(&wOpcode, 2);
        pOut->WriteBytes(&byKind, 1);
        *pOut << GObj_Cast(OwnerPC())->GetCharName();
        *pOut << strText.c_str();
        CMainProcess::SendToShardManager(pOut);
        *pwResult = 1;
        return;
    }
    case 6:
    case 7:
        SummonSiegeGuard(pMsg, pwResult, *GetTID(&wTypeID) >> 11);
        return;
    case 8:
        UseFortressStructItem(pMsg, pwResult);
        return;
    case 9:
        SummonSiegeObject(pMsg, pwResult);
        return;
    case 10:
        UseTimedJobItem(this, pwResult);
        return;
    case 11:
        SummonSiegeMonster(pwResult);
        return;
    default:
        return;
    }

    // TypeID4 2: the summon scrolls.
    CGObjPC* pPC = OwnerPC();
    if (pOwner->QB_IsBlocked(0x10000))
    {
        *pwResult = 0x185F;
        return;
    }
    if (pOwner->GetTeleportState() == 1)
    {
        *pwResult = 0x1869;
        return;
    }
    if (pOwner->GetMotionState() == 4)
    {
        *pwResult = 5;
        return;
    }
    AJStateChanger* pJob =
        (AJStateChanger*)((CAsyncJobMgr*)((BYTE*)pPC + 0x1D8))->FindJob(AJ_STATE_SLOT343);
    if (pJob && pJob->m_byValue == 4)
    {
        *pwResult = 5;
        return;
    }
    BYTE byState = pOwner->m_pLifeState[0x13];
    if (byState)
    {
        *pwResult = (byState == 2) ? 0x18AD : 0x189D;
        return;
    }
    pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    std::string strCodeName(pRef->Params[0].Desc);
    if (pRef->m_setSlot.size())
    {
        // The level step of the owner: the largest entry not above the level.
        BYTE byLevel = pOwner->GetLevel();
        std::set<BYTE>::const_iterator it = pRef->m_setSlot.upper_bound(byLevel);
        if (it == pRef->m_setSlot.begin() || it == pRef->m_setSlot.end())
        {
            BSAssertFail();
            *pwResult = 5;
            return;
        }
        --it;
        char szStep[260];
        if (FAILED(StringCchPrintfA(szStep, 0xFF, "_%d", *it)))
        {
            BSAssertFail();
            *pwResult = 5;
            return;
        }
        strCodeName.append(szStep);
    }
    if (!strCodeName.size())
    {
        *pwResult = 5;
        return;
    }
    if (!Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
    {
        *pwResult = 5;
        return;
    }
    const BYTE* pObj =
        GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
    if (!pObj)
    {
        *pwResult = 5;
        return;
    }
    if (pOwner->GetBodyMode() == 7 || pOwner->GetBodyMode() == 6)
    {
        *pwResult = 0x187A;
        return;
    }
    DWORD dwWorldRegion = WorldRegion(pOwner);
    WORD wObjTypeID;
    if (GetSingleton_CGameWorldMgr()->Sub5F6C90(dwWorldRegion))
    {
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is1_2_3_2(&wObjTypeID))
        {
            *pwResult = 0x1879;
            return;
        }
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is1_2_3_1(&wObjTypeID))
        {
            *pwResult = 0x1879;
            return;
        }
    }
    if (pOwner->GetJobState() == 2 && pOwner->m_pRegion &&
        !(*(const BYTE* const*)((const BYTE*)pOwner->m_pRegion + 0x10))[2])
    {
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is1_2_3_2(&wObjTypeID))
        {
            *pwResult = 0x1895;
            return;
        }
    }
    WORD wRegionID;
    if (pOwner->m_pRegion && (*pOwner->GetRegionID(&wRegionID) & 0x8000))
    {
        // In a dungeon only the automatic monster scroll.
        if (Util_StrCmpNoCase(GetCodeName(), "ITEM_ETC_AUTOMOB"))
        {
            *pwResult = 0x1879;
            return;
        }
    }
    CGObj* pObj98 = *(CGObj* const*)((const BYTE*)pOwner + 0x98);
    if (pObj98 && !pObj98->IsSkillObject())
    {
        *pwResult = 0x1879;
        return;
    }
    if (pOwner->GetMotionState() == 0x11 || pOwner->GetMotionState() == 0xF)
    {
        *pwResult = 5;
        return;
    }
    if (pPC->IsCasting() || pPC->GetC0C())
    {
        *pwResult = 5;
        return;
    }
    if (OwnerPC()->m_SkillBlock.m_pTransformBuff && OwnerPC()->m_SkillBlock.Sub49A1B0() != 4)
        OwnerPC()->m_SkillBlock.EndBuff(OwnerPC()->m_SkillBlock.m_pTransformBuff);
    BYTE* pObjC1C = *(BYTE**)((BYTE*)OwnerPC() + 0xC1C);
    if (pObjC1C)
        *(DWORD*)(pObjC1C + 0x10) = 0;
    wObjTypeID = *(const WORD*)(pObj + 0x80);
    if (RefTypeID_Is(wObjTypeID, 1, 1, 2, 3) == 1)
    {
        // A COS (horse, pet, ...).
        WORD wResult = OwnerPC()->CanSummonCOS((const RefObjCommon*)pObj);
        *pwResult = wResult;
        if (wResult != 1)
            return;
        switch (*(const WORD*)(pObj + 0x80) >> 11)
        {
        case 1:
            if (pOwner->m_pLifeState[0xC] == 2)
            {
                *pwResult = 0x1876;
                return;
            }
            // fall through
        case 2:
        {
            if (pOwner->m_pLifeState[0xD])
            {
                *pwResult = 0x1878;
                return;
            }
            AQ_COSManipulator* pCOSJob = AQ_COSManipulator::Alloc();
            if (!pCOSJob->Init(0, COS_OP_ADD_NEW, OwnerPC(), (DWORD_PTR)pObj))
            {
                pCOSJob->ReturnToPool();
                *pwResult = 0x1811;
                return;
            }
            if (GameDBJob_Post(pCOSJob, 1))
                *pwResult = 1;
            else
                *pwResult = 0x1811;
            return;
        }
        case 3:
        case 4:
            BSAssertFail();
            LogPrintf(0x2000001, "Invalid Summon Scroll Item!! RefObjCodeName[%s]",
                      pRef->CodeName128.c_str());
            *pwResult = 0x1811;
            return;
        default:
            return;
        }
    }
    // A monster next to the first target of the owner.
    CGObj* pTarget = CGObjChar::GetFirstTarget(OwnerPC());
    if (!pTarget || pTarget == GObj_Cast(OwnerPC()) || !pTarget->IsChar())
    {
        *pwResult = 0x1873;
        return;
    }
    if (!OwnerPC()->StartSummonDelay())
    {
        *pwResult = 0x185B;
        return;
    }
    GOBJ_PLACE place = *Place(pTarget);
    dwWorldRegion = WorldRegion(GObj_Cast(OwnerPC()));
    GetSingleton_CGameWorldMgr()->SpawnMonster(&place, dwWorldRegion, 0, pObj, 0, 0,
                                               0.0f, 70.0f, 0, 0, 0, 0.0f, 1);
    *pwResult = 1;
}

void CGItemExpendable::SummonSiegeGuard(CMsg* pMsg, WORD* pwResult, int nTID4)
{
    SIEGE_ITEM_TARGET target;
    ReadSiegeTarget(pMsg, &target);
    *pwResult = 1;
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    BYTE byMode;
    if (nTID4 == 6)
    {
        if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            *pwResult = 0x18E2;
            return;
        }
        byMode = 0;
    }
    else
    {
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            *pwResult = 0x18EE;
            return;
        }
        byMode = 1;
    }
    if (!CheckSiegeAuthority(byMode, pwResult, pRef))
        return;
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (!CheckSiegeTarget(pOwner, target, pRef, pwResult))
        return;
    const BYTE* pObj = FindParamObj(pRef, pwResult);
    if (!pObj)
        return;
    if (!GameReferenceData_HasA0CValue(GetSingleton_CGameReferenceData(),
                                       *(const DWORD*)(pObj + 8), target.dwFortressID))
    {
        *pwResult = 0x18E7;
        return;
    }
    BYTE byLevel = pOwner->GetLevel();
    const BYTE* pGuard = (const BYTE*)RefValueListMap_Get(
        pRef->Params[0].Desc,
        (RefValueListMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0x904), byLevel);
    if (!pGuard)
    {
        *pwResult = 0x1811;
        LogPrintf(0x2000001, "Trying to summon unknown SiegeGuarder codename[%s] level[%d]",
                  pRef->Params[0].Desc.c_str(), byLevel);
        return;
    }
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(target.dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    if (nTID4 == 7 &&
        pFortress->CountGuards() >= pFortress->GetRef()->MaxGuard)
    {
        *pwResult = 0x18EF;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    byLevel = GObj_Cast(pPC)->GetLevel();
    pFortress->SpawnGuard(&target.vPos, pPC, pPC->GetGuildID(),
                             *(const DWORD*)(pGuard + 8), *(const DWORD*)(pGuard + 0x19C),
                             target.wRegionID, 0.0f, byLevel);
}

void CGItemExpendable::SummonSiegeObject(CMsg* pMsg, WORD* pwResult)
{
    SIEGE_ITEM_TARGET target;
    ReadSiegeTarget(pMsg, &target);
    *pwResult = 1;
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    if (!CheckSiegeAuthority(0, pwResult, pRef))
        return;
    if (!CheckSiegeTarget(GObj_Cast(OwnerPC()), target, pRef, pwResult))
        return;
    const BYTE* pObj = FindParamObj(pRef, pwResult);
    if (!pObj)
        return;
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(target.dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    BYTE byLevel = GObj_Cast(pPC)->GetLevel();
    pFortress->SpawnGuard(&target.vPos, pPC, pPC->GetGuildID(),
                             *(const DWORD*)(pObj + 8), *(const DWORD*)(pObj + 0x19C),
                             target.wRegionID, 0.0f, byLevel);
}

void CGItemExpendable::UseFortressStructItem(CMsg* pMsg, WORD* pwResult)
{
    DWORD dwFortressID = 0;
    DWORD dwSpotID = 0;
    pMsg->Read(dwFortressID);
    pMsg->Read(dwSpotID);
    *pwResult = 1;
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    const BYTE* pSpot = GameReferenceData_Find0D0(GetSingleton_CGameReferenceData(), dwSpotID);
    const RefObjItem* pRef =
        pSpot ? static_cast<const RefObjItem*>(GetRecord()->m_pRefObj) : NULL;
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    // The position of the spot: +0xDC, its region +0xC and position +0x10.
    const BYTE* pSpotPos = *(const BYTE* const*)(pSpot + 0xDC);
    if (!IsInRange(GObj_Cast(OwnerPC()), (const Vector3*)(pSpotPos + 0x10),
                                   (const WORD*)(pSpotPos + 0xC), pRef->Range))
    {
        *pwResult = 0x18D8;
        return;
    }
    const BYTE* pObj = GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), *(const std::string*)(pSpot + 0x50));
    if (!pObj)
    {
        *pwResult = 2;
        return;
    }
    WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
    if (TypeID_Is1_2_5_6(&wObjTypeID))
    {
        if (CheckSiegeAuthority(1, pwResult, pRef))
            BuildFortressStruct(dwFortressID, pSpot, pObj, pwResult);
        return;
    }
    wObjTypeID = *(const WORD*)(pObj + 0x80);
    if (TypeID_Is1_2_5_5(&wObjTypeID))
    {
        if (CheckSiegeAuthority(2, pwResult, pRef))
            UpgradeFortressStruct(dwFortressID, pSpot, pObj, pwResult);
        return;
    }
    *pwResult = 0x18D6;
}

void CGItemExpendable::BuildFortressStruct(DWORD dwFortressID, const BYTE* pSpot,
                                           const BYTE* pObj, WORD* pwResult)
{
    if (GameReferenceData_FindFortressIDOfWorld(GetSingleton_CGameReferenceData(),
                                                *(const std::string*)(pSpot + 0x6C)) !=
        dwFortressID)
    {
        *pwResult = 0x18D7;
        return;
    }
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    if (pFortress->CountBarricades() >= pFortress->GetRef()->MaxBarricade)
    {
        *pwResult = 0x18EF;
        return;
    }
    DWORD dwSpotID = *(const DWORD*)pSpot;
    CGObj* pStruct = pFortress->FindStruct(dwSpotID);
    if (pStruct && pStruct->IsSiegeStructType6())
    {
        *pwResult = 0x18F4;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    pFortress->BuildStruct(pPC, pPC->GetGuildID(), dwSpotID,
                              *(const DWORD*)(pObj + 8), *(const DWORD*)(pObj + 0x19C));
}

void CGItemExpendable::UpgradeFortressStruct(DWORD dwFortressID, const BYTE* pSpot,
                                             const BYTE* pObj, WORD* pwResult)
{
    if (dwFortressID != GameReferenceData_FindFortressIDOfWorld(
                            GetSingleton_CGameReferenceData(), *(const std::string*)(pSpot + 0x6C)))
    {
        *pwResult = 0x18D7;
        return;
    }
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    if (pFortress->HasType5StructOfGuild(OwnerPC()->GetGuildID()))
    {
        *pwResult = 0x18E8;
        return;
    }
    DWORD dwSpotID = *(const DWORD*)pSpot;
    CGObj* pStruct = pFortress->FindStruct(dwSpotID);
    if (!pStruct || ((CGObjSiegeStruct*)pStruct)->GetRefEventStructID() != dwSpotID)
    {
        *pwResult = 2;
        return;
    }
    if (pStruct->GetLevel())
    {
        *pwResult = 0x18F1;
        return;
    }
    const BYTE* pEntry = GameReferenceData_FindA34ByName(GetSingleton_CGameReferenceData(),
                                                         std::string(pStruct->GetCodeName()));
    if (!pEntry)
    {
        *pwResult = 2;
        return;
    }
    const BYTE* pNext = GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), *(const std::string*)(pEntry + 0x3C));
    if (!pObj)
    {
        *pwResult = 2;
        return;
    }
    if (pFortress->IsAllianceGuild(OwnerPC()->GetGuildID()))
    {
        *pwResult = 0x18E3;
        return;
    }
    SiegeFortressStruct* pRequest = SiegeFortressStruct::Alloc();
    pRequest->dwFortressID = dwFortressID;
    pRequest->dwOwnerGuildID = OwnerPC()->GetGuildID();
    pRequest->dwRefEventStructID = *(const DWORD*)pSpot;
    // BUG(GS-451): pNext is not checked (pObj is): an entry without a known next object crashes.
    pRequest->dwRefObjID = *(const DWORD*)(pNext + 8);
    pRequest->nHP = *(const int*)(pNext + 0x19C);
    pRequest->wState = 0;
    GM_GetLocalTimestamp(&pRequest->MakeDate);
    pFortress->AddRequest(OwnerPC(), pRequest, 0);
}

void CGItemExpendable::SummonSiegeMonster(WORD* pwResult)
{
    if (!OwnerPC())
    {
        BSAssertFail();
        LogPrintf(0x2000001, "SiegeSummonMonster Scroll Owner is NULL!!. ");
        *pwResult = 5;
        return;
    }
    if (!GObj_Cast(OwnerPC())->IsPC())
    {
        BSAssertFail();
        LogPrintf(0x2000001, "SiegeSummonMonster Scroll Owner is not PC. ");
        *pwResult = 5;
        return;
    }
    *pwResult = 1;
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    if (!pRef)
    {
        BSAssertFail();
        *pwResult = 2;
        return;
    }
    if (!CheckSiegeAuthority(1, pwResult, pRef))
        return;
    const std::string& strCodeName = pRef->Params[0].Desc;
    if (!strCodeName.size())
    {
        BSAssertFail();
        LogPrintf(0x2000001, "SiegeSummonMonster is NULL");
        *pwResult = 5;
        return;
    }
    if (!Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
    {
        BSAssertFail();
        LogPrintf(0x2000001, "Abnormal siege summon monster Original code name : xxx");
        *pwResult = 5;
        return;
    }
    const BYTE* pSummon = (const BYTE*)GameReferenceData_GetObjListValue(
        strCodeName, GetSingleton_CGameReferenceData(), GObj_Cast(OwnerPC())->GetLevel());
    if (!pSummon)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Not found RefsummonMonster. Item Owner Level : %d, SiegeSummonMonster Org "
                  "CodeName : %s",
                  GObj_Cast(OwnerPC())->GetLevel(), strCodeName.c_str());
        *pwResult = 5;
        return;
    }
    const BYTE* pMonster =
        (const BYTE*)((CReferenceData*)((GetSingleton_CGameReferenceData())))->FindRefObj(*(const DWORD*)(pSummon + 4));
    if (!pMonster)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Not found pRefSiegeSummonMonster. ObjID : %d, SiegeSummonMonster Org "
                  "CodeName : %s",
                  *(const DWORD*)(pSummon + 4), strCodeName.c_str());
        *pwResult = 5;
        return;
    }
    switch (pRef->Params[2].Param)                                  // e_SISFPI_Time
    {
    case 0:
        break;
    case 1:
        if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            *pwResult = 0x18E2;
            return;
        }
        break;
    case 2:
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning() == 1)
        {
            *pwResult = 0x18EE;
            return;
        }
        break;
    default:
        BSAssertFail();
        LogPrintf(0x2000001, "Check FreeParam[ (%d)e_SISFPI_Time ] of RefItem", 2);
        *pwResult = 5;
        return;
    }
    GOBJ_POSITION pos;
    switch (pRef->Params[1].Param)                                  // e_SISFPI_Place
    {
    case 0:
        break;
    case 1:
        if (!GetSingleton_CGameWorldMgr()->IsSiegeWorld(
                GObj_Cast(OwnerPC())->GetWorldID(&pos)->wGameWorldID))
        {
            *pwResult = 0x18E1;
            return;
        }
        break;
    case 2:
        if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(
                GObj_Cast(OwnerPC())->GetWorldID(&pos)->wGameWorldID) == 1)
        {
            *pwResult = 0x18F3;
            return;
        }
        break;
    default:
        BSAssertFail();
        LogPrintf(0x2000001, "Check FreeParam[ (%d)e_SISFPI_Place ] of RefItem", 1);
        *pwResult = 5;
        return;
    }
    BYTE byRarity = (BYTE)(pMonster[0x89] & 0xF);
    CGObj* pOwner = GObj_Cast(OwnerPC());
    DWORD dwWorldRegion = WorldRegion(pOwner);
    if (!GetSingleton_CGameWorldMgr()->SpawnMonster((GOBJ_PLACE*)Place(pOwner),
                                                    dwWorldRegion, 0, pMonster, 0, 0, 0.0f, 0.0f,
                                                    byRarity, 0, 0, 0.0f, 1))
    {
        BSAssertFail();
        // BUG(GS-452): the code name goes to "%s" as the std::string object itself (0x1C
        // bytes by value): the format reads its first DWORD, not the text.
        struct STRING_COPY
        {
            DWORD adw[7];
        } codeName;
        memcpy(&codeName, pMonster + 0x10, sizeof(codeName));
        LogPrintf(0x2000001,
                  "Failed to SpawnNPC. It's Siege Summon Monster. RefObjID : %d, CodeName : %s",
                  *(const DWORD*)(pMonster + 8), codeName);
        *pwResult = 5;
        return;
    }
    GetSingleton_CLogBuilder()->LogChar(pRef->ObjName128.c_str(), OwnerPC(), 0xED, 0, 0);
}

// ---------------------------------------------------------------------------------------------
// The items of slot 309 (TypeID3 13)

void CGItemExpendable::UseMiscItem(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4)
{
    *pwResult = 2;
    *pnUsed = 1;
    CGObjPC* pPC = OwnerPC();
    CGObj* pOwner = GObj_Cast(pPC);
    if (pOwner->m_pLifeState[0x11] != 1)
    {
        *pwResult = 0x186B;
        return;
    }
    const RefObjItem* pRef;
    WORD wTypeID;
    switch (*GetTID(&wTypeID) >> 11)
    {
    case 1:
    case 2:
    case 3:
    {
        // A skill (buff) of the item: Params[0] is the skill ID.
        *pwResult = 2;
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        if (!pRef || !pRef->Params[0].Param)
            break;
        int nSkillID = pRef->Params[0].Param;
        const CReferenceData::RefSkillMap& skills =
            reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
        CReferenceData::RefSkillMap::const_iterator it = skills.find(nSkillID);
        const RefSkill* pSkill = it == skills.end() ? NULL : it->second;
        if (!pSkill)
            break;
        __int64 nID64 = GetSerial();
        if (!pPC->m_SkillBlock.UseSkill(reinterpret_cast<const CSkillData*>(pSkill), nID64, 0))
            return;
        *pwResult = 1;
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        DWORD dwRefObjID = GetRefObjID();
        BYTE bySlot = ((CGStorage*)((BYTE*)pPC + 0x1C10))->FindItemSlotFrom(this, 13);
        // The skill ID goes in the item argument of the log.
        pLog->LogItem((CGObjChar*)pPC, NULL, 0x6E, bySlot, 0, dwRefObjID, 0,
                      (CGItem*)(DWORD_PTR)nSkillID, NULL, 0);
        return;
    }
    case 4:
    {
        *pwResult = 2;
        if (pPC->HasServiceOfKind(3))
        {
            *pwResult = 0x1894;
            return;
        }
        if (1.0f != pPC->m_fDropRate)
        {
            *pwResult = 0x1894;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        int nParam0 = pRef->Params[0].Param;
        __int64 nID64 = GetSerial();
        if (pPC->RegisterTimedJob(3, pRef->ID, nParam0, 0, 0, 0, 0, 0, nID64, 0) == 1)
            *pwResult = 1;
        return;
    }
    case 5:
    {
        *pwResult = 2;
        if (pPC->HasServiceOfKind(9))
        {
            *pwResult = 0x1894;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        int nParam0 = pRef->Params[0].Param;
        __int64 nID64 = GetSerial();
        if (pPC->RegisterTimedJob(9, pRef->ID, nParam0, 0, 0, 0, 0, 0, nID64, 0) == 1)
            *pwResult = 1;
        return;
    }
    case 6:
    {
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        DWORD dwRecoverRate = pRef ? pRef->Params[1].Param : 0;
        DWORD dwAmount = pRef ? pRef->Params[0].Param : 0;
        DWORD dwExpRate = pRef ? pRef->Params[2].Param : 0;
        *pwResult = UseResurrection(dwAmount, (CGObjChar*)pPC, dwExpRate,
                                                    dwRecoverRate);
        return;
    }
    case 7:
    {
        // The repair of every equipped item of the inventory.
        int nRepaired = 0;
        int nSlots = *(const int*)((const BYTE*)pPC + 0x1C2C);
        for (int i = 0; i < nSlots; ++i)
        {
            CGItem* pItem = ((CGObjChar*)pPC)->GetInventoryItem(i);
            if (!pItem || !pItem->IsEquip() || !pItem->CanRepair())
                continue;
            int nDur = *(const int*)((const BYTE*)pItem + 0x194);
            int nData = static_cast<CInstanceItem*>(pItem->m_pRecord)->Data;
            if (nDur == nData)
                continue;
            if (pPC->OffsetItemDurability(i, nDur - nData) == 1)
            {
                nRepaired += 1;
                pItem->UseRepairCount();
            }
        }
        *pwResult = nRepaired ? 1 : 0x1888;
        return;
    }
    case 8:
    {
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        if ((BYTE)(bySlot - 13) > 0x62)
        {
            *pwResult = 0x1882;
            return;
        }
        CGItem* pItem = ((CGObjChar*)pPC)->GetInventoryItem(bySlot);
        if (!pItem || !pItem->IsEquip() || !pItem->IsArmor())
        {
            *pwResult = 0x1884;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        int nMaxDegree = pRef ? pRef->Params[0].Param : 0;
        if (pItem->GetDegree() > nMaxDegree)
        {
            *pwResult = 0x1883;
            return;
        }
        std::string strCodeName(pItem->m_pRecord->m_pRefObj->OrgObjCodeName128);
        if (!strCodeName.size())
        {
            *pwResult = 2;
            return;
        }
        if (pOwner->MutateItemAt(bySlot, (DWORD)(DWORD_PTR)strCodeName.c_str()) == 1)
            *pwResult = 1;
        return;
    }
    case 9:
    {
        DWORD dwRefObjID = pMsg->ReadForwardOnly<DWORD>();
        BYTE byScale = pMsg->ReadForwardOnly<BYTE>();
        *pwResult = DB_Update_CHAR(dwRefObjID, pPC, byScale);
        return;
    }
    case 10:
    case 11:
        *pwResult = 2;
        return;
    case 13:
        *pwResult = 2;
        BSAssertFail();
        return;
    case 14:
        *pwResult = UseDataStreams(NULL, pnUsed);
        return;
    case 15:
    {
        // The data stream item used on the summoned COS of a summoner item.
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        CGItem* pSummoner = NULL;
        DWORD dwData = FindSummonerItem(bySlot, &pSummoner, pwResult);
        if (*pwResult != 1)
            return;
        CGObj* pCOS = GObj_Cast(((CGObjPC*)pPC->vf375(*(const DWORD*)(dwData + 0x20))));
        if (!pCOS)
        {
            *pwResult = 0x18B8;
            return;
        }
        *pwResult = UseDataStreams((CGObjPC*)pCOS, pnUsed);
        return;
    }
    case 16:
    {
        // The extension of the period of a 3-1-14 item.
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        if ((BYTE)(bySlot - 13) > 0x62)
        {
            *pwResult = 0x1882;
            return;
        }
        CGItem* pItem = ((CGObjChar*)pPC)->GetInventoryItem(bySlot);
        WORD wItemTypeID;
        if (!pItem || !InstanceItem_IsTypeID(*pItem->GetTID(&wItemTypeID), 1, 14))
        {
            *pwResult = 3;
            return;
        }
        CInstanceItem* pRecord = static_cast<CInstanceItem*>(pItem->m_pRecord);
        if (!pRecord->Data)
        {
            *pwResult = 0x18F8;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        CTimeSpan span(0, 0, 0, pRef->Params[0].Param);
        CDateTime dtFrom;
        if (pItem->IsAvatarPeriodValid() == 1)
            dtFrom = (__time32_t)pRecord->Data;
        else
            dtFrom = CDateTime(CDateTime::GetCurrent());
        __time32_t tEnd = (dtFrom + span).GetTime();
        pRecord->SetColumn(&InstanceItemData::Data, (int)tEnd);
        int nRemain = (int)(tEnd - CDateTime::GetCurrent().GetTime());
        AQ_AvatarSpecial* pJob = AQ_AvatarSpecial::Alloc();
        if (!pJob->Init(pOwner->GetJID(), pRecord, 1, pItem))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        GetSingleton_CLogBuilder()->LogItem((CGObjChar*)pPC, NULL, 0x99, 0xFF, bySlot, 0, 0,
                                            this, NULL, 0);
        if (!GameDBJob_Post(pJob, 1))
        {
            *pwResult = 0x1811;
            return;
        }
        CMsg* pOut = GObj_Cast(OwnerPC())->AllocMsgForPeer(0x3078);
        BYTE byKind = 2;
        pOut->WriteBytes(&byKind, 1);
        pOut->WriteBytes(&bySlot, 1);
        pOut->WriteBytes(&nRemain, 4);
        GObj_Cast(OwnerPC())->SendMsgToPeer(pOut);
        *pwResult = 1;
        return;
    }
    case 17:
    {
        // The expansion of the inventory (Params[0] slots; Params[1] 0 or 1).
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        if (!pRef)
            BSAssertFail();
        BYTE byCount = (BYTE)pRef->Params[0].Param;
        int nKind;
        if (!pRef->Params[1].Param)
            nKind = 0;
        else if (pRef->Params[1].Param == 1)
            nKind = 3;
        else
        {
            *pwResult = 3;
            return;
        }
        *pwResult = GObj_Cast(OwnerPC())->ExpandInventory(byCount, nKind);
        return;
    }
    case 19:
    {
        // A service of kind 11 (Params[0] seconds, Params[1] .. [3]): extended or registered.
        pRef = static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        if (!pRef)
        {
            *pwResult = 2;
            return;
        }
        int nID = pRef->ID;
        if (pPC->vf374() &&
            GObjServiceSet_HasOtherKind11(pPC->vf374(), nID) == 1)
        {
            *pwResult = 0x1894;
            return;
        }
        int nSeconds = pRef->Params[0].Param;
        int nParam2 = pRef->Params[2].Param;
        int nParam3 = pRef->Params[3].Param;
        int nParam1 = pRef->Params[1].Param;
        CTimedJob* pEntry = GObjServiceSet_FindByKind(pPC->vf374(), 11);
        if (pEntry)
        {
            ITimedJobCommonData* pService = pEntry->GetRecord();
            if (!pService)
            {
                *pwResult = 2;
                return;
            }
            pService->SetTimeToKeep(pService->GetTimeToKeep() + nSeconds);
            CMsg* pOut = pOwner->AllocMsgForPeer(0x3531);
            __time32_t tNow = (__time32_t)time(NULL);
            DWORD dwLeft = CTimedJob::GetRemainSeconds(pService->GetTimeToKeep(), (int)tNow);
            DWORD dwValue = (DWORD)pService->GetJobID();
            pOut->WriteBytes(&dwValue, 4);
            pOut->WriteBytes(&dwLeft, 4);
            pOwner->SendMsgToPeer(pOut);
            *pwResult = 1;
        }
        else
        {
            CTimeSpan span(0, 0, 0, nSeconds);
            CDateTime dtNow((__time32_t)time(NULL));
            CDateTime dtEnd = dtNow + span;
            DWORD dwJID = pOwner->GetJID();
            __int64 nID64 = GetSerial();
            if (pPC->RegisterTimedJob(11, pRef->ID, (int)dtEnd.GetTime(), nParam1,
                                            nParam2, nParam3, 0, 0, nID64, (int)dwJID) != 1)
            {
                return;
            }
            *pwResult = 1;
            pEntry = GObjServiceSet_FindByKind(pPC->vf374(), 11);
        }
        ITimedJobCommonData* pService = pEntry->GetRecord();
        GetSingleton_CLogBuilder()->LogItem((CGObjChar*)pPC, NULL, 0xAA, 0xFF, 0xFF, 0, 0, this,
                                            pService, 0);
        return;
    }
    default:
        BSAssertFail();
        return;
    }
    // TypeID4 1 .. 3 without the reference, Params[0] or the skill.
    BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// The COS items (slots 327 and 328)

void CGItemExpendable::UsePetItem(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    // The third argument of slot 306 is the out pointer of the target ID here.
    DWORD* pdwTarget = (DWORD*)(DWORD_PTR)dwArg3;
    WORD wTypeID;
    BYTE byTID3 = (BYTE)((*GetTID(&wTypeID) >> 7) & 0xF);
    BYTE byTID4 = (BYTE)((*GetTID(&wTypeID) >> 11) & 0x1F);
    if (byTID3 == 2)
    {
        if (byTID4 != 7)
        {
            BSAssertFail();
            return;
        }
        // The status potion of a pet of the owner.
        DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
        CGObj* pTarget = GObj_Cast(CGame::FindObjectByID(dwTargetID));
        if (!pTarget || !pTarget->IsCOS() || GObj_Cast((CGObjChar*)pTarget)->IsSilkPet() == 1 ||
            pTarget->IsMercenary() == 1 ||
            *(CGObjPC* const*)((const BYTE*)pTarget + 0x1CD8) != OwnerPC())
        {
            *pwResult = 3;
            return;
        }
        int anParams[6] = { 0, 0, 0, 0, 0, 0 };
        GetParams6(anParams);
        ((CGObjChar*)pTarget)->m_AbnormalStatus.CureStatus((const DWORD*)anParams, NULL, NULL, NULL);
        *pdwTarget = dwTargetID;
        *pwResult = 1;
        return;
    }
    if (byTID3 != 1)
    {
        BSAssertFail();
        return;
    }
    switch (byTID4)
    {
    case 4:
    case 5:
    case 7:
    {
        // The HP / MP potion of a pet of the owner (the game ID in the packet).
        int nCoolID = 0;
        if (!OwnerPC()->CheckItemCooldown(&nCoolID, this))
        {
            *pwResult = 0x185B;
            return;
        }
        int nHP = 0;
        int nMP = 0;
        BOOL bOverTime;
        GetPotionAmounts(&nHP, &bOverTime, &nMP);
        if (nHP <= 0 && nMP <= 0)
        {
            *pwResult = 2;
            return;
        }
        if ((WORD)(pMsg->m_wWritePos - pMsg->m_wReadPos) < 4)
        {
            *pwResult = 0x1811;
            return;
        }
        DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
        CGObj* pTarget = GObj_Cast(CGame::FindObjectByID(dwTargetID));
        if (!pTarget || *(CGObjPC* const*)((const BYTE*)pTarget + 0x1CD8) != OwnerPC())
        {
            *pwResult = 0x1871;
            return;
        }
        if (pTarget->IsMercenary() == 1)
        {
            *pwResult = 3;
            return;
        }
        if (GObj_Cast((CGObjChar*)pTarget)->IsSilkPet() == 1)
        {
            *pwResult = 3;
            return;
        }
        if (((const BYTE*)pTarget)[0xD34] & 0x20)
        {
            // In this state the HP potion takes HP; the MP comes back at once.
            pTarget->ConsumeHpMp(nHP, 0, 0x20);
            ((CGObjChar*)pTarget)->Recover(0, nMP, (WORD)0x20);
        }
        else
        {
            ((CGObjChar*)pTarget)->Recover(nHP, nMP, (WORD)0x20);
        }
        OwnerPC()->StartItemCooldown(nCoolID, 1.1f);
        *pdwTarget = pTarget->m_dwGameID;
        *pwResult = 1;
        return;
    }
    case 6:
    {
        // The revival of the dead pet of a summoner item in the inventory.
        if (GObj_Cast(OwnerPC())->IsPC() != 1)
            BSAssertFail();
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        CGStorage* pStorage = (CGStorage*)((BYTE*)OwnerPC() + 0x1C10);
        if (!pStorage)
            BSAssertFail();
        if (bySlot == 0xFF || bySlot > pStorage->m_nCapacity)
        {
            BSAssertFail();
            *pwResult = 0x1806;
            return;
        }
        CGItem* pItem = pStorage->GetItem(bySlot);
        if (!pItem || !pItem->IsContainerSummonerItem())
        {
            *pwResult = 3;
            return;
        }
        BYTE* pData = (BYTE*)pItem->GetCharData();
        if (!pData)
        {
            *pwResult = 3;
            return;
        }
        CInstanceCOS* pCOS = *(CInstanceCOS**)(pData + 4);
        if (!pCOS || (pCOS->State & 1))
        {
            *pwResult = 3;
            return;
        }
        const RefObjChar* pRefChar = static_cast<const RefObjChar*>(pCOS->m_pRefObj);
        pCOS->SetColumn(&InstanceCOSData::State, (BYTE)(pCOS->State ^ 1));
        pCOS->SetColumn(&InstanceCOSData::HP, pRefChar->MaxHP);
        pCOS->SetColumn(&InstanceCOSData::MP, pRefChar->MaxMP);
        float fHGP = (float)((int)((WORD)pCOS->HGP * 100) / 10000.0);
        if (fHGP < 30.0)
            pCOS->SetColumn(&InstanceCOSData::HGP, (short)3000);
        std::string strName(pCOS->GetName());
        AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
        if (!pJob->Init((DWORD_PTR)pCOS, COS_OP_UPDATE, OwnerPC(), (DWORD_PTR)pItem))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        if (!GameDBJob_Post(pJob, 1))
        {
            *pwResult = 0x1811;
            return;
        }
        GetSingleton_CLogBuilder()->LogChar(strName.c_str(), OwnerPC(), 0xD9, 0, 0);
        *pwResult = 1;
        return;
    }
    case 9:
    {
        // The HGP of a summoned pet: Params[0] percent more, up to 100 (10000).
        DWORD dwCOSID = pMsg->ReadForwardOnly<DWORD>();
        if (GObj_Cast(OwnerPC())->IsPC() != 1)
            BSAssertFail();
        CGObj* pCOSObj = GObj_Cast((CGObjChar*)OwnerPC()->m_COSManager.FindCOS(dwCOSID));
        if (!pCOSObj || !pCOSObj->IsGoldPet())
        {
            *pwResult = 3;
            return;
        }
        CInstanceCOS* pCOS = static_cast<CInstanceCOS*>(pCOSObj->m_pRecord);
        float fHGP = (float)((int)((WORD)pCOS->HGP * 100) / 10000.0);
        if (!(fHGP < 99.0f))
        {
            *pwResult = 0x18B3;
            return;
        }
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
        int nAdd = pRef->Params[0].Param * 10000 / 100;
        if (nAdd < 1 || nAdd >= 10000)
            BSAssertFail();
        DWORD dwOldHGP = (WORD)pCOS->HGP;
        DWORD dwHGP = dwOldHGP + nAdd;
        if (dwHGP < 1)
            dwHGP = 1;
        else if (dwHGP >= 10000)
            dwHGP = 10000;
        pCOS->SetColumn(&InstanceCOSData::HGP, (short)dwHGP);
        // The subject of the job is the old HGP value (the record is not passed).
        AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
        if (!pJob->Init(dwOldHGP, COS_OP_UPDATE_HGP, OwnerPC(), (DWORD_PTR)pCOSObj))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        if (!GameDBJob_Post(pJob, 1))
        {
            *pwResult = 0x1811;
            return;
        }
        *pdwTarget = dwCOSID;
        *pwResult = 1;
        return;
    }
    default:
        BSAssertFail();
        return;
    }
}

void CGItemExpendable::ExtendPetRentTime(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4)
{
    WORD wTypeID;
    if (((*GetTID(&wTypeID) >> 11) & 0x1F) != 12)
    {
        BSAssertFail();
        return;
    }
    // The rent time of the pet of a summoner item: Params[0] minutes more.
    BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
    CGItem* pSummoner = NULL;
    CInstanceCOS* pCOS = (CInstanceCOS*)(DWORD_PTR)FindSummonerItem(bySlot, &pSummoner, pwResult);
    if (*pwResult != 1)
        return;
    const RefObjCommonRow* pRefCOS = pCOS->m_pRefObj;
    if (!pRefCOS)
        BSAssertFail();
    WORD wCOSTypeID = pRefCOS->TypeID;
    if (!RefTypeID_Is(wCOSTypeID, 1, 1, 2, 3, 4))
    {
        *pwResult = 0x18B8;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    TIMESTAMP_STRUCT ts = pCOS->RentEndTime;
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd(ts.year, ts.month, ts.day, ts.hour, ts.minute, ts.second);
    if ((dtEnd - dtNow).GetTotalSeconds() <= 0)
        dtEnd = CDateTime(dtNow);
    CDateTime dtNew = dtEnd + CTimeSpan(0, 0, pRef->Params[0].Param, 0);
    ts.year = (SQLSMALLINT)dtNew.GetYear();
    ts.month = (SQLUSMALLINT)dtNew.GetMonth();
    ts.day = (SQLUSMALLINT)dtNew.GetDay();
    ts.hour = (SQLUSMALLINT)dtNew.GetHour();
    ts.minute = (SQLUSMALLINT)dtNew.GetMinute();
    ts.second = (SQLUSMALLINT)dtNew.GetSecond();
    pCOS->SetColumn(&InstanceCOSData::RentEndTime, ts);
    if (!(pCOS->State & 1))
        pCOS->SetColumn(&InstanceCOSData::State, (BYTE)(pCOS->State | 1));
    AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
    if (!pJob->Init(pSummoner->m_dwGameID, COS_OP_UPDATE_RENTTIME,
                    OwnerPC(), (DWORD_PTR)pCOS))
    {
        pJob->ReturnToPool();
        *pwResult = 2;
        return;
    }
    if (!GameDBJob_Post(pJob, 1))
    {
        *pwResult = 2;
        return;
    }
    std::string strName("!!Nonamed!!");
    if (pCOS->GetName() && lstrlenA(pCOS->GetName()) > 0)
        strName.assign(pCOS->GetName());
    char szDesc[0x400];
    StringCchPrintfA(szDesc, 0x400, " TargetCOS ID[%d] Name[%s]", pCOS->ID, strName.c_str());
    std::string strLog;
    GM_FormatTimestamp(&strLog, &ts);
    strLog.append(szDesc);
    GetSingleton_CLogBuilder()->LogChar(strLog.c_str(), OwnerPC(), 0xDB, 0, 0);
    *pwResult = 1;
}

// ---------------------------------------------------------------------------------------------
// The siege skill items (slots 329 and 330)

void CGItemExpendable::UseSiegeSkillOnEnemy(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    // A skill (Params[0]) on an enemy of the siege (game ID DWORD).
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    if (GObj_Cast(OwnerPC())->IsPC() != 1)
        BSAssertFail();
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    CGObj* pTarget = GObj_Cast(CGame::FindObjectByID(dwTargetID));
    if (!pTarget)
    {
        *pwResult = 3;
        return;
    }
    if (pTarget->IsSiegeObjectType2() || pTarget->IsSiegeStruct() || pTarget->IsNPCNPC())
    {
        *pwResult = 0x18ED;
        return;
    }
    if (!g_pRegionManager->CanSee((GOBJ_PLACE*)Place(GObj_Cast(OwnerPC())),
                                  (GOBJ_PLACE*)Place(pTarget), 0))
    {
        *pwResult = 0x18ED;
        return;
    }
    if ((OwnerPC())->IsRiding() == 1)
    {
        *pwResult = 0x183E;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    if (pTarget->IsPC())
    {
        // No skill on the own guild or alliance.
        if (pPC->GetGuildID() &&
            ((CGObjPC*)pTarget)->GetGuildID() == pPC->GetGuildID())
        {
            *pwResult = 0x18EC;
            return;
        }
        if (pPC->GetAllianceID() &&
            pPC->GetAllianceID() == ((CGObjPC*)pTarget)->GetAllianceID())
        {
            *pwResult = 0x18EC;
            return;
        }
    }
    else if (pTarget->IsCOS())
    {
        // The guild or alliance of the pet's owner.
        CGObjPC* pCOSOwner = *(CGObjPC* const*)((const BYTE*)pTarget + 0x1CD8);
        if (pPC->GetGuildID() && pCOSOwner->GetGuildID() == pPC->GetGuildID())
        {
            *pwResult = 0x18EC;
            return;
        }
        if (pPC->GetAllianceID() &&
            pCOSOwner->GetAllianceID() == pPC->GetAllianceID())
        {
            *pwResult = 0x18EC;
            return;
        }
    }
    else if (pTarget->IsSiegeObject())
    {
        // A siege object: the guild of slot 402.
        CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(
            ((CGObjSiegeObject*)pTarget)->GetOwnerGuildID());
        if (pGuild)
        {
            if (((CGObjSiegeObject*)pTarget)->GetOwnerGuildID() == pPC->GetGuildID())
            {
                *pwResult = 0x18EC;
                return;
            }
            if (pPC->GetAllianceID() &&
                pGuild->GetAllianceIDChecked() == pPC->GetAllianceID())
            {
                *pwResult = 0x18EC;
                return;
            }
        }
    }
    GOBJ_POSITION pos;
    if (!GetSingleton_CGameWorldMgr()->IsSiegeWorld(GObj_Cast(pPC)->GetWorldID(&pos)->wGameWorldID))
    {
        *pwResult = 0x18E1;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    int nSkillID = pRef ? pRef->Params[0].Param : 0;
    if (!OwnerPC()->m_SkillBlock.UseSkillOnTarget((DWORD)nSkillID, dwTargetID))
        return;
    *pwResult = 1;
}

void CGItemExpendable::UseSiegeSkillOnStruct(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    // A skill (Params[0]) on a damaged structure of the own fortress within Range.
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    if (GObj_Cast(OwnerPC())->IsPC() != 1)
        BSAssertFail();
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    CGObj* pTarget = GObj_Cast(CGame::FindObjectByID(dwTargetID));
    if (!pTarget)
    {
        *pwResult = 3;
        return;
    }
    if (!pTarget->IsSiegeStruct() || (((CGObjSiegeStruct*)pTarget)->GetState() & 1) ||
        pTarget->GetMaxHP() == pTarget->GetCurHP())
    {
        *pwResult = 0x18ED;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    CGObj* pOwner = GObj_Cast(pPC);
    GOBJ_POSITION pos;
    if (!GetSingleton_CGameWorldMgr()->IsSiegeWorld(pOwner->GetWorldID(&pos)->wGameWorldID))
    {
        *pwResult = 0x18E1;
        return;
    }
    DWORD dwFortressID = GetSingleton_CGameWorldMgr()->OnLoginInSiegeWorld(
        pOwner->GetWorldID(&pos)->wGameWorldID);
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(dwFortressID);
    if (!pFortress)
    {
        *pwResult = 3;
        return;
    }
    if (pFortress->GetOwnerGuild() &&
        ((CGuildCommon*)pFortress->GetOwnerGuild())->GetID() != pPC->GetGuildID())
    {
        *pwResult = 0x18E5;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GetRecord()->m_pRefObj);
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    GuildMember* pMember = GObjPC_GetGuild(pPC)->FindMember(pPC->GetCharID());
    if (!pMember)
        BSAssertFail();
    if (!(pMember->GetSiegeAuthority() & *(const BYTE*)&pRef->Params[4].Param))
    {
        *pwResult = 0x18E6;
        return;
    }
    if (!g_pRegionManager->CanSee((GOBJ_PLACE*)Place(pOwner),
                                  (GOBJ_PLACE*)Place(pTarget), 0))
    {
        *pwResult = 0x18ED;
        return;
    }
    const GOBJ_PLACE* pTo = Place(pTarget);
    const GOBJ_PLACE* pFrom = Place(pOwner);
    Vector3 vTo;
    vTo.x = pTo->x;
    vTo.y = pTo->y;
    vTo.z = pTo->z;
    Vector3 vFrom;
    vFrom.x = pFrom->x;
    vFrom.y = pFrom->y;
    vFrom.z = pFrom->z;
    WORD wTargetRegion;
    WORD wOwnerRegion;
    const WORD* pwTargetRegion = pTarget->GetRegionID(&wTargetRegion);
    const WORD* pwOwnerRegion = pOwner->GetRegionID(&wOwnerRegion);
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &vFrom, &vTo, pwOwnerRegion, pwTargetRegion);
    float fDistance = vOffset.Length();
    if (!((double)(int)pRef->Range >= fDistance))
    {
        *pwResult = 0x18EA;
        return;
    }
    int nSkillID = pRef->Params[0].Param;
    if (!OwnerPC()->m_SkillBlock.UseSkillOnTarget((DWORD)nSkillID, dwTargetID))
        return;
    *pwResult = 1;
}

CDateTime* CGItemExpendable::GetRentExtension(CGObj* pCOSObj, CGItem* pItem, int* pnMinutes,
                                              CDateTime* pdtEnd)
{
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd = CGItemExpendable::RentEnd(pCOSObj);
    int nMinutes = (dtEnd - dtNow).GetTotalMinutes();
    int nCount = pItem->GetStockCount() < nMinutes ? pItem->GetStockCount() : nMinutes;
    *pnMinutes = nCount;
    *pdtEnd += CTimeSpan(nCount * 60);
    return pdtEnd;
}

WORD CGItemExpendable::CheckRentTime(CGObj* pCOSObj, CGItem* pItem, const RefObjItem* pRef)
{
    WORD wTypeID;
    if (!GObj_Cast((CGObjChar*)pCOSObj)->IsSilkPet() ||
        !CGItemExpendable::Is3_3_13_15(*pItem->GetTID(&wTypeID)) || !(pRef->Params[5].Param & 2))
    {
        return 3;
    }
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd = CGItemExpendable::RentEnd(pCOSObj);
    return (WORD)(((dtEnd - dtNow).GetTotalMinutes() <= 2) + 1);
}

WORD CGItemExpendable::CheckDataStreams(CGObj* pTarget)
{
    if (!pTarget)
    {
        pTarget = GObj_Cast(m_pOwner);
        if (!pTarget)
            return 2;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GObj_Cast(this)->m_pRecord->m_pRefObj);
    CGObjPC* pPC = (CGObjPC*)pTarget;
    if (pPC->vf374() &&
        GObjServiceSet_HasEntry(pPC->vf374(), 5, pRef->ID))
    {
        return 0x1894;
    }
    WORD wTypeID;
    const RefObjItemLinkTables::DataStreamMap& streams = pRef->pLinkTables->mapAll;
    for (RefObjItemLinkTables::DataStreamMap::const_iterator it = streams.begin();
         it != streams.end(); ++it)
    {
        sDataStream* pStream = it->second;
        DWORD dwTag = pStream->m_dw04;
        switch (dwTag)
        {
        case 'BCS1':
        {
            // INC_INVENTORY_SIZE (1): the inventory grows by the first value.
            int nKind = pStream->GetStatusKind();
            if (!nKind)
                return 2;
            if (pPC->HasServiceKind5('BCS1', nKind))
                return 0x1894;
            if (pTarget->IsGoldPet())
            {
                if (!CGItemExpendable::Is3_3_13_15(*GetTID(&wTypeID)) ||
                    !(pRef->Params[5].Param & 1))
                    return 3;
            }
            else
            {
                if (!GObj_Cast((CGObjChar*)pTarget)->IsSilkPet())
                {
                    BSAssertFail();
                    return 2;
                }
                WORD wResult = CGItemExpendable::CheckRentTime(pTarget, this, pRef);
                if (wResult != 1)
                    return wResult;
            }
            if (nKind == 1)
            {
                DWORD dwSize = *(const DWORD*)((const BYTE*)pTarget + 0x1C2C);
                DWORD dwUsed = *(const DWORD*)((const BYTE*)pTarget + 0x1C30);
                const std::vector<int>& vecValue =
                    *(const std::vector<int>*)((const BYTE*)pStream + 0x2C);
                if (dwSize < dwUsed + vecValue.at(0))
                    return 2;
            }
            break;
        }
        case 'PSU1':
        {
            // A skill of the target's level ("%s_%03d" with a value) or of the name.
            const RefSkill* pSkill;
            if (static_cast<PSU*>(pStream)->m_nValue)
            {
                char szName[260];
                if (FAILED(StringCchPrintfA(szName, 0xFF, "%s_%03d", pStream->m_strName.c_str(),
                                            pTarget->GetLevel())))
                {
                    BSAssertFail();
                    return 5;
                }
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               std::string(szName));
            }
            else
            {
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               pStream->m_strName);
            }
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            if (GObjChar_HasEntry(pPC, 0, *(const DWORD*)((const BYTE*)pSkill + 4)))
                return 0x1894;
            if (!GObjChar_CanTakeSkill(*(const DWORD*)((const BYTE*)pSkill + 4), pTarget))
                return 2;
            if (GObj_Cast((CGObjChar*)pTarget)->IsSilkPet())
            {
                WORD wResult = CGItemExpendable::CheckRentTime(pTarget, this, pRef);
                if (wResult != 1)
                    return wResult;
            }
            else
            {
                if (!pTarget->IsGoldPet())
                {
                    BSAssertFail();
                    return 2;
                }
                if (!CGItemExpendable::Is3_3_13_15(*GetTID(&wTypeID)) ||
                    !(pRef->Params[5].Param & 1))
                    return 3;
            }
            break;
        }
        case 'UIL1':
        case 'BFI1':
        {
            const BYTE* pObj = GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            if (pPC->HasServiceKind5((int)dwTag, *(const int*)(pObj + 8)))
                return 0x1894;
            break;
        }
        case 'UIU1':
        {
            const BYTE* pObj = GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
            if (InstanceItem_IsTypeID(wObjTypeID, 3, 13) && (wObjTypeID & 0xF800) == 0x2000 &&
                pPC->HasServiceOfKind(3))
            {
                return 0x1894;
            }
            break;
        }
        case 'USU1':
        {
            const RefSkill* pSkill = GameReferenceData_FindSkillByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            if (GObjChar_HasEntry(pPC, 0, *(const DWORD*)((const BYTE*)pSkill + 4)))
                return 0x1894;
            if (!GObjChar_CanTakeSkill(*(const DWORD*)((const BYTE*)pSkill + 4), pTarget))
                return 2;
            break;
        }
        case 'UQL1':
            if (!g_pQuestManager)
                BSAssertFail();
            if (!g_pQuestManager->FindQuestByName(pStream->m_strName.c_str()))
            {
                BSAssertFail();
                return 2;
            }
            break;
        case 'USL1':
            break;
        default:
            BSAssertFail();
            break;
        }
    }
    return 1;
}

// sub_49F590
WORD CGItemExpendable::UseDataStreams(CGObjPC* pPC, int* pnMinutes)
{
    CGItem* pItem = this;
    WORD wResult = ((CGItemExpendable*)pItem)->CheckDataStreams(GObj_Cast(pPC));
    if (wResult != 1)
        return wResult;
    if (!pPC)
    {
        pPC = (CGObjPC*)pItem->GetOwner();
        if (!pPC)
            return 2;
    }

    const RefObjItem* pRef = pItem->GetRefItem();
    CDateTime dtBase((__time32_t)time(NULL));
    dtBase += CTimeSpan(pRef->Params[0].Param);

    const RefObjItemLinkTables::DataStreamMap& mapStreams = pRef->pLinkTables->mapAll;
    CDateTime dtEnd;
    for (RefObjItemLinkTables::DataStreamMap::const_iterator it = mapStreams.begin();
         it != mapStreams.end(); ++it)
    {
        const sDataStream* pStream = it->second;
        DWORD dwTag = pStream->m_dw04;
        DWORD dwID = 0;
        switch (dwTag)
        {
        case DATA_STREAM_PSU1:
        {
            const RefSkill* pSkill;
            if (((const PSU*)pStream)->m_nValue)
            {
                // The skill of the level: "<name>_<level>".
                char szName[256];
                const char* pszName = pStream->m_strName.c_str();
                if (StringCchPrintfA(szName, 0xFF, "%s_%03d", pszName,
                                     GObj_Cast(pPC)->GetLevel()))
                {
                    BSAssertFail();
                    return 5;
                }
                std::string strName(szName);
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               strName);
            }
            else
            {
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               pStream->m_strName);
            }
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            dwID = pSkill->GetID();
            dtEnd = (__time32_t)time(NULL);
            if (pItem->IsTimeLimitItem(pRef, 2))
            {
                CGItemExpendable::GetRentExtension(GObj_Cast(pPC), pItem, pnMinutes, &dtEnd);
            }
            else
            {
                if (!pItem->IsTimeLimitItem(pRef, 1))
                {
                    BSAssertFail();
                    return 2;
                }
                dtEnd += CTimeSpan((LONG)pSkill->GetDurationSec());
            }
            if (!pItem->RegisterTimedJob(pPC, 0, pSkill->GetID(), dtEnd.GetTime(),
                                        0, 1, 0, 0, 0))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_USU1:
        {
            const RefSkill* pSkill =
                GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                      pStream->m_strName);
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            dwID = pSkill->GetID();
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan((LONG)pSkill->GetDurationSec());
            if (!pItem->RegisterTimedJob(pPC, 0, pSkill->GetID(), dtEnd.GetTime(),
                                        0, 1, 0, 0, 0))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_BFI1:
        {
            const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wTypeID = pObj->TypeID;
            dwID = pObj->ID;
            // Only a 3-3-3 object of TypeID4 4 gets a timed job; the notice is sent anyway.
            if (TypeID_Is3_3_3(&wTypeID) && (wTypeID & 0xF800) == 0x2000)
            {
                dtEnd = (__time32_t)time(NULL);
                dtEnd += CTimeSpan(((const BUFF_ITEM*)pStream)->m_nValue);
                if (!pItem->RegisterTimedJob(pPC, 5, pRef->ID, dtEnd.GetTime(),
                                            DATA_STREAM_BFI1, pObj->ID, 0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            break;
        }
        case DATA_STREAM_BCS1:
        {
            const BUF_CHARACTER_STATUS* pStatus = (const BUF_CHARACTER_STATUS*)pStream;
            BYTE byKind = pStream->GetStatusKind();
            dwID = byKind;
            if (!byKind)
                return 2;
            dtEnd = (__time32_t)time(NULL);
            if (!pItem->IsTimeLimitItem(pRef, 2))
            {
                BSAssertFail();
                return 2;
            }
            CGItemExpendable::GetRentExtension(GObj_Cast(pPC), pItem, pnMinutes, &dtEnd);
            int nValue = pStatus->m_vecStatus.at(0);
            // A failed registration returns 2 without an assert here.
            if (!pItem->RegisterTimedJob(pPC, 5, pRef->ID, dtEnd.GetTime(),
                                        DATA_STREAM_BCS1, byKind, nValue, 0, 0))
            {
                return 2;
            }
            break;
        }
        case DATA_STREAM_UIL1:
        {
            const UsedObjectLimit* pLimit = (const UsedObjectLimit*)pStream;
            const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            dwID = pObj->ID;
            // The remaining count: one less for the target P.
            DWORD dwRemain = (WORD)pLimit->m_nValue2;
            if (pLimit->m_nTarget == sDataStream::TARGET_P)
            {
                if ((WORD)dwRemain)
                    dwRemain += 0xFFFF;
                else
                    BSAssertFail();
            }
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan(pLimit->m_nValue1);
            DWORD dwCounts = ((DWORD)(WORD)dwRemain << 16) | (WORD)pLimit->m_nValue2;
            if (!pItem->RegisterTimedJob(pPC, 5, pRef->ID, dtBase.GetTime(),
                                        DATA_STREAM_UIL1, pObj->ID, pLimit->m_nValue1,
                                        dtEnd.GetTime(), dwCounts))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_UQL1:
        {
            const UsedObjectLimit* pLimit = (const UsedObjectLimit*)pStream;
            const char* pszName = pStream->m_strName.c_str();
            const BYTE* pQuest =
                GetSingleton_CQuestManager()->FindQuestByName(pszName);
            if (!pQuest)
            {
                BSAssertFail();
                return 2;
            }
            WORD wCount = (WORD)pLimit->m_nValue2;
            dwID = *(const DWORD*)(pQuest + 4);
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan(pLimit->m_nValue1);
            __time32_t tEnd = dtEnd.GetTime();
            DWORD dwCounts = ((DWORD)wCount << 16) | (WORD)pLimit->m_nValue2;
            if (!pItem->RegisterTimedJob(pPC, 5, pRef->ID, tEnd, DATA_STREAM_UQL1,
                                        *(const DWORD*)(pQuest + 4), pLimit->m_nValue1, tEnd,
                                        dwCounts))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_UIU1:
        {
            const RefObjItem* pObj = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wTypeID = pObj->TypeID;
            dwID = pObj->ID;
            if (TypeID_Is3_3_13(&wTypeID) && (wTypeID & 0xF800) == 0x2000)
            {
                // Kind 3: Params[0] of the object as the end time.
                if (!pItem->RegisterTimedJob(pPC, 3, pObj->ID, pObj->Params[0].Param, 0, 0,
                                            0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            else
            {
                if (!TypeID_Is3_3_3_10(&wTypeID))
                    break;
                const RefObjItem* pJobObj = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
                    GetSingleton_CGameReferenceData(), pStream->m_strName);
                if (!pJobObj)
                {
                    BSAssertFail();
                    return 2;
                }
                int nJobID = pJobObj->Params[1].Param;
                int nValue = pJobObj->Params[2].Param;
                int nSeconds = pJobObj->Params[0].Param;
                dtEnd = (__time32_t)time(NULL);
                dtEnd += CTimeSpan(nSeconds);
                if (GObjChar_HasEntry((CGObjPC*)pItem->GetOwner(), 10, nJobID))
                    return 6292;
                if (!pItem->RegisterTimedJob(pPC, 10, pJobObj->ID, dtEnd.GetTime(), nJobID,
                                            nValue, 0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            break;
        }
        default:
            BSAssertFail();
            return 2;
        }

        if (!dwID || !pPC->vf374())
        {
            BSAssertFail();
            return 2;
        }
        switch (dwTag)
        {
        case DATA_STREAM_BCS1:
            pItem->NotifyTimedJob(pPC, 0x79, dwTag, 0, dwID);
            break;
        case DATA_STREAM_PSU1:
        case DATA_STREAM_USU1:
            pItem->NotifyTimedJob(pPC, 0x6E, dwTag, 0, dwID);
            break;
        case DATA_STREAM_UIL1:
        case DATA_STREAM_BFI1:
        case DATA_STREAM_UQL1:
            // The low byte of UsedObjectLimit::m_nValue2 (+0x2C).
            // BUG(GS-473): a BFI1 tag is a BUFF_ITEM of 0x2C bytes; the byte is read past it.
            pItem->NotifyTimedJob(pPC, 0x79, dwTag, *((const BYTE*)pStream + 0x2C),
                                 dwID);
            break;
        }
    }
    return 1;
}

// sub_49FF20
WORD CGItemExpendable::UseResurrection(DWORD dwAmount, CGObjChar* pPC, DWORD dwExpRate,
                                       DWORD dwRecoverRate)
{
    if (GObj_Cast(pPC)->GetLifeState() != 2)
        return 6279;

    DWORD dwLostExp = (DWORD)abs((int)static_cast<CGObjPC*>(pPC)->m_dwLostExp); // +0x1CE0
    pPC->ReturnToTown(1);
    float fRate = (float)((double)dwExpRate / 100.0);
    if (GObj_Cast(pPC)->m_pLifeState[0x0C] == 2)
        fRate = (float)(fRate * 0.5);
    float fExp = (float)((double)dwLostExp * fRate);
    DWORD dwExp = (DWORD)(int)fExp;
    float fRest = (float)(fExp - (double)dwExp);
    if (fRest > 0.000001f)
        ++dwExp;
    if (dwExp)
        GObj_Cast(pPC)->OffsetExpPoint(0, dwExp, 0, 0, 0, 0);

    int nHP = 0;
    int nMP = 0;
    if (dwAmount)
    {
        nHP = (int)dwAmount;
        nMP = (int)dwAmount;
    }
    else if (dwRecoverRate)
    {
        float fRecover = (float)((double)dwRecoverRate / 100.0);
        nHP = (int)((double)GObj_Cast(pPC)->GetMaxHP() * fRecover);
        nMP = (int)((double)GObj_Cast(pPC)->GetMaxMP() * fRecover);
    }
    pPC->Recover(nHP, nMP, (WORD)8);

    CTrainingCampCommon* pCamp = static_cast<CGObjPC*>(pPC)->m_pTrainingCamp;
    if (pCamp && pCamp->IsMemberLeader((DWORD)GObj_Cast(pPC)->GetID64()) == 1)
        static_cast<CTrainingCamp*>(pCamp)->RefreshLeaderHonorBuffs();
    return 1;
}

// sub_4A00C0
WORD CGItemExpendable::UseReturnScroll(CMsg* pMsg, CGObjPC* pPC, int nParam0, int nParam1)
{
    GOBJ_POSITION pos;
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    if (!pMgr->CanReturnTo(GObj_Cast(pPC)->GetWorldID(&pos)->wGameWorldID))
        return 6389;
    pMgr = GetSingleton_CGameWorldMgr();
    if (pMgr->Sub5F6C90(*(const DWORD*)GObj_Cast(pPC)->GetWorldID(&pos)))
        return 6266;
    if (GObj_Cast(pPC)->QB_IsBlocked(0x20000))
        return 6239;
    if (GObj_Cast(pPC)->GetTeleportState())
        return 6237;
    if (pPC->StateBlock()[0x0C] == 2)
        return 6261;
    if (GObj_Cast(pPC)->IHaveCart())
        return 6238;

    const RefOptionalTeleport* pTeleport = NULL;
    BYTE byKind;
    *pMsg >> byKind;
    WORD wRegionID;
    Vector3 vPos;
    WORD wWorldID;
    switch (byKind)
    {
    case 2:
        if (!((CGObjChar*)pPC)->GetReturnPointA(&wRegionID, &vPos, &wWorldID))
            return 6277;
        break;
    case 3:
        if (!((CGObjChar*)pPC)->GetReturnPointB(&wRegionID, &vPos, &wWorldID))
            return 6278;
        break;
    case 7:
    {
        // An optional teleport of the reference data (+0xA8C) by the DWORD of the packet.
        DWORD dwTeleportID;
        *pMsg >> dwTeleportID;
        pTeleport = GameReferenceData_FindOptionalTeleport(GetSingleton_CGameReferenceData(),
                                                           dwTeleportID);
        if (!pTeleport || !**(const WORD* const*)&pTeleport->dwRegion)
        {
            BSAssertFail();
            return 2;
        }
        if (!pTeleport->IsLevelInRange(GObj_Cast(pPC)->GetLevel()))
            return 6397;
        wWorldID = pTeleport->WorldID;
        break;
    }
    default:
        return 2;
    }

    // BUG(GS-472): the game world of the target is not checked for NULL before its slot 21.
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
    DWORD dwResult = 0;
    if (!pWorld->CanEnter(pPC, &dwResult))
        return (WORD)dwResult;
    if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(wWorldID) == 1)
    {
        if (GObj_Cast(pPC)->GetJobState() != 4)
            return 6377;
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning() == 1)
            return 6386;
    }

    ((CGObjChar*)pPC)->StopMove(pPC->PrepareWorldEntry(), 1);
    ((CGObjChar*)pPC)->SetTeleportState((DWORD)pTeleport, (BYTE)((nParam1 == 0) + 1), 3,
                    (float)(DWORD)nParam0, byKind);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 4, byKind);
    return 1;
}

// sub_4A0380
WORD CGItemExpendable::UseResurrectScroll(CGObjPC* pPC, int nParam0, int nParam1,
                                          const std::string* pDesc2, const std::string* pDesc3)
{
    if (GObj_Cast(pPC)->QB_IsBlocked(0x20000))
        return 6239;
    if (GObj_Cast(pPC)->GetTeleportState())
        return 6237;
    if (pPC->StateBlock()[0x0C] == 2)
        return 6261;
    GOBJ_POSITION pos;
    if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning() == 1)
    {
        WORD wWorldID = GObj_Cast(pPC)->GetWorldID(&pos)->wGameWorldID;
        if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(wWorldID) == 1)
            return 6379;
    }
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    if (pMgr->Sub5F6C90(*(const DWORD*)GObj_Cast(pPC)->GetWorldID(&pos)))
        return 6266;

    BYTE byState = (BYTE)((nParam1 == 0) + 1);
    if (Util_StrCmpNoCase(pDesc2->c_str(), "RESURRECT") &&
        Util_StrCmpNoCase(pDesc2->c_str(), "THIEFDEN"))
    {
        return 2;
    }

    DWORD dwTeleport;
    DWORD dwThiefDen;
    if (!Util_StrCmpNoCase(pDesc2->c_str(), "THIEFDEN"))
    {
        if (GObj_Cast(pPC)->GetJobState() != 2)
            return 6250;
        // The teleport (+0x190) of the reference object named by Params[3].
        const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
            GetSingleton_CGameReferenceData(), *pDesc3);
        if (!pObj || !pObj->pTeleport)
            return 2;
        dwThiefDen = 1;
        dwTeleport = (DWORD)pObj->pTeleport;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 2, 0);
    }
    else
    {
        if (GObj_Cast(pPC)->IHaveCart())
            return 6238;
        dwThiefDen = 0;
        dwTeleport = 0;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 1, 0);
    }
    GObj_Cast(pPC)->SaveCurPosAsLastTelPosition();
    ((CGObjChar*)pPC)->StopMove(pPC->PrepareWorldEntry(), 1);
    ((CGObjChar*)pPC)->SetTeleportState(dwTeleport, byState, 3, (float)(DWORD)nParam0,
                    dwThiefDen);
    return 1;
}

// sub_4A05B0
WORD CGItemExpendable::CheckHwanItem(CGObjChar* pPC)
{
    if (!pPC)
        return 2;
    if (GObj_Cast(pPC)->GetLifeState() == 2)
        return 6281;
    if (GObj_Cast(pPC)->GetBodyMode() == 1)
        return 6350;
    return ((CInstancePC*)GObj_Cast(pPC)->m_pRecord)->RemainHwanCount != 5 ? 1 : 6206;
}

// sub_4A0600
WORD CGItemExpendable::UseHwanItem(CGObjChar* pPC, BYTE byValue)
{
    WORD wResult = CGItemExpendable::CheckHwanItem(pPC);
    if (wResult == 1)
    {
        pPC->StopMove(((CGObjPC*)pPC)->PrepareWorldEntry(), 1);
        static_cast<CGObjPC*>(pPC)->AddHwanCount(byValue, 0);
    }
    return wResult;
}

// sub_4A0650
void CGItemExpendable::UseTimedJobItem(CGItem* pItem, WORD* pwResult)
{
    *pwResult = 2;
    const RefObjItem* pRef = pItem->GetRefItem();
    int nSeconds = pRef->Params[0].Param;
    int nJobID = pRef->Params[1].Param;
    int nValue = pRef->Params[2].Param;
    CDateTime dtEnd((__time32_t)time(NULL));
    dtEnd += CTimeSpan(nSeconds);

    CGObjPC* pOwner = (CGObjPC*)pItem->GetOwner();
    if (pOwner->vf374() &&
        GObjServiceSet_HasKind10(pOwner->vf374(), nJobID))
    {
        *pwResult = 6292;
        return;
    }
    __int64 nItemID = pItem->GetSerial();
    if (pOwner->RegisterTimedJob(10, pRef->ID, dtEnd.GetTime(), nJobID, nValue, 0, 0, 0,
                                nItemID, 0) == 1)
    {
        *pwResult = 1;
    }
}

// sub_4A0780
void CGItemExpendable::RegisterCollectionBook(CGObjChar* pPC, CGItem* pItem, WORD* pwResult)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
    {
        *pwResult = 6206;
        return;
    }
    if (GObj_Cast(pPC)->IsRegisteredCollectionBook_Item2(
            (DWORD)GObj_Cast(pItem)->GetCodeName()) == 1)
    {
        *pwResult = 6168;
        return;
    }
    if (!static_cast<CGObjPC*>(pPC)->RegisterCollectionBookItem(GObj_Cast(pItem)->GetCodeName()))
    {
        *pwResult = 2;
        return;
    }
    *pwResult = 1;

    std::string strCodeName(GObj_Cast(pItem)->GetCodeName());
    const BYTE* pQuest =
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    if (pQuest)
    {
        GetSingleton_CLogBuilder()->LogChar(GObj_Cast(pItem)->GetCodeName(), (CGObjPC*)pPC, 243,
                                            *(const DWORD*)(pQuest + 0x94),
                                            *(const DWORD*)(pQuest + 0x58));
    }
}

// sub_4A08E0
void __stdcall CGItemExpendable::EnterInstanceWorld(CGItem* pItem, CGObjChar* pPC, WORD* pwResult)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
    {
        *pwResult = 6206;
        return;
    }
    const BYTE* pRegion = (const BYTE*)GObj_Cast(pPC)->m_pRegion;
    if (pRegion && (*(const BYTE* const*)(pRegion + 0x10))[2] == 1)
    {
        *pwResult = 6219;
        return;
    }

    const RefObjItem* pRef = pItem->GetRefItem();
    const BYTE* pWorld =
        (const BYTE*)((CReferenceData*)(GetSingleton_CGameReferenceData()))->FindGameWorldByCodeName(pRef->Params[1].Desc);
    if (!pWorld || !pRef)
    {
        *pwResult = 6206;
        return;
    }
    BYTE byMaxLevel = (BYTE)pRef->Params[3].Param;
    BYTE byMinLevel = (BYTE)pRef->Params[2].Param;
    if (byMinLevel > GObj_Cast(pPC)->GetLevel() || GObj_Cast(pPC)->GetLevel() > byMaxLevel)
    {
        *pwResult = 6225;
        return;
    }
    if ((BYTE)pRef->Params[5].Param == 7)
    {
        const BYTE* pParty = static_cast<CGObjPC*>(pPC)->GetParty();
        if (!pParty || GObj_Cast(pPC)->GetJID() != *(const DWORD*)(pParty + 0x0C))
        {
            *pwResult = 6223;
            return;
        }
    }

    sGameWorldCreateParam param;
    param.m_dw0 = GObj_Cast(pPC)->GetJID();
    param.m_b4 = 9;
    param.m_dw8 = pRef->ID;
    param.m_b12 = 5;
    param.m_b13 = 0;
    param.m_dwDuration = *(const DWORD*)(pWorld + 0x2C);
    param.m_dwEmptyRemainTime = *(const DWORD*)(pWorld + 0x30);
    param.m_b24 = 0;
    DWORD dwKey = GameWorld_MakeKey(*(const DWORD*)pWorld, 1);
    WORD wResult = GetSingleton_CGameWorldMgr()->CreateInstanceWorld(pPC, &dwKey,
                                                                     &param);
    if (wResult == 1)
    {
        *pwResult = 1;
    }
    else
    {
        *pwResult = 6206;
        if (wResult == 7)
            *pwResult = 6226;
    }
}

// sub_4A1D30
const BYTE* GameReferenceData_FindQuestByName(CGameReferenceData* pRef,
                                              const std::string& strName)
{
    return MapFindValue(RefData_Member<RefByNameMap>(pRef, 0xB7C), strName);
}

// sub_4A1F00
const RefOptionalTeleport* GameReferenceData_FindOptionalTeleport(CGameReferenceData* pRef, DWORD dwID)
{
    return reinterpret_cast<const RefOptionalTeleport*>(
        MapFindValue(RefData_Member<RefByIDMap>(pRef, 0xA8C), dwID));
}

// sub_4A1ED0
BOOL RefOptionalTeleport::IsLevelInRange(BYTE byLevel) const
{
    WORD wMin = LevelMin;
    if (wMin)
    {
        WORD wMax = LevelMax;
        if (wMax && (byLevel < wMin || byLevel > wMax))
            return FALSE;
    }
    return TRUE;
}

// sub_4A2030
const BYTE* GameReferenceData_FindA34ByName(CGameReferenceData* pRef, const std::string& strName)
{
    RefVector& vec = RefData_Member<RefVector>(pRef, 0xA34);
    for (RefVector::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        const BYTE* pEntry = *it;
        if (IsSameString(RefData_String(pEntry, 0x04).c_str(), strName.c_str(), 0x10001))
            return pEntry;
    }
    return NULL;
}

// sub_4A21E0
DWORD GameReferenceData_FindFortressIDOfWorld(CGameReferenceData* pRef,
                                              const std::string& strWorldCodeName)
{
    const BYTE* pWorld = (const BYTE*)((CReferenceData*)(pRef))->FindGameWorldByCodeName(strWorldCodeName);
    if (!pWorld)
        return 0;
    std::string strFortress("");
    if (!GameReferenceData_GetParamString("REF_SIEGE_FORTRESS", pRef,
                                          RefData_String(pWorld, 0x34), strFortress))
    {
        return 0;
    }
    RefVector& vec = RefData_Member<RefVector>(pRef, 0x9FC);
    for (RefVector::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        const BYTE* pFortress = *it;
        if (IsSameString(RefData_String(pFortress, 0x08).c_str(), strFortress.c_str(), 0x10001))
            return *(const DWORD*)(pFortress + 4);
    }
    return 0;
}

// sub_4A23D0 / sub_4A2490: the "STRING" value pszName of the config group strGroup (the group is
// the key of the multimap, the name is compared with the row's ValueCodeName128).
BOOL GameReferenceData_GetParamString(const char* pszName, CGameReferenceData* pRef,
                                      const std::string& strGroup, std::string& strOut)
{
    std::string strName(pszName, strlen(pszName));
    RefParamMap& params = RefData_Member<RefParamMap>(pRef, 0xABC);
    RefParamMap::iterator itEnd = params.upper_bound(strGroup);
    for (RefParamMap::iterator it = params.lower_bound(strGroup); it != itEnd; ++it)
    {
        const BYTE* pParam = it->second;
        if (IsSameString(RefData_String(pParam, 0x20).c_str(), strName.c_str(), 0) &&
            IsSameString(RefData_String(pParam, 0x58).c_str(), "STRING", 0))
        {
            strOut.assign(RefData_String(pParam, 0x3C), 0, std::string::npos);
            return TRUE;
        }
    }
    return FALSE;
}

// sub_4A25C0
DWORD GameReferenceData_GetObjListValue(const std::string& strCodeName, CGameReferenceData* pRef,
                                        BYTE byIndex)
{
    if (!strCodeName.size() || (BYTE)(byIndex - 1) > 0x6D)
        return 0;
    const BYTE* pObj = GameReferenceData_FindObjByCodeName(pRef, strCodeName);
    if (!pObj)
        return 0;
    RefListByIDMap& lists = RefData_Member<RefListByIDMap>(pRef, 0xA44);
    RefListByIDMap::iterator it = lists.find(*(const int*)(pObj + 0x0C));
    if (it == lists.end() || !it->second)
        return 0;
    return it->second->at(byIndex - 1);
}

// sub_4A2B00
BOOL GameReferenceData_HasA0CValue(CGameReferenceData* pRef, DWORD dwValue, DWORD dwKey)
{
    RefByIDMultiMap& entries = RefData_Member<RefByIDMultiMap>(pRef, 0xA0C);
    std::pair<RefByIDMultiMap::iterator, RefByIDMultiMap::iterator> range =
        entries.equal_range(dwKey);
    for (RefByIDMultiMap::iterator it = range.first; it != range.second; ++it)
    {
        if (*(const DWORD*)(it->second + 8) == dwValue)
            return TRUE;
    }
    return FALSE;
}

// sub_4A2CE0
DWORD RefValueListMap_Get(const std::string& strKey, RefValueListMap* pMap, BYTE byIndex)
{
    RefValueListMap::iterator it = pMap->find(strKey);
    if (it == pMap->end())
        return 0;
    std::vector<DWORD>* pList = it->second;
    // BUG(GS-471): the size is checked against byIndex, the entry read is byIndex - 1: the last
    // entry is never returned and byIndex 0 throws out_of_range.
    if (pList->size() <= byIndex)
        return 0;
    return pList->at(byIndex - 1);
}
