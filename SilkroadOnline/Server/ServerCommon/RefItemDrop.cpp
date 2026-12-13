#include "ServerCommon/RefDataDrop.h"

#include <math.h>
#include <stdlib.h>

#include <algorithm>
#include <list>
#include <set>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"              // CDBTable::CreateRecord / FreeRecord
#include "ServerCommon/InstanceRecords.h"   // InstanceItem_IsTypeID
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"           // g_pShardDB (the rent info table 0x34)
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "BSNet/NetEngineLog.h"             // NetEngineLog
#include "ServerCommon/RefDataMisc.h"       // RefTID_Is_3_1_13_4
#include "ServerCommon/GameReferenceData.h" // GetSingleton_CGameReferenceData,
                                            // CReferenceData::FindObjByCodeName

// RefItemDrop.cpp: the game server's part of ServerCommon\RefItemDrop.cpp of the original
// (0x71B880 .. 0x7300F0 of SR_GameServer): the draws from the drop class entries, the magic
// options and the white stats of new items. The tables themselves are built in RefDataDrop.cpp.
// What the code needs from the game server is declared in RefDataDrop.h / GameReferenceData.h
// (the game server defines it); this file includes no server header.

// sub_72E140. The body sits in the ShardDB.obj range of the binary (a COMDAT copy of the
// header member; both callers, 0x724120 and 0x7242E0, are in this file). The checked
// iterator's throws (STL_tree_Xinvarg_196) cannot happen.
const RefDropItemAssign* RefDropClassEntry::PickItem() const
{
    if (!dwCount || mapProb.empty())
        return NULL;
    DWORD dwRand = (DWORD)rand() % dwCount;
    std::map<DWORD, RefDropItemAssign>::const_iterator it = mapProb.lower_bound(dwRand);
    if (it == mapProb.end())
    {
        if (mapProb.begin() == mapProb.end())
            return NULL;
        --it;
    }
    return &it->second;
}

// sub_7242E0. The index is tested as a signed int; at() cannot throw inside the size check.
const RefDropItemAssign* RefDropClassEntry::PickFromList(
    const std::vector<RefDropClassEntry>& vecEntry, int nClass)
{
    if (nClass < 0 || vecEntry.empty() || (unsigned int)nClass >= vecEntry.size())
        return NULL;
    const RefDropClassEntry& entry = vecEntry.at(nClass);
    if (entry.mapProb.empty())
        return NULL;
    return entry.PickItem();
}

// sub_72E040 (entry in eax, TypeID pushed; sub_724120): a random item of the TypeID's list of
// mapItem (std::map::find, sub_666520), NULL for an unknown TypeID. rand() % the list size
// (signed); the lists are never empty.
const RefDropItemAssign* RefDropClassEntry::PickItemOfType(DWORD dwTypeID) const
{
    std::map<DWORD, std::vector<RefDropItemAssign*> >::const_iterator it = mapItem.find(dwTypeID);
    if (it == mapItem.end())
        return NULL;
    const std::vector<RefDropItemAssign*>& vecItem = it->second;
    int nCount = (int)vecItem.size();
    unsigned int nIndex = (unsigned int)(rand() % nCount);
    return vecItem.at(nIndex);
}

// sub_724120: the index checks of the fall-back steps are at() (out_of_range for a class that
// steps below 0 inside the first loop, as STL_vector_Xran_250 of the original).
const RefDropItemAssign* RefDropClassSlot::PickItem(int nCountry, int nClass, int nMaxReqLevel,
                                                    int bFallback)
{
    if (nCountry < 0)
    {
        BSAssertFail();
        return NULL;
    }
    if (nCountry >= 3)
    {
        if (nCountry != 3)
        {
            BSAssertFail();
            return NULL;
        }
        nCountry = rand() % 2;
    }
    if (nClass < 0)
        return NULL;
    std::vector<RefDropClassEntry>& vecEntry = aEntry[nCountry];
    if (vecEntry.empty() || (unsigned int)nClass >= vecEntry.size())
        return NULL;
    RefDropClassEntry* pEntry = &vecEntry.at(nClass);
    if (!pEntry->mapProb.size())
    {
        // A step of 0 is no fall-back and the walk stops before the index goes below 0 (the
        // original never ends with step 0 and throws from at() below 0).
        if (bFallback != 1 || nClass <= 0 || !b30)
            return NULL;
        while (nClass > 0)
        {
            if (nClass < (int)b30)
                break;
            nClass -= b30;
            if (vecEntry.at(nClass).mapProb.size())
            {
                pEntry = &vecEntry.at(nClass);
                break;
            }
        }
    }
    if (!pEntry || !pEntry->mapProb.size())
        return NULL;
    // Equipment above the level limit makes the next step draw an item of the same TypeID.
    const RefDropItemAssign* pResult = NULL;
    DWORD dwTypeID = 0;
    if (nClass < 0)
        return NULL;
    for (;;)
    {
        if (vecEntry.at(nClass).mapProb.size())
        {
            RefDropClassEntry& entry = vecEntry.at(nClass);
            if (dwTypeID)
                pResult = entry.PickItemOfType(dwTypeID);
            else
                pResult = entry.PickItem();
            if (!pResult)
                return NULL;
            const RefObjCommon* pItem = pResult->pItem;
            WORD wTypeID = pItem->TypeID;
            if (!InstanceItem_IsTypeID(wTypeID, 1) ||
                (int)pItem->ReqLevel[0].Level <= nMaxReqLevel)
            {
                break;
            }
            dwTypeID = wTypeID;
        }
        nClass -= b30;
        if (nClass < 0)
            break;
    }
    if (pResult && (unsigned int)(rand() % 100) <= pResult->dw08)
        return pResult;
    return NULL;
}

// sub_724330 (level in eax, this pushed; sub_6E46F0 is the map's find): the row of the level;
// rand() % 101 above Prob gives 0. The fraction rand() / 32767.0 is stored as a float; the
// span and GoldMin are loaded as unsigned values (x87, rounded by __ftol2_sse).
int RefMagicOptTables::PickDropGold(DWORD dwLevel)
{
    DropGoldMap::iterator it = m_mapDropGold.find(dwLevel);
    if (it == m_mapDropGold.end() || !it->second)
        return 0;
    const RefDropGold* pRow = it->second;
    if ((DWORD)(rand() % 101) > pRow->Prob)
        return 0;
    float fRand = (float)((double)rand() / 32767.0);
    if (pRow->GoldMax < pRow->GoldMin)
        BSAssertFail();
    return (int)((double)(DWORD)(pRow->GoldMax - pRow->GoldMin) * fRand + (double)pRow->GoldMin);
}

// The two rand() values of the last (rand2 << 15 | rand1) % 1000000 draw (RefDataDrop.h).
int g_nRandLow = 0;

int g_nRandHigh = 0;

// sub_7243E0 (sub_6E46F0 is the map's find; a key with a NULL row counts as missing).
int RefMagicOptTables::GetDropGoldMin(DWORD dwLevel)
{
    DropGoldMap::iterator it = m_mapDropGold.find(dwLevel);
    if (it == m_mapDropGold.end() || !it->second)
        return 0;
    const RefDropGold* pRow = it->second;
    return (int)pRow->GoldMin;
}

// sub_724400: the inlined (rand2 << 15 | rand1) % 1000000 draw (g_nRandLow / g_nRandHigh),
// then the rows in key order: the first row whose Prob is not below the draw gives its Level
// (clamped to 1 .. 8) - 1. A missing row value, a Prob of 1000000 or more before the draw is
// reached and the end of the map give 0.
int RefMagicOptTables::PickDropOptLevel()
{
    g_nRandLow = rand();
    g_nRandHigh = rand();
    DWORD dwDraw = ((DWORD)g_nRandLow | (DWORD)(g_nRandHigh << 15)) % 1000000;
    for (DropOptLevelSelMap::iterator it = m_mapDropOptLevelSel.begin();
         it != m_mapDropOptLevelSel.end(); ++it)
    {
        const RefDropOptLevelSel* pRow = it->second;
        if (!pRow)
            return 0;
        if (dwDraw <= pRow->Prob)
        {
            int nLevel = pRow->Level;
            if (nLevel < 1)
                return 0;
            if (nLevel >= 8)
                nLevel = 8;
            return nLevel - 1;
        }
        if ((double)pRow->Prob >= 1000000.0)
            return 0;
    }
    return 0;
}

// sub_7244F0: the draw's two rand() values are locals (g_nRandLow / g_nRandHigh are not
// written); the rate test is made on floats.
int RefMagicOptTables::PickDropClass(int nSel, DWORD dwKey, float fRate, DWORD dwDivisor)
{
    if (nSel < 0 || nSel >= REF_DROP_CLASS_SEL_COUNT)
        BSAssertFail();
    DropClassSelMap::iterator itSel = m_amapDropClassSel[nSel].find(dwKey);   // sub_6E4810
    if (itSel == m_amapDropClassSel[nSel].end() || !itSel->second)
        return -1;
    const RefDropClassSel* pSel = itSel->second;
    int nLow = rand();
    int nHigh = rand();
    DWORD dwDraw = ((DWORD)(nHigh << 15) | (DWORD)nLow) % (1000000 / dwDivisor);
    float fDiff = (float)(fRate - 1.0);
    fDiff = (float)fabs(fDiff);
    DWORD dwValue;
    // 0x724579: an unordered rate also keeps the unscaled draw.
    if (fDiff > 0.000001f)
        dwValue = (DWORD)(__int64)((double)(int)dwDraw / fRate);
    else
        dwValue = dwDraw;
    RefDropClassSel::const_iterator it = pSel->lower_bound(dwValue);  // STL_tree_LowerBound_26
    if (it == pSel->end())
        return -1;
    return (int)it->second;
}

// sub_72DF10 (group in eax, object in ecx, kind pushed; sub_7245C0, sub_725990, sub_726900,
// sub_726A70)
const RefCustomizingReservedItemDropEntry* RefObjChar::FindCustomizingDrop(int nGroup,
                                                                           BYTE byKind) const
{
    if ((unsigned int)nGroup >= REF_CUSTOMIZING_DROP_GROUP_COUNT)
        return NULL;
    const RefObjCustomizingDropVector& vecDrop = m_avecCustomizingReservedItemDrop[nGroup];
    int nCount = (int)vecDrop.size();
    for (int i = 0; i < nCount; ++i)
    {
        if ((byKind & 0x0F) == vecDrop.at(i).b00)
            return &vecDrop.at(i);
    }
    return NULL;
}

// sub_72DF90 (the same registers): the group has an entry of the kind.
BOOL RefObjChar::HasCustomizingDrop(int nGroup, BYTE byKind) const
{
    if ((unsigned int)nGroup >= REF_CUSTOMIZING_DROP_GROUP_COUNT)
        return FALSE;
    const RefObjCustomizingDropVector& vecDrop = m_avecCustomizingReservedItemDrop[nGroup];
    int nCount = (int)vecDrop.size();
    for (int i = 0; i < nCount; ++i)
    {
        if ((byKind & 0x0F) == vecDrop.at(i).b00)
            return TRUE;
    }
    return FALSE;
}

// sub_72DEE0 (object in ebx, kind pushed): one of the 16 groups has an entry of the kind.
BOOL RefObjChar::HasAnyCustomizingDrop(BYTE byKind) const
{
    for (int nGroup = 0; nGroup < REF_CUSTOMIZING_DROP_GROUP_COUNT; ++nGroup)
    {
        if (HasCustomizingDrop(nGroup, byKind) == TRUE)
            return TRUE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// CRefDropData

// The magic option of one level into the next parameter slot: (value << 32) | the level's ID,
// MagParamNum the slot + 1.
static void RefItemDrop_SetMagicOption(CInstanceItem* pItem, BYTE bySlot, WORD wID,
                                       DWORD dwValue)
{
    if (bySlot >= _countof(pItem->MagParam))
        return;
    pItem->SetMagParam(bySlot, ((__int64)dwValue << 32) | wID);
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum, (BYTE)(bySlot + 1),
                       5);
}

// sub_724A00
void CRefDropData::AddAssignedItemDrop(RefMagicOptTables* pTables, CDBTable* pItemTable,
                                       const RefObjChar* pMonster, CDBRecordList* pList,
                                       unsigned int nMax)
{
    const RefObjAssignedDropVector& vecDrop = pMonster->m_vecAssignedItemDrop;
    int nEntries = (int)vecDrop.size();
    for (int i = 0; i < nEntries; ++i)
    {
        const RefMonsterAssignedItemDropEntry& entry = vecDrop.at(i);
        if (!entry.RefItemID || entry.DropAmountMin > entry.DropAmountMax)
            continue;
        int nDraws = entry.DropAmountMin + rand() % (entry.DropAmountMax - entry.DropAmountMin + 1);
        for (int nDraw = 0; nDraw < nDraws; ++nDraw)
        {
            if (pList->size() >= nMax)
                break;
            g_nRandLow = rand();
            g_nRandHigh = rand();
            DWORD dwDraw = ((DWORD)g_nRandLow | (DWORD)(g_nRandHigh << 15)) % 1000000;
            if (entry.DropRatio * 1000000.0 < (double)dwDraw)
                continue;

            CInstanceItem* pItem = (CInstanceItem*)pItemTable->CreateRecord();
            if (!pItem)
            {
                BSAssertFail();
                continue;
            }
            pItem->InitData();
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID,
                               (int)entry.RefItemID, 0);
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, 1, 2);
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel,
                               entry.OptLevel, 3);

            for (unsigned int nOpt = 0; nOpt < entry.vecMagicOptID.size(); ++nOpt)
            {
                if (!entry.vecMagicOptID.at(nOpt))
                    continue;
                const RefMagicOptLevel* pLevel =
                    pTables->FindMagicOptLevelEntry(entry.vecMagicOptID.at(nOpt));
                if (!pLevel)
                {
                    BSAssertFail();
                    continue;
                }
                RefItemDrop_SetMagicOption(pItem, pItem->MagParamNum, pLevel->ID,
                                           entry.vecMagicOptValue.at(nOpt));
            }

            if (entry.pRentItem)
            {
                if (!g_pShardDB ||
                    !pItem->CreatePackedRentInfo(g_pShardDB->GetTable(0x34), entry.pRentItem))
                {
                    LogPrintf(0x2000000,
                              "###%s%s%d### Insert RentItemData Fail!(RefMonID:%d,RefItemID:%d)",
                              "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\RefItemDrop.cpp",
                              "CRefDropData::AddAssignedItemDrop", 675, pMonster->ID,
                              entry.RefItemID);
                    // A rental without its companion record must not become a permanent drop.
                    pItemTable->FreeRecord(pItem);
                    continue;
                }
            }
            pItem->m_qwDirty = 0;
            pList->push_back(pItem);
        }
    }
}

// sub_726900
int CRefDropData::SetDropGold(const RefObjChar* pMonster, DWORD dwLevel, BYTE byKind,
                              RefMagicOptTables* pTables, CInstanceItem* pItem)
{
    int nGold = pTables->PickDropGold(dwLevel);
    if (nGold <= 0)
        return 0;
    switch (byKind >> 4)
    {
    case 0:
        nGold = (int)(double)nGold;
        break;
    case 1:
        nGold = (int)((double)nGold * 9.0);
        break;
    default:
        BSAssertFail();
        break;
    }
    BYTE byRarity = byKind & 0x0F;
    if (byRarity == 7)
        nGold *= 4;
    if (pMonster->HasAnyCustomizingDrop(byKind) == TRUE)
    {
        if (pMonster->HasCustomizingDrop(11, byKind) == TRUE)
        {
            const RefCustomizingReservedItemDropEntry* pEntry =
                pMonster->FindCustomizingDrop(11, byKind);
            if (pEntry)
                nGold *= (int)pEntry->adw0C[0];
            if (!nGold)
                return 0;
        }
    }
    else if (byRarity == 3 || byRarity == 8)
    {
        nGold *= 30;
    }
    else if (byRarity == 4)
    {
        nGold *= 4;
    }

    int nSize;
    if (nGold >= 10000)
        nSize = 3;
    else if (nGold >= 1000)
        nSize = 2;
    else
        nSize = 1;
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID, nSize, 0);
    if (nGold >= 0x7FFFFFFF)
        BSAssertFail();
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, nGold, 2);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The monster drop chain (chunk 105; the generator of CGObjMob::CreateInventory and its steps)

namespace
{

const char s_szRefItemDropLine713[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\RefItemDrop.cpp(713) : ";
const char s_szRefItemDropLine813[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\RefItemDrop.cpp(813) : ";

// The four reinforce recipes of the unique and customizing drops (a local array of strings in
// both bodies).
const char* const s_apszReinforceRecipe[4] =
{
    "ITEM_ETC_ARCHEMY_REINFORCE_RECIPE_WEAPON_B",
    "ITEM_ETC_ARCHEMY_REINFORCE_RECIPE_SHIELD_B",
    "ITEM_ETC_ARCHEMY_REINFORCE_RECIPE_ARMOR_B",
    "ITEM_ETC_ARCHEMY_REINFORCE_RECIPE_ACCESSARY_B",
};

inline BOOL RefItemDrop_IsEquip(WORD wTypeID)
{
    return InstanceItem_IsTypeID(wTypeID, 1);
}

// CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE) == CSTR_EQUAL of the code name
// (inline in sub_726020).
inline BOOL RefItemDrop_IsCodeName(const RefObjCommon* pObj, const char* pszName)
{
    const char* pszCode = pObj->CodeName128.c_str();
    return CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszCode, lstrlenA(pszCode),
                          pszName, lstrlenA(pszName)) == CSTR_EQUAL;
}

// The DWORD at +0x10 of a magic option descriptor (read without a virtual call; m_dwValue of
// the single value / range descriptors): the percentage MATTR_NOT_REPARABLE adds to Data.
inline DWORD RefItemDrop_GetDescValue(const mfunc_desc* pDesc)
{
    return static_cast<const mfunc_single_value*>(pDesc)->m_dwValue;
}

// Data + Data * nPercent / 100 (both loaded as unsigned values; a negative share becomes 0).
inline void RefItemDrop_AddDataPercent(CInstanceItem* pItem, DWORD dwPercent)
{
    int nData = pItem->Data;
    int nAdd = (int)((double)dwPercent / 100.0 * (double)(DWORD)nData);
    if (nAdd < 0)
        nAdd = 0;
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, nData + nAdd, 2);
}

// The columns of a new item that is not equipment (sub_724E30 / sub_726A70): variance, magic
// parameter count and plus 0, ID64 0 (no update group).
inline void RefItemDrop_ClearItemColumns(CInstanceItem* pItem)
{
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Variance, (__int64)0, 4);
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum, (BYTE)0, 5);
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel, (BYTE)0, 3);
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->ID64, (__int64)0, 0);
}

// A new record of the reference object with Data 1 (sub_725990 cases 6 / 10, sub_726020):
// RefItemID without update group; the dirty bits are not cleared.
inline CInstanceItem* RefItemDrop_NewItem(CDBTable* pItemTable, const RefObjCommon* pObj)
{
    CInstanceItem* pItem = (CInstanceItem*)pItemTable->CreateRecord();
    pItem->InitData();
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID, pObj->ID, 0);
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, 1, 2);
    return pItem;
}

}  // namespace

// sub_7245C0
void CRefDropData::GenerateMonsterDrops(const RefObjChar* pMonster, RefMagicOptTables* pTables,
                                        CDBTable* pItemTable, BYTE byKind, CDBRecordList* pList,
                                        float fRatio)
{
    if (!pItemTable)
        BSAssertFail();
    DWORD dwLevel = pMonster->Lvl;
    int nCountry = pMonster->Country;
    unsigned int nMax;
    int nRounds;
    switch (byKind & 0x0F)
    {
    case 1:
        nMax = 9;
        nRounds = 2;
        break;
    case 3:
        nMax = Util_StrCmpNoCase(pMonster->CodeName128.c_str(), "MOB_RM_ROC") != 0 ? 60 : 250;
        nRounds = 10;
        break;
    case 4:
        nMax = 30;
        nRounds = 5;
        break;
    case 5:
        nMax = 60;
        nRounds = 60;
        break;
    case 6:
        nMax = 20;
        nRounds = 4;
        break;
    case 7:
        nMax = 30;
        nRounds = 8;
        break;
    case 8:
        nMax = 60;
        nRounds = 10;
        break;
    default:
        nMax = 8;
        nRounds = 1;
        break;
    }
    const RefCustomizingReservedItemDropEntry* pEntry = NULL;
    BOOL bEntry = FALSE;
    if (pMonster->HasCustomizingDrop(11, byKind) == TRUE)
    {
        pEntry = pMonster->FindCustomizingDrop(11, byKind);
        bEntry = TRUE;
    }
    else if (pMonster->HasCustomizingDrop(12, byKind) == TRUE)
    {
        pEntry = pMonster->FindCustomizingDrop(12, byKind);
        bEntry = TRUE;
    }
    if (bEntry && pEntry)
        nRounds = (int)pEntry->adw0C[1];

    if (pMonster->HasAnyCustomizingDrop(byKind) == TRUE)
    {
        AddCustomizingDrops(pList, pMonster, pTables, pItemTable, byKind, nMax);
    }
    else if ((byKind & 0x0F) == 3 || (byKind & 0x0F) == 8)
    {
        AddUniqueDrops(pItemTable, pList, pTables, pMonster);
    }
    AddRndItemDrops(pTables, pItemTable, pMonster, pList, nMax);
    AddAssignedItemDrop(pTables, pItemTable, pMonster, pList, nMax);

    // The count is taken once; the draws below count their own items.
    unsigned int nCount = (unsigned int)pList->size();
    for (int nRound = 0; nRound < nRounds; ++nRound)
    {
        for (int nDraw = 0; nDraw < 8; ++nDraw)
        {
            if (nCount >= nMax)
                return;
            CInstanceItem* pItem = (CInstanceItem*)pItemTable->CreateRecord();
            if (!pItem)
                BSAssertFail();
            pItem->InitData();
            int nResult;
            switch (nDraw)
            {
            case 0:
                nResult = SetDropGold(pMonster, dwLevel, byKind, pTables, pItem);
                break;
            case 1:
                nResult = DrawClassItem(pTables, 0, byKind, dwLevel, nCountry, pItem, pMonster,
                                        fRatio);
                break;
            case 2:
                nResult = DrawClassItem(pTables, 2, byKind, dwLevel, nCountry, pItem, pMonster,
                                        fRatio);
                break;
            case 3:
                nResult = DrawClassItem(pTables, 3, byKind, dwLevel, nCountry, pItem, pMonster,
                                        fRatio);
                break;
            case 4:
                nResult = DrawClassItem(pTables, 6, byKind, dwLevel, nCountry, pItem, pMonster,
                                        fRatio);
                break;
            case 5:
                nResult = DrawClassItem(pTables, 10, byKind, dwLevel, nCountry, pItem, pMonster,
                                        fRatio);
                break;
            case 6:
            {
                int nSel = (rand() % 2 != 0) + 4;
                nResult = DrawClassItem(pTables, nSel, byKind, dwLevel, nCountry, pItem,
                                        pMonster, fRatio);
                break;
            }
            case 7:
            {
                int nSel = (rand() % 2 != 0) + 8;
                nResult = DrawClassItem(pTables, nSel, byKind, dwLevel, nCountry, pItem,
                                        pMonster, fRatio);
                break;
            }
            default:
                nResult = 0;
                break;
            }
            pItem->m_qwDirty = 0;
            if (nResult == 1)
            {
                ++nCount;
                pList->push_back(pItem);
            }
            else
            {
                pItemTable->FreeRecord(pItem);
            }
        }
        if (nCount >= nMax)
            return;
    }
}

// sub_724E30
void CRefDropData::AddRndItemDrops(RefMagicOptTables* pTables, CDBTable* pItemTable,
                                   const RefObjChar* pMonster, CDBRecordList* pList,
                                   unsigned int nMax)
{
    const RefObjRndDropVector& vecDrop = pMonster->m_vecAssignedItemRndDrop;
    unsigned int nEntries = (unsigned int)vecDrop.size();
    // The items still to draw of the previous entry (0 after its loop) count to the limit.
    int nLeft = 0;
    for (unsigned int nEntry = 0; nEntry < nEntries; ++nEntry)
    {
        const RefMonsterAssignedItemRndDropEntry& entry = vecDrop.at(nEntry);
        if ((unsigned int)(nLeft + (int)pList->size()) >= nMax)
        {
            LogPrintf(0x1000000,
                      "Mob inventory is full. Assigned monster item setting was bypass! (%s)",
                      s_szRefItemDropLine713);
            return;
        }
        g_nRandLow = rand();
        g_nRandHigh = rand();
        DWORD dwDraw = ((DWORD)g_nRandLow | (DWORD)(g_nRandHigh << 15)) % 1000000;
        if (entry.f24 * 1000000.0 < (double)dwDraw)
            continue;

        int nMin = entry.DropAmountMin;
        nLeft = nMin + abs(rand()) % (entry.DropAmountMax - nMin + 1);
        std::vector<RefDropItemGroupRow*> vecGroup;
        if (!CReferenceData::GetInstance()->GetDropItemGroup(entry.ItemGroupID, vecGroup))
        {
            LogPrintf(0x2000000, "Invalid DropItemGroupID is used! [DropItemGroupID: %d]",
                      entry.ItemGroupID);
            BSAssertFail();
            return;
        }
        // The indices of the rows not drawn yet (all of them; rows of a b20 1 entry go out
        // when drawn).
        std::vector<BYTE> vecIndex(vecGroup.size(), 0);
        for (unsigned int i = 0; i < vecGroup.size(); ++i)
            vecIndex.at(i) = (BYTE)i;
        // The draws repeat until nLeft items passed SelectRatio (a row of ratio 0 passes only
        // on a draw of 0); a b20 entry stops once every row was drawn.
        while (nLeft > 0 && !vecIndex.empty())
        {
            unsigned int nPick = (DWORD)abs(rand()) % (DWORD)vecIndex.size();
            unsigned int nRow = vecIndex.at(nPick);
            g_nRandLow = rand();
            g_nRandHigh = rand();
            DWORD dwRowDraw = ((DWORD)g_nRandLow | (DWORD)(g_nRandHigh << 15)) % 1000000;
            if (dwRowDraw > (DWORD)(__int64)(vecGroup.at(nRow)->SelectRatio * 1000000.0))
                continue;
            if (entry.b20 == 1)
                vecIndex.erase(std::find(vecIndex.begin(), vecIndex.end(), (BYTE)nRow));
            const RefDropItemGroupRow* pRow = vecGroup.at(nRow);
            const RefObjCommon* pObj =
                CReferenceData::GetInstance()->FindRefObj((int)pRow->RefItemID);
            if (!pObj)
            {
                BSAssertFail();
                continue;
            }
            CInstanceItem* pItem = (CInstanceItem*)pItemTable->CreateRecord();
            pItem->InitData();
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID, pObj->ID, 0);
            WORD wTypeID = pObj->TypeID;
            if (RefItemDrop_IsEquip(wTypeID))
            {
                if (!ItemVariance_Init(NULL, pItem, (const RefObjItem*)pObj))
                {
                    pItemTable->FreeRecord(pItem);
                    continue;
                }
                CReferenceData::RefMagicOptGroupVector vecMagic;
                if (CReferenceData::GetInstance()->GetMagicOptGroup(pRow->RefMagicGroupID,
                                                                     vecMagic) == TRUE)
                {
                    BYTE bySlot = 0;
                    for (unsigned int i = 0; i < vecMagic.size(); ++i)
                    {
                        if (bySlot >= _countof(pItem->MagParam))
                            break;
                        const RefMagicOptGroup* pMagic = vecMagic.at(i);
                        if (pMagic->Type != 1)
                            continue;
                        const RefMagicOptLevel* pLevel =
                            pTables->FindMagicOptLevelEntry((WORD)pMagic->MagicOptID);
                        if (!pLevel)
                        {
                            LogPrintf(0x2000000, "Unregistered MagicOptionID[%d] used! : %s",
                                      pMagic->MagicOptID, s_szRefItemDropLine813);
                            continue;
                        }
                        WORD wID = pLevel->ID;
                        DWORD dwValue = pMagic->CustomValue;
                        if (!dwValue)
                            dwValue = pLevel->pDesc->Random();
                        RefItemDrop_SetMagicOption(pItem, bySlot, wID, dwValue);
                        ++bySlot;
                    }
                }
            }
            else
            {
                if (!InstanceItem_IsTypeID(wTypeID, 3))
                    BSAssertFail();
                RefItemDrop_ClearItemColumns(pItem);
                DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, 1, 2);
            }
            pItem->m_qwDirty = 0;
            pList->push_back(pItem);
            --nLeft;
        }
    }
}

// sub_725600
CInstanceItem* CRefDropData::CreateEquipItem(CDBTable* pItemTable, RefMagicOptTables* pTables,
                                             DWORD dwLevel, int nCountry,
                                             const RefObjCommon** ppRef)
{
    *ppRef = NULL;
    std::map<DWORD, int>::const_iterator itBand = pTables->m_mapLevelBand.lower_bound(dwLevel);
    if (itBand == pTables->m_mapLevelBand.end())
        return NULL;
    const RefDropItemAssign* pAssign =
        pTables->m_aDropClass[0].PickItem(nCountry, itBand->second, (int)dwLevel, 1);
    if (!pAssign)
        return NULL;
    const RefObjCommon* pObj = pAssign->pItem;
    if (!pObj)
        return NULL;
    *ppRef = pObj;
    if (!RefItemDrop_IsEquip(pObj->TypeID))
        BSAssertFail();
    WORD wTypeID = pObj->TypeID;
    if (RefObj_IsAccessoryType(wTypeID))
        return NULL;
    CInstanceItem* pItem = (CInstanceItem*)pItemTable->CreateRecord();
    pItem->InitData();
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID, pObj->ID, 0);
    pItem->ResolveRefObj();
    if (!InitItemOptions(pItem, NULL))
    {
        pItemTable->FreeRecord(pItem);
        return NULL;
    }
    return pItem;
}

// sub_725720
BOOL CRefDropData::InitItemOptions(CInstanceItem* pItem, const ITEM_OPTION_BLOCK* pBlock)
{
    if (!pItem->RefItemID || !pItem->m_pRefObj)
    {
        BSAssertFail();
        return FALSE;
    }
    const RefObjItem* pRef = (const RefObjItem*)pItem->m_pRefObj;
    if (!RefItemDrop_IsEquip(pRef->TypeID))
        return FALSE;
    BYTE byFlags = 0;
    if (pBlock)
        byFlags = (BYTE)pBlock->dwFlags;
    if (byFlags & 4)
    {
        if (!RefObj_IsValidSlotForItem(pRef, pBlock->byOptLevel))
        {
            BSAssertFail();
            return FALSE;
        }
        DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel, pBlock->byOptLevel,
                           3);
    }
    else
    {
        DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel, (BYTE)5, 3);
        for (int i = 0; i < 2; ++i)
        {
            int nLevel = rand() % 5 + 1;
            if (pItem->OptLevel > nLevel)
                DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel, (BYTE)nLevel,
                                   3);
        }
    }
    if (!ItemVariance_Init(pBlock, pItem, pRef))
        return FALSE;
    return AddMagicOptions(pRef, pItem, pBlock) != FALSE;
}

// sub_725820 (__cdecl; sub_725990, sub_726020): the return scroll ITEM_ETC_SCROLL_RETURN_02
// (when it is an item of TypeID2 3) as a new item record of the table (InitData, RefItemID,
// Data 1) at the end of the list. Nothing without the reference object.
void ItemDrop_AddReturnScroll(CDBTable* pTable, CDBRecordList* pList)
{
    const BYTE* pRef;
    {
        std::string strCodeName("ITEM_ETC_SCROLL_RETURN_02");
        pRef = GetSingleton_CGameReferenceData()->FindObjByCodeName(strCodeName);
    }
    if (!pRef)
        return;
    const RefObjCommon* pRefObj = (const RefObjCommon*)pRef;
    WORD wTypeID = pRefObj->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0x0C || (wTypeID & 0x60) != 0x60)
        return;
    CInstanceItem* pItem = static_cast<CInstanceItem*>(pTable->CreateRecord());
    pItem->InitData();
    pItem->SetColumn(&InstanceItemData::RefItemID, pRefObj->ID);
    pItem->SetColumn(&InstanceItemData::Data, 1);
    pList->push_back(pItem);
}

// sub_725990: the counts are DWORD draws (the span modulo as unsigned) tested as int.
void CRefDropData::AddCustomizingDrop(CDBRecordList* pList, const RefObjChar* pMonster,
                                      RefMagicOptTables* pTables, int nGroup,
                                      CDBTable* pItemTable, BYTE byKind)
{
    if (!pMonster || !pMonster->HasAnyCustomizingDrop(byKind) ||
        !pMonster->HasCustomizingDrop(nGroup, byKind))
    {
        return;
    }
    const RefCustomizingReservedItemDropEntry* pEntry =
        pMonster->FindCustomizingDrop(nGroup, byKind);
    if (!pEntry)
        return;
    const DWORD dwMin = pEntry->adw0C[0];
    const DWORD dwSpan = pEntry->adw0C[1] - dwMin + 1;
    DWORD dwLevel = pMonster->Lvl;
    switch (nGroup)
    {
    case 0:
    {
        int nCount = (int)(dwMin + (DWORD)abs(rand()) % dwSpan);
        if (nCount <= 0)
            return;
        for (int n = 0; n < nCount; ++n)
        {
            const RefObjCommon* pRef = NULL;
            CInstanceItem* pItem =
                CreateEquipItem(pItemTable, pTables, dwLevel, pMonster->Country, &pRef);
            if (!pItem)
                continue;
            BOOL bRaised = FALSE;
            // The group-0 entries of kind 4 (copies of the entries).
            const RefObjCustomizingDropVector& vecOpt =
                pMonster->m_avecCustomizingReservedItemDrop[0];
            for (unsigned int i = 0; i < vecOpt.size(); ++i)
            {
                RefCustomizingReservedItemDropEntry opt = vecOpt.at(i);
                if (opt.dw04 != 4 || (DWORD)(rand() % 101) >= opt.adw0C[1])
                    continue;
                BYTE bySlot = pItem->MagParamNum;
                if (bySlot >= _countof(pItem->MagParam))
                    break;
                const RefMagicOptLevel* pLevel =
                    pTables->FindMagicOptLevelEntry((WORD)opt.adw0C[0]);
                if (!pLevel)
                {
                    BSAssertFail();
                    continue;
                }
                const RefMagicOptGroupByName* pGroup = pLevel->pGroup;
                if (pGroup && !Util_StrCmpNoCase(pGroup->MOptName128.c_str(), "MATTR_NOT_REPARABLE"))
                {
                    if (pRef && RefObj_IsAccessoryType(pRef->TypeID))
                        continue;
                    if (bySlot < ((const RefObjItem*)pRef)->MaxMagicOptCount &&
                        !RefObj_IsEquipOfCountry(pRef, 2))
                    {
                        RefItemDrop_AddDataPercent(pItem, RefItemDrop_GetDescValue(pLevel->pDesc));
                        bRaised = TRUE;
                    }
                }
                DWORD dwValue = opt.adw0C[2];
                WORD wID = pLevel->ID;
                if (!dwValue)
                    dwValue = pLevel->pDesc->Random();
                RefItemDrop_SetMagicOption(pItem, bySlot, wID, dwValue);
            }
            // The item of a Rarity 8 monster without MATTR_NOT_REPARABLE is not kept: its record
            // goes back to the item table.
            if (pMonster->Rarity != 8 || bRaised)
                pList->push_back(pItem);
            else
                pItemTable->FreeRecord(pItem);
        }
        return;
    }
    case 1:
    case 11:
    case 12:
    case 13:
        return;
    case 6:
    {
        std::string astrRecipe[4];
        for (int i = 0; i < 4; ++i)
            astrRecipe[i] = s_apszReinforceRecipe[i];
        // Two draws whose results the binary drops (the counts of sub_726020).
        rand();
        if (pMonster->Rarity == 8)
            rand();
        int nCount = (int)(dwMin + (DWORD)abs(rand()) % dwSpan);
        for (int n = nCount; n > 0; --n)
        {
            int nRecipe = rand() % 4;
            const RefObjCommon* pObj = (const RefObjCommon*)GetSingleton_CGameReferenceData()->FindObjByCodeName(std::string(astrRecipe[nRecipe].c_str()));
            if (pObj)
                pList->push_back(RefItemDrop_NewItem(pItemTable, pObj));
        }
        return;
    }
    case 10:
    {
        int nCount = (int)(dwMin + (DWORD)abs(rand()) % dwSpan);
        if (nCount <= 0)
            return;
        for (int n = 0; n < nCount; ++n)
        {
            int nClass = pTables->PickDropClass(10, dwLevel, 1000000.0f, 1);
            if (nClass < 0)
                continue;
            const RefDropItemAssign* pAssign =
                pTables->m_aDropClass[10].PickItem(pMonster->Country, nClass, (int)dwLevel, 0);
            if (!pAssign || !pAssign->pItem)
                return;
            const RefObjCommon* pObj = pAssign->pItem;
            if (!InstanceItem_IsTypeID(pObj->TypeID, 3))
                return;
            pList->push_back(RefItemDrop_NewItem(pItemTable, pObj));
        }
        return;
    }
    case 14:
    {
        rand();     // dropped, as in case 6
        int nCount = (int)(dwMin + (DWORD)abs(rand()) % dwSpan);
        if (pMonster->Rarity == 8 || nCount <= 0)
            return;
        for (int n = nCount; n > 0; --n)
            ItemDrop_AddReturnScroll(pItemTable, pList);
        return;
    }
    default:
        BSAssertFail();
        return;
    }
}

// sub_725FD0
void CRefDropData::AddCustomizingDrops(CDBRecordList* pList, const RefObjChar* pMonster,
                                       RefMagicOptTables* pTables, CDBTable* pItemTable,
                                       BYTE byKind, unsigned int nMax)
{
    if (!pMonster->HasAnyCustomizingDrop(byKind))
        return;
    for (int nGroup = 0; nGroup < REF_CUSTOMIZING_DROP_GROUP_COUNT; ++nGroup)
    {
        if (pList->size() >= nMax)
            break;
        AddCustomizingDrop(pList, pMonster, pTables, nGroup, pItemTable, byKind);
    }
}

// sub_726020
void CRefDropData::AddUniqueDrops(CDBTable* pItemTable, CDBRecordList* pList,
                                  RefMagicOptTables* pTables, const RefObjChar* pMonster)
{
    DWORD dwLevel = pMonster->Lvl;
    int nCountry = pMonster->Country;
    const RefObjCommon* pRef = NULL;

    // Equipment, MATTR_NOT_REPARABLE (level 1) on the items that have room for it.
    int nCount = abs(rand()) % 4 + 5;
    if (pMonster->Rarity == 8)
        nCount = abs(rand()) % 2 + 1;
    else if (RefItemDrop_IsCodeName(pMonster, "MOB_RM_ROC"))
        nCount = abs(rand()) % 31 + 50;
    RefMagicOptGroupByName* pGroup =
        pTables->FindMagicOptByCodeName(std::string("MATTR_NOT_REPARABLE"));
    // Without MATTR_NOT_REPARABLE in the reference data the items get no option.
    const RefMagicOptLevel* pLevel = pGroup ? MagOptEachLevel_FindByID(pGroup, 1) : NULL;
    for (int i = 0; i < nCount; ++i)
    {
        CInstanceItem* pItem = CreateEquipItem(pItemTable, pTables, dwLevel, nCountry, &pRef);
        if (pItem)
        {
            if (!pRef)
                BSAssertFail();
            BYTE bySlot = pItem->MagParamNum;
            if (pLevel && bySlot < ((const RefObjItem*)pRef)->MaxMagicOptCount &&
                !RefObj_IsEquipOfCountry(pRef, 2))
            {
                WORD wID = pLevel->ID;
                DWORD dwValue = pLevel->pDesc->Random();
                RefItemDrop_SetMagicOption(pItem, bySlot, wID, dwValue);
                RefItemDrop_AddDataPercent(pItem, RefItemDrop_GetDescValue(pLevel->pDesc));
            }
            pList->push_back(pItem);
        }
        else if (pRef)
        {
            // A drawn accessory (TID3 5 or 12) does not count.
            WORD wTypeID = pRef->TypeID;
            if (RefItemDrop_IsEquip(wTypeID))
            {
                WORD wTID3 = (wTypeID >> 7) & 0x0F;
                if (wTID3 == 5 || wTID3 == 12)
                    --i;
            }
        }
    }

    // More equipment without the option.
    nCount = abs(rand()) % 3;
    if (RefItemDrop_IsCodeName(pMonster, "MOB_TK_BONELORD"))
        nCount = abs(rand()) % 2;
    else if (RefItemDrop_IsCodeName(pMonster, "MOB_TQ_WHITESNAKE"))
        nCount = abs(rand()) % 3 + 1;
    else if (RefItemDrop_IsCodeName(pMonster, "MOB_RM_ROC"))
        nCount = abs(rand()) % 11 + 10;
    else if (pMonster->Rarity == 8)
        nCount = 0;
    for (int n = nCount; n > 0; --n)
    {
        CInstanceItem* pItem = CreateEquipItem(pItemTable, pTables, dwLevel, nCountry, &pRef);
        if (pItem)
            pList->push_back(pItem);
    }

    // Reinforce recipes.
    std::string astrRecipe[4];
    for (int i = 0; i < 4; ++i)
        astrRecipe[i] = s_apszReinforceRecipe[i];
    nCount = abs(rand()) % 3;
    if (RefItemDrop_IsCodeName(pMonster, "MOB_TQ_WHITESNAKE"))
        nCount = abs(rand()) % 3 + 1;
    else if (RefItemDrop_IsCodeName(pMonster, "MOB_RM_ROC"))
        nCount = abs(rand()) % 51 + 50;
    else if (pMonster->Rarity == 8)
        nCount = abs(rand()) % 2 + 1;
    for (int n = 0; n < nCount; ++n)
    {
        int nRecipe = rand() % 4;
        std::string strName(astrRecipe[nRecipe].c_str());
        const RefObjCommon* pObj = CReferenceData::GetInstance()->FindRefObjByCodeName(strName);
        if (pObj)
            pList->push_back(RefItemDrop_NewItem(pItemTable, pObj));
    }

    // Return scrolls.
    nCount = abs(rand()) % 11 + 10;
    if (pMonster->Rarity == 8)
        nCount = 0;
    else if (RefItemDrop_IsCodeName(pMonster, "MOB_RM_ROC"))
        nCount = abs(rand()) % 51 + 100;
    for (int n = nCount; n > 0; --n)
        ItemDrop_AddReturnScroll(pItemTable, pList);
}

// sub_726A70
int CRefDropData::DrawClassItem(RefMagicOptTables* pTables, int nSel, BYTE byKind, DWORD dwLevel,
                                int nCountry, CInstanceItem* pItem, const RefObjChar* pMonster,
                                float fRatio)
{
    if (!pMonster)
    {
        BSAssertFail();
        return 0;
    }
    int nMul = 1;
    int nTries = 1;
    switch (byKind >> 4)
    {
    case 0:
        break;
    case 1:
        nTries = 9;
        nMul = 9;
        break;
    default:
        BSAssertFail();
        break;
    }
    if (pMonster->HasAnyCustomizingDrop(byKind) != TRUE)
    {
        switch (byKind & 0x0F)
        {
        case 3:
            if (Util_StrCmpNoCase(pMonster->CodeName128.c_str(), "MOB_TQ_WHITESNAKE"))
                nTries = 2 * (15 * nTries);
            else
                nTries *= 60;
            break;
        case 4:
            nTries = 4 * nMul;
            break;
        case 8:
            nTries = 2 * (15 * nMul);
            break;
        }
        if (!nSel)
            nSel = rand() % 1000 == 1;
    }
    else
    {
        if (pMonster->HasCustomizingDrop(12, byKind) == TRUE)
        {
            const RefCustomizingReservedItemDropEntry* pEntry =
                pMonster->FindCustomizingDrop(12, byKind);
            if (pEntry)
                nTries = nMul * (int)pEntry->adw0C[0];
        }
        if (!nSel)
        {
            BOOL bDraw = TRUE;
            int nDraw = 0;
            if (pMonster->HasCustomizingDrop(1, byKind) == TRUE)
            {
                const RefCustomizingReservedItemDropEntry* pEntry =
                    pMonster->FindCustomizingDrop(1, byKind);
                if (pEntry)
                    nDraw = (int)((DWORD)rand() % pEntry->adw0C[0]);
                else
                    bDraw = FALSE;
            }
            else
            {
                nDraw = rand() % 1000;
            }
            if (bDraw && nDraw == 1)
                nSel = 1;
        }
    }
    if (nTries <= 0)
        return 0;
    for (int nTry = 0; nTry < nTries; ++nTry)
    {
        int nClass;
        if (pMonster->HasAnyCustomizingDrop(byKind) == TRUE &&
            pMonster->HasCustomizingDrop(1, byKind) == TRUE)
        {
            const RefCustomizingReservedItemDropEntry* pEntry =
                pMonster->FindCustomizingDrop(1, byKind);
            if (!pEntry)
                continue;
            nClass = pTables->PickDropClass(nSel, dwLevel, fRatio, pEntry->adw0C[1]);
        }
        else
        {
            nClass = pTables->PickDropClass(nSel, dwLevel, fRatio, 1);
        }
        if (nClass < 0)
            continue;
        const RefDropItemAssign* pAssign =
            pTables->m_aDropClass[nSel].PickItem(nCountry, nClass, (int)dwLevel, nSel < 2);
        if (!pAssign || !pAssign->pItem)
            continue;
        const RefObjItem* pObj = (const RefObjItem*)pAssign->pItem;
        DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID, pObj->ID, 0);
        if (!pItem->RefItemID)
            BSAssertFail();
        WORD wTypeID = pObj->TypeID;
        if (RefItemDrop_IsEquip(wTypeID))
        {
            BYTE byOptLevel = (BYTE)pTables->PickDropOptLevel();
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel, byOptLevel, 3);
            if (pItem->OptLevel > 8)
            {
                BSAssertFail();
                DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel, (BYTE)8, 3);
            }
            // A plus above the class limit draws again (the columns stay set).
            if ((int)pItem->OptLevel <= (int)pTables->m_adw00[pObj->ItemClass - 1] &&
                ItemVariance_Init(NULL, pItem, pObj))
            {
                AddMagicOptions(pObj, pItem, NULL);
                return 1;
            }
            continue;
        }
        if (!InstanceItem_IsTypeID(wTypeID, 3))
            BSAssertFail();
        RefItemDrop_ClearItemColumns(pItem);
        DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, (int)pAssign->dw0C, 2);
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// _AddMagicOptions (0x7276A0) and the option test 0x727EF0

namespace
{

// The number of magic options to roll: the smallest of four rand() % 6 + 1 draws and the
// item's MaxMagicOptCount, kept within 1 .. 6 and 1 .. MaxMagicOptCount (the clamps of the
// original in its order).
int RollMagicOptCount(int nMax)
{
    int nNum = nMax;
    for (int k = 4; k != 0; --k)
    {
        int nDraw = rand() % 6 + 1;
        if (nNum > nDraw)
            nNum = nDraw;
    }
    if (nNum < 1)
        nNum = 1;
    else if (nNum >= 6)
        nNum = 6;
    if (nNum < 1)
        return 1;
    int nUpper = (nMax < 1) ? 1 : nMax;
    if (nNum >= nUpper)
        nNum = (nMax < 1) ? 1 : nMax;
    return nNum;
}

}  // namespace

// _AddMagicOptions (0x7276A0)
BOOL __stdcall AddMagicOptions(const RefObjItem* pRefItem, CInstanceItem* pItem,
                               const ITEM_OPTION_BLOCK* pBlock)
{
    if (!pRefItem)
    {
        LogPrintf(0x2000000, "_AddMagicOptions() pRefItem is Null Pointer Error!");
        BSAssertFail();
        return FALSE;
    }
    if (!pItem)
    {
        LogPrintf(0x2000000, "_AddMagicOptions() pItem is Null Pointer Error!");
        BSAssertFail();
        return FALSE;
    }
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum, (BYTE)0, 5);

    DWORD dwFlags = 0;
    if (pBlock)
        dwFlags = pBlock->dwFlags;
    WORD wTypeID = pRefItem->TypeID;
    BOOL bEquip = (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0x0C && (wTypeID & 0x60) == 0x20;
    if (!(bEquip && pRefItem->Rarity == 2) && !(dwFlags & 2))
    {
        // Without given parameters about 70 % of the other items get no magic option.
        if (rand() % 101 > 30)
            return FALSE;
    }

    int nMax = pRefItem->MaxMagicOptCount;
    int nNum = RollMagicOptCount(nMax);

    // g_aMagOptEachLevelTable[Country].find(TID3 | TID4 << 16)
    DWORD dwKey = ((wTypeID & 0xF800) << 5) | ((wTypeID >> 7) & 0x0F);
    if (pRefItem->Country >= MAGOPT_EACH_LEVEL_TABLE_COUNT)
    {
        BSAssertFail();
        return FALSE;
    }
    MagOptEachLevelTable& table = g_aMagOptEachLevelTable[pRefItem->Country];
    MagOptEachLevelTable::iterator itSlots = table.find(dwKey);
    if (itSlots == table.end())
        return FALSE;
    MagOptEachLevelSlots* pSlots = &itSlots->second;
    if (!pSlots)
        return FALSE;

    // The slots already used; only the first set is used (the original constructs and
    // destroys an array of two).
    std::set<int> asetUsed[2];
    BOOL bFromBlock = dwFlags & 2;
    int nAdded = 0;
    if (bFromBlock)
        nNum = pBlock->byMagParamNum;
    if (nNum < 0 || nNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range!", nNum);
        BSAssertFail();
        return FALSE;
    }

    for (int i = 0; i < nNum; ++i)
    {
        std::vector<RefMagicOptGroupByName*>& vecGroup = pSlots->avecGroup[0];
        if (vecGroup.empty())
            continue;
        DWORD dwSize = (DWORD)vecGroup.size();

        DWORD dwIndex = 0;
        RefMagicOptGroupByName* pGroup = NULL;
        RefMagicOptLevel* pLevel = NULL;
        DWORD dwBlockValue = 0;
        if (bFromBlock)
        {
            // The given parameter: ID in the low, value in the high DWORD.
            __int64 nParam = pBlock->anMagParam[i];
            dwBlockValue = (DWORD)(nParam >> 32);
            if (!RefData_FindAssignedMagicOptEntry((WORD)nParam, pRefItem, pGroup, pLevel,
                                                   dwIndex))
                continue;
        }
        else
        {
            dwIndex = rand() % dwSize;
        }

        if (asetUsed[0].find((int)dwIndex) != asetUsed[0].end())
            continue;
        if (!bFromBlock)
        {
            pGroup = vecGroup.at(dwIndex);
            pLevel = pGroup->PickLevelByProb();
        }
        if (!pLevel)
            continue;
        if (pLevel->pDesc->m_dwCode == 'nrep')
        {
            // A random slot is retried; a given parameter is skipped (the original retries it too,
            // reads the same 'pern' entry again and never ends).
            if (!bFromBlock)
                --i;
            continue;
        }
        if (!pLevel->CountApplicableParams(pRefItem))
            continue;
        if ((int)pLevel->MLevel >= 0xFFFF)
            BSAssertFail();
        WORD wID = pLevel->ID;
        DWORD dwValue;
        if (bFromBlock)
        {
            if (!MagOptEachLevel_IsValueInRange(pGroup, dwBlockValue, pLevel->MLevel))
            {
                // The parameters set so far stay; MagParamNum stays 0.
                BSAssertFail();
                return FALSE;
            }
            dwValue = dwBlockValue;
        }
        else
        {
            dwValue = pLevel->pDesc->Random();
        }
        pItem->SetMagParam(nAdded, ((__int64)dwValue << 32) | wID);
        ++nAdded;
        asetUsed[0].insert((int)dwIndex);
    }

    if (nAdded > 12)
        BSAssertFail();
    int nLimit = nMax;
    if (bFromBlock && pBlock)
        nLimit = pBlock->byMagParamNum;
    if (nAdded > nLimit)
    {
        BSAssertFail();
        nAdded = nLimit;
    }
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum, (BYTE)nAdded, 5);
    return TRUE;
}

// sub_727EF0: FindMagicOptByCodeName, then MagOptEachLevel_FindByID (sub_492730, level 1).
BOOL RefMagicOptTables::IsApplicableByName(const std::string& strName, const RefObjCommonRow* pObj)
{
    RefMagicOptGroupByName* pGroup = FindMagicOptByCodeName(strName);
    if (!pGroup)
        return FALSE;
    RefMagicOptLevel* pLevel = MagOptEachLevel_FindByID(pGroup, 1);
    if (!pLevel)
        return FALSE;
    return pLevel->CountApplicableParams(pObj);
}

// ---------------------------------------------------------------------------------------------
// The white stats of a dropped item (chunk 97). The column setters: Data group 2 (dirty
// bit 4), Variance group 4 (dirty bit 0x10).

namespace
{

inline void ItemVariance_SetVariance(CInstanceItem* pItem, __int64 nVariance)
{
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Variance, nVariance, 4);
}

inline void ItemVariance_SetData(CInstanceItem* pItem, int nData)
{
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, nData, 2);
}

// The stat of the durability in the first five bits (rewrite helper; inlined twice in sub_7286C0
// / sub_7289E0): the variance of the block (Data from its stat), the block's Data, or nStats
// random stats (all drawn first; the first one also gives the Data, unclamped).
int ItemVariance_InitStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                           const RefObjItem* pRef, int nStats)
{
    BYTE byFlags = 0;
    if (pBlock)
        byFlags = (BYTE)pBlock->dwFlags;
    if (byFlags & 1)
    {
        ItemVariance_SetVariance(pItem, pBlock->nVariance);
        float fLow = pRef->Dur.L;
        float fScale = ItemVariance_ScaleRange((BYTE)(pItem->Variance & 0x1F), &pRef->Dur);
        ItemVariance_SetDurability(pRef, pItem, (DWORD)(__int64)((double)fScale + fLow));
        return 1;
    }
    if (byFlags & 8)
    {
        ItemVariance_SetDurability(pRef, pItem, pBlock->dwData);
        return 1;
    }
    int anStat[7];
    for (int i = 0; i < nStats; ++i)
        anStat[i] = (int)(ItemVariance_RandLow() * 31.0);
    for (int i = 0; i < nStats; ++i)
        ItemVariance_SetVariance(pItem, pItem->Variance | ((__int64)(anStat[i] & 0x1F) << (5 * i)));
    float fLow = pRef->Dur.L;
    float fScale = ItemVariance_ScaleRange((BYTE)anStat[0], &pRef->Dur);
    ItemVariance_SetData(pItem, (int)(__int64)((double)fScale + fLow));
    return 1;
}

}  // namespace

// sub_728470 (reference in eax; record, durability pushed; sub_7286C0, sub_7289E0)
void ItemVariance_SetDurability(const RefObjItem* pRef, CInstanceItem* pItem,
                                DWORD dwDurability)
{
    if (!pRef->IsValidDurability(dwDurability))
        BSAssertFail();
    int nMin = 0;
    int nMax = 0;
    pRef->GetDurabilityRange(nMin, nMax);
    float fMin = (float)(unsigned int)nMin;
    float fMax = (float)(unsigned int)nMax;
    DWORD dwMax = (DWORD)(__int64)fMax;
    DWORD dwMin = (DWORD)(__int64)fMin;
    DWORD dwValue = dwDurability;
    if (dwMin > dwMax)
    {
        NetEngineLog(0x2000001, "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                     (double)dwMin, (double)dwMax,
                     "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\RefItemDrop.cpp",
                     3592);
        dwValue = (DWORD)(__int64)fMin;
    }
    if (dwValue >= dwMin)
    {
        if (dwValue >= dwMax)
            dwValue = dwMax;
    }
    else
    {
        dwValue = (DWORD)(__int64)fMin;
    }
    ItemVariance_SetData(pItem, (int)dwValue);
    int nStat = (int)(((double)(unsigned int)pItem->Data - fMin) / ((double)fMax - fMin) * 31.0);
    WORD wTypeID = pRef->TypeID;
    if (TypeID_IsArmor(&wTypeID))
    {
        ItemVariance_SetVariance(pItem, pItem->Variance | (__int64)(nStat & 0x1F));
        return;
    }
    wTypeID = pRef->TypeID;
    if ((!(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x20
         && (wTypeID & 0x780) == 0x300)
        || TypeID_IsShield(&wTypeID))
    {
        ItemVariance_SetVariance(pItem, pItem->Variance | (__int64)(nStat & 0x1F));
    }
}

// sub_7286C0 (block in eax, record in edi, reference pushed; sub_727590: armors and shields)
int ItemVariance_InitSixStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                              const RefObjItem* pRef)
{
    return ItemVariance_InitStats(pBlock, pItem, pRef, 6);
}

// sub_7289E0 (the same registers; sub_727590: weapons, TypeID 3-1-6)
int ItemVariance_InitSevenStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                                const RefObjItem* pRef)
{
    return ItemVariance_InitStats(pBlock, pItem, pRef, 7);
}

// sub_728D50 (block in eax, record in esi; sub_727590): the variance of an item with two
// stats: the block's variance when its bit 0 is set, else the two 5-bit stats from
// ItemVariance_RandLow * 31 ORed into bits 0 .. 4 and 5 .. 9 (both draws are made first). Then
// Data 1. Returns 1.
int ItemVariance_InitTwoStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem)
{
    DWORD dwFlags = 0;
    if (pBlock)
        dwFlags = pBlock->dwFlags;
    if (dwFlags & 1)
    {
        pItem->SetColumn(&InstanceItemData::Variance, pBlock->nVariance);
    }
    else
    {
        BYTE byStat1 = (BYTE)(int)(ItemVariance_RandLow() * 31.0);
        double dDraw2 = ItemVariance_RandLow();
        pItem->SetColumn(&InstanceItemData::Variance,
                         pItem->Variance | (__int64)(byStat1 & 0x1F));
        BYTE byStat2 = (BYTE)(int)(dDraw2 * 31.0);
        pItem->SetColumn(&InstanceItemData::Variance,
                         pItem->Variance | ((__int64)(byStat2 & 0x1F) << 5));
    }
    pItem->SetColumn(&InstanceItemData::Data, 1);
    return 1;
}

// sub_728EB0 (__thiscall block; sub_727590): 1 when the block gives no variance (bit 0 of the
// flags; no block counts as none), else 0 after an assert.
int ItemOptionBlock_CheckNoVariance(const ITEM_OPTION_BLOCK* pBlock)
{
    DWORD dwFlags = 0;
    if (pBlock)
        dwFlags = pBlock->dwFlags;
    if (!(dwFlags & 1))
        return 1;
    BSAssertFail();
    return 0;
}

// sub_728ED0 (stat in al, range in esi; sub_7286C0, sub_7289E0): the part byStat / 31 of the
// range's width; the width goes through __int64 and unsigned int (truncated). A range with L
// above U asserts and is used anyway.
float ItemVariance_ScaleRange(BYTE byStat, const RefObjItemRange* pRange)
{
    float fScale = (float)((double)byStat / 31.0);
    if (!(pRange->L <= pRange->U))
        BSAssertFail();
    // 0x728EFB: truncate the difference before any rounding to float.
    DWORD dwWidth = (DWORD)(__int64)((double)pRange->U - pRange->L);
    return (float)((double)dwWidth * fScale);
}

// sub_729280 (sub_7286C0, sub_7289E0, sub_728D50): the smallest of three rand() / 32767 draws
// (starting from 1.0); a result above 1.0 asserts.
float ItemVariance_RandLow()
{
    float fMin = 1.0f;
    for (int i = 3; i != 0; --i)
    {
        float fDraw = (float)((double)rand() / 32767.0);
        if (fMin > fDraw)
            fMin = fDraw;
    }
    if (fMin > 1.0)
        BSAssertFail();
    return fMin;
}

// sub_727590 (block in eax, record in ecx, reference pushed; sub_4ED910, sub_6BEA80,
// sub_724E30, sub_725720, sub_726A70)
int ItemVariance_Init(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                      const RefObjItem* pRef)
{
    if (!pRef)
        return 0;
    WORD wTypeID = pRef->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0xC || (wTypeID & 0x60) != 0x20)
        return 0;
    ItemVariance_SetVariance(pItem, 0);
    wTypeID = pRef->TypeID;
    if (TypeID_IsArmor(&wTypeID))
        return ItemVariance_InitSixStats(pBlock, pItem, pRef);
    if (TypeID_Is3_1_6(&wTypeID))
        return ItemVariance_InitSevenStats(pBlock, pItem, pRef);
    if (TypeID_IsShield(&wTypeID))
        return ItemVariance_InitSixStats(pBlock, pItem, pRef);
    if (RefObj_IsAccessoryType(wTypeID))
        return ItemVariance_InitTwoStats(pBlock, pItem);
    if (RefTID_Is_3_1_13_4(wTypeID))
        return ItemOptionBlock_CheckNoVariance(pBlock);
    BSAssertFail();
    return 0;
}

// sub_72F410: the draw is made once; vecLevel.at() (loc_492770 throws out_of_range) cannot fail
// inside the size check.
RefMagicOptLevel* RefMagicOptGroupByName::PickLevelByProb() const
{
    g_nRandLow = rand();
    g_nRandHigh = rand();
    DWORD dwDraw = ((DWORD)(g_nRandHigh << 15) | (DWORD)g_nRandLow) % 1000000;
    DWORD dwTotal = 0;
    for (unsigned int i = 0; i < vecLevel.size(); ++i)
    {
        RefMagicOptLevel* pLevel = vecLevel.at(i);
        dwTotal += pLevel->dwProb;
        if (dwDraw <= dwTotal)
            return pLevel;
    }
    return NULL;
}
