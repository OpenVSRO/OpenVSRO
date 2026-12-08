#include "CItemData.h"

#include <stdio.h>                          // swprintf_s
#include <stdlib.h>                         // free, wcstol
#include <string.h>                         // memset

#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "RefDataString.h"               // SetRefDataString, REFDATA_FOLDER_*
#include "Client/Util/StringConvert.h"               // WideToLString
#include "CDataManager.h"                // g_charVisualChangeData (0xEE73C0)
#include "Client/Object/TypeID.h"                      // STypeID::IsArmor (0x56FA30)
#include "Client/Object/Character/CICUser.h"                     // GetEquipSlotFromTypeId (0x9DB5E0)
#include "SpecialItemSet.h"         // GetSpecialItemSet / RegisterSpecialItem
#include "CSkillData.h"
#include "Client/CGlobalDataManager.h"          // g_GlobalDataManager.GetItemData (0x93F5F0)

#include "Client/Item/SRefSetItemGroup.h"             // SRefSetItemGroup::PackArmorSetKey (0x666470)
#include "Client/Item/SSetItemList.h"

// --- globals ---

// 0x973680 (cdecl): the equipment category bit of an item type word -- the armor pieces by TypeID4
// (1 head, 4 shoulders, 2 chest, 16 legs, 8 hands, 32 feet), 64 a TypeID3 6 weapon, 128 a shield,
// 256 a TypeID3 7 job suit; 0 for anything else. CItemData::Parse uses it when the item's param[6] does
// not override the mask.
static DWORD ClassifyItemType(WORD wTypeWord)
{
    const STypeID type(wTypeWord);
    if ( type.IsArmor() )
    {
        switch ( type.GetTID4() )
        {
        case 1: return 1;
        case 2: return 4;
        case 3: return 2;
        case 4: return 16;
        case 5: return 8;
        case 6: return 32;
        }
    }
    if ( type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 6 )
        return 64;
    if ( type.IsShield() )                                      // 0x56FAB0
        return 128;
    if ( type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 7 )
        return 256;
    return 0;
}

// ------------------------------------------------------------------- SItemRecord

// 0x974870 (folded)
SItemRecord::SItemRecord()
{
    // The SObjectDefinition base and the 20 astrParam slots construct themselves. Zero the two POD
    // runs of the extension that surround the string array.
    memset(&dwExt1C0, 0, (char*)&astrParam[0] - (char*)&dwExt1C0);
    memset(&byExt534, 0, (char*)this + sizeof(SItemRecord) - (char*)&byExt534);
}

// 0x973A90 (folded): the string array and the base tear themselves down.
SItemRecord::~SItemRecord()
{
}

// 0x973640
BOOL SItemRecord::HasModelFile() const
{
    if ( !strModelFile.empty() )
        return TRUE;
    if ( !dwOrgObjID )
        return FALSE;
    const SItemRecord* pOrg = g_GlobalDataManager.GetItemData(dwOrgObjID);   // 0x93F5F0
    return pOrg && !pOrg->strModelFile.empty();
}

// ------------------------------------------------------------------- CItemData

// 0x974A00
CItemData::CItemData()
    : m_pExtra(NULL)
    , m_dwPadC(0)
{
    m_record.dwShopNpcID = 0;       // explicit in the original ctor (already zeroed by the record)
}

// 0x976640 (dtor body); vslot-0 deleting dtor 0x9766C0 runs this then free(this) when flagged.
CItemData::~CItemData()
{
    if (m_pExtra)
    {
        delete m_pExtra;                        // 0x975910, then free
        m_pExtra = NULL;
    }
    // m_record destructs automatically.
}

// 0x975A10
DWORD CItemData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_record.ParseObjectDefinition(pLine, pSeparators);         // 0x972910 shared

    m_record.dwExt1C0 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1C4 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1C8 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1CC = (DWORD)pLine->ReadInt(NULL, true);
    m_record.byExt1D0 = (BYTE)pLine->ReadInt(NULL, true);

    // Set registration.
    m_record.dwSetId = (DWORD)pLine->ReadInt(NULL, true);
    if (m_record.dwSetId)
    {
        SRefSetItemGroup* pSet = g_GlobalDataManager.FindSetItemGroup(m_record.dwSetId);   // 0x941280
        if (pSet)                                               // quirk 6: silently skipped if absent
        {
            int nNeed = 1;
            int nIdx = GetEquipSlotFromTypeId(m_record.wTypeBits);          // 0x9DB5E0
            pSet->dwEquipSlotMask |= (1u << nIdx);
            if (nIdx >= 11)
            {
                pSet->dwEquipSlotMask |= 0x1000;
                nNeed = 2;                                      // two slots for idx >= 11
            }
            DWORD dwKey;
            if (STypeID(m_record.wTypeBits).IsArmor())   // 0x56FA30
                dwKey = pSet->PackArmorSetKey(m_record.GetTID3(), m_record.byCountryCopy,
                                              (BYTE)m_record.dwExt1C4, m_record.byExt1D0,
                                              (BYTE)m_record.dwRarity);
            else
                dwKey = (pSet->dwID << 16)
                      | (9 * (m_record.byCountryCopy
                              + 3 * (m_record.byExt1D0 + 37 * m_record.dwRarity)) + 5);
            SSetItemList* pList = g_GlobalDataManager.GetOrCreateSetItemList(dwKey);  // 0x946D30
            for (int i = 0; i < SSetItemList::ITEM_COUNT && nNeed; ++i)
            {
                if (pList->adwItem[i] == m_record.dwID)
                    --nNeed;
                if (pList->adwItem[i] == 0)
                {
                    pList->adwItem[i] = m_record.dwID;
                    --nNeed;
                }
            }
        }
    }

    // Numeric columns rec +0x1D8 .. +0x2B0 (int(F) = read-float-truncate, quirk 1).
    m_record.dwExt1D8 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt1DC = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt1E0 = pLine->ReadFloat(NULL, true);
    m_record.fExt1E4 = pLine->ReadFloat(NULL, true);
    m_record.fExt1E8 = pLine->ReadFloat(NULL, true);
    m_record.dwExt1EC = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt1F0 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt1F4 = pLine->ReadFloat(NULL, true);
    m_record.fExt1F8 = pLine->ReadFloat(NULL, true);
    m_record.fExt1FC = pLine->ReadFloat(NULL, true);
    m_record.fExt200 = pLine->ReadFloat(NULL, true);
    m_record.dwExt204 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt208 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 6; ++i)
        m_record.afExt20C[i] = pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 4; ++i)
        m_record.afExt224[i] = pLine->ReadFloat(NULL, true) / 1000.0f;
    for (int i = 0; i < 9; ++i)
        m_record.adwExt234[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 4; ++i)
        m_record.adwExt258[i] = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt268 = pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 4; ++i)
        m_record.adwExt26C[i] = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt27C = pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 8; ++i)
        m_record.afExt280[i] = pLine->ReadFloat(NULL, true) / 1000.0f;
    m_record.dwExt2A0 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt2A4 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt2A8 = pLine->ReadFloat(NULL, true);
    m_record.dwExt2AC = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt2B0 = (DWORD)(int)pLine->ReadFloat(NULL, true);

    // 20 param slots: (type, string). A string "name:value" is split into local copies (the slot keeps
    // the whole text -- the expression objects below parse it); COOLTIME:<hex> sets the cool-time byte
    // and remembers its param type (quirk 2).
    m_record.byCoolTime = 0;
    m_record.dwCoolTimeParamId = 0;
    LWString strToken;
    for (int i = 0; i < 20; ++i)
    {
        m_record.adwParamType[i] = (DWORD)pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_record.astrParam[i], strToken.c_str(), REFDATA_FOLDER_NONE);

        LWString& strParam = m_record.astrParam[i];
        if (!strParam.empty())
        {
            size_t nColon = strParam.find(L':');
            if (nColon != LWString::npos && nColon > 0)
            {
                LWString strName = strParam.substr(0, nColon);
                LWString strValue = strParam.substr(nColon + 1);
                if (strName == L"COOLTIME")
                {
                    m_record.byCoolTime = (BYTE)wcstol(strValue.c_str(), NULL, 16);
                    m_record.dwCoolTimeParamId = m_record.adwParamType[i];
                }
            }
        }
    }

    m_record.byExt534 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byExt535 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.dwExt538 = (DWORD)pLine->ReadInt(NULL, true);

    // Special-item indexing.
    LString strCodeNarrow = WideToLString(m_record.strCodeName);
    RegisterSpecialItem(GetSpecialItemSet(), m_record.dwID, &m_record.wTypeBits, strCodeNarrow);   // 0x9756A0

    // Expression objects: only for a specific item type (tid1/2/3 == 3/3/13, tid4 in {14,15}).
    if (m_record.GetTID1() == 3 && m_record.GetTID2() == 3 && m_record.GetTID3() == 13
        && (m_record.GetTID4() == 14 || m_record.GetTID4() == 15))
    {
        m_pExtra = new SItemExtraData;                                          // 0x24, ctor 0x975850
        for (int i = 1; i <= 4; ++i)
            if (m_record.adwParamType[i] == 1)
            {
                LString strExpr = WideToLString(m_record.astrParam[i]);
                m_pExtra->ParseExpressionObjects(strExpr);                      // 0x82F310
            }
    }

    // Equipment category mask (and visual-change registration).
    if (m_record.GetTID1() == 3 && m_record.GetTID2() == 1)
    {
        m_record.dwItemCategoryMask = ((int)m_record.adwParamType[6] < 0)
            ? ClassifyItemType(m_record.wTypeBits)
            : m_record.adwParamType[6];                         // quirk 3: param[6] overrides
        if (m_record.GetTID3() == 6)
            m_record.dwItemCategoryMask |= 0x40;
        g_charVisualChangeData.AddValidObjectId(m_record.dwID, (int)m_record.dwItemCategoryMask);
    }
    else
    {
        m_record.dwItemCategoryMask = (DWORD)-1;
    }

    return m_record.dwID;
}

// 0x974FA0: companion objects, five-object lists, item skills, and socket-stone skills.
// Not in the original: the original leaves the fields of its stack SItemReferenceEntry that a
// branch does not set uninitialised (and reuses one entry for every push of a branch); here every
// entry starts zeroed. The consumers read only the fields each branch sets.
int CItemData::CollectReferences(LVector<SItemReferenceEntry>::Type* pOutRefs)
{
    if (m_record.IsTypeId_3_3_3_2())
    {
        if (m_record.astrParam[1].empty())
        {
            // 0x9752D9: a single unsuffixed object code, available at every level.
            const SObjectDefinition* pObject =
                g_GlobalDataManager.FindObjectRecordByCodeName(m_record.astrParam[0]);
            SItemReferenceEntry entry = {0};
            entry.dwRefObjId = pObject->dwID;
            pOutRefs->push_back(entry);
        }
        else
        {
            LWString strLevels = m_record.astrParam[1];
            while (!strLevels.empty())
            {
                const size_t nComma = strLevels.find(L',');
                // 0x9750B6 / 0x97525C: the original consumes only comma-terminated,
                // nonempty tokens; a final unterminated token is discarded.
                if (nComma == LWString::npos || nComma == 0)
                    break;
                const BYTE byLevel = static_cast<BYTE>(_wtoi(strLevels.substr(0, nComma + 1).c_str()));
                strLevels = strLevels.substr(nComma + 1);

                // 0x975191..0x9751EB: the original format at 0xDA214C is L"%s_%d".
                wchar_t szCode[256];
                swprintf_s(szCode, 0x100, L"%s_%d", m_record.astrParam[0].c_str(),
                           static_cast<int>(byLevel));
                const SObjectDefinition* pObject =
                    g_GlobalDataManager.FindObjectRecordByCodeName(LWString(szCode));
                if (pObject)
                {
                    SItemReferenceEntry entry = {0};
                    entry.byReqLevel = byLevel;
                    entry.dwRefObjId = pObject->dwID;
                    pOutRefs->push_back(entry);
                }
            }
        }
    }
    else if (!m_record.Bionic() && m_record.GetTID1() == 3 && m_record.GetTID2() == 3)
    {
        const BYTE byTID3 = m_record.GetTID3();
        const BYTE byTID4 = m_record.GetTID4();
        if (byTID3 == 11 && (byTID4 == 3 || byTID4 == 4))
        {
            // 0x97559E..0x975632: five object codes, preserving zero for an unknown code.
            SItemReferenceEntry entry = {0};
            for (int i = 0; i < 5; ++i)
            {
                const SObjectDefinition* pObject =
                    g_GlobalDataManager.FindObjectRecordByCodeName(m_record.astrParam[i]);
                entry.adwRefObjIds[i] = pObject ? pObject->dwID : 0;
            }
            pOutRefs->push_back(entry);
        }
        else if ((byTID3 == 1 && byTID4 == 10)
                 || (byTID3 == 13 && byTID4 >= 1 && byTID4 <= 3)
                 || (m_record.IsTypeId_3_3_13_15() && (m_record.adwParamType[5] & 2)))
        {
            // 0x9753A6..0x97551A: normal items use Param1; charged items use the last PSU1 key.
            LWString strSkillCode;
            if (m_record.IsTypeId_3_3_13_15() && (m_record.adwParamType[5] & 2))
            {
                for (SItemExtraData::DataStreamMap::iterator it = m_pExtra->m_mapAll.begin();
                     it != m_pExtra->m_mapAll.end(); ++it)
                {
                    if (it->second->m_dw04 == 'PSU1')
                        strSkillCode = MultiToLWString(it->first);
                }
            }
            else
            {
                strSkillCode = m_record.astrParam[0];
            }
            const SSkillRecord* pSkill = g_GlobalDataManager.FindSkillRecordByCodeName(strSkillCode);
            SItemReferenceEntry entry = {0};
            entry.dwLinkedId = pSkill->dwID;
            pOutRefs->push_back(entry);
        }
        else if (byTID3 == 11 && byTID4 == 8)
        {
            // 0x975558..0x975597: Param3..Param7, stop at the first empty code, skip unknown skills.
            for (int i = 2; i < 7 && !m_record.astrParam[i].empty(); ++i)
            {
                const SSkillRecord* pSkill =
                    g_GlobalDataManager.FindSkillRecordByCodeName(m_record.astrParam[i]);
                if (pSkill)
                {
                    SItemReferenceEntry entry = {0};
                    entry.dwLinkedId = pSkill->dwID;
                    pOutRefs->push_back(entry);
                }
            }
        }
    }
    // The existing callers consume the output vector, not this legacy return value.
    return 0;
}
