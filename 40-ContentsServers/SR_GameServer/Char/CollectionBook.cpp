#include "CollectionBook.h"

#include <string.h>
#include <list>
#include <map>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/RefData/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/RefData/TableKeeper.h"           // CDBObjectList_DetachAndClear
#include "SR_GameServer/AsyncQuery/AsyncQuery_CollectionBook.h"
#include "SR_GameServer/Item/InstanceItem.h"             // GameDBJob_Post
#include "SR_GameServer/Event/EventHandlers.h"
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameReferenceData
#include "SR_GameServer/GameWorld/GameWorldExtern.h"         // CGObjPC::Disconnect
#include "SR_GameServer/Object/GObjPC.h"

#include "ServerCommon/RefData/RefDataObj.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/Object/GObjPCTokenMap.h"

namespace
{

// ---------------------------------------------------------------------------------------------
// PC_BLOCK_22C0: the collection book of the player


const int COLLECTION_BOOK_DISCONNECT_REASON = 4;

const unsigned int TABLE_COLLECTION_BOOK    = 0x37;

}  // namespace

// Obj::ZeroFirstDword
DWORD* CollectionBookValue_Init(DWORD* pValue)
{
    *pValue = 0;
    return pValue;
}

// sThemeData::vf00 (chunk 96)
void sThemeData::Release()
{
    PoolObject_Release(this, "sThemeData");
}

// sub_69E0A0 (chunk 96)
void sThemeData::Clear()
{
    m_dwThemeID = 0;
    m_nItemCount = 0;
    m_vecSlotBits.clear();
}

// 0x69ED80
void sThemeData::SetSlot(DWORD dwSlot)
{
    DWORD dwBit = dwSlot - 1;
    m_vecSlotBits.at(dwBit >> 5) |= 1 << (dwBit & 0x1F);
}

// sub_69E030
BOOL sThemeData::Init(DWORD dwThemeID)
{
    RefCollectionBookTheme* pRefTheme =
        GameReferenceData_FindCollectionBookThemeByID(GetSingleton_CGameReferenceData(), dwThemeID);
    if (!pRefTheme)
    {
        LogPrintf(0x2000001, "Can't find RefCollectionBook_Theme ID : %u", dwThemeID);
        return FALSE;
    }
    m_dwThemeID = pRefTheme->ID;
    DWORD dwWords = pRefTheme->CompleteNum >> 5;
    if (pRefTheme->CompleteNum & 0x1F)
        ++dwWords;
    DWORD dwZero;
    m_vecSlotBits.resize(dwWords, *CollectionBookValue_Init(&dwZero));
    return TRUE;
}

// sub_69E0B0
PC_BLOCK_22C0::PC_BLOCK_22C0()
{
    m_pOwner = NULL;
    m_mapTheme.clear();
}

// sub_69E190
PC_BLOCK_22C0::~PC_BLOCK_22C0()
{
    Release();
}

// sub_69E1F0
BOOL PC_BLOCK_22C0::Init(CGObjPC* pOwner, std::list<CDBRecord*>* pList)
{
    if (!pOwner)
        return FALSE;
    m_pOwner = pOwner;
    return Load(pList);
}

// sub_69E2D0
BOOL PC_BLOCK_22C0::Load(std::list<CDBRecord*>* pList)
{
    for (std::list<CDBRecord*>::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CInstanceCollectionBook* pRecord = (CInstanceCollectionBook*)*it;
        if (!pRecord)
        {
            LogPrintf(0x2000001, "pInstanceCB is NULL!!!");
            return FALSE;
        }
        RefCollectionBookTheme* pRefTheme = GameReferenceData_FindCollectionBookThemeByID(
            GetSingleton_CGameReferenceData(), (DWORD)pRecord->ThemeID);
        if (!pRefTheme)
        {
            LogPrintf(0x1000000,
                      "Can't find ReferenceData. Why have this CollectionBook_Theme ID? "
                      "ThemeID : %u, Character : %s",
                      pRecord->ThemeID, m_pOwner->GetCharName());
            continue;
        }

        sThemeData* pTheme;
        CollectionBookThemeMap::iterator itTheme = m_mapTheme.find((DWORD)pRecord->ThemeID);
        if (itTheme == m_mapTheme.end())
        {
            pTheme = PoolObject_Alloc<sThemeData>();
            if (!pTheme->Init((DWORD)pRecord->ThemeID))
            {
                pTheme->Release();
                LogPrintf(0x2000001, "Failed insert new sThemeData!!!");
                return FALSE;
            }
            m_mapTheme.insert(CollectionBookThemeMap::value_type((DWORD)pRecord->ThemeID, pTheme));
        }
        else
        {
            pTheme = itTheme->second;
        }

        if ((DWORD)pRecord->SlotIndex <= pRefTheme->CompleteNum)
        {
            pTheme->SetSlot((DWORD)pRecord->SlotIndex);
            ++pTheme->m_nItemCount;
        }
        else
        {
            LogPrintf(0x1000000,
                      "SlotIndex is larger than ReferenceData. Why have this Data? ThemeID : %u, "
                      "SlotIndex : %u Character : %s",
                      pRecord->ThemeID, pRecord->SlotIndex, m_pOwner->GetCharName());
        }
    }

    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_COLLECTION_BOOK);
    if (pTable)
        CDBObjectList_DetachAndClear(pList, pTable);
    return TRUE;
}

// sub_69E210
void PC_BLOCK_22C0::Release()
{
    m_pOwner = NULL;
    for (CollectionBookThemeMap::iterator it = m_mapTheme.begin(); it != m_mapTheme.end(); ++it)
    {
        if (it->second)
            it->second->Release();
    }
    m_mapTheme.clear();
}

// sub_69E530
void PC_BLOCK_22C0::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode != 1)
    {
        BSAssertFail();
        return;
    }
    pStream->Write<DWORD>((DWORD)m_mapTheme.size());
    for (CollectionBookThemeMap::iterator it = m_mapTheme.begin(); it != m_mapTheme.end(); ++it)
    {
        sThemeData* pTheme = it->second;
        if (!pTheme)
        {
            LogPrintf(0x2000001, "ThemeData is NULL! ThemeID : %u, Character : %s", it->first,
                      m_pOwner->GetCharName());
            BSAssertFail();
            m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
            return;
        }
        if (pTheme->m_vecSlotBits.empty())
        {
            LogPrintf(0x2000001, "Size of SlotData is 0! ThemeID : %u, Character : %s", it->first,
                      m_pOwner->GetCharName());
            BSAssertFail();
            m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
            return;
        }
        for (DWORD i = 0; i < pTheme->m_vecSlotBits.size(); ++i)
        {
            if (!pTheme->m_vecSlotBits[i])
                continue;
            DWORD dwBits = pTheme->m_vecSlotBits.at(i);
            pStream->Write<DWORD>(it->first);
            pStream->Write<DWORD>(i);
            pStream->Write<DWORD>(dwBits);
        }
    }
}

// sub_69E790
BOOL PC_BLOCK_22C0::RegisterItem(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const RefCollectionBookItem* pRefItem = (const RefCollectionBookItem*)
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    strCodeName.clear();
    if (!pRefItem)
    {
        LogPrintf(0x2000001, "Can't find RefCollectionBook_Item CodeName : %s", pszCodeName);
        return FALSE;
    }

    DWORD dwThemeID = pRefItem->ThemeID;
    DWORD dwSlot = pRefItem->SlotIndex;
    sThemeData* pTheme;
    CollectionBookThemeMap::iterator it = m_mapTheme.find(dwThemeID);
    if (it == m_mapTheme.end())
    {
        pTheme = PoolObject_Alloc<sThemeData>();
        if (pTheme->Init(dwThemeID))
            m_mapTheme.insert(CollectionBookThemeMap::value_type(dwThemeID, pTheme));
        else
            pTheme->Release();      // BUG(GS-2053): and used below all the same
    }
    else
    {
        pTheme = it->second;
        if (!pTheme)
        {
            LogPrintf(0x2000001, "Registered instance CollectionBook_Theme is NULL! ThemeID : %u",
                      dwThemeID);
            m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
            return FALSE;
        }
    }

    if (IsSlotSet(dwSlot, &pTheme->m_vecSlotBits))
        return FALSE;
    pTheme->SetSlot(dwSlot);
    ++pTheme->m_nItemCount;

    AQ_CollectionBook* pJob = AQ_CollectionBook::Alloc();
    if (!pJob->Init(GObj_Cast(m_pOwner)->m_dwGameID, (DWORD)m_pOwner->GetID64(), dwThemeID, dwSlot,
                    pRefItem->ItemCodeName.c_str()))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    return GameDBJob_Post(pJob, 1) != FALSE;
}

// sub_69E9B0
BOOL PC_BLOCK_22C0::IsThemeAccomplishedByName(const char* pszTheme)
{
    std::string strTheme(pszTheme, strlen(pszTheme));
    RefCollectionBookTheme* pRefTheme =
        GameReferenceData_FindCollectionBookTheme(GetSingleton_CGameReferenceData(), strTheme);
    strTheme.clear();
    if (pRefTheme)
        return IsThemeComplete(pRefTheme);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Theme CodeName! : %s", pszTheme);
    return FALSE;
}

// sub_69EAA0
BOOL PC_BLOCK_22C0::IsThemeAccomplished(DWORD dwThemeID)
{
    RefCollectionBookTheme* pRefTheme =
        GameReferenceData_FindCollectionBookThemeByID(GetSingleton_CGameReferenceData(), dwThemeID);
    if (pRefTheme)
        return IsThemeComplete(pRefTheme);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Theme ID! : %u", dwThemeID);
    return FALSE;
}

// sub_69EB00
BOOL PC_BLOCK_22C0::IsItemRegisteredByName(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const RefCollectionBookItem* pRefItem = (const RefCollectionBookItem*)
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    strCodeName.clear();
    if (pRefItem)
        return IsItemSlotRegistered(pRefItem);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Item CodeName! : %s", pszCodeName);
    return FALSE;
}

// sub_69EC00
BOOL PC_BLOCK_22C0::IsItemRegistered(DWORD dwSlot, DWORD dwThemeID)
{
    RefCollectionBookItem* pRefItem = GameReferenceData_FindCollectionBookItem(
        GetSingleton_CGameReferenceData(), dwThemeID, dwSlot);
    if (pRefItem)
        return IsItemSlotRegistered(pRefItem);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Item ThemeID : %u, SlotIndex : %u",
              dwThemeID, dwSlot);
    return FALSE;
}

// sub_69EC50
BOOL PC_BLOCK_22C0::IsThemeComplete(const RefCollectionBookTheme* pRefTheme)
{
    if (!pRefTheme)
    {
        LogPrintf(0x2000001, "RefCollectionBook_Theme is NULL!!");
        return FALSE;
    }
    CollectionBookThemeMap::iterator it = m_mapTheme.find(pRefTheme->ID);
    if (it == m_mapTheme.end())
        return FALSE;
    sThemeData* pTheme = it->second;
    if (!pTheme)
    {
        LogPrintf(0x2000001, "Theme Data is NULL!!");
        return FALSE;
    }
    return pTheme->m_nItemCount == pRefTheme->CompleteNum;
}

// sub_69ECE0
BOOL PC_BLOCK_22C0::IsItemSlotRegistered(const RefCollectionBookItem* pRefItem)
{
    if (!pRefItem)
    {
        LogPrintf(0x2000001, "RefCollectionBook_Item is NULL!!");
        BSAssertFail();
        m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
        return FALSE;
    }
    CollectionBookThemeMap::iterator it = m_mapTheme.find(pRefItem->ThemeID);
    if (it == m_mapTheme.end())
        return FALSE;
    // A NULL theme is not checked here.
    return IsSlotSet(pRefItem->SlotIndex, &it->second->m_vecSlotBits);
}

// sub_69EDC0
BOOL PC_BLOCK_22C0::IsSlotSet(DWORD dwSlot, const std::vector<DWORD>* pvecBits)
{
    DWORD dwWord = (dwSlot - 1) >> 5;
    DWORD dwBit = (dwSlot - 1) & 0x1F;
    if (dwWord + 1 <= pvecBits->size())
        return (pvecBits->at(dwWord) & (1 << dwBit)) != 0;
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Item SlotIndex! CharName : %s",
              m_pOwner->GetCharName());
    BSAssertFail();
    m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
    return FALSE;
}

// sub_6A0C30
RefCollectionBookTheme* GameReferenceData_FindCollectionBookTheme(CGameReferenceData* pRef,
                                                                  const std::string& strName)
{
    CReferenceData::RefCollectionBookThemeMap& map =
        ((CReferenceData*)pRef)->m_mapCollectionBookTheme;
    CReferenceData::RefCollectionBookThemeMap::iterator it = map.find(strName);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_6A0DD0
RefCollectionBookTheme* GameReferenceData_FindCollectionBookThemeByID(CGameReferenceData* pRef,
                                                                      DWORD dwThemeID)
{
    CReferenceData::RefCollectionBookThemeByIDMap& map =
        ((CReferenceData*)pRef)->m_mapCollectionBookThemeByID;
    CReferenceData::RefCollectionBookThemeByIDMap::iterator it = map.find(dwThemeID);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_6A0B30
RefCollectionBookItem* GameReferenceData_FindCollectionBookItem(CGameReferenceData* pRef,
                                                                DWORD dwThemeID, DWORD dwSlot)
{
    RefCollectionBookTheme* pTheme = GameReferenceData_FindCollectionBookThemeByID(pRef, dwThemeID);
    if (!pTheme)
        return NULL;
    if ((DWORD)(pTheme->vecItem.size() - 1) < dwSlot || dwSlot < 1)
        return NULL;
    return pTheme->vecItem.at(dwSlot);
}

// ---------------------------------------------------------------------------------------------
// The pool of the themes (LINKGAP pass; no init function, 500 per block, the name from its
// SetName instance 0x69F6C0).
CChunkAllocatorST<sThemeData> sThemeData::s_Pool(NULL, 0, 500,
    "sThemeData");                                                  // 0xD16BD0, initializer 0x69EFF0
