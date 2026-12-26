#include "ServerCommon/RefDataMisc.h"

#include <math.h>

#include <cmath>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/NetEngineLog.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefInstanceGenerator.h"

// The gacha item sets (slot 0x47), read against the item rows of RefDataObj.h.

static const char s_szReferenceDataFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\ReferenceData.cpp";

// The checks of one free parameter against the item (the durability bounds are converted as
// the original does, _ftol2).
void CGachaFreeParamEntry::CheckEntry(const RefObjItem* pItem)
{
    if (this->bValid != 1)
        return;
    switch (this->btType)
    {
    case CGachaFreeParamEntry::TYPE_DURABILITY:
        if (!pItem->IsValidDurabilityOrStack((DWORD)this->nValue))
        {
            BSAssertFail();
            __int64 nMin = (__int64)pItem->Dur.L;
            if (nMin > (__int64)pItem->Dur.U)
            {
                NetEngineLog(0x2000001,
                             "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                             (double)(__int64)pItem->Dur.L, (double)(__int64)pItem->Dur.U,
                             s_szReferenceDataFile, 4329);
                this->nValue = (__int64)pItem->Dur.L;
            }
            if (this->nValue < (__int64)pItem->Dur.L)
                this->nValue = (__int64)pItem->Dur.L;
            else if (this->nValue >= (__int64)pItem->Dur.U)
                this->nValue = (__int64)pItem->Dur.U;
        }
        break;
    case CGachaFreeParamEntry::TYPE_MAGIC_OPTION:
        {
            if (!RefObj_IsEquipItem(pItem))
                BSAssertFail();
            CReferenceData* pData = CReferenceData::GetInstance();
            RefMagicOptGroupByName* pGroup = pData->m_MagicOpt.FindMagicOptById(this->dwCode);
            if (!pGroup)
            {
                BSAssertFail();
                break;
            }
            RefMagicOptLevel* pLevel = MagOptEachLevel_FindByID(pGroup, this->btLevel);
            if (!pLevel)
            {
                BSAssertFail();
                break;
            }
            DWORD dwValue = (DWORD)this->nValue;
            if (!pLevel->CountApplicableParams(pItem))
            {
                BSAssertFail();
                break;
            }
            RefMagicOptLevel* pRange = MagOptEachLevel_FindByID(pGroup, pLevel->MLevel);
            if (!pRange || pRange->pDesc->GetMin() > dwValue || pRange->pDesc->GetMax() < dwValue)
                BSAssertFail();
        }
        break;
    case CGachaFreeParamEntry::TYPE_OPT_LEVEL:
        if (!RefObj_IsValidSlotForItem(pItem, (BYTE)this->nValue))
        {
            BSAssertFail();
            if (this->nValue < 0)
                this->nValue = 0;
            else if (this->nValue >= 12)
                this->nValue = 12;
        }
        break;
    }
}

int CRefRow::Read(RefGachaItemSetRow& r)
{
    *this >> r.Service;
    if (!r.Service)
        return 0;
    *this >> r.dw04 >> r.RefItemID >> r.w0C >> r.Count >> r.dw10 >> r.b14;
    for (int i = 0; i < 4; ++i)
        *this >> r.Param[i].Param >> r.Param[i].Desc;

    RefObjCommonRow* pObj = CReferenceData::GetInstance()->FindRefObj(r.RefItemID);
    // The original goes on with the NULL object and crashes at its MaxStack; the row is dropped.
    if (!pObj)
    {
        ::BSAssertFail();
        return 0;
    }
    if (!r.Count)
        ::BSAssertFail();
    const RefObjItem* pItem = static_cast<const RefObjItem*>(pObj);
    if (r.Count > (DWORD)pItem->MaxStack)
        ::BSAssertFail();
    WORD wTypeID = pObj->TypeID;
    if ((wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x20 &&
        r.Count != 1)
    {
        ::BSAssertFail();
    }
    if (r.pFreeParam)
        ::BSAssertFail();
    r.pFreeParam = new CGachaFreeParam;
    for (int i = 0; i < 4; ++i)
    {
        if (!r.Param[i].Param)
            continue;
        // The entries of the earlier Desc columns are checked again.
        r.pFreeParam->Parse(r.Param[i].Desc);
        for (unsigned int j = 0; j < r.pFreeParam->m_vecEntry.size(); ++j)
            (r.pFreeParam->m_vecEntry.at(j))->CheckEntry(pItem);
    }
    return r.Service;
}

int CRefInstanceGenerator::LoadGachaItemSet(CDBRecord* pRecord)
{
    CReferenceData* pData = this;
    CRefRow row(static_cast<CDBRecStream*>(pRecord));
    RefGachaItemSetRow* pRow = new RefGachaItemSetRow;
    if (row.Read(*pRow))
        pData->m_vecGachaItemSet.push_back(pRow);
    else
        delete pRow;
    return 1;
}

int CRefInstanceGenerator::BuildGachaItemSet(RefTableEntry* pTable, unsigned int)
{
    if (pTable->m_listRows.size() == 0)
        return 0;
    for (CDBRecordList::iterator it = pTable->m_listRows.begin(); it != pTable->m_listRows.end();
         ++it)
    {
        if (!LoadGachaItemSet(*it))
        {
            BSAssertFail();
            return 0;
        }
    }
    // BuildFromTable runs BuildWinLoseRewardTable when the rows are loaded.
    BuildWinLoseRewardTable();
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Win / lose reward tables (CRefInstanceGenerator::BuildWinLoseRewardTable 0x4ab710)

// The working data of one LOSE gacha set (0x54 bytes, ctor 0x4ab4e0 / dtor 0x4ab570), one
// element per row of the set in row order.
struct RefWinLoseRewardSet
{
    RefWinLoseRewardSet()
        : fFractionSum(0.0f)
    {
    }

    float               fFractionSum;            // +0   sum of vecFraction
    std::vector<float>  vecScaled;               // +4   share * 10000
    std::vector<float>  vecShare;                // +14  weight / total weight
    std::vector<float>  vecFraction;             // +24  vecScaled - its integer part
    std::vector<float>  vecExtra;                // +34  remainder points given to the row
    std::vector<float>  vecPending;              // +44  remainder points not given out yet
};

typedef std::map<DWORD, DWORD> RefWinLoseWeightMap;
typedef std::map<DWORD, RefWinLoseRewardSet*> RefWinLoseSetMap;

static const char s_szGachaWin[] = "WIN";
static const char s_szGachaLose[] = "LOSE";

static BOOL RefGacha_IsCode(const RefGachaCode* pCode, const char* pszCode)
{
    return CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pCode->CodeName128.c_str(),
                          lstrlenA(pszCode), pszCode, lstrlenA(pszCode)) == CSTR_EQUAL;
}

// The insert of both kinds: a key that is already set asserts and keeps the old row.
static void RefGacha_InsertReward(CReferenceData::RefWinLoseRewardSetMap* pMap, DWORD dwKey,
                                  RefGachaItemSetRow* pRow)
{
    CReferenceData::RefWinLoseRewardSetMap::iterator it = pMap->find(dwKey);
    if (it != pMap->end() && it->second)
        BSAssertFail();
    else
        pMap->insert(std::make_pair(dwKey, pRow));
}

// A LOSE set: every row gets its share of 10000 points, the integer parts first, then the
// remainder in rounds weighted by the fractions; each row is keyed by the running total of its
// points.
static void RefGacha_BuildLoseSet(CReferenceData* pData, DWORD dwSetID,
                                  RefWinLoseWeightMap& mapWeight, RefWinLoseRewardSet* pSet,
                                  CReferenceData::RefWinLoseRewardSetMap* pReward)
{
    CReferenceData::RefGachaItemSetVector& vecRow = pData->m_vecGachaItemSet;
    CReferenceData::RefGachaItemSetVector::iterator it;
    DWORD dwTotal = mapWeight[dwSetID];
    // With a total weight of 0 the shares are NaN, no row ever collects a point of the remainder
    // and the original never ends the rounds below; the set gets no rewards.
    if (!dwTotal)
    {
        BSAssertFail();
        return;
    }
    mapWeight[dwSetID] = 0;
    for (it = vecRow.begin(); it != vecRow.end(); ++it)
    {
        if ((*it)->dw04 != dwSetID)
            continue;
        float fShare = (float)((double)(*it)->w0C / (double)dwTotal);
        pSet->vecShare.push_back(fShare);
        float fScaled = (float)(fShare * 10000.0);
        pSet->vecScaled.push_back(fScaled);
        DWORD dwPoints = (DWORD)(__int64)fScaled;
        float fFraction = fScaled - (float)dwPoints;
        pSet->fFractionSum += fFraction;
        pSet->vecFraction.push_back(fFraction);
        pSet->vecExtra.push_back(0.0f);
        pSet->vecPending.push_back(0.0f);
        mapWeight[dwSetID] += dwPoints;
    }
    const int nRemainder = 10000 - (int)mapWeight[dwSetID];
    int nLeft = nRemainder;
    while (nLeft)
    {
        unsigned int i = 0;
        for (it = vecRow.begin(); it != vecRow.end() && nLeft; ++it)
        {
            if ((*it)->dw04 != dwSetID)
                continue;
            float fShareSq = std::pow(pSet->vecShare.at(i), 2);
            float fFraction = pSet->vecFraction.at(i) / pSet->fFractionSum;
            float fWeight = std::pow(fFraction, 2) * fShareSq;
            fWeight = (float)sqrt((double)fWeight);
            fWeight = fWeight / pSet->fFractionSum * (float)nRemainder;
            pSet->vecPending.at(i) += fWeight;
            if (pSet->vecPending.at(i) >= 1.0f)
            {
                int nPoints = (int)pSet->vecPending.at(i);
                if (nLeft < nPoints)
                    nPoints = nLeft;
                pSet->vecPending.at(i) -= (float)nPoints;
                pSet->vecExtra.at(i) += (float)nPoints;
                nLeft -= nPoints;
            }
            ++i;
        }
    }
    mapWeight[dwSetID] = 0;
    unsigned int i = 0;
    for (it = vecRow.begin(); it != vecRow.end(); ++it)
    {
        if ((*it)->dw04 != dwSetID)
            continue;
        mapWeight[dwSetID] += (DWORD)(__int64)(pSet->vecExtra.at(i) + pSet->vecScaled.at(i));
        RefGacha_InsertReward(pReward, mapWeight[dwSetID], *it);
        ++i;
    }
    if (mapWeight[dwSetID] != 10000 && mapWeight[dwSetID] != 9999)
        BSAssertFail();
}

void CRefInstanceGenerator::BuildWinLoseRewardTable()
{
    CReferenceData* pData = this;
    CReferenceData::RefGachaItemSetVector& vecRow = pData->m_vecGachaItemSet;
    CReferenceData::RefGachaItemSetVector::iterator itRow;
    RefWinLoseWeightMap mapWeight;
    RefWinLoseSetMap mapSet;
    // The reward map and the working data of each set, the total weight of its rows.
    for (itRow = vecRow.begin(); itRow != vecRow.end(); ++itRow)
    {
        DWORD dwSetID = (*itRow)->dw04;
        CReferenceData::RefWinLoseRewardMap::iterator it =
            pData->m_mapWinLoseReward.find(dwSetID);
        if (it == pData->m_mapWinLoseReward.end() || !it->second)
        {
            CReferenceData::RefWinLoseRewardSetMap* pReward =
                new CReferenceData::RefWinLoseRewardSetMap;
            it = pData->m_mapWinLoseReward.find(dwSetID);
            if (it == pData->m_mapWinLoseReward.end() || !it->second)
                pData->m_mapWinLoseReward.insert(std::make_pair(dwSetID, pReward));
            mapWeight.insert(std::make_pair(dwSetID, (DWORD)0));
            mapSet.insert(std::make_pair(dwSetID, new RefWinLoseRewardSet));
        }
        mapWeight[dwSetID] += (*itRow)->w0C;
    }
    for (RefWinLoseWeightMap::iterator itSet = mapWeight.begin(); itSet != mapWeight.end();
         ++itSet)
    {
        DWORD dwSetID = itSet->first;
        CReferenceData::RefGachaCodeMap::iterator itCode = pData->m_mapGachaCode.find(dwSetID);
        RefGachaCode* pCode = itCode == pData->m_mapGachaCode.end() ? NULL : itCode->second;
        CReferenceData::RefWinLoseRewardMap::iterator itReward =
            pData->m_mapWinLoseReward.find(dwSetID);
        CReferenceData::RefWinLoseRewardSetMap* pReward =
            itReward == pData->m_mapWinLoseReward.end() ? NULL : itReward->second;
        RefWinLoseRewardSet* pSet = mapSet.find(dwSetID)->second;  // the lookup is a find
        // A set without _RefGachaCode row is skipped (the original reads the code name through
        // the NULL pointer).
        if (!pCode)
        {
            BSAssertFail();
            continue;
        }
        if (RefGacha_IsCode(pCode, s_szGachaWin))
        {
            // A WIN set keys its rows by their second ID.
            for (itRow = vecRow.begin(); itRow != vecRow.end(); ++itRow)
            {
                if ((*itRow)->dw04 == dwSetID)
                    RefGacha_InsertReward(pData->m_mapWinLoseReward.find(dwSetID)->second,
                                          (*itRow)->dw10, *itRow);
            }
            continue;
        }
        if (!RefGacha_IsCode(pCode, s_szGachaLose))
        {
            BSAssertFail();
            continue;
        }
        RefGacha_BuildLoseSet(pData, dwSetID, mapWeight, pSet, pReward);
    }
    // The row vector is emptied (end = begin); the rows stay referenced by the reward maps.
    vecRow.clear();
    mapWeight.clear();
    for (RefWinLoseSetMap::iterator it = mapSet.begin(); it != mapSet.end(); ++it)
        delete it->second;
}
