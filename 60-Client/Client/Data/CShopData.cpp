#include "CShopData.h"
#include "Client/CGlobalDataManager.h"           // g_GlobalDataManager: the shop tab and shop item maps
#include "ShopTabData.h"                 // CShopTabData::GetData
#include "RefDataString.h"                   // SetRefDataString
#include "gfxmainframe/String/StringProcessW.h"  // CStringProcessW::ReadToken / ReadInt

#include <stdlib.h>   // free
#include <string.h>   // memset

namespace
{
    // The tab id slots of a shop row.
    const int kTabSlots = 10;
}

// 0x95EAF0
CShopData::CShopData()
{
    // m_mapTabsByGroup and the 4 LWString members of m_Data are built by the implicit member
    // initializers (the map allocates its tree head node; each LWString sets size 0, capacity 7,
    // buf[0] = L'\0'). Nothing else runs implicitly.
    memset(m_adwUnused, 0, sizeof(m_adwUnused));   // zero +0x10..0x37 (dead block, never read)

    // Original runs a redundant m_mapTabsByGroup.clear() here on the just-constructed empty map;
    // dropped (behaviour identical, no node to free yet).

    // Quirk: the ctor leaves m_Data.nID, nField3C, nField40 and anTabID[] uninitialised; only the
    // strings and the +0x10 block are set. Matched by not touching those members here.
}

// 0x95E950
CShopData::~CShopData()
{
    // Free each group's tab-id list. The list OBJECT was raw-allocated (operator new(0xC) / malloc) by
    // LinkTabs, so its nodes are released by the list destructor and the control block itself by free()
    // -- the original's manual malloc'd-list pattern, kept as-is.
    for (TabsByGroupMap::iterator it = m_mapTabsByGroup.begin(); it != m_mapTabsByGroup.end(); ++it)
    {
        TabIdList* pList = it->second;
        pList->~TabIdList();   // frees the list's pooled head and data nodes
        free(pList);           // frees the raw-allocated list control block
    }
    m_mapTabsByGroup.clear();

    // Implicit after this: ~SShopDataRecord (the 4 ~LWString, helper 0x95E530) and ~TabsByGroupMap
    // (frees the tree head node). The map holds owned lists, not borrowed records, so there is nothing
    // borrowed to leave alone.
}

// 0x95E5F0
int CShopData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strField20, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_Data.nField3C = pLine->ReadInt(NULL, true);
    m_Data.nField40 = pLine->ReadInt(NULL, true);
    for (int i = 0; i < kTabSlots; ++i)
        m_Data.anTabID[i] = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strField6C, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strField88, strToken.c_str(), REFDATA_FOLDER_NONE);
    return m_Data.nID;
}

// 0x95E790
void CShopData::LinkTabs()
{
    for (int i = 0; i < kTabSlots; ++i)
    {
        int nTabID = m_Data.anTabID[i];
        if (!nTabID)
            continue;

        // 0x937DA0 (CGlobalDataManager index FindRecordAt800): the tab record in the shop tab map. The
        // original uses the result without a check.
        LMap<DWORD, CShopTabData*>::Type::iterator itTab = g_GlobalDataManager.m_mapShopTabData.find(nTabID);
        CShopTabData* pTab = (itTab != g_GlobalDataManager.m_mapShopTabData.end()) ? itTab->second : NULL;
        SShopTabRecord* pTabRecord = pTab->GetData();

        // 0x937960 (index FindRecordAt812): the shop item list of this tab (m_mapShopItems); a tab without
        // shop items is not linked.
        LMap<DWORD, LList<CShopItemData*>::Type*>::Type::iterator itItems =
            g_GlobalDataManager.m_mapShopItems.find(pTabRecord->nID);
        if (itItems == g_GlobalDataManager.m_mapShopItems.end() || !itItems->second)
            continue;

        DWORD dwGroup = pTab->GetData()->nGroupID;
        TabsByGroupMap::iterator itGroup = m_mapTabsByGroup.find(dwGroup);
        if (itGroup == m_mapTabsByGroup.end())
        {
            // The list object is raw-allocated (freed with free() in the destructor).
            TabIdList* pList = new TabIdList;
            pList->push_back(nTabID);
            m_mapTabsByGroup.insert(std::make_pair(dwGroup, pList));
        }
        else
        {
            itGroup->second->push_back(nTabID);
        }
    }
}
