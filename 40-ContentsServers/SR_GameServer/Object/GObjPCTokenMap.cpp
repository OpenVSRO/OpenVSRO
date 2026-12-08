#include "GObjPCTokenMap.h"

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/RefData/ReferenceData.h"
#include "SR_GameServer/GameTime.h"
#include "GObjPC.h"
#include "SR_ShardManager/PackedDateTime.h"      // PackedDateTime_GetLocal (copy below)

#include <hash_map>
#include <string>
#include <vector>
#include "BSNet/Msg/Msg.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/Shop/OpenMarketAgent.h"          // CTimedJobManager
#include "GObjPC_COSManager.h"
#include <math.h>
#include <new>
#include <strsafe.h>
#include "BSLib/Util/TimeSpan.h"
#include "ServerCommon/Community/GuildCommon.h"
#include "ServerCommon/RefData/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"
#include "SR_GameServer/Item/InstanceItem.h"
#include "SR_GameServer/Char/PCClientConfig.h"
#include "SR_GameServer/Shop/FleaMarket.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/GameExtern.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/Item/GItem.h"
#include "SR_GameServer/Item/GItemCOSSummoner.h"
#include "SR_GameServer/Item/GItemExpendable.h"
#include "GObjCOS.h"
#include "GObjCOS_Mercenary.h"
#include "GObjPC_Calls.h"       // CGObjPC::MountCOS / CGObjPC::DismountCOS
#include "SR_GameServer/Storage/GStorageOP.h"
#include "SR_GameServer/GameWorld/MapFind.h"
#include "GObjRelationMgr.h"
#include "SR_GameServer/Shop/BuyBackItem.h"
#include "ServerCommon/RefData/RefDataShop.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GObjChar.h"

namespace
{

// The hash map +0xB0C of the game reference data (the value of a code name).
typedef stdext::hash_map<std::string, DWORD> GameRefNameMapB0C;

inline GameRefNameMapB0C* GameReferenceData_GetB0C(CGameReferenceData* pRef)
{
    return (GameRefNameMapB0C*)((BYTE*)pRef + 0xB0C);
}

// The gold limits of an operation: 0x0A and 0x18 / the others (as in Msg_ReadStorageUpdate).
const __int64 STORAGE_MSG_GOLD_LIMIT_SMALL = 100000000;

const __int64 STORAGE_MSG_GOLD_LIMIT = 1000000000;

// The answer form of the operations that have one.
const int STORAGE_MSG_MODE_ANSWER = 1;

// The moved stacks of an operation (0x00, 0x23 / 0x24 answers): their count, then per stack
// the operation of the update and the slots and the count of the stack.
void WriteSubStacks(CMsg* pMsg, const STORAGE_UPDATE* pUpdate)
{
    BYTE byCount = (BYTE)pUpdate->m_vecSub.size();
    *pMsg << byCount;
    for (size_t i = 0; i < pUpdate->m_vecSub.size(); ++i)
    {
        const STORAGE_UPDATE& sub = pUpdate->m_vecSub.at(i);
        *pMsg << pUpdate->m_byOperation;
        *pMsg << sub.m_bySrcSlot;
        *pMsg << sub.m_bySlot;
        *pMsg << sub.m_wCount;
    }
}

}  // namespace

void Msg_WriteStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate, int nMode)
{
    *pMsg << pUpdate->m_byOperation;

    // RefPrice::SetCost of currency 0 inlined: the clamped gold amount (+0x90) is set again; a
    // second silk price is asserted and nothing is set.
    __int64 nLimit = (pUpdate->m_byOperation == 0x0A || pUpdate->m_byOperation == 0x18)
                   ? STORAGE_MSG_GOLD_LIMIT_SMALL : STORAGE_MSG_GOLD_LIMIT;
    __int64 nGold = pUpdate->m_List.anValue[0];
    if (nGold < 0)
        nGold = 0;
    else if (nGold >= nLimit)
        nGold = nLimit;
    if (RefPrice::GetCurrencyTypeTable()[0] == 3 &&
        ((const RefPrice*)&pUpdate->m_List)->GetSilkCost())
    {
        BSAssertFail();
    }
    else
    {
        pUpdate->m_List.nCount |= 1;
        pUpdate->m_List.anValue[0] = nGold;
    }

    BYTE byOperation = pUpdate->m_byOperation;
    switch (byOperation)
    {
    case 0x00:
    case 0x10:
        if (byOperation == 0x10)
            *pMsg << pUpdate->m_dw30;
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        if (nMode == STORAGE_MSG_MODE_ANSWER && pUpdate->m_byOperation == 0x00)
            WriteSubStacks(pMsg, pUpdate);
        break;

    case 0x01:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        if (nMode != STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x02:
    case 0x03:
    case 0x1E:
    case 0x1F:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        if (nMode != STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x04:
        *pMsg << pUpdate->m_bySrcSlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_bySlot;
        break;

    case 0x05:
        *pMsg << pUpdate->m_bySrcSlot;
        break;

    case 0x06:
    case 0x11:
    case 0x1C:
        if (byOperation == 0x11)
            *pMsg << pUpdate->m_dw30;
        else if (byOperation == 0x1C)
            *pMsg << pUpdate->m_dwOwnerID;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_bySlot;
        else
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x07:
    case 0x12:
    case 0x17:
        if (byOperation == 0x12)
            *pMsg << pUpdate->m_dw30;
        if (pUpdate->m_byOperation == 0x17)
            *pMsg << pUpdate->m_dw118;
        *pMsg << pUpdate->m_bySrcSlot;
        break;

    case 0x08:
    case 0x13:
    case 0x2B:
        if (byOperation == 0x13)
            *pMsg << pUpdate->m_dw30;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            // The slots of the bought stacks, then (0x2B) the moved stacks.
            BYTE bySlots = (BYTE)pUpdate->m_vec64.size();
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << bySlots;
            for (int i = 0; i < bySlots; ++i)
                *pMsg << pUpdate->m_vec64.at(i);
            *pMsg << pUpdate->m_wCount;
            if (pUpdate->m_byOperation == 0x2B)
            {
                BYTE byCount = (BYTE)pUpdate->m_vecSub.size();
                *pMsg << byCount;
                for (int i = 0; i < byCount; ++i)
                {
                    *pMsg << pUpdate->m_vecSub.at(i).m_bySrcSlot;
                    *pMsg << pUpdate->m_vecSub.at(i).m_wCount;
                }
            }
        }
        else
        {
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << pUpdate->m_wCount;
            *pMsg << pUpdate->m_dw0C;
        }
        break;

    case 0x09:
    case 0x14:
        if (byOperation == 0x14)
            *pMsg << pUpdate->m_dw30;
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_wCount;
        *pMsg << pUpdate->m_dw0C;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_byIndex;
        break;

    case 0x0A:
        if (pUpdate->m_List.anValue[0] >= 0xFFFFFFFFi64)
            BSAssertFail();
        *pMsg << pUpdate->m_List.anValue[0];
        break;

    case 0x0B:
    case 0x0C:
    case 0x0D:
    case 0x20:
    case 0x21:
        if (pUpdate->m_List.anValue[0] == 0x7FFFFFFFFFFFFFFFi64)
            BSAssertFail();
        *pMsg << pUpdate->m_List.anValue[0];
        break;

    case 0x0E:
    case 0x15:
        *pMsg << pUpdate->m_bySlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_by08;
        break;

    case 0x0F:
    case 0x16:
        *pMsg << pUpdate->m_bySrcSlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_by08;
        break;

    case 0x18:
        if (nMode != STORAGE_MSG_MODE_ANSWER)
        {
            if (pUpdate->m_List.anValue[4] >= 0xFFFFFFFFi64)
                BSAssertFail();
            *pMsg << pUpdate->m_w12;
            *pMsg << pUpdate->m_by14;
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << pUpdate->m_str11C;
            *pMsg << pUpdate->m_wCount;
            *pMsg << pUpdate->m_List.anValue[4];
            *pMsg << pUpdate->m_dw0C;
        }
        else
        {
            BYTE bySlots = (BYTE)pUpdate->m_vec64.size();
            *pMsg << pUpdate->m_w12;
            *pMsg << pUpdate->m_by14;
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << bySlots;
            for (std::vector<BYTE>::const_iterator it = pUpdate->m_vec64.begin();
                 it != pUpdate->m_vec64.end(); ++it)
            {
                BYTE bySlot = *it;
                *pMsg << bySlot;
            }
            *pMsg << pUpdate->m_wCount;
        }
        break;

    case 0x1A:
    case 0x1B:
        *pMsg << pUpdate->m_dw0C;
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        break;

    case 0x1D:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        if (nMode != STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x22:
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            *pMsg << pUpdate->m_bySlot;
            *pMsg << pUpdate->m_byIndex;
            *pMsg << pUpdate->m_wCount;
        }
        break;

    case 0x23:
    case 0x24:
        *pMsg << pUpdate->m_bySrcSlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            *pMsg << pUpdate->m_bySlot;
            *pMsg << pUpdate->m_wCount;
            WriteSubStacks(pMsg, pUpdate);
        }
        else
        {
            *pMsg << pUpdate->m_bySlot;
        }
        break;

    case 0x27:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        break;

    case 0x28:
        *pMsg << pUpdate->m_adwParam[3];
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        break;

    case 0x29:
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            BYTE byValue = (BYTE)pUpdate->m_adwParam[2];
            *pMsg << byValue;
            *pMsg << pUpdate->m_adwParam[3];
            *pMsg << pUpdate->m_wCount;
        }
        break;

    case 0x2A:
        *pMsg << pUpdate->m_bySlot;
        break;

    default:
        BSAssertFail();
        break;
    }
}

void Msg_WriteWordByteByte(const BYTE* pData, CMsg* pMsg)
{
    pMsg->WriteBytes(pData, 2);
    pMsg->WriteBytes(pData + 2, 1);
    pMsg->WriteBytes(pData + 3, 1);
}

BOOL TypeID_Is4_1_1_1(const WORD* pwTypeID)
{
    WORD w = *pwTypeID;
    return !(w & 2) && (w & 0x1C) == 0x10 && (w & 0x60) == 0x20 && (w & 0x780) == 0x80 &&
           (w & 0xF800) == 0x800;
}

DWORD* SystemTime_Pack(const SYSTEMTIME* pTime, DWORD* pdwOut)
{
    DWORD dw = ((DWORD)pTime->wSecond << 6) | (pTime->wMinute & 0x3F);
    dw = (dw << 5) | (pTime->wHour & 0x1F);
    dw = (dw << 5) | (pTime->wDay & 0x1F);
    dw = (dw << 4) | (pTime->wMonth & 0x0F);
    dw = (dw << 6) | ((pTime->wYear - 16) & 0x3F);
    *pdwOut = dw;
    return pdwOut;
}

void* DwordPtrMap_Find(DwordPtrMap* pMap, DWORD dwKey)
{
    DwordPtrMap::iterator it = pMap->find(dwKey);
    if (it == pMap->end())
        return NULL;
    return it->second;
}

DWORD GameReferenceData_FindB0CByName(const char* pszName, CGameReferenceData* pRef)
{
    GameRefNameMapB0C* pMap = GameReferenceData_GetB0C(pRef);
    GameRefNameMapB0C::iterator it = pMap->find(std::string(pszName));
    if (it == pMap->end())
        return 0;
    return it->second;
}

void ItemOptionBlock_Reset(ITEM_OPTION_BLOCK* pBlock)
{
    pBlock->dwFlags |= 0xF;
    pBlock->byOptLevel = 0;
    pBlock->nVariance = 0;
    pBlock->dwData = 0;
    pBlock->byMagParamNum = 0;
    for (int i = 0; i < 12; ++i)
    {
        pBlock->dwFlags |= 2;
        pBlock->anMagParam[i] = 0;
    }
    pBlock->dwFlags = 0;
}

void CInstanceItem::CopyColumns(const CInstanceItem* pSrc)
{
    m_pRefObj = pSrc->m_pRefObj;
    SetColumn(&InstanceItemData::ID64, pSrc->ID64);
    SetColumn(&InstanceItemData::RefItemID, pSrc->RefItemID);
    SetColumn(&InstanceItemData::OptLevel, pSrc->OptLevel);
    SetColumn(&InstanceItemData::Variance, pSrc->Variance);
    SetColumn(&InstanceItemData::Data, pSrc->Data);
    // sub_42FC40
    SetColumn(&InstanceItemData::CreaterName, std::string(pSrc->CreaterName));
    SetColumn(&InstanceItemData::MagParamNum, pSrc->MagParamNum);
    if (pSrc->MagParamNum)
    {
        unsigned int i = 0;
        do
        {
            SetMagParam(i, pSrc->MagParam[i]);
            ++i;
        } while (i < pSrc->MagParamNum);
    }
    SetColumn(&InstanceItemData::Serial64, pSrc->Serial64);
}

DWORD GameRefData_FindQuestID(CGameReferenceData* pRef, const std::string* pstrCodeName)
{
    CReferenceData::RefQuestMap& map = ((CReferenceData*)pRef)->m_mapQuest;
    for (CReferenceData::RefQuestMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        const RefQuest* pQuest = it->second;
        if (pQuest->CodeName == *pstrCodeName)
            return pQuest->ID;
    }
    return 0;
}

LONG Timestamp_GetSpanToNow(int nUnit, const TIMESTAMP_STRUCT* pFrom)
{
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    return Timestamp_GetSpan(pFrom, nUnit, &now);
}

void CInstancePC::SetPosition(const Vector3* pPos)
{
    SetColumn(&InstancePCData::PosX, pPos->x);
    SetColumn(&InstancePCData::PosY, pPos->y);
    SetColumn(&InstancePCData::PosZ, pPos->z);
}

// sub_4F9980 (GObjPC.h; sub_4DDBC0)
void Record_Sub4F9980(CInstanceObj* pRecord, std::string strText)
{
    static_cast<CInstancePC*>(pRecord)->SetColumn(&InstancePCData::NickName16, strText);
}

// sub_4F9A30
void CPublisher::AddObserver(CObserver* pObserver)
{
    if (m_setObservers.find(pObserver) == m_setObservers.end())
    {
        pObserver->m_pPublisher = this;
        m_setObservers.insert(pObserver);                           // sub_4FDD00
    }
}

// sub_4F9A90
void CGObjRelation::Observe(CGObjChar* pTarget, DWORD dwMask, int nRange)
{
    m_dwMask = dwMask;
    m_nRange = nRange;
    if (m_pOwner && m_pOwner != pTarget->m_RelationMgr.m_pOwner)
    {
        Detach(0);
        pTarget->m_RelationMgr.m_Publisher.AddObserver(this);
    }
}

CChunkAllocatorST<COSData> COSData::s_Pool(NULL, 0, 500, "COSData");

CChunkAllocatorST<CharData> CGObjPC_COSManager::s_CharDataPool(NULL, 0, 500,
                                                               "COSManager::CharData");

// ---------------------------------------------------------------------------------------------
// COSData

void COSData::Delete()
{
    if (m_bInUse)
    {
        m_bInUse = 0;
        m_dwItemID = 0;
        m_pCOS = NULL;
        s_Pool.Free(this);
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", "COSData");
    BSAssertFail();
}

COSData* COSData::New()
{
    COSData* pData = s_Pool.Alloc();
    pData->m_bInUse = 1;
    return pData;
}

void COSData::Destroy(COSData** ppData)
{
    COSData* pData = *ppData;
    if (!pData)
        return;
    if (pData->m_bInUse)
    {
        pData->m_bInUse = 0;
        (*ppData)->m_dwItemID = 0;
        (*ppData)->m_pCOS = NULL;
        s_Pool.Free(*ppData);
    }
    *ppData = NULL;
}

// The game server's copy of PackedDateTime_GetLocal (SR_ShardManager/PackedDateTime.h; the
// shard manager's is 0x43F8C0): sub_4F9320 lies in this range (0x4F3DD0 .. 0x4F9B50) with the
// same arithmetic (GetLocalTime; year - 16, month, day, hour, minute, second; retn 4).
void PackedDateTime_GetLocal(DWORD* pdwOut)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    *pdwOut = ((BYTE)st.wYear - 16) & 0x3F
            | (((st.wMonth & 0xF)
                | (16 * ((st.wDay & 0x1F)
                         | (32 * ((st.wHour & 0x1F)
                                  | (32 * ((st.wSecond << 6) | (st.wMinute & 0x3F)))))))) << 6);
}
