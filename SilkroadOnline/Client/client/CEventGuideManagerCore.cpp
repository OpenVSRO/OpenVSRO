#include "CEventGuideManagerCore.h"
#include "Data/CCharacterData.h"                 // SCharacterRecord (GetCharacterData)

#include <stdlib.h>                              // malloc / free (CRT; the original operator new maps here)

#include "gfx/gfxmainframe/StringProcessW.h"     // CStringProcessW::ReadInt / ReadToken (ported)
#include "gfx/gfxmainframe/StringSeparatorsW.h"  // STRING_SEPARATORS_W
#include "Data/RefShopLookups.h"                 // g_GlobalDataManager, SItemRecord, GetItemData (0x93F5F0)
#include "CICPlayer.h"                           // g_pLocalPlayer (the local character)
#include "TypeID.h"                              // STypeID (the COS kinds)

// ---------------------------------------------------------------------------
// Foreign objects and helpers (unported; typed externs / views).
// ---------------------------------------------------------------------------

// The local player the collectors read is the real CICPlayer (g_pLocalPlayer, CICPlayer.h).

// ---------------------------------------------------------------------------
// Candidate collectors (file-static, __cdecl free functions in the original).
// Each appends candidate condition ids for the query; an empty result gets a 0 pushed.
// ---------------------------------------------------------------------------

// 0x979160
static void CollectRegionConditions(DWORD dwSub, LVector<int>::Type& out)
{
    switch (dwSub)
    {
    case 1: out.push_back(1); break;
    case 2: out.push_back(2); break;
    case 5: out.push_back(5); break;
    case 6: out.push_back(6); break;
    case 3:
        if (g_pLocalPlayer)
        {
            // Town/safe sectors: the five rectangles below. "In field" (outside all of them) -> push 3.
            static const struct { BYTE x0, x1, y0, y1; } s_safeSectors[] =
            {
                { 0xA7, 0xA9, 0x61, 0x62 },
                { 0x4D, 0x50, 0x67, 0x6B },
                { 0x6B, 0x6C, 0x6A, 0x6B },
                { 0x86, 0x88, 0x5B, 0x5E },
                { 0x98, 0x99, 0x66, 0x67 },
            };
            BYTE sectorX = static_cast<BYTE>(g_pLocalPlayer->m_wRegionId & 0xFF);
            BYTE sectorY = static_cast<BYTE>(g_pLocalPlayer->m_wRegionId >> 8);
            bool bInSafe = false;
            for (int i = 0; i < 5; ++i)
            {
                if (sectorX >= s_safeSectors[i].x0 && sectorX <= s_safeSectors[i].x1
                    && sectorY >= s_safeSectors[i].y0 && sectorY <= s_safeSectors[i].y1)
                {
                    bInSafe = true;
                    break;
                }
            }
            if (!bInSafe)
                out.push_back(3);
        }
        break;
    default:
        break;
    }
    if (out.empty())
        out.push_back(0);
}

// 0x979360
static void CollectItemConditions(DWORD dwItemRefId, LVector<int>::Type& out)
{
    SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemRefId);   // 0x93F5F0
    if (pItem)
    {
        if (pItem->IsEquipment())
        {
            out.push_back(1);
        }
        else if (pItem->IsTypeId_3_3_3_2())   // 0x666DA0
        {
            // The COS the item refers to (its reference list, SItemRecord::pSpecialItemRefs): without
            // a second parameter string the first entry; else the entry of the character level (the
            // last one whose level is reached, the first one at any rate).
            // 0x9793F8..0x979419: with an empty astrParam[1] the original dereferences begin() through
            // the checked iterator (FUN_00573B50/FUN_00573520): an empty list throws
            // std::out_of_range("invalid vector<T> subscript"), it is NOT tolerated. In builds without
            // _SECURE_SCL_THROWS, front() on an empty list is undefined behaviour; at(0) reproduces the
            // original's deterministic std::out_of_range with any STL configuration.
            LVector<SItemReferenceEntry>::Type& refs = *pItem->pSpecialItemRefs;
            DWORD dwRepRef = 0;
            if (pItem->astrParam[1].empty())
            {
                dwRepRef = refs.at(0).dwRefObjId;
            }
            else
            {
                int nIndex = 0;
                for (LVector<SItemReferenceEntry>::Type::iterator it = refs.begin(); it != refs.end(); ++it, ++nIndex)
                {
                    if (it->byReqLevel <= g_pLocalPlayer->m_byLevel || !nIndex)
                        dwRepRef = it->dwRefObjId;
                }
            }

            SCharacterRecord* pRefRecord = g_GlobalDataManager.GetCharacterData(dwRepRef);   // 0x93F630
            if (pRefRecord)
            {
                STypeID refType(pRefRecord->wTypeBits);
                if (refType.IsTypeId_1_2_3_1())
                    out.push_back(2);
                else if (refType.IsTypeId_1_2_3_2())
                    out.push_back(3);
            }
        }
    }
    if (out.empty())
        out.push_back(0);
}

// 0x9794E0
static void CollectCharacterConditions(DWORD dwSub, LVector<int>::Type& out)
{
    if (!g_pLocalPlayer || dwSub != 0)
    {
        out.push_back(static_cast<int>(dwSub));
        return;
    }

    if (g_pLocalPlayer->m_byHwanCount == CICPlayer::HWAN_COUNT_MAX)
        out.push_back(1);
    if (g_pLocalPlayer->m_dwSkillPoints != 0)
        out.push_back(4);

    // quirk: HP ratio divides by the max-HP stat (+0x458) with no zero check. When it is 0 the result
    // is +inf/NaN; the <= 0.99 compare is false either way, so the branch is simply skipped.
    double dRatio = static_cast<double>(g_pLocalPlayer->GetClampedHealth())
                  / static_cast<double>(g_pLocalPlayer->m_dwMaxHealth);
    if (dRatio <= 0.99)
        out.push_back(2);

    if (g_pLocalPlayer->m_dwAbnormalMask != 0)
        out.push_back(3);

    if (out.empty())
        out.push_back(0);
}

// 0x979690: dispatch the collector for the category; the default category pushes the raw sub value.
static void CollectConditions(DWORD dwCategory, DWORD dwSubArg, LVector<int>::Type& out)
{
    out.clear();
    switch (dwCategory)
    {
    case 4: CollectItemConditions(dwSubArg, out);      break;
    case 6: CollectCharacterConditions(dwSubArg, out); break;
    case 9: CollectRegionConditions(dwSubArg, out);    break;
    default: out.push_back(static_cast<int>(dwSubArg)); break;
    }
}

// ---------------------------------------------------------------------------
// CEventGuideManagerCore
// ---------------------------------------------------------------------------

CEventGuideManagerCore::CEventGuideManagerCore()
{
    // POD base: no base ctor call in the original; just zero the two state fields and let the map
    // default-construct empty.
    nState = 0;
    qwMask = 0;
}

CEventGuideManagerCore::~CEventGuideManagerCore()
{
    qwMask = 0;
    for (ConditionMap::iterator outer = m_mapConditions.begin(); outer != m_mapConditions.end(); ++outer)
    {
        InnerConditionMap& inner = outer->second;
        for (InnerConditionMap::iterator it = inner.begin(); it != inner.end(); ++it)
        {
            // Owned raw record: operator new(0x18) in ReadCondition pairs with free in this CRT.
            free(it->second);
            it->second = 0;
        }
        inner.clear();
    }
    m_mapConditions.clear();
}

int CEventGuideManagerCore::GetGuide(DWORD dwCategory, DWORD dwSubArg)
{
    int nRepeatable = 0;
    int nGuideId = GetGuideForCondition(dwCategory, dwSubArg, &nRepeatable);   // slot 2 (virtual)
    OnGuideSelected(nGuideId, nRepeatable);                                     // slot 3 (virtual)
    return nGuideId;
}

int CEventGuideManagerCore::GetGuideForCondition(DWORD dwCategory, DWORD dwSubArg, int* pOutRepeatable)
{
    DWORD dwCondition = SelectCondition(dwCategory, dwSubArg);
    SEventGuideCondition* pEntry = FindCondition(dwCategory, dwCondition);
    if (!pEntry || !pEntry->MatchesContext(static_cast<DWORD>(qwMask), static_cast<DWORD>(qwMask >> 32)))
        return 0;   // quirk: *pOutRepeatable left untouched on the 0 paths (GetGuide pre-zeroes it)
    *pOutRepeatable = static_cast<int>(pEntry->dwRepeatable);
    return static_cast<int>(pEntry->dwGuideId);
}

void CEventGuideManagerCore::OnGuideSelected(int /*nGuideId*/, int /*nRepeatable*/)
{
    // no-op hook in Core; the derived CEventGuideManager sends the "mark guide shown" request here.
}

BOOL CEventGuideManagerCore::CheckConditionMask(const SEventGuideCondition* pEntry) const
{
    // A null entry, a non-overlapping shown-mask, or a repeatable (dwRepeatable != 0) entry all pass.
    return !pEntry
        || (qwMask & pEntry->qwMask) == 0
        || !pEntry->IsOneTime();        // 0x977060
}

SEventGuideCondition* CEventGuideManagerCore::FindCondition(DWORD dwCategory, DWORD dwConditionId)
{
    ConditionMap::iterator outer = m_mapConditions.find(dwCategory);
    if (outer == m_mapConditions.end())
        return 0;
    InnerConditionMap& inner = outer->second;
    InnerConditionMap::iterator it = inner.find(dwConditionId);
    if (it == inner.end())
        return 0;
    return it->second;
}

BOOL CEventGuideManagerCore::CheckCondition(DWORD dwCategory, DWORD dwConditionId)
{
    SEventGuideCondition* pEntry = FindCondition(dwCategory, dwConditionId);
    if (!pEntry)
        return FALSE;
    if (!pEntry->MatchesContext(static_cast<DWORD>(qwMask), static_cast<DWORD>(qwMask >> 32)))
        return FALSE;
    return CheckConditionMask(pEntry);
}

DWORD CEventGuideManagerCore::SelectCondition(DWORD dwCategory, DWORD dwSubArg)
{
    LVector<int>::Type candidates;
    CollectConditions(dwCategory, dwSubArg, candidates);

    // Special case: region category 9 / sub 4 with nState == 1 forces the single candidate 4.
    if (dwCategory == 9 && dwSubArg == 4 && nState == 1)
    {
        candidates.clear();
        candidates.push_back(4);
    }

    for (LVector<int>::Type::iterator it = candidates.begin(); it != candidates.end(); ++it)
    {
        if (CheckCondition(dwCategory, static_cast<DWORD>(*it)))
            return static_cast<DWORD>(*it);   // first passing candidate wins (collector push order)
    }
    return 0xFFFFFFFF;   // none
}

BOOL CEventGuideManagerCore::AddCondition(SEventGuideCondition* pEntry)
{
    if (!pEntry)
        return TRUE;
    // map[category][condition] = pEntry. The inner map is created on demand; the insert is a unique
    // insert, so a duplicate (category, condition) keeps the first record and frees the new one.
    if (!m_mapConditions[pEntry->dwCategory].insert(
            std::make_pair(pEntry->dwCondition, pEntry)).second)
        free(pEntry);
    return TRUE;
}

BOOL CEventGuideManagerCore::ReadCondition(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators)
{
    // GameGuideData.cpp asserts "NULL != pStr" / "NULL != pStrEnd" (the second param is the separators).
    if (!pStr || !pSeparators)
        return FALSE;

    if (!pStr->ReadInt(0, true))   // first column = enable flag; 0 skips the row
        return FALSE;

    LWString strSkip;
    pStr->ReadToken(&strSkip, pSeparators, true, false);   // skip the name column
    pStr->ReadToken(&strSkip, pSeparators, true, false);   // skip the second column

    // operator new(0x18) in the original -> malloc in this CRT (POD record, no ctor); freed with free.
    SEventGuideCondition* pEntry = static_cast<SEventGuideCondition*>(malloc(sizeof(SEventGuideCondition)));
    if (pEntry)
    {
        if (pEntry->Read(pStr, pSeparators) == 1)        // 0x978140
            AddCondition(pEntry);
        else
            free(pEntry);   // quirk: parse failure silently drops the row (still returns TRUE)
    }
    return TRUE;   // quirk: TRUE even when the allocation or the parse failed
}
