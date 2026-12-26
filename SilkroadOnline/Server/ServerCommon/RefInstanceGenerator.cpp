#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"

// RefInstanceGenerator.cpp: the game server's part of ServerCommon\RefInstanceGenerator.cpp of
// the original (0x6B7140 .. 0x71B880 of SR_GameServer). The builders and loaders shared with
// the shard manager are in ReferenceData.cpp and the RefData*.cpp files; the members here are
// the lookups only the game server has.

// sub_6BBDE0: use the spawner's missing-monster path for an invalid level too.
RefObjCommonRow* CReferenceData::PickMonsterByLevel(int nLevel)
{
    if (nLevel <= 0 || nLevel > 140 || (size_t)nLevel > m_vecMonsterByLevel.size())
        return NULL;
    RefObjVector& vecMonster = m_vecMonsterByLevel[nLevel - 1];
    if (vecMonster.empty())
        return NULL;
    unsigned int nPick = (unsigned int)(rand() % (int)vecMonster.size());
    return vecMonster.at(nPick);
}

// sub_6BF080
RefTeleportRow* CReferenceData::FindTeleportByCodeName(const std::string& strCodeName)
{
    std::string strKey(strCodeName.c_str());
    RefTeleportByCodeNameMap::iterator it = m_mapTeleportByCodeName.find(strKey);
    if (it == m_mapTeleportByCodeName.end())
        return NULL;
    return it->second;
}

// sub_6BF190. The grade is (ItemClass + 2) / 3 (an int division of the zero-extended byte); the
// TypeID is cleared first and written last on every path; a Rarity other than 0 / 2 / 3 / 6
// leaves byKind as it was.
ITEM_GRADE_INFO* RefObjItem::GetGradeInfo(ITEM_GRADE_INFO* pInfo, BYTE byExtra) const
{
    pInfo->wTypeID = 0;
    pInfo->byGrade = (BYTE)(((int)ItemClass + 2) / 3);
    pInfo->byExtra = byExtra;
    switch (Rarity)
    {
    case 0:
    case 3:
        pInfo->byKind = 1;
        break;
    case 2:
    case 6:
        pInfo->byKind = 2;
        break;
    }
    pInfo->wTypeID = TypeID;
    return pInfo;
}

// sub_6BF270. The grade is compared as an int: a grade of 0xFF never matches.
bool RefObjItem::IsGradeItemOf(const ITEM_GRADE_INFO* pInfo) const
{
    return CheckGradeKind(pInfo) == 1
        && pInfo->byKind == Rarity
        && (int)pInfo->byGrade + 1 == (int)ItemClass
        && pInfo->byExtra == (BYTE)Params[7].Param;
}

// sub_6BF4D0 (std::find_if sub_6E26C0 with a copy of the info; the checked iterator's throws
// cannot happen inside the range).
RefObjItem* CReferenceData::FindGradeItem(const ITEM_GRADE_INFO* pInfo)
{
    ITEM_GRADE_INFO info = *pInfo;
    for (RefSpecialItemVector::iterator it = m_vecSpecialItem.begin();
         it != m_vecSpecialItem.end(); ++it)
    {
        RefObjItem* pItem = static_cast<RefObjItem*>(*it);
        if (pItem->IsGradeItemOf(&info))
            return pItem;
    }
    return NULL;
}

// sub_6BF560 uses lower_bound after an exact lookup fails. A single lower_bound
// also finds exact matches without copying the whole group on each item.
float CReferenceData::GetAlchemyMerit(int nCategory, DWORD dwGroup, BYTE byValue)
{
    if (nCategory < 0 || nCategory >= 4 || dwGroup >= m_vecGameWorldPosition.size())
        return 0.0f;
    const RefGameWorldPositionMap& mapMerit = m_vecGameWorldPosition[dwGroup];
    if (mapMerit.empty())
        return 0.0f;
    RefGameWorldPositionMap::const_iterator it = mapMerit.lower_bound(byValue);
    if (it == mapMerit.end())
        --it;
    return it->second ? it->second->af20[nCategory] : 0.0f;
}

// sub_6BC0E0 (std::map<std::string, RefObjVector>::operator[] sub_6C1DF0). The index is
// checked like at().
RefObjCommonRow* CReferenceData::PickTrapMonster(const std::string& strKey)
{
    RefObjVector& vecMonster = m_mapTrapMonster[strKey];
    if (vecMonster.empty())
        return NULL;
    int nCount = (int)vecMonster.size();
    unsigned int nIndex = (unsigned int)(rand() % nCount);
    return vecMonster.at(nIndex);
}

// sub_6BC3B0 (std::map<DWORD, RefObjVector>::operator[] sub_6C1EF0). Kind 0 leaves the loop
// without the empty check of the other kinds.
RefObjCommonRow* CReferenceData::PickEventItem(int nKey, BYTE byKind)
{
    // The keys are looked up with find and an unknown kind asserts once (the binary's
    // operator[] inserts every key it looks at, and an unknown kind asserts per key).
    RefObjListByIDMap* pMap;
    switch (byKind)
    {
    case 0:
        pMap = &m_mapEventItemPoolKind0;
        break;
    case 1:
        pMap = &m_mapEventItemPoolKind1;
        break;
    case 2:
        pMap = &m_mapEventItemPoolKind2;
        break;
    case 3:
        pMap = &m_mapEventItemPoolKind3;
        break;
    default:
        BSAssertFail();
        return NULL;
    }
    RefObjVector* pVec;
    for (;;)
    {
        RefObjListByIDMap::iterator it = pMap->find((DWORD)nKey);
        pVec = it != pMap->end() ? &it->second : NULL;
        if (!byKind || (pVec && !pVec->empty()))
            break;
        if (!nKey)
            return NULL;
        --nKey;
    }
    if (!pVec)
        return NULL;
    if (pVec->empty())
        return NULL;
    unsigned int nIndex = (unsigned int)rand() % (unsigned int)pVec->size();
    return pVec->at(nIndex);
}

#ifdef SR_GAMESERVER
// ---------------------------------------------------------------------------------------------
// The game server's item helper in this .obj range (chunk 97)

#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataDrop.h"      // ItemVariance_Init

// sub_6BEA80
int CInstanceItem::InitVariance()
{
    return ItemVariance_Init(NULL, this, static_cast<const RefObjItem*>(m_pRefObj));
}
#endif
