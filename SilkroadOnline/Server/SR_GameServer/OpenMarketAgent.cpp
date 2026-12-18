#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/OpenMarketMgr.h"

#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <strsafe.h>

#include <algorithm>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerConfig.h"     // Cfg_ReadNextToken (0x951E50)
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "SR_GameServer/AsyncQuery_LogWriter.h"
#include "SR_GameServer/AsyncQuery_OpenMarket.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/Transaction.h"

#include <math.h>
#include "BSLib/BSDebug.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/TradeMgr.h"
#include "SR_GameServer/GObjPC.h"

namespace
{

// The records of a goods list go back to the instance table nIndex (asserted when it is
// missing; the list is detached anyway).
void DetachRecords(CDBRecordList* pList, unsigned int nIndex)
{
    if (!g_pShardDB)
        BSAssertFail();
    CDBTable* pTable = g_pShardDB->GetTable(nIndex);
    if (!pTable)
        BSAssertFail();
    CDBObjectList_DetachAndClear(pList, pTable);
}

// The (now - end) span in seconds of sub_477AA0 / sub_477B30.
LONG SecondsSinceEnd(const TIMESTAMP_STRUCT& end, const TIMESTAMP_STRUCT& now)
{
    CDateTime dtEnd(end.year, end.month, end.day, end.hour, end.minute, end.second);
    CDateTime dtNow(now.year, now.month, now.day, now.hour, now.minute, now.second);
    return (dtNow - dtEnd).GetTotalSeconds();
}

// The sale time of a new goods (3 days, plus slot 30 of the player's service) and the time a
// goods over its end is kept for its owner (28 days), in seconds.
const LONG OPEN_MARKET_SALE_SECONDS = 3 * 24 * 60 * 60;

const LONG OPEN_MARKET_KEEP_SECONDS = 28 * 24 * 60 * 60;

// The ID64 and serial of a goods taken out: 0 < value < 0x7FFFFFFFFFFFFFFF.
inline BOOL IsValidDBValue(__int64 nValue)
{
    return nValue > 0 && nValue < 0x7FFFFFFFFFFFFFFFi64;
}

// The predicate of the find_if of PutoutItemWithDBIDX (sub_47E7F0).
struct GoodsHasPersnalID
{
    explicit GoodsHasPersnalID(DWORD dwPersnalID) : m_dwPersnalID(dwPersnalID) {}
    bool operator()(const openmarket_goods* pGoods) const
    {
        return (DWORD)pGoods->PersnalID == m_dwPersnalID;
    }
    DWORD m_dwPersnalID;
};

}  // namespace

int CGItem::GetDegree()
{
    BYTE byClass = static_cast<RefObjItem*>(GetRecord()->m_pRefObj)->ItemClass;
    if (!byClass)
        return 0;
    if (GObj_Cast(this)->IsEquip())
        return (byClass - 1) / 3 + 1;
    return byClass;
}

// The static objects of the open market, in the order of the binary.
CChunkAllocatorST<openmarket_goods> g_OpenMarketGoodsPool;           // 0xCCED50

CChunkAllocatorST<OpenMarketContext> g_OpenMarketContextPool;        // 0xCCEDB0


// ---------------------------------------------------------------------------------------------
// openmarket_goods

void openmarket_goods::Release()
{
    if (m_byInUse)
    {
        m_byInUse = 0;
        g_OpenMarketGoodsPool.Free(this);
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
              "openmarket_goods");
    BSAssertFail();
}

void openmarket_goods::Reset()
{
    m_bySlot = 0xFF;
    Status = 0xFF;
    SellFee = 0;
    m_dwSellerCharID = 0;
    JID = 0;
    PersnalID = 0;
    RefItemID = 0;
    TidGroupID = 0;
    ItemClass = 0;
    ItemID = 0;
    SellCnt = 0;
    Price = 0;
    Deposit = 0;
    UseCash = 0;
    Serial64 = 0;
    CharName16.clear();
    memset(&RegDate, 0, sizeof(RegDate));
    memset(&EndDate, 0, sizeof(EndDate));
    if (m_listItem.size())
        DetachRecords(&m_listItem, 4);
    if (m_listBindingOption.size())
        DetachRecords(&m_listBindingOption, 0x33);
    if (m_listCOS.size())
        DetachRecords(&m_listCOS, 7);
    m_listCOS.clear();
    m_listItem.clear();
    m_listBindingOption.clear();
    m_strItemText.clear();
}

void openmarket_goods::CopyFromRecord(CGObjPC* pPC, const CInstanceOpenMarket* pRecord)
{
    if (!pPC)
        BSAssertFail();
    JID = pRecord->JID;
    PersnalID = pRecord->PersnalID;
    CharName16.assign(pRecord->CharName16, 0, std::string::npos);
    Status = pRecord->Status;
    RefItemID = pRecord->RefItemID;
    TidGroupID = pRecord->TidGroupID;
    ItemClass = pRecord->ItemClass;
    ItemID = pRecord->ItemID;
    SellCnt = pRecord->SellCnt;
    RegDate = pRecord->RegDate;
    EndDate = pRecord->EndDate;
    Price = pRecord->Price;
    Deposit = pRecord->Deposit;
    SellFee = pRecord->SellFee;
    UseCash = pRecord->UseCash;
    Serial64 = pRecord->Serial64;
    m_dwSellerCharID = pPC->GetCharID();
}

void openmarket_goods::CopyFromSearchRecord(const CInstanceOpenMarket* pRecord)
{
    JID = pRecord->JID;
    PersnalID = pRecord->PersnalID;
    CharName16.assign(pRecord->CharName16, 0, std::string::npos);
    Status = pRecord->Status;
    RefItemID = pRecord->RefItemID;
    TidGroupID = pRecord->TidGroupID;
    ItemClass = pRecord->ItemClass;
    ItemID = pRecord->ItemID;
    SellCnt = pRecord->SellCnt;
    RegDate = pRecord->RegDate;
    EndDate = pRecord->EndDate;
    Price = pRecord->Price;
    Deposit = pRecord->Deposit;
    UseCash = pRecord->UseCash;
    Serial64 = pRecord->Serial64;
    SellFee = 0;
}

BOOL openmarket_goods::IsBeforeEnd() const
{
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    return SecondsSinceEnd(EndDate, now) <= 1;
}

BOOL openmarket_goods::IsExpiredAt(const TIMESTAMP_STRUCT* pTime) const
{
    return SecondsSinceEnd(EndDate, *pTime) > 1;
}

// sub_4775E0
openmarket_goods* openmarket_goods::New()
{
    openmarket_goods* pGoods = g_OpenMarketGoodsPool.Alloc();
    pGoods->m_byInUse = 1;
    return pGoods;
}

// sub_4775F0
void openmarket_goods::Delete(openmarket_goods** ppGoods)
{
    if (!*ppGoods)
        return;
    if ((*ppGoods)->m_byInUse)
    {
        (*ppGoods)->m_byInUse = 0;
        g_OpenMarketGoodsPool.Free(*ppGoods);
    }
    *ppGoods = NULL;
}

void OpenMarket_ToTimestamp(TIMESTAMP_STRUCT* pStamp, CDateTime* pTime)
{
    pStamp->year = (SQLSMALLINT)pTime->GetYear();
    pStamp->month = (SQLUSMALLINT)pTime->GetMonth();
    pStamp->day = (SQLUSMALLINT)pTime->GetDay();
    pStamp->hour = (SQLUSMALLINT)pTime->GetHour();
    pStamp->minute = (SQLUSMALLINT)pTime->GetMinute();
    pStamp->second = (SQLUSMALLINT)pTime->GetSecond();
    pStamp->fraction = 0;
}

// ---------------------------------------------------------------------------------------------
// OpenMarketContext

OpenMarketContext::OpenMarketContext()
{
    Clear();
}

void OpenMarketContext::Release()
{
    if (m_byInUse)
    {
        m_byInUse = 0;
        g_OpenMarketContextPool.Free(this);
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
              "OpenMarketContext");
    BSAssertFail();
}

void OpenMarketContext::Clear()
{
    m_byPage = 0;
    for (GoodsVector::iterator it = m_vecGoods.begin(); it != m_vecGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (pGoods)
        {
            pGoods->Reset();
            openmarket_goods::Delete(&pGoods);
        }
    }
    m_vecGoods.clear();
}

openmarket_goods* OpenMarketContext::FindItem(const std::string& strCharName, int nPersnalID)
{
    for (GoodsVector::iterator it = m_vecGoods.begin(); it != m_vecGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (nPersnalID != pGoods->PersnalID)
            continue;
        const char* pszGoods = pGoods->CharName16.c_str();
        const char* pszName = strCharName.c_str();
        if (CompareStringA(0x400, 0, pszName, lstrlenA(pszName), pszGoods,
                           lstrlenA(pszGoods)) == CSTR_EQUAL)
            return *it;
    }
    return NULL;
}

BOOL OpenMarketContext::EraseItem(int nPersnalID, const std::string& strCharName)
{
    GoodsVector::iterator it = m_vecGoods.begin();
    for (; it != m_vecGoods.end(); ++it)
    {
        if (nPersnalID == (*it)->PersnalID)
            break;
    }
    if (it == m_vecGoods.end())
        return FALSE;

    const char* pszGoods = (*it)->CharName16.c_str();
    const char* pszName = strCharName.c_str();
    if (CompareStringA(0x400, 0, pszName, lstrlenA(pszName), pszGoods,
                       lstrlenA(pszGoods)) != CSTR_EQUAL)
    {
        openmarket_goods* pGoods = *it;
        LogPrintf(0x2000001,
                  "##%s %d## Invalid charname goods! [JID:%d] [PersnalID:%d] [CharName:%s] [Req "
                  "CharName:%s]",
                  "OpenMarketContext::EraseItem", 235, pGoods->JID, pGoods->PersnalID,
                  pGoods->CharName16.c_str(), pszName);
        return FALSE;
    }

    openmarket_goods* pGoods = *it;
    if (!pGoods)
        return FALSE;
    pGoods->Reset();
    openmarket_goods::Delete(&pGoods);
    m_vecGoods.erase(it);
    return TRUE;
}

OpenMarketContext* OpenMarketContext::Alloc()
{
    OpenMarketContext* pContext = g_OpenMarketContextPool.Alloc();
    pContext->m_byInUse = 1;
    return pContext;
}

void OpenMarketContext::ReleaseContext(OpenMarketContext** ppContext)
{
    if (!*ppContext)
        return;
    if ((*ppContext)->m_byInUse)
    {
        (*ppContext)->m_byInUse = 0;
        g_OpenMarketContextPool.Free(*ppContext);
    }
    *ppContext = NULL;
}

// ---------------------------------------------------------------------------------------------
// COpenMarketAgent

COpenMarketAgent::~COpenMarketAgent()
{
    Clear();
}

void COpenMarketAgent::Clear()
{
    for (GoodsList::iterator it = m_listGoods.begin(); it != m_listGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (pGoods)
        {
            pGoods->Reset();
            openmarket_goods::Delete(&pGoods);
        }
    }
    m_listGoods.clear();
}

openmarket_goods* COpenMarketAgent::AddGoods(CGObjPC* pPC, const CInstanceOpenMarket* pRecord)
{
    openmarket_goods* pGoods = openmarket_goods::New();
    if (!pGoods)
        return NULL;
    pGoods->CopyFromRecord(pPC, pRecord);
    m_listGoods.push_back(pGoods);
    return pGoods;
}

BYTE COpenMarketAgent::CalcFreeSlots(CGObjPC* pPC)
{
    DWORD dwCount = (DWORD)m_listGoods.size();
    DWORD dwLimit = 10;
    CTimedJob* pEntry = pPC->vf374()->FindByCategory(TIMED_JOB_OPEN_MARKET_TICKET);
    if (pEntry)
        dwLimit = pEntry->GetRecord()->GetData1() + 10;
    if (dwCount >= dwLimit)
        return 0;
    DWORD dwPage = 10 * (dwCount / 10);
    if (!dwPage)
        return (BYTE)(10 - dwCount);
    return (BYTE)(dwPage - dwCount + 10);
}

openmarket_goods* COpenMarketAgent::FindGoods(int nPersnalID)
{
    for (GoodsList::iterator it = m_listGoods.begin(); it != m_listGoods.end(); ++it)
    {
        if ((*it)->PersnalID == nPersnalID)
            return *it;
    }
    return NULL;
}

BOOL COpenMarketAgent::RemoveGoods(int nPersnalID)
{
    GoodsList::iterator it = m_listGoods.begin();
    for (; it != m_listGoods.end(); ++it)
    {
        if ((*it)->PersnalID == nPersnalID)
            break;
    }
    if (it == m_listGoods.end())
        return FALSE;
    openmarket_goods* pGoods = *it;
    openmarket_goods::Delete(&pGoods);
    m_listGoods.erase(it);
    return TRUE;
}

BOOL COpenMarketAgent::RegisterGoods(CGObjPC* pPC, openmarket_goods* pGoods)
{
    LONG lExtra = 0;
    int nUseCash = 0;
    CTimedJob* pEntry = pPC->vf374()->FindByCategory(TIMED_JOB_OPEN_MARKET_TICKET);
    if (pEntry)
    {
        lExtra = pEntry->GetRecord()->GetData2();
        nUseCash = pEntry->GetRecord()->GetJobID();
    }
    pGoods->UseCash = nUseCash;
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    pGoods->SellFee = g_pOpenMarketMgr->CalcSellFee(pPC, pGoods->Price);
    CTimeSpan span(0, 0, 0, lExtra + OPEN_MARKET_SALE_SECONDS);
    CDateTime now = CDateTime::GetCurrent();
    // Both stamps are the inlined sub_47EC50.
    OpenMarket_ToTimestamp(&pGoods->RegDate, &now);
    now += span;
    OpenMarket_ToTimestamp(&pGoods->EndDate, &now);
    pGoods->SetStatus(0);
    m_listGoods.push_back(pGoods);
    return TRUE;
}

BOOL COpenMarketAgent::PutonGoods(GoodsList* pGoods, CGObjPC* pPC)
{
    CGStorage* pInventory = (CGStorage*)pPC->GetInventory();
    for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
    {
        CGItem* pItem = pInventory->GetItem((*it)->m_bySlot);
        if (!pItem)
            return FALSE;
        (*it)->JID = GObj_Cast(pPC)->GetJID();
        (*it)->m_dwSellerCharID = pPC->GetCharID();
        if (!RegisterGoods(pPC, *it))
            return FALSE;
        BOOL bEquipment = GObj_Cast(pItem)->IsEquip() == 1;
        (*it)->ItemID = GObj_Cast(pItem)->GetID64();
        (*it)->Serial64 = pItem->GetSerial();
        (*it)->ItemClass = (BYTE)pItem->GetDegree();
        if (bEquipment)
            pItem->GetText(8, &(*it)->m_strItemText);
        pInventory->PopItem((*it)->m_bySlot);
        GetSingleton_CGame()->RemoveObject((CGObj*)pItem);
    }
    return TRUE;
}

WORD COpenMarketAgent::PutoutItemWithDBIDX(CGObjPC* pPC, DWORD dwPersnalID, GoodsList* pOut)
{
    BYTE bySlot = ((CGStorage*)pPC->GetInventory())->FindFirstEmptySlot(13);
    if (bySlot == 0xFF)
        return 0x700E;
    GoodsList::iterator it = std::find_if(m_listGoods.begin(), m_listGoods.end(),
                                          GoodsHasPersnalID(dwPersnalID));
    if (it == m_listGoods.end())
        return 3;
    if (!*it)
    {
        // The JID of the player and the requested PersnalID (the entry has none).
        LogPrintf(0x2000001, "##%s %d## Put out requested item is null. [JID:%d] [PersnalID:%d]",
                  "COpenMarketAgent::PutoutItemWithDBIDX", 416, GObj_Cast(pPC)->GetJID(),
                  dwPersnalID);
        return 2;
    }
    if ((*it)->Status && (*it)->Status != 2)
        return 0x7020;
    if (!IsValidDBValue((*it)->ItemID))
    {
        LogPrintf(0x2000001, "##%s %d## Put out requested item db id is invalid value(%I64d)",
                  "COpenMarketAgent::PutoutItemWithDBIDX", 429, (*it)->ItemID);
        return 3;
    }
    if (!IsValidDBValue((*it)->Serial64))
    {
        LogPrintf(0x2000001, "##%s %d## Put out requested item serial is invalid value(%I64d)",
                  "COpenMarketAgent::PutoutItemWithDBIDX", 435, (*it)->Serial64);
        return 3;
    }
    (*it)->m_bySlot = bySlot;
    pOut->push_back(*it);
    m_listGoods.erase(it);
    return 1;
}

WORD COpenMarketAgent::PutoutItemOverTime(CGObjPC* pPC, GoodsList* pOut)
{
    // Read and not used.
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    BYTE byFrom = 13;
    GoodsList::iterator it = m_listGoods.begin();
    while (it != m_listGoods.end())
    {
        openmarket_goods* pGoods = *it;
        if (!pGoods)
        {
            // The JID of the player; the entry has no PersnalID (0).
            LogPrintf(0x2000001,
                      "##%s %d## Put out requested item is null. [JID:%d] [PersnalID:%d]",
                      "COpenMarketAgent::PutoutItemOverTime", 468, GObj_Cast(pPC)->GetJID(), 0);
            return 2;
        }
        if (pGoods->Status != 2)
        {
            ++it;
            continue;
        }
        if (!IsValidDBValue(pGoods->ItemID))
        {
            DWORD dwJID = GObj_Cast(pPC)->GetJID();
            LogPrintf(0x2000001,
                      "##%s %d## Put out requested item db id is invalid value(%I64d) / "
                      "PersnalID(%d) / status(%d) / JID(%d)",
                      "COpenMarketAgent::PutoutItemOverTime", 486, pGoods->ItemID,
                      pGoods->PersnalID, pGoods->Status, dwJID);
            return 2;
        }
        if (!IsValidDBValue(pGoods->Serial64))
        {
            DWORD dwJID = GObj_Cast(pPC)->GetJID();
            LogPrintf(0x2000001,
                      "##%s %d## Put out requested item serial is invalid value(%I64d) / "
                      "PersnalID(%d) / status(%d) / JID(%d)",
                      "COpenMarketAgent::PutoutItemOverTime", 493, pGoods->Serial64,
                      pGoods->PersnalID, pGoods->Status, dwJID);
            return 2;
        }
        BYTE bySlot = ((CGStorage*)pPC->GetInventory())->FindFirstEmptySlot(byFrom);
        if (bySlot == 0xFF)
            return 1;
        pGoods->m_bySlot = bySlot;
        byFrom = (BYTE)(bySlot + 1);
        pOut->push_back(pGoods);
        it = m_listGoods.erase(it);
    }
    return 1;
}

BOOL COpenMarketAgent::OnServiceEnded(GoodsList* pOut, DWORD dwServiceRefID)
{
    const BYTE* pRef = (const BYTE*)GetSingleton_CGameReferenceData()->FindRefObj(dwServiceRefID);
    if (!pRef)
        return FALSE;
    // Not in the original (fix, GS-4131): the extra time of the ticket (Params[2], the Data2 that
    // RegisterGoods adds), only off the goods on sale registered with it. Original (0x478828,
    // 0x478896): Params[1] (+0x2C0, the number of lots) off every goods on sale and off every
    // goods of the ticket, bought or expired ones included.
    CTimeSpan spanService(0, 0, 0, reinterpret_cast<const RefObjItem*>(pRef)->Params[2].Param);
    CTimeSpan spanKeep(0, 0, 0, OPEN_MARKET_KEEP_SECONDS);
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    for (GoodsList::iterator it = m_listGoods.begin(); it != m_listGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (!pGoods)
            return FALSE;
        if (pGoods->Status || dwServiceRefID != (DWORD)pGoods->UseCash)
            continue;
        CDateTime dtEnd(pGoods->EndDate.year, pGoods->EndDate.month, pGoods->EndDate.day,
                        pGoods->EndDate.hour, pGoods->EndDate.minute, pGoods->EndDate.second);
        dtEnd -= spanService;
        // Inlined sub_47EC50.
        OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
        if (pGoods->IsExpiredAt(&now) == TRUE)
        {
            dtEnd += spanKeep;
            OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
            pGoods->SetStatus(2);
        }
        pOut->push_back(pGoods);
    }
    return TRUE;
}

BOOL COpenMarketAgent::CheckExpired(GoodsList* pOut)
{
    CTimeSpan spanKeep(0, 0, 0, OPEN_MARKET_KEEP_SECONDS);
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    GoodsList::iterator it = m_listGoods.begin();
    while (it != m_listGoods.end())
    {
        openmarket_goods* pGoods = *it;
        if (!pGoods)
            return FALSE;
        BYTE byStatus = pGoods->Status;
        if (!byStatus)
        {
            if (pGoods->IsExpiredAt(&now) == TRUE)
            {
                CDateTime dtEnd(pGoods->EndDate.year, pGoods->EndDate.month,
                                pGoods->EndDate.day, pGoods->EndDate.hour,
                                pGoods->EndDate.minute, pGoods->EndDate.second);
                dtEnd += spanKeep;
                // Inlined sub_47EC50.
                OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
                pGoods->SetStatus(2);
                pOut->push_back(pGoods);
            }
        }
        else if ((byStatus == 2 || byStatus == 1) && pGoods->IsExpiredAt(&now) == TRUE)
        {
            pGoods->SetStatus(0xFF);
            pOut->push_back(pGoods);
            it = m_listGoods.erase(it);
            continue;
        }
        ++it;
    }
    return TRUE;
}

WORD COpenMarketAgent::ReceiptGoods(DWORD dwPersnalID, __int64* pnGold, GoodsList* pOut)
{
    GoodsList::iterator it = m_listGoods.begin();
    for (; it != m_listGoods.end(); ++it)
    {
        if ((DWORD)(*it)->PersnalID == dwPersnalID)
            break;
    }
    if (it == m_listGoods.end())
        return 0x701E;
    openmarket_goods* pGoods = *it;
    if (!pGoods)
        return 2;
    switch (pGoods->Status)
    {
    case 1:
        pGoods->SetStatus(0xFF);
        *pnGold += pGoods->Deposit - pGoods->SellFee + pGoods->Price;
        pOut->push_back(pGoods);
        return 1;
    case 0xFF:
        return 0x701E;
    default:
        return 2;
    }
}

// ---------------------------------------------------------------------------------------------
// The services of the player

CTimedJob* CTimedJobManager::FindByCategory(BYTE byCategory)
{
    std::set<CTimedJob*>& set = m_setJobs;
    for (std::set<CTimedJob*>::iterator it = set.begin(); it != set.end(); ++it)
    {
        CTimedJob* pEntry = *it;
        if (pEntry->GetRecord()->GetCategory() == byCategory)
            return pEntry;
    }
    return NULL;
}
