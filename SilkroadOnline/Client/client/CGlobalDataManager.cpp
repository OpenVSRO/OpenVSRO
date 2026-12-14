#include "client/CGlobalDataManager.h"
#include "project/client_runtime_report.h"

#include <stdlib.h>     // _wtol, free
#include <string.h>     // strlen, _strlwr_s, memcpy, memset
#include <wchar.h>      // wcscmp, wcslen
#include <new>          // ::operator new
#include <time.h>         // struct tm, _mktime32

#include "BSLib/BSDebug.h"                            // BSAssertDialog
#include "GFXFileManager/FileManager.h"               // IFileManager (Open 11 / Close 17 / Read 18 / GetFileSize 35)
#include "gfx/gfxmainframe/StringLineReaderW.h"       // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"          // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h"       // STRING_SEPARATORS_W
#include "BSLib/Util/StringCheck.h"                   // CStringLineReader, CStringProcess, STRING_SEPARATORS
#include "client/StringConvert.h"                     // WideToLString
#include "client/TypeID.h"                            // STypeID
#include "client/Data/RefShopLookups.h"               // the shop record classes of the finders
#include "client/Data/SObjectDefinition.h"
#include "client/Data/CCharacterData.h"
#include "client/Data/CItemData.h"
#include "client/Data/CTeleportBuilding.h"
#include "client/Data/MasteryData.h"
#include "client/Data/GameGuideData.h"
#include "client/Data/LevelData.h"
#include "client/Data/ActionWndData.h"
#include "client/Data/ShopGroupData.h"
#include "client/Data/ShopTabData.h"
#include "client/Data/TeleportData.h"
#include "client/Data/NPCChatData.h"
#include "client/Data/SkillGroupData.h"
#include "client/Data/MagicOptionData.h"
#include "client/Data/DropGoldData.h"
#include "client/Data/NPCPosData.h"
#include "client/Data/GhachaNpcData.h"
#include "client/Data/LevelGoldData.h"
#include "client/Data/StallNetworkData.h"
#include "client/Data/CRefShopTabGroupData.h"
#include "client/Data/CShopItemData.h"
#include "client/Data/CRefShopdata.h"
#include "client/Data/CRefPackageItemData.h"
#include "client/Data/CRefShopGoodsData.h"
#include "client/Data/CRefShopGroupData.h"
#include "client/Data/CRefMappingShopGroup.h"
#include "client/Data/CRefShopTabData.h"
#include "client/Data/CRefMappingShopWithTabData.h"
#include "client/Data/CRefScrapOfPackageItemData.h"
#include "client/Data/CRefPricePolicyOfItem.h"
#include "client/Data/CRefAccessPermissionOfShop.h"
#include "client/Data/CRefTreatItemOfShop.h"
#include "client/Data/CRefRewardPolicyToSellPackageItem.h"
#include "client/Data/CRefRewardPolicyToBuyScrapItem.h"
#include "client/Data/CRefRewardPolicyToSellScrapItem.h"
#include "client/Data/CRefConditionToSellPackageItem.h"
#include "client/Data/CRefConditionToBuyScrapItem.h"
#include "client/Data/CRefConditionToSellScrapItem.h"
#include "client/Data/CShopItemStockQuantity.h"
#include "client/Data/CShopItemStockPeriod.h"
#include "client/Data/GameWorldData.h"
#include "client/SShrineReputationEntry.h"    // the shrine entries of m_map764
#include "client/Data/GameWorldConfigData.h"
#include "client/Data/EventData.h"
#include "client/Data/MallItemMenuListData.h"
#include "client/Data/MessageTipData.h"
#include "client/Data/SNpcCustomizationRecord.h"
#include "client/FmnTidGroupMapRecord.h"
#include "client/WorldMap_MapInfo.h"
#include "client/WorldMap_DungeonMapInfo.h"
#include "client/WorldMap_LocalInfo.h"
#include "client/WorldMap_InstanceInfo.h"
#include "client/WorldMapInstanceData.h"
#include "client/CShopData.h"
#include "client/TeleportLink.h"
#include "client/TeleportLinkRecord.h"
#include "client/CQuestData.h"
#include "client/CQuestRewardData.h"
#include "client/CGhachaItemSetData.h"
#include "client/CWorldMapGuideDataManager.h"
#include "client/CWorldMapGuideData.h"
#include "client/CEventGuideManagerCore.h"
#include "client/SMallHotItem.h"
#include "client/SWorldMapGuideSection.h"
#include "client/SSiegeBlessBuff.h"
#include "client/SForceAddObject.h"
#include "client/SOptionalTeleport.h"
#include "client/SRefSetItemGroup.h"
#include "client/SSetItemList.h"
#include "client/SCollectionBookTheme.h"
#include "client/SCollectionBookItem.h"
#include "client/SGroupWorldConfig.h"
#include "Landscape/MapEngine/SWorld.h"          // g_World
#include "client/Data/CSkillData.h"
#include "client/CEventGuideManager.h"
#include "client/SSiegeFortressRecord.h"
#include "client/SSiegeItemForgeRecord.h"
#include "client/SMagicOptGroupRecord.h"
#include "client/SRentItemRecord.h"
#include "client/SGhachaTreeCategory.h"
#include "client/SItemOptAbilityRecord.h"
#include "client/SItemOptLevelRecord.h"
#include "client/SEventZoneRecord.h"
#include "client/SStructNameRecord.h"
#include "client/SSiegeFortressReward.h"
#include "client/SMagicOptionAssign.h"
#include "client/SPlayerSkillLists.h"
#include "client/CTextStringManager.h"           // g_TextStringManager
#include "client/CSOItem.h"
#include "client/CSOPackageItem.h"
#include "client/WStringFromQuotedLine.h"
#include "client/CItemEffect.h"
#include "client/SStructureVisual.h"            // ParseStructureVisualRecord (ICATStruct.cpp)
#include "NavMesh_new/RegionManagerBody.h"      // NavPlace, SNavCallBack (the event zones' objects)
#include "EngineCommon/EngineMath.h"            // Vector3
#include "client/CICPlayer.h"                   // g_pLocalPlayer
#include "client/CQuestManager.h"
#include "client/SMapMarker.h"
#include "client/GlobalEffectManager.h"         // GetSkillIdByCodeNameMap
#include <stdio.h>                               // swprintf_s
#include "client/WStringFormat.h"                // FormatWString
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)

// --- the data loader's free helpers --------------------------------------------------------------

namespace
{
    // 0x00EAE948 / 0x00EAE758: the two key tables of the skilldataenc.txt stream (DecodeBuffer).
    const BYTE s_abyStreamKeyA[167] =
    {
        0x07, 0x83, 0xBC, 0xEE, 0x4B, 0x79, 0x19, 0xB6, 0x2A, 0x53, 0x4F, 0x3A, 0xCF, 0x71, 0xE5, 0x3C,
        0x2D, 0x18, 0x14, 0xCB, 0xB6, 0xBC, 0xAA, 0x9A, 0x31, 0x42, 0x3A, 0x13, 0x42, 0xC9, 0x63, 0xFC,
        0x54, 0x1D, 0xF2, 0xC1, 0x8A, 0xDD, 0x1C, 0xB3, 0x52, 0xEA, 0x9B, 0xD7, 0xC4, 0xBA, 0xF8, 0x12,
        0x74, 0x92, 0x30, 0xC9, 0xD6, 0x56, 0x15, 0x52, 0x53, 0x60, 0x11, 0x33, 0xC5, 0x9D, 0x30, 0x9A,
        0xE5, 0xD2, 0x93, 0x99, 0xEB, 0xCF, 0xAA, 0x79, 0xE3, 0x78, 0x6A, 0xB9, 0x02, 0xE0, 0xCE, 0x8E,
        0xF3, 0x63, 0x5A, 0x73, 0x74, 0xF3, 0x72, 0xAA, 0x2C, 0x9F, 0xBB, 0x33, 0x91, 0xDE, 0x5F, 0x91,
        0x66, 0x48, 0xD1, 0x7A, 0xFD, 0x3F, 0x91, 0x3E, 0x5D, 0x22, 0xEC, 0xEF, 0x7C, 0xA5, 0x43, 0xC0,
        0x1D, 0x4F, 0x60, 0x7F, 0x0B, 0x4A, 0x4B, 0x2A, 0x43, 0x06, 0x46, 0x14, 0x45, 0xD0, 0xC5, 0x83,
        0x92, 0xE4, 0x16, 0xD0, 0xA3, 0xA1, 0x13, 0xDA, 0xD1, 0x51, 0x07, 0xEB, 0x7D, 0xCE, 0xA5, 0xDB,
        0x78, 0xE0, 0xC1, 0x0B, 0xE5, 0x8E, 0x1C, 0x7C, 0xB4, 0xDF, 0xED, 0xB8, 0x53, 0xBA, 0x2C, 0xB5,
        0xBB, 0x56, 0xFB, 0x68, 0x95, 0x6E, 0x65
    };
    const BYTE s_abyStreamKeyB[495] =
    {
        0x0D, 0x05, 0x90, 0x41, 0xF9, 0xD0, 0x65, 0xBF, 0xF9, 0x0B, 0x15, 0x93, 0x80, 0xFB, 0x01, 0x02,
        0xB6, 0x08, 0xC4, 0x3C, 0xC1, 0x49, 0x94, 0x4D, 0xCE, 0x1D, 0xFD, 0x69, 0xEA, 0x19, 0xC9, 0x57,
        0x9C, 0x4D, 0x84, 0x62, 0xE3, 0x67, 0xF9, 0x87, 0xF4, 0xF9, 0x93, 0xDA, 0xE5, 0x15, 0xF1, 0x4C,
        0xA4, 0xEC, 0xBC, 0xCF, 0xDD, 0xB3, 0x6F, 0x04, 0x3D, 0x70, 0x1C, 0x74, 0x21, 0x6B, 0x00, 0x71,
        0x31, 0x7F, 0x54, 0xB3, 0x72, 0x6C, 0xAA, 0x42, 0xC1, 0x78, 0x61, 0x3E, 0xD5, 0xF2, 0xE1, 0x27,
        0x36, 0x71, 0x3A, 0x25, 0x36, 0x57, 0xD1, 0xF8, 0x70, 0x86, 0xBD, 0x0E, 0x58, 0xB3, 0x76, 0x6D,
        0xC3, 0x50, 0xF6, 0x6C, 0xA0, 0x10, 0x06, 0x64, 0xA2, 0xD6, 0x2C, 0xD4, 0x27, 0x30, 0xA5, 0x36,
        0x1C, 0x1E, 0x3E, 0x58, 0x9D, 0x59, 0x76, 0x9D, 0xA7, 0x42, 0x5A, 0xF0, 0x00, 0xBC, 0x69, 0x31,
        0x40, 0x1E, 0xFA, 0x09, 0x1D, 0xE7, 0xEE, 0xE4, 0x54, 0x89, 0x36, 0x7C, 0x67, 0xC8, 0x65, 0x22,
        0x7E, 0xA3, 0x60, 0x44, 0x1E, 0xBC, 0x68, 0x6F, 0x15, 0x2A, 0xFD, 0x9D, 0x3F, 0x36, 0x6B, 0x28,
        0x06, 0x67, 0xFE, 0xC6, 0x49, 0x6B, 0x9B, 0x3F, 0x80, 0x2A, 0xD2, 0xD4, 0xD3, 0x20, 0x1B, 0x96,
        0xF4, 0xD2, 0xCA, 0x8C, 0x74, 0xEE, 0x0B, 0x6A, 0xE1, 0xE9, 0xC6, 0xD2, 0x6E, 0x33, 0x63, 0xC0,
        0xE9, 0xD0, 0x37, 0xA9, 0x3C, 0xF7, 0x18, 0xF2, 0x4A, 0x74, 0xEC, 0x41, 0x61, 0x7A, 0x19, 0x47,
        0x8F, 0xA0, 0xBB, 0x94, 0x8F, 0x3D, 0x11, 0x11, 0x26, 0xCF, 0x69, 0x18, 0x1B, 0x2C, 0x87, 0x6D,
        0xB3, 0x22, 0x6C, 0x78, 0x41, 0xCC, 0xC2, 0x84, 0xC5, 0xCB, 0x01, 0x6A, 0x37, 0x00, 0x01, 0x65,
        0x4F, 0xA7, 0x85, 0x85, 0x15, 0x59, 0x05, 0x67, 0xF2, 0x4F, 0xAB, 0xB7, 0x88, 0xFA, 0x69, 0x24,
        0x9E, 0xC6, 0x7B, 0x3F, 0xD5, 0x0E, 0x4D, 0x7B, 0xFB, 0xB1, 0x21, 0x3C, 0xB0, 0xC0, 0xCB, 0x2C,
        0xAA, 0x26, 0x8D, 0xCC, 0xDD, 0xDA, 0xC1, 0xF8, 0xCA, 0x7F, 0x6A, 0x3F, 0x2A, 0x61, 0xE7, 0x60,
        0x5C, 0xCE, 0xD3, 0x4C, 0xAC, 0x45, 0x40, 0x62, 0xEA, 0x51, 0xF1, 0x66, 0x5D, 0x2C, 0x45, 0xD6,
        0x8B, 0x7D, 0xCE, 0x9C, 0xF5, 0xBB, 0xF7, 0x52, 0x24, 0x1A, 0x13, 0x02, 0x2B, 0x00, 0xBB, 0xA1,
        0x8F, 0x6E, 0x7A, 0x33, 0xAD, 0x5F, 0xF4, 0x4A, 0x82, 0x76, 0xAB, 0xDE, 0x80, 0x98, 0x8B, 0x26,
        0x4F, 0x33, 0xD8, 0x68, 0x1E, 0xD9, 0xAE, 0x06, 0x6B, 0x7E, 0xA9, 0x95, 0x67, 0x60, 0xEB, 0xE8,
        0xD0, 0x7D, 0x07, 0x4B, 0xF1, 0xAA, 0x9A, 0xC5, 0x29, 0x93, 0x9D, 0x5C, 0x92, 0x3F, 0x15, 0xDE,
        0x48, 0xF1, 0xCA, 0xEA, 0xC9, 0x78, 0x3C, 0x28, 0x7E, 0xB0, 0x46, 0xD3, 0x71, 0x6C, 0xD7, 0xBD,
        0x2C, 0xF7, 0x25, 0x2F, 0xC7, 0xDD, 0xB4, 0x6D, 0x35, 0xBB, 0xA7, 0xDA, 0x3E, 0x3D, 0xA7, 0xCA,
        0xBD, 0x87, 0xDD, 0x9F, 0x22, 0x3D, 0x50, 0xD2, 0x30, 0xD5, 0x14, 0x5B, 0x8F, 0xF4, 0xAF, 0xAA,
        0xA0, 0xFC, 0x17, 0x3D, 0x33, 0x10, 0x99, 0xDC, 0x76, 0xA9, 0x40, 0x1B, 0x64, 0x14, 0xDF, 0x35,
        0x68, 0x66, 0x5B, 0x49, 0x05, 0x33, 0x68, 0x26, 0xC8, 0xBA, 0xD1, 0x8D, 0x39, 0x2B, 0xFB, 0x3E,
        0x24, 0x52, 0x2F, 0x9A, 0x69, 0xBC, 0xF2, 0xB2, 0xAC, 0xB8, 0xEF, 0xA1, 0x17, 0x29, 0x2D, 0xEE,
        0xF5, 0x23, 0x21, 0xEC, 0x81, 0xC7, 0x5B, 0xC0, 0x82, 0xCC, 0xD2, 0x91, 0x9D, 0x29, 0x93, 0x0C,
        0x9D, 0x5D, 0x57, 0xAD, 0xD4, 0xC6, 0x40, 0x93, 0x8D, 0xE9, 0xD3, 0x35, 0x9D, 0xC6, 0xD3
    };
}

// 0x4F5140 (cdecl): adds a key stream (s_abyStreamKeyA[pos % 167] - s_abyStreamKeyB[pos % 495]) to
// nSize bytes of pData, the stream position starting at nKey + nStart (skilldataenc.txt, the on-demand
// row reader 0x93EF10).
void DecodeBuffer(BYTE* pData, int nSize, int nKey, unsigned int nStart)
{
    unsigned int nPos = nStart + nKey;
    for (unsigned int i = 0; i < (unsigned int)nSize; ++i, ++nPos)
        pData[i] = (BYTE)(pData[i] + s_abyStreamKeyA[nPos % 167] - s_abyStreamKeyB[nPos % 495]);
}

// 0x4FA040 (cdecl): a UTF-16 file image (dwSize bytes, byte-order mark first) as a new ANSI text
// (release with free: operator new is malloc in this CRT); its length into *pnLength.
char* ConvertUtf16FileToAnsi(const void* pData, DWORD dwSize, int* pnLength)
{
    const WCHAR* pszText = static_cast<const WCHAR*>(pData) + 1;     // after the byte-order mark
    const int nChars = (int)dwSize / 2 - 1;
    *pnLength = WideCharToMultiByte(CP_ACP, 0, pszText, nChars, NULL, 0, NULL, NULL);
    char* pszAnsi = static_cast<char*>(operator new(*pnLength + 1));
    WideCharToMultiByte(CP_ACP, 0, pszText, nChars, pszAnsi, *pnLength, NULL, NULL);
    pszAnsi[*pnLength] = 0;
    return pszAnsi;
}

namespace
{
    // The key of the skilldataenc.txt stream (DecodeBuffer) and the bytes it leaves undecoded at the
    // end of the file.
    const int SKILLDATA_KEY        = 0x8C1F;
    const int SKILLDATA_PLAIN_TAIL = 22;

    // The event-guide categories of an item (RequestItemGuide) and an opened window (RequestWindowGuide).
    const DWORD GUIDE_CATEGORY_LEVEL  = 1;
    const DWORD GUIDE_CATEGORY_QUEST  = 2;
    const DWORD GUIDE_CATEGORY_TARGET = 3;
    const DWORD GUIDE_CATEGORY_ITEM   = 4;
    const DWORD GUIDE_CATEGORY_JOB    = 5;
    const DWORD GUIDE_CATEGORY_STATUS = 6;
    const DWORD GUIDE_CATEGORY_HOTKEY = 7;
    const DWORD GUIDE_CATEGORY_WINDOW = 8;
    const DWORD GUIDE_CATEGORY_STALL  = 9;    // the actions
    const DWORD GUIDE_ACTION_1        = 1;
    const DWORD GUIDE_ACTION_MOVE     = 2;
    const DWORD GUIDE_ACTION_MOVE_2   = 3;
    const DWORD GUIDE_ACTION_4        = 4;
    const DWORD GUIDE_STALL_ENTERED   = 5;
    const DWORD GUIDE_ACTION_MENTOR   = 6;
    // The country of the usable character lists (GetUsableCharacterObjects).
    const BYTE  COUNTRY_CHINA         = 0;
    const BYTE  COUNTRY_EUROPE        = 1;

    // The service column of most tables: rows with 0 are skipped.
    int ReadIntColumn(CStringProcessW* pLine)
    {
        return pLine->ReadInt(NULL, true);
    }

    void ReadTokenColumn(CStringProcessW* pLine, LWString* pstrToken, STRING_SEPARATORS_W* pSeparators)
    {
        pLine->ReadToken(pstrToken, pSeparators, true, false);
    }

    bool IsToken(const LWString& strToken, const wchar_t* psz)
    {
        return wcscmp(strToken.c_str(), psz) == 0;
    }
}

// 0x4FA1C0 (cdecl; also called by 0x4FAC00): mktime of tm with daylight saving time on.
__time32_t MakeDaylightTime(struct tm* pTime)
{
    pTime->tm_isdst = 1;
    return _mktime32(pTime);
}

namespace
{
    // LoadData data type 99: a "YYYY-MM-DD hh:mm:ss" column as a time (MakeDaylightTime).
    __time32_t ParseRentTime(const LWString& strTime)
    {
        CStringProcessW lineTime;
        lineTime.Attach(const_cast<wchar_t*>(strTime.c_str()));
        struct tm tmTime;
        memset(&tmTime, 0, sizeof(tmTime));
        tmTime.tm_year = lineTime.ReadInt(NULL, true) - 1900;
        lineTime.SkipTo(L'-', true);
        tmTime.tm_mon = lineTime.ReadInt(NULL, true) - 1;
        lineTime.SkipTo(L'-', true);
        tmTime.tm_mday = lineTime.ReadInt(NULL, true);
        lineTime.SkipTo(L' ', true);
        tmTime.tm_hour = lineTime.ReadInt(NULL, true);
        lineTime.SkipTo(L':', true);
        tmTime.tm_min = lineTime.ReadInt(NULL, true);
        lineTime.SkipTo(L':', true);
        tmTime.tm_sec = lineTime.ReadInt(NULL, true);
        return MakeDaylightTime(&tmTime);
    }

    // 0x745100 (index ReadCategoryHierarchy; thiscall on the tree): one refgachatreeforclientuidata
    // row with a nonzero service byte. A new category takes the row's TypeID and name; the item is
    // filed in its category (a second item of an ID replaces the first, which is freed; the original
    // leaks it).
    void ReadCategoryHierarchy(CGlobalDataManager::GhachaTree* pTree, CStringProcessW* pLine,
                               STRING_SEPARATORS_W* pSeparators)
    {
        if (!(BYTE)pLine->ReadInt(NULL, true))
            return;
        BYTE byTID1 = (BYTE)pLine->ReadInt(NULL, true);
        BYTE byTID2 = (BYTE)pLine->ReadInt(NULL, true);
        BYTE byTID3 = (BYTE)pLine->ReadInt(NULL, true);
        BYTE byTID4 = (BYTE)pLine->ReadInt(NULL, true);
        WORD wTypeID = (WORD)(((byTID1 & 7) << 2) | ((byTID2 & 3) << 5) | ((byTID3 & 0xF) << 7) | (byTID4 << 11));
        DWORD dwCategoryID = (DWORD)pLine->ReadInt(NULL, true);
        LWString strCategoryName;
        pLine->ReadToken(&strCategoryName, pSeparators, true, false);
        DWORD dwItemID = (DWORD)pLine->ReadInt(NULL, true);
        LWString strItemName;
        pLine->ReadToken(&strItemName, pSeparators, true, false);
        BYTE byValue = (BYTE)pLine->ReadInt(NULL, true);

        SGhachaTreeCategory* pCategory;
        CGlobalDataManager::GhachaTree::iterator it = pTree->find(dwCategoryID);
        if (it == pTree->end())
        {
            pCategory = new SGhachaTreeCategory;
            pCategory->dwCategoryID = dwCategoryID;
            pCategory->wTypeID = wTypeID;
            pCategory->strName = strCategoryName;
            (*pTree)[dwCategoryID] = pCategory;
        }
        else
        {
            pCategory = it->second;
        }

        SGhachaTreeItem* pItem = new SGhachaTreeItem;
        pItem->dwItemID = dwItemID;
        pItem->wTypeID = wTypeID;
        pItem->strName = strItemName;
        pItem->byValue24 = byValue;
        SGhachaTreeItem*& rpSlot = pCategory->mapItems[dwItemID];
        delete rpSlot;
        rpSlot = pItem;
    }
}

// ================================================================================================
// LoadData 0x952890
// ================================================================================================

// 0x952890. The table is UTF-16 with a byte-order mark; every non-empty line is one row, the
// columns are separated by tabs. Data types (CGame::LoadGameData's tables):
//   0 skillmasterydata        1 skilldataenc / skilldata_virtual  2 itemdata    3 worldmap_mapinfo
//   4 worldmap_localinfo      5 characterdata    6 gameguidedata    7 usableresobjiddata
//   8 leveldata               9 actionwnddata    10..13 id lists (12 erasableskill, 13 erasablemastery)
//   14 shopdata               15 shopgroup       16 shoptab         17 shopitem
//   18 teleportdata           19 teleportlink    20 teleportbuilding  21 npcchat
//   23 skillgroup             24 magicoption     25 questdata       26 questcontentsdata
//   27 linked id counts       28 dg              29 npcpos          30 gachaitemset
//   31 gachanpcmap            32 levelgold       33 fmncategorytreedata  34 fmntidgroupmapdata
//   35 refshop  36 refshoptabgroup  37 refshoptab  38 refmappingshopwithtab  39 refpackageitem
//   40 refshopgoods  41 refscrapofpackageitem  42 refpricepolicyofitem  43 refaccesspermissionofshop
//   44 reftreatitemofshop  45..47 refrewardpolicy*  48..50 refcondition*  51 shopitemstockquantity
//   52 refshopgroup  53 refmappingshopgroup  54 siegefortress  55 eventzonedata  56 gameworlddata
//   57 atstructeffect  58 siegefortressitemforge  59 siegefortressbattlerank  60 siegestructupgradedata
//   61 force_addobject  65 refabilitybyitemoptleveldata  66 magicoptionassign
//   67 refgachatreeforclientuidata  68 hwanleveldata  69 eventdata  71 worldmap_instanceinfo
//   72 event_npc_look  74 refskillbyitemoptleveldata  75 / 76 refmagicoptbyitemoptleveldata (two forms)
//   77 itemeffect  78 refoptionalteleport  79 eventguidedata  80 item_grouping  81 refsetitemgroup
//   82 specialnpcdata  83 maxtradescaledata  85 mallitemmenulistdata  86 refshopitemstockperiod
//   87 gameworldconfigdata  89 worldmapguidedata  90 eventword  91 refmagicoptgroup
//   93 worldmapguidedata_region  94 / 100 refquestrewarditems / refeventrewarditems
//   95 / 101 refqusetreward / refeventreward  97 collectionbook_theme  98 collectionbook_item
//   99 refrentitem  102 siegefortressreward  103 refsiegeblessbuff  104 refsiegedungeon
//   106 groupworld_config_forclient
BOOL CGlobalDataManager::LoadData(IFileManager* pFM, const char* pszPath, int nDataType, int nFileList)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
    {
        bool bContinue = BSAssertDialog(__LINE__, __FILE__, "File Not Find. (LoadData) : \"%s\"", pszPath);
        if (!bContinue)
            __debugbreak();
        return bContinue;
    }

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD nChars = dwSize >> 1;
    // operator new maps to the CRT malloc in this build: released with free below.
    wchar_t* pText = (wchar_t*)::operator new(2 * (nChars + 1));
    pText[nChars] = 0;
    DWORD dwRead;
    pFM->Read(hFile, pText, dwSize, &dwRead);                          // slot 18
    if (nDataType == 1 && nFileList == 2)
        DecodeBuffer((BYTE*)pText, (int)dwSize - SKILLDATA_PLAIN_TAIL, SKILLDATA_KEY, 0);

    CStringLineReaderW reader(FALSE, TRUE);
    reader.Attach(pText + 1, (int)nChars - 1);                         // after the byte-order mark

    STRING_SEPARATORS_W separators;
    separators.Add(0, 0);
    separators.Add(L'\t', 0);
    separators.Add(L'\r', 0);

    // questcontentsdata.txt (26): the quests by code name (from questdata.txt, loaded before), and the
    // code names the rows refer to with the ids of the quests that name them.
    LHashMap<LWString, CQuestData*>::Type mapQuestByName;
    CQuestData::QuestRefMap mapQuestRefs;
    if (nDataType == 26)
    {
        // (GlobalDataManager.cpp line 1369 in the original)
        if (m_mapQuest.empty() && !BSAssertDialog(__LINE__, __FILE__, "Quest is empty!!"))
            __debugbreak();
        for (LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.begin(); it != m_mapQuest.end(); ++it)
            mapQuestByName.insert(std::make_pair(it->second->m_strCodeName, it->second));
    }

    // The seekable tables keep their file open: each row's place is filed for the on-demand reader.
    int nRecordFile = -1;
    switch (nDataType)
    {
    case 1: nRecordFile = RECORD_FILE_SKILL;     break;
    case 2: nRecordFile = RECORD_FILE_ITEM;      break;
    case 5: nRecordFile = RECORD_FILE_CHARACTER; break;
    }
    SRecordFileLocation location;
    location.hFile = INVALID_HANDLE_VALUE;
    location.nOffset = 0;
    location.nSize = 0;
    if (nRecordFile != -1)
    {
        if (!m_pSeekIFileMgr)
            m_pSeekIFileMgr = pFM;
        if (m_pSeekIFileMgr != pFM && !BSAssertDialog(__LINE__, __FILE__, "m_pSeekIFileMgr == pIFileMgr"))
            __debugbreak();
        location.hFile = hFile;
    }

    // A file list: the folder of the list, every row names a file in it.
    LString strFolder;
    if (nFileList == 1)
    {
        strFolder.assign(pszPath, strlen(pszPath));
        int nPos = (int)strFolder.rfind("\\", LString::npos, 1);
        if (nPos >= 0)
            strFolder.resize(nPos + 1);
        else
            strFolder.assign("", (size_t)0);
    }

    int      nSection = 0;              // the current "#section" of the sectioned tables (3, 89)
    DWORD    dwStructureState = 0;      // atstructeffect.txt (57)
    DWORD    dwRow = 0;                 // rows handled (teleportlink.txt files its links by it)
    // worldmapguidedata_region.txt (93): the last "XxY" cell; kept between rows (the original's
    // locals are not reset, so a piece without "x" repeats the previous cell).
    SIntPair cell;
    cell.first = 0;
    cell.second = 0;

    while (CStringProcessW* pLine = reader.NextNonEmptyLine())
    {
        if (nFileList == 1)
        {
            LString strName = WideToLString(pLine->m_pszLine);
            if (!strName.empty())
                _strlwr_s(&strName[0], strName.size() + 1);
            LString strFile(strFolder, 0, LString::npos);
            strFile.append(strName, 0, LString::npos);
            LoadData(pFM, strFile.c_str(), nDataType, 2);
            continue;
        }

        switch (nDataType)
        {
        case 0:
        {
            CMasteryData* pMastery = new CMasteryData;
            int nID = pMastery->Read(pLine, &separators);
            m_mapMastery.insert(std::make_pair((DWORD)nID, pMastery));
            break;
        }

        case 1:
        case 2:
        case 5:
        {
            if (!ReadIntColumn(pLine))
                break;
            // The row's byte place in the text: the reader's cursor is past the line (and its
            // terminator); the line's rest after the service column is the record.
            int nConsumed = (int)(reader.m_pszCursor - reader.m_pszText) * 2;
            if (reader.m_pszText[nConsumed / 2 - 1])
                nConsumed += 4;
            const wchar_t* pszRest = pLine->m_pszLine + pLine->m_nPos;
            location.nSize = 2 * (int)wcslen(pszRest);
            location.nOffset = nConsumed - location.nSize - 2;

            DWORD dwID = (DWORD)-1;
            if (nDataType == 1)
            {
                if (nFileList == 3) // Shard RefSkill overlay. Retain the same code for any existing ID.
                {
                    CSkillData* pSkill = new CSkillData;
                    dwID = pSkill->ParseRecord(pLine, &m_separators);
                    LMap<DWORD, CSkillData*>::Type::iterator original = m_mapSkill.find(dwID);
                    if (!dwID || dwID == (DWORD)-1 ||
                        (original != m_mapSkill.end() &&
                         original->second->GetRecord()->strBasicCode != pSkill->GetRecord()->strBasicCode))
                    {
                        delete pSkill;
                        ClientRuntimeReport::Event("REFSKILL_OVERLAY_REJECTED", dwID, 0, 0, _ReturnAddress());
                        break;
                    }
                    if (original == m_mapSkill.end())
                        m_mapSkill.insert(std::make_pair(dwID, pSkill));
                    else
                    {
                        delete original->second;
                        original->second = pSkill;
                    }
                    m_mapRecordLocation[nRecordFile][dwID] = location;
                    break;
                }
                dwID = CreateAndRegisterSkillRecord(pLine);
            }
            else if (nDataType == 2)
            {
                dwID = LoadItemRecord(pLine);
                LMap<DWORD, CItemData*>::Type::iterator itFind = m_dsItemMap.find(dwID);
                if (itFind == m_dsItemMap.end()
                    && !BSAssertDialog(__LINE__, __FILE__, "itFind != m_dsItemMap.end()"))
                    __debugbreak();
                m_pItemIdByName->insert(
                    std::make_pair(WideToLString(itFind->second->GetRecord()->strCodeName), dwID));
            }
            else
            {
                dwID = LoadCharacterRecord(pLine);
                LMap<DWORD, CCharacterData*>::Type::iterator itFind = m_dsCharacterMap.find(dwID);
                if (itFind == m_dsCharacterMap.end()
                    && !BSAssertDialog(__LINE__, __FILE__, "itFind != m_dsCharacterMap.end()"))
                    __debugbreak();
                m_pCharacterIdByName->insert(
                    std::make_pair(WideToLString(itFind->second->GetRecord()->strCodeName), dwID));
            }
            if (dwID == (DWORD)-1 && !BSAssertDialog(__LINE__, __FILE__, "dwID != (DWORD)-1"))
                __debugbreak();
            m_mapRecordLocation[nRecordFile].insert(std::make_pair(dwID, location));
            break;
        }

        case 3:
        {
            // "#section<TAB>WLocalmap" / "#section<TAB>Dungeonmap" switch the record type.
            STRING_SEPARATORS_W tabSeparator;
            tabSeparator.AddSeparator(L'\t');
            LWString strToken;
            pLine->ReadToken(&strToken, &tabSeparator, true, false);
            if (!IsToken(strToken, L"#section"))
            {
                pLine->SetPos(0);
                if (nSection == 1)
                {
                    CWorldMap_MapInfo* pInfo = new CWorldMap_MapInfo;
                    int nID = pInfo->Read(pLine, &separators);
                    m_mapWorldMapInfo.insert(std::make_pair((DWORD)nID, pInfo));
                }
                else if (nSection == 2)
                {
                    CWorldMap_DungeonMapInfo* pInfo = new CWorldMap_DungeonMapInfo;
                    int nID = pInfo->Read(pLine, &separators);
                    m_mapWorldMapDungeonInfo.insert(std::make_pair((DWORD)nID, pInfo));
                }
            }
            else
            {
                pLine->ReadToken(&strToken, &tabSeparator, true, false);
                if (IsToken(strToken, L"WLocalmap"))
                    nSection = 1;
                else if (IsToken(strToken, L"Dungeonmap"))
                    nSection = 2;
            }
            break;
        }

        case 4:
        {
            LWString strService;
            ReadTokenColumn(pLine, &strService, &separators);
            if (_wtol(strService.c_str()))
            {
                CWorldMap_LocalInfo* pInfo = new CWorldMap_LocalInfo;
                int nID = pInfo->Read(pLine, &separators);
                m_mapWorldMapLocalInfo.insert(std::make_pair((DWORD)nID, pInfo));
            }
            break;
        }

        case 6:
            if (ReadIntColumn(pLine))
            {
                CGameGuideData* pGuide = new CGameGuideData;
                DWORD dwID = pGuide->Read(pLine, &separators);
                m_mapGameGuide.insert(std::make_pair(dwID, pGuide));
                m_listGameGuide.push_back(pGuide);
            }
            break;

        case 7:
        {
            // The usable objects by country (0 China, 1 Europe). An id that is neither a character
            // nor an item lands in the Europe list (quirk of the original's branch order).
            if (!ReadIntColumn(pLine))
                break;
            DWORD dwID = (DWORD)ReadIntColumn(pLine);
            if (FindCharacterDataOnDemand(dwID))
            {
                BYTE byCountry = FindCharacterDataOnDemand(dwID)->GetRecord()->byCountry;
                if (byCountry == 0)
                {
                    m_vecUsableCharacterObj.push_back(dwID);
                    m_listUsableResObj.push_back(dwID);
                }
                else if (FindCharacterDataOnDemand(dwID)->GetRecord()->byCountry == 1)
                {
                    m_vecUsableCharacterObjEurope.push_back(dwID);
                    m_listUsableResObjEurope.push_back(dwID);
                }
            }
            else if (!FindItemDataOnDemand(dwID))
            {
                m_listUsableResObjEurope.push_back(dwID);
            }
            else if (FindItemDataOnDemand(dwID)->GetRecord()->byCountry == 0)
            {
                m_listUsableResObj.push_back(dwID);
            }
            else if (FindItemDataOnDemand(dwID)->GetRecord()->byCountry == 1)
            {
                m_listUsableResObjEurope.push_back(dwID);
            }
            break;
        }

        case 8:
        {
            CLevelData* pLevel = new CLevelData;
            BYTE byLevel = pLevel->Read(pLine, &separators);
            m_mapLevel.insert(std::make_pair(byLevel, pLevel));
            break;
        }

        case 9:
        {
            CActionWndData* pAction = new CActionWndData;
            DWORD dwID = pAction->Read(pLine, &separators);
            m_mapActionWnd.insert(std::make_pair(dwID, pAction));
            break;
        }

        case 10:
        case 11:
        case 12:
        case 13:
        {
            LMap<DWORD, LList<DWORD>::Type*>::Type& mapLists = m_mapIdLists[nDataType - 10];
            DWORD dwKey = (DWORD)ReadIntColumn(pLine);
            DWORD dwValue = (DWORD)ReadIntColumn(pLine);
            LMap<DWORD, LList<DWORD>::Type*>::Type::iterator it = mapLists.find(dwKey);
            if (it != mapLists.end())
            {
                it->second->push_back(dwValue);
            }
            else
            {
                LList<DWORD>::Type* pList = new LList<DWORD>::Type;
                pList->push_back(dwValue);
                mapLists.insert(std::make_pair(dwKey, pList));
            }
            break;
        }

        case 14:
            if (ReadIntColumn(pLine))
            {
                CShopData* pShop = new CShopData;
                int nID = pShop->Read(pLine, &separators);
                pShop->LinkTabs();
                m_mapShopData.insert(std::make_pair((DWORD)nID, pShop));
            }
            break;

        case 15:
            if (ReadIntColumn(pLine))
            {
                CShopGroupData* pGroup = new CShopGroupData;
                int nID = pGroup->Read(pLine, &separators);
                m_mapShopGroupData.insert(std::make_pair((DWORD)nID, pGroup));
            }
            break;

        case 16:
            if (ReadIntColumn(pLine))
            {
                CShopTabData* pTab = new CShopTabData;
                int nID = pTab->Read(pLine, &separators);
                m_mapShopTabData.insert(std::make_pair((DWORD)nID, pTab));
            }
            break;

        case 17:
            if (ReadIntColumn(pLine))
            {
                // The goods of a tab, in file order.
                CShopItemData* pItem = new CShopItemData;
                pItem->ParseRecord(pLine, &separators);
                pItem->InitializeItem();
                DWORD dwTabID = (DWORD)pItem->GetData()->nTabID;
                LMap<DWORD, LList<CShopItemData*>::Type*>::Type::iterator it = m_mapShopItems.find(dwTabID);
                if (it != m_mapShopItems.end())
                {
                    it->second->push_back(pItem);
                }
                else
                {
                    LList<CShopItemData*>::Type* pItems = new LList<CShopItemData*>::Type;
                    pItems->push_back(pItem);
                    m_mapShopItems.insert(std::make_pair(dwTabID, pItems));
                }
            }
            break;

        case 18:
            if (ReadIntColumn(pLine))
            {
                CTeleportData* pTeleport = new CTeleportData;
                int nID = pTeleport->Read(pLine, &separators);
                m_mapTeleport.insert(std::make_pair((DWORD)nID, pTeleport));
            }
            break;

        case 19:
            if (ReadIntColumn(pLine))
            {
                // A link is filed under its row; its owner teleport learns the target and the row.
                CTeleportLink* pLink = new CTeleportLink;
                int nOwnerID = pLink->Read(pLine, &separators);
                m_mapTeleportLink.insert(std::make_pair(dwRow, pLink));
                LMap<DWORD, CTeleportData*>::Type::iterator it = m_mapTeleport.find((DWORD)nOwnerID);
                if (it != m_mapTeleport.end())
                    it->second->AddLink((DWORD)pLink->GetData()->nTargetTeleportID, (int)dwRow);
            }
            break;

        case 20:
            if (ReadIntColumn(pLine))
            {
                CTeleportBuilding* pBuilding = new CTeleportBuilding;
                pBuilding->Parse(pLine, &separators);
                m_mapTeleportBuilding.insert(std::make_pair(pBuilding->GetRecord()->dwID, pBuilding));
                m_pTeleportBuildingByName->insert(std::make_pair(pBuilding->GetRecord()->strCodeName, pBuilding));
            }
            break;

        case 21:
        {
            if (!ReadIntColumn(pLine))
                break;
            // Filed under the owner object's id; a chat of an unknown owner is dropped.
            CNPCChatData* pChat = new CNPCChatData;
            LWString strOwner(*pChat->Read(pLine, &separators));
            SObjectDefinition* pOwner = FindObjectRecordByCodeName(strOwner);
            if (pOwner)
            {
                pChat->SetOwnerID(pOwner->dwID);
                m_mapNPCChat.insert(std::make_pair(pOwner->dwID, pChat));
            }
            else
            {
                delete pChat;
            }
            break;
        }

        case 23:
            if (ReadIntColumn(pLine))
            {
                // Grouped by the group number (the high word of Read's result).
                CSkillGroupData* pSkillGroup = new CSkillGroupData;
                WORD wGroup = HIWORD(pSkillGroup->Read(pLine, &separators));
                LMap<WORD, LVector<CSkillGroupData*>::Type*>::Type::iterator it = m_mapSkillGroups.find(wGroup);
                if (it != m_mapSkillGroups.end())
                {
                    it->second->push_back(pSkillGroup);
                }
                else
                {
                    LVector<CSkillGroupData*>::Type* pGroups = new LVector<CSkillGroupData*>::Type;
                    pGroups->push_back(pSkillGroup);
                    m_mapSkillGroups.insert(std::make_pair(wGroup, pGroups));
                }
            }
            break;

        case 24:
            if (ReadIntColumn(pLine))
            {
                CMagicOptionData* pOption = new CMagicOptionData;
                int nID = pOption->Read(pLine, &separators);
                m_mapMagicOption.insert(std::make_pair((DWORD)nID, pOption));
            }
            break;

        case 25:
            if (ReadIntColumn(pLine))
            {
                // Quests of a type above 110 are not used by the client.
                CQuestData* pQuest = new CQuestData;
                DWORD dwID = pQuest->ParseRecord(pLine, &separators);
                if (pQuest->m_byType <= 110)
                    m_mapQuest.insert(std::make_pair(dwID, pQuest));
                else
                    delete pQuest;
            }
            break;

        case 26:
        {
            // The rest of the row belongs to the quest of the code name (an unknown one is skipped).
            LWString strCodeName;
            pLine->ReadToken(&strCodeName, &separators, true, false);
            LWString strKey(strCodeName);
            LHashMap<LWString, CQuestData*>::Type::iterator it = mapQuestByName.find(strKey);
            if (it != mapQuestByName.end())
                it->second->ParseContents(pLine, &separators, &mapQuestRefs);
            break;
        }

        case 27:
        {
            DWORD dwKey = (DWORD)ReadIntColumn(pLine);
            DWORD dwLinkedID = (DWORD)ReadIntColumn(pLine);
            LMap<DWORD, LMap<DWORD, DWORD>::Type*>::Type::iterator it = m_mapLinkedIdCounts.find(dwKey);
            if (it != m_mapLinkedIdCounts.end())
            {
                it->second->insert(std::make_pair(dwLinkedID, (DWORD)1));
            }
            else
            {
                LMap<DWORD, DWORD>::Type* pLinked = new LMap<DWORD, DWORD>::Type;
                pLinked->insert(std::make_pair(dwLinkedID, (DWORD)1));
                m_mapLinkedIdCounts.insert(std::make_pair(dwKey, pLinked));
            }
            break;
        }

        case 28:
        {
            CDropGoldData* pGold = new CDropGoldData;
            BYTE byLevel = (BYTE)pGold->Read(pLine, &separators);
            m_mapDropGold.insert(std::make_pair(byLevel, pGold));
            break;
        }

        case 29:
        {
            CNPCPosData* pPos = new CNPCPosData;
            DWORD dwID = pPos->Read(pLine, &separators);
            m_mapNPCPos.insert(std::make_pair(dwID, pPos));
            break;
        }

        case 30:
        {
            // A row without a gacha id is not filed (the record leaks).
            CGhachaItemSetData* pSet = new CGhachaItemSetData;
            BYTE byGacha = pSet->ReadItemCategoryRecord(pLine, &separators);
            if (byGacha)
                m_mapGhachaItemSet.insert(std::make_pair(byGacha, pSet));
            break;
        }

        case 31:
        {
            // A row without an NPC id is not filed (the record leaks).
            CGhachaNpcData* pNpc = new CGhachaNpcData;
            DWORD dwNpcID = pNpc->Read(pLine, &separators);
            if (dwNpcID)
                m_mapGhachaNpc.insert(std::make_pair(dwNpcID, pNpc));
            break;
        }

        case 32:
        {
            CLevelGoldData* pGold = new CLevelGoldData;
            BYTE byLevel = pGold->Read(pLine, &separators);
            m_mapLevelGold.insert(std::make_pair(byLevel, pGold));
            break;
        }

        case 33:
        {
            if (!ReadIntColumn(pLine))
                break;
            CStallNetworkData* pCategory = new CStallNetworkData;
            LWString strKey = pCategory->ReadCategoryTree(pLine, &separators);
            m_mapFmnCategoryTree.insert(std::make_pair(strKey, pCategory));
            break;
        }

        case 34:
            if (ReadIntColumn(pLine))
            {
                // The row is read through a CStallNetworkData; only a copy of its record is filed.
                CStallNetworkData group;
                WORD wTidGroup = group.ReadTidGroupMap(pLine, &separators);
                SFmnTidGroupMapRecord* pRecord = new SFmnTidGroupMapRecord(*group.GetTidGroupData());
                if (!m_mapFmnTidGroup.insert(std::make_pair(wTidGroup, pRecord)).second)
                    delete pRecord;
            }
            break;

        case 35:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefShopdata* pShop = new CRefShopdata;
                int nID = pShop->ParseRecord(pLine, &separators);
                m_mapRefShop.insert(std::make_pair((DWORD)nID, pShop));
            }
            break;

        case 36:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefShopTabGroupData* pTabGroup = new CRefShopTabGroupData;
                int nID = pTabGroup->ParseRecord(pLine, &separators);
                m_mapRefShopTabGroup.insert(std::make_pair((DWORD)nID, pTabGroup));
            }
            break;

        case 37:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // Each tab joins its tab group (nRefTabID is the group's id).
                CRefShopTabData* pTab = new CRefShopTabData;
                int nID = pTab->Parse(pLine, &separators);
                m_mapRefShopTab.insert(std::make_pair((DWORD)nID, pTab));
                LMap<DWORD, CRefShopTabGroupData*>::Type::iterator it =
                    m_mapRefShopTabGroup.find((DWORD)pTab->GetData()->nRefTabID);
                if (it != m_mapRefShopTabGroup.end())
                    it->second->AddTab(pTab);
            }
            break;

        case 38:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // A row whose shop or tab group is unknown is skipped (the original does not test
                // the lookups).
                CRefMappingShopWithTabData mapping;
                int nShopID = mapping.Parse(pLine, &separators);
                LMap<DWORD, CRefShopdata*>::Type::iterator itShop = m_mapRefShop.find((DWORD)nShopID);
                LMap<DWORD, CRefShopTabGroupData*>::Type::iterator itGroup =
                    m_mapRefShopTabGroup.find((DWORD)mapping.GetData()->nTabID);
                if (itShop != m_mapRefShop.end() && itGroup != m_mapRefShopTabGroup.end())
                    itShop->second->AddTabGroup(itGroup->second);
            }
            break;

        case 39:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefPackageItemData* pPackage = new CRefPackageItemData;
                int nID = pPackage->ParseRecord(pLine, &separators);
                m_mapPackageItem.insert(std::make_pair((DWORD)nID, pPackage));
            }
            break;

        case 40:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // The package goes into its tab's slot; the row object (and the package item it
                // builds) is dropped. A row whose tab or package is unknown fills no slot (the
                // original does not test the lookups).
                CRefShopGoodsData goods;
                goods.ParseRecord(pLine, &separators);
                LMap<DWORD, CRefShopTabData*>::Type::iterator itTab =
                    m_mapRefShopTab.find((DWORD)goods.GetData()->nTabID);
                LMap<DWORD, CRefPackageItemData*>::Type::iterator itPackage =
                    m_mapPackageItem.find((DWORD)goods.GetData()->nPackageID);
                if (itTab != m_mapRefShopTab.end() && itPackage != m_mapPackageItem.end())
                {
                    itTab->second->SetGoodsSlot(itPackage->second, goods.GetData()->bySlotIndex);
                    goods.InitializeItem();
                }
            }
            break;

        case 41:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // An unknown package gets no item (the original does not test the lookup).
                CRefScrapOfPackageItemData* pScrap = new CRefScrapOfPackageItemData;
                int nID = pScrap->Parse(pLine, &separators);
                m_mapScrapOfPackageItem.insert(std::make_pair((DWORD)nID, pScrap));
                LMap<DWORD, CRefPackageItemData*>::Type::iterator itPackage =
                    m_mapPackageItem.find((DWORD)pScrap->m_Data.nPackageID);
                if (itPackage != m_mapPackageItem.end())
                    itPackage->second->AddItem(pScrap);
            }
            break;

        case 42:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // An unknown package gets no price (the original does not test the lookup).
                CRefPricePolicyOfItem* pPrice = new CRefPricePolicyOfItem;
                int nID = pPrice->Parse(pLine, &separators);
                m_mapPricePolicyOfItem.insert(std::make_pair((DWORD)nID, pPrice));
                LMap<DWORD, CRefPackageItemData*>::Type::iterator itPackage =
                    m_mapPackageItem.find((DWORD)pPrice->GetData()->nPackageID);
                if (itPackage != m_mapPackageItem.end())
                    itPackage->second->ApplyPaymentData(pPrice);
            }
            break;

        case 43:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefAccessPermissionOfShop* pRecord = new CRefAccessPermissionOfShop;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapAccessPermissionOfShop.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 44:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefTreatItemOfShop* pRecord = new CRefTreatItemOfShop;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapTreatItemOfShop.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 45:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefRewardPolicyToBuyScrapItem* pRecord = new CRefRewardPolicyToBuyScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapRewardPolicyToBuyScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 46:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefRewardPolicyToSellPackageItem* pRecord = new CRefRewardPolicyToSellPackageItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapRewardPolicyToSellPackageItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 47:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefRewardPolicyToSellScrapItem* pRecord = new CRefRewardPolicyToSellScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapRewardPolicyToSellScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 48:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefConditionToSellPackageItem* pRecord = new CRefConditionToSellPackageItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapConditionToSellPackageItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 49:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefConditionToBuyScrapItem* pRecord = new CRefConditionToBuyScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapConditionToBuyScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 50:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefConditionToSellScrapItem* pRecord = new CRefConditionToSellScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapConditionToSellScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 51:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CShopItemStockQuantity* pStock = new CShopItemStockQuantity;
                WORD wKey = pStock->Parse(pLine, &separators);
                m_setStockQuantityKey.insert(wKey);
                m_mapStockQuantity.insert(std::make_pair(wKey, pStock));
            }
            break;

        case 52:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // Filed by its id and by its code name.
                CRefShopGroupData* pGroup = new CRefShopGroupData;
                WORD wGroupID = pGroup->ParseRecord(pLine, &separators);
                m_mapRefShopGroup.insert(std::make_pair((DWORD)wGroupID, pGroup));
                m_mapRefShopGroupByName.insert(std::make_pair(pGroup->GetData()->strCodeName, pGroup));
            }
            break;

        case 53:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // A row whose group or shop is unknown is skipped (the original does not test the
                // lookups).
                CRefMappingShopGroup mapping;
                WORD wGroupID = mapping.ParseRecord(pLine, &separators);
                LMap<DWORD, CRefShopGroupData*>::Type::iterator itGroup =
                    m_mapRefShopGroup.find((DWORD)wGroupID);
                LMap<DWORD, CRefShopdata*>::Type::iterator itShop =
                    m_mapRefShop.find((DWORD)mapping.GetData()->nShopID);
                if (itGroup != m_mapRefShopGroup.end() && itShop != m_mapRefShop.end())
                    itGroup->second->AddShop(itShop->second);
            }
            break;

        case 54:
        {
            if (!ReadIntColumn(pLine))
                break;
            SSiegeFortressRecord* pFortress = new SSiegeFortressRecord;
            DWORD dwID = pFortress->ReadRecord(pLine, &separators);
            m_mapSiegeFortress.insert(std::make_pair(dwID, pFortress));
            break;
        }

        case 56:
        {
            SGameWorldData* pWorld = new SGameWorldData;
            WORD wID = pWorld->Read(pLine, &separators);
            m_mapGameWorld.insert(std::make_pair(wID, pWorld));
            break;
        }

        case 57:
            ParseStructureVisualRecord(pLine, &separators, &dwStructureState);
            break;

        case 59:
        {
            if (!ReadIntColumn(pLine))
                break;
            LWString strToken;
            BYTE byRank = (BYTE)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwKey = (DWORD)ReadIntColumn(pLine);
            ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            m_mapBattleRank.insert(std::make_pair(dwKey, byRank));
            m_mapBattleRankName.insert(std::make_pair(byRank, WideToLString(strToken)));
            break;
        }

        case 60:
        {
            // The upgrade chain of a structure: structure -> next stage, then every further stage
            // under the structure id with the stage in the top bits (0x40000000 per stage).
            if (!ReadIntColumn(pLine))
                break;
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            CCharacterData* pStructure = FindCharacterDataByCodeName(strToken);
            DWORD dwStructureID = pStructure ? pStructure->GetRecord()->dwID : 0;
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"xxx"))
                break;
            CCharacterData* pNext = FindCharacterDataByCodeName(strToken);
            DWORD dwNextID = pNext ? pNext->GetRecord()->dwID : 0;
            m_mapStructUpgrade.insert(std::make_pair(dwStructureID, dwNextID));
            for (DWORD dwStageKey = dwStructureID + 0x40000000;
                 pLine->ReadToken(&strToken, &separators, true, false);
                 dwStageKey += 0x40000000)
            {
                if (IsToken(strToken, L"xxx") || IsToken(strToken, L""))
                    break;
                // An unknown code name is skipped (the original reads through the NULL record).
                CCharacterData* pStage = FindCharacterDataByCodeName(strToken);
                if (pStage)
                    m_mapStructUpgrade.insert(std::make_pair(dwStageKey, pStage->GetRecord()->dwID));
            }
            break;
        }

        case 61:
        {
            if (!ReadIntColumn(pLine))
                break;
            SForceAddObject* pObject = new SForceAddObject;
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            pObject->strCodeName = strToken;
            pObject->byRegionX = (BYTE)ReadIntColumn(pLine);
            pObject->byRegionZ = (BYTE)ReadIntColumn(pLine);
            pObject->vPos.x = pLine->ReadFloat(NULL, true);
            pObject->vPos.y = pLine->ReadFloat(NULL, true);
            pObject->vPos.z = pLine->ReadFloat(NULL, true);
            pObject->fAngle = pLine->ReadFloat(NULL, true);
            pObject->byValue30 = (BYTE)ReadIntColumn(pLine);
            pObject->byValue31 = (BYTE)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwFortressID = FindMapCategoryIdByName(strToken);
            if (!dwFortressID && !BSAssertDialog(__LINE__, __FILE__, "dwFortressID"))
                __debugbreak();
            pObject->dwFortressID = dwFortressID;
            pObject->dwKey = dwFortressID | ((DWORD)MAKEWORD(pObject->byValue31, pObject->byValue30) << 16);
            m_listForceAddObject.push_back(pObject);
            break;
        }

        case 65:
        {
            DWORD dwResult = 0;
            ParseObjectVariant(pLine, &separators, &dwResult);
            break;
        }

        case 68:
        {
            // Two text columns per hwan level.
            BYTE byLevel = (BYTE)ReadIntColumn(pLine);
            LWString strToken;
            LVector<LWString>::Type vecTexts;
            ReadTokenColumn(pLine, &strToken, &separators);
            vecTexts.push_back(strToken);
            ReadTokenColumn(pLine, &strToken, &separators);
            vecTexts.push_back(strToken);
            m_mapHwanLevel[byLevel] = vecTexts;
            break;
        }

        case 69:
        {
            DWORD dwID = (DWORD)ReadIntColumn(pLine);
            SEventData* pEvent = new SEventData;
            pEvent->Read(pLine, &separators);
            m_mapEventData.insert(std::make_pair(dwID, pEvent));
            break;
        }

        case 71:
        {
            // One record per world region of the rectangle (x from..to, z from..to) that leads into
            // the instance region.
            LWString strName;
            LWString strUnused;
            ReadTokenColumn(pLine, &strName, &separators);
            ReadTokenColumn(pLine, &strUnused, &separators);
            int nXFrom = ReadIntColumn(pLine);
            int nZFrom = ReadIntColumn(pLine);
            int nXTo = ReadIntColumn(pLine);
            int nZTo = ReadIntColumn(pLine);
            BYTE byRegionX = (BYTE)ReadIntColumn(pLine);
            BYTE byRegionZ = (BYTE)ReadIntColumn(pLine);
            WORD wInstanceRegion = (WORD)(MAKEWORD(byRegionX, byRegionZ) & 0x7FFF);
            float fX = (float)ReadIntColumn(pLine);
            float fY = (float)ReadIntColumn(pLine);
            float fZ = (float)ReadIntColumn(pLine);
            for (int nZ = nZFrom; nZ <= nZTo; ++nZ)
            {
                for (int nX = nXFrom; nX <= nXTo; ++nX)
                {
                    CWorldMap_InstanceInfo* pInfo = new CWorldMap_InstanceInfo;
                    SWorldMapInstanceData* pData = pInfo->GetData();
                    pData->dwWorldRegion = 0;
                    pData->dwWorldRegion |= (DWORD)nX;
                    pData->dwWorldRegion |= (DWORD)nZ << 8;
                    pData->vPos.x = fX;
                    pData->vPos.y = fY;
                    pData->vPos.z = fZ;
                    pData->dwInstanceRegion = wInstanceRegion;
                    pData->strName = strName;
                    pData->wInstanceRegion = (WORD)((wInstanceRegion & 0x7FFF) | (pData->wInstanceRegion & 0x8000));
                    m_mapWorldMapInstanceInfo.insert(std::make_pair(pData->dwWorldRegion, pInfo));
                }
            }
            break;
        }

        case 72:
            if (ReadIntColumn(pLine))
            {
                SNpcCustomizationRecord* pLook = new SNpcCustomizationRecord;
                if (pLook)
                {
                    pLook->Parse(pLine, &separators);
                    m_hashNpcCustomization.insert(std::make_pair(pLook->strCodeName, pLook));
                }
            }
            break;

        case 78:
        {
            if (!ReadIntColumn(pLine))
                break;
            // Filed by id; its id also joins the teleport ids of its region.
            SOptionalTeleport* pTeleport = new SOptionalTeleport;
            LWString strToken;
            pTeleport->dwID = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            pTeleport->strName = strToken;
            pTeleport->wValue3C = (WORD)ReadIntColumn(pLine);
            pTeleport->fX = pLine->ReadFloat(NULL, true);
            pTeleport->fY = pLine->ReadFloat(NULL, true);
            pTeleport->fZ = pLine->ReadFloat(NULL, true);
            pTeleport->dwValue4C = (DWORD)ReadIntColumn(pLine);
            pTeleport->dwRegion = (DWORD)ReadIntColumn(pLine);
            pTeleport->byValue54 = (BYTE)ReadIntColumn(pLine);
            m_mapOptionalTeleport.insert(std::make_pair(pTeleport->dwID, pTeleport));
            LMap<DWORD, LVector<DWORD>::Type>::Type::iterator it = m_mapOptionalTeleportByRegion.find(pTeleport->dwRegion);
            if (it == m_mapOptionalTeleportByRegion.end())
            {
                LVector<DWORD>::Type vecIDs;
                vecIDs.push_back(pTeleport->dwID);
                m_mapOptionalTeleportByRegion.insert(std::make_pair(pTeleport->dwRegion, vecIDs));
            }
            else
            {
                it->second.push_back(pTeleport->dwID);
            }
            break;
        }

        case 79:
            if (m_pEventGuideManager)
                m_pEventGuideManager->ReadCondition(pLine, &separators);
            break;

        case 77:
        {
            // itemeffect.txt: "#section itemcodename" rows give an item code name, "#section
            // itemtypeid" rows the four TypeID columns; then the effect, the category and a value. The
            // section survives the call.
            static BYTE s_byItemEffectSection = 0;          // 0xEEEAA1
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"itemcodename"))
                    s_byItemEffectSection = 1;
                else if (IsToken(strToken, L"itemtypeid"))
                    s_byItemEffectSection = 2;
            }
            else if (s_byItemEffectSection == 1)
            {
                // The TypeID of these entries is unused (the original leaves it uninitialised).
                SItemEffectEntry entry;
                entry.wTypeID = 0;
                entry.strItemCodeName = strToken;
                ReadTokenColumn(pLine, &entry.strEffectName, &separators);
                BYTE byCategory = (BYTE)ReadIntColumn(pLine);
                entry.byValue3A = (BYTE)ReadIntColumn(pLine);
                CItemEffect::GetInstance()->AddByItemCodeName(entry, byCategory);
            }
            else if (s_byItemEffectSection == 2)
            {
                SItemEffectEntry entry;
                WORD wTypeID1 = (WORD)_wtol(strToken.c_str());
                WORD wTypeID2 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID3 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID4 = (WORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &entry.strEffectName, &separators);
                STypeID tid(0, (BYTE)wTypeID1, (BYTE)wTypeID2, (BYTE)wTypeID3, wTypeID4);
                BYTE byCategory = (BYTE)ReadIntColumn(pLine);
                entry.wTypeID = tid.wValue;
                entry.byValue3A = (BYTE)ReadIntColumn(pLine);
                CItemEffect::GetInstance()->AddByTypeID(entry, byCategory);
            }
            break;
        }

        case 80:
        {
            // item_grouping.txt: "#section GROUPING_TID" rows map a type id to a group name,
            // "#section GROUPING_CODENAME" rows a code name to one. The section survives the call.
            static BYTE s_byItemGroupingSection = 0;        // 0xEEEAA0
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"GROUPING_TID"))
                    s_byItemGroupingSection = 1;
                else if (IsToken(strToken, L"GROUPING_CODENAME"))
                    s_byItemGroupingSection = 2;
            }
            else if (s_byItemGroupingSection == 1)
            {
                LWString strGroup;
                WORD wTypeID1 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID2 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID3 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID4 = (WORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &strGroup, &separators);
                STypeID tid(0, (BYTE)wTypeID1, (BYTE)wTypeID2, (BYTE)wTypeID3, wTypeID4);
                m_mapItemGroupingByTID.insert(std::make_pair(tid.wValue, strGroup));
            }
            else if (s_byItemGroupingSection == 2)
            {
                LWString strCodeName;
                LWString strGroup;
                ReadTokenColumn(pLine, &strCodeName, &separators);
                ReadTokenColumn(pLine, &strGroup, &separators);
                m_hashItemGroupingByName.insert(std::make_pair(strCodeName, strGroup));
            }
            break;
        }

        case 81:
            if (ReadIntColumn(pLine))
            {
                SRefSetItemGroup* pGroup = new SRefSetItemGroup;
                pGroup->dwID = (DWORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &pGroup->str04, &separators);
                ReadTokenColumn(pLine, &pGroup->str20, &separators);
                ReadTokenColumn(pLine, &pGroup->strSetName, &separators);
                ReadTokenColumn(pLine, &pGroup->str58, &separators);
                pGroup->byValue74 = (BYTE)ReadIntColumn(pLine);
                pGroup->adwBonusGroupId[0] = (DWORD)ReadIntColumn(pLine);
                pGroup->dwEquipSlotMask = 0;
                for (int i = 1; i < SRefSetItemGroup::BONUS_COUNT; ++i)
                    pGroup->adwBonusGroupId[i] = (DWORD)ReadIntColumn(pLine);
                m_hashSetItemGroup.insert(std::make_pair(pGroup->dwID, pGroup));
            }
            break;

        case 82:
        {
            DWORD* pdwNpcID = new DWORD;
            *pdwNpcID = (DWORD)ReadIntColumn(pLine);
            m_vecSpecialNpc.push_back(pdwNpcID);
            m_setSpecialNpc.insert(*pdwNpcID);
            break;
        }

        case 83:
            AppendReferenceId((DWORD)ReadIntColumn(pLine));
            break;

        case 85:
        {
            // mallitemmenulistdata.txt: "#section ITEMMALL_MENU_LIST" / "ITEMMALL_HOTITEM_LIST". The
            // section rows are not counted; the section survives the call.
            static int s_nMallItemSection = 0;              // 0xEEEA9C
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"ITEMMALL_MENU_LIST"))
                    s_nMallItemSection = 1;
                else if (IsToken(strToken, L"ITEMMALL_HOTITEM_LIST"))
                    s_nMallItemSection = 2;
                continue;
            }
            int nService = _wtol(strToken.c_str());
            if (s_nMallItemSection == 1)
            {
                if (!nService)
                    break;
                CMallItemMenuListData* pMenu = new CMallItemMenuListData;
                WORD wID = pMenu->Read(pLine, &separators);
                m_mapMallItemMenu.insert(std::make_pair(wID, pMenu));
            }
            if (s_nMallItemSection == 2 && nService)
            {
                SMallHotItem* pHot = new SMallHotItem;
                ReadTokenColumn(pLine, &strToken, &separators);
                WORD wGroup = (WORD)ReadIntColumn(pLine);
                pHot->dwValue = (DWORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &pHot->strCodeName, &separators);
                m_mapMallHotItem.insert(std::make_pair(wGroup, pHot));
            }
            break;
        }

        case 86:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CShopItemStockPeriod* pPeriod = new CShopItemStockPeriod;
                int nID = pPeriod->Parse(pLine, &separators);
                m_mapStockPeriod.insert(std::make_pair((DWORD)nID, pPeriod));
            }
            break;

        case 87:
        {
            SGameWorldConfigData* pConfig = new SGameWorldConfigData;
            ReadTokenColumn(pLine, &pConfig->strGroupCodeName, &separators);
            ReadTokenColumn(pLine, &pConfig->strValueCodeName, &separators);
            ReadTokenColumn(pLine, &pConfig->strType, &separators);
            pConfig->ReadValue(pLine, &separators, pConfig->strType);
            m_vecGameWorldConfig.push_back(pConfig);
            break;
        }

        case 89:
        {
            // worldmapguidedata.txt: "#section <kind> <flag> <code name> <text>" headers (not
            // counted), then the rows of the kind with a service column.
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"MAP_MANAGER"))
                    nSection = 1;
                else if (IsToken(strToken, L"AREA"))
                    nSection = 2;
                else if (IsToken(strToken, L"MONSTER"))
                    nSection = 3;
                else if (IsToken(strToken, L"QUEST"))
                    nSection = 4;
                if (ReadIntColumn(pLine) == 1)
                {
                    SWorldMapGuideSection* pSection = new SWorldMapGuideSection;
                    pSection->nKind = nSection;
                    ReadTokenColumn(pLine, &strToken, &separators);
                    pSection->strCodeName = WideToLString(strToken.c_str());
                    ReadTokenColumn(pLine, &strToken, &separators);
                    pSection->strText.assign(strToken.c_str());
                    m_vecGuideSections.push_back(pSection);
                }
                continue;
            }
            if (!_wtol(strToken.c_str()))
                break;
            LWString strKey;
            switch (nSection)
            {
            case 1:
            {
                CWorldMapGuideDataManager* pManager = new CWorldMapGuideDataManager;
                pManager->ParseRecord(&strKey, pLine, &separators);
                m_hashGuideManager.insert(std::make_pair(strKey, pManager));
                break;
            }
            case 2:
            {
                CWorldMapGuideData* pGuide = new CWorldMapGuideData;
                pGuide->ReadLocalGuide(&strKey, pLine, &separators);
                m_hashAreaGuide.insert(std::make_pair(strKey, pGuide));
                break;
            }
            case 3:
            {
                CWorldMapGuideData* pGuide = new CWorldMapGuideData;
                pGuide->Parse(&strKey, pLine, &separators);
                m_hashMonsterGuide.insert(std::make_pair(strKey, pGuide));
                break;
            }
            case 4:
            {
                CWorldMapGuideData* pGuide = new CWorldMapGuideData;
                pGuide->ReadEventGuide(&strKey, pLine, &separators);
                LHashMap<LWString, LVector<CWorldMapGuideData*>::Type*>::Type::iterator it =
                    m_hashQuestGuides.find(strKey);
                if (it != m_hashQuestGuides.end())
                {
                    it->second->push_back(pGuide);
                }
                else
                {
                    LVector<CWorldMapGuideData*>::Type* pGuides = new LVector<CWorldMapGuideData*>::Type;
                    pGuides->push_back(pGuide);
                    m_hashQuestGuides.insert(std::make_pair(strKey, pGuides));
                }
                break;
            }
            }
            break;
        }

        case 90:
        {
            // The word's key: the language in the high byte, the low byte of the text's first
            // character in the low byte.
            BYTE byLanguage = (BYTE)ReadIntColumn(pLine);
            LWString strWord;
            LWString strText;
            ReadTokenColumn(pLine, &strWord, &separators);
            ReadTokenColumn(pLine, &strText, &separators);
            WORD wKey = MAKEWORD((BYTE)strText.at(0), byLanguage);
            m_hashEventWord.insert(std::make_pair(strWord, wKey));
            break;
        }

        case 91:
        {
            if (!ReadIntColumn(pLine))
                break;
            SMagicOptGroupRecord* pGroup = new SMagicOptGroupRecord;
            DWORD dwID = pGroup->ParseRecord(pLine, &separators);
            m_mapMagicOptGroup.insert(std::make_pair(dwID, pGroup));
            break;
        }

        case 93:
        {
            // worldmapguidedata_region.txt: a MONSTER guide and its regions "x1Xz1,x2Xz2,..."
            // (rows of an unknown guide are not counted).
            LWString strName;
            LWString strList;
            ReadTokenColumn(pLine, &strName, &separators);
            CWorldMapGuideData* pGuide = g_GlobalDataManager.FindMonsterGuideByName(strName);
            if (!pGuide)
                continue;
            ReadTokenColumn(pLine, &strList, &separators);
            LWString strPiece;
            LWString strX;
            LWString strZ;
            for (LWString::size_type nComma = strList.find(L",", 0); nComma != LWString::npos;
                 nComma = strList.find(L",", 0))
            {
                strPiece = strList.substr(0, nComma);
                LWString::size_type nX = strPiece.find(L"x", 0);
                if (nX != LWString::npos)
                {
                    strX = strPiece.substr(0, nX);
                    cell.first = _wtol(strX.c_str());
                    strZ = strPiece.substr(nX + 1, strPiece.size());
                    cell.second = _wtol(strZ.c_str());
                }
                strList = strList.substr(nComma + 1, strList.size());
                pGuide->m_monster.vecPairs.push_back(cell);
            }
            LWString::size_type nX = strList.find(L"x", 0);
            if (nX != LWString::npos)
            {
                strX = strList.substr(0, nX);
                cell.first = _wtol(strX.c_str());
                strZ = strList.substr(nX + 1, strList.size());
                cell.second = _wtol(strZ.c_str());
            }
            pGuide->m_monster.vecPairs.push_back(cell);
            break;
        }

        case 94:
        case 100:
        {
            // A reward item line: the reward's item list gets the item (with its text unless "xxx").
            // Rows of an active reward id below 10000 are not counted.
            LWString strToken;
            DWORD dwRewardID = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            if (ReadIntColumn(pLine) && dwRewardID < 10000)
                continue;
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwItemID = GetItemIdByWideName(strToken.c_str());
            LWString strText;
            ReadTokenColumn(pLine, &strText, &separators);
            bool bHasText = strText != LWString(L"xxx");
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwCount = (DWORD)ReadIntColumn(pLine);
            LMap<DWORD, CQuestRewardData*>::Type::iterator it = m_mapQuestReward.find(dwRewardID);
            if (it != m_mapQuestReward.end())
            {
                SQuestRewardPayload* pPayload = it->second->GetRewardPayload();
                if (pPayload->bHasReward && pPayload->pItemList)
                {
                    SQuestRewardText* pItem = new SQuestRewardText;
                    if (bHasText)
                        pItem->strText = strText;
                    pItem->dwValue0 = dwCount;
                    pItem->dwValue1 = dwItemID;
                    pPayload->pItemList->vecTexts.push_back(pItem);
                }
            }
            break;
        }

        case 95:
        case 101:
        {
            CQuestRewardData* pReward = new CQuestRewardData;
            int nID = pReward->ReadRewardDefinition(pLine, &separators);
            m_mapQuestReward.insert(std::make_pair((DWORD)nID, pReward));
            break;
        }

        case 97:
        {
            if (!ReadIntColumn(pLine))
                break;
            SCollectionBookTheme* pTheme = new SCollectionBookTheme;
            LWString strToken;
            pTheme->dwID = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &pTheme->str04, &separators);
            ReadTokenColumn(pLine, &pTheme->str20, &separators);
            ReadTokenColumn(pLine, &pTheme->str3C, &separators);
            pTheme->dwValue58 = (DWORD)ReadIntColumn(pLine);
            m_mapCollectionBookTheme.insert(std::make_pair(pTheme->dwID, pTheme));
            break;
        }

        case 98:
        {
            if (!ReadIntColumn(pLine))
                break;
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            // A row naming an unknown object is skipped (the original reads through the NULL
            // record).
            SObjectDefinition* pObject = FindObjectRecordByCodeName(strToken);
            if (!pObject)
                break;
            SCollectionBookItem* pItem = new SCollectionBookItem;
            pItem->dwObjectID = pObject->dwID;
            ReadTokenColumn(pLine, &pItem->str04, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            pItem->dwValue20 = (DWORD)ReadIntColumn(pLine);
            pItem->dwValue24 = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &pItem->str28, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            pItem->str44 = WideToLString(strToken);
            m_mapCollectionBookItem.insert(std::make_pair(pItem->dwObjectID, pItem));
            break;
        }

        case 106:
        {
            // One value of a group world per row (the key is matched against the token as it is
            // after the previous key's value was read, as in the original).
            DWORD dwID = (DWORD)ReadIntColumn(pLine);
            SGroupWorldConfig* pConfig = FindRecordAt2132(dwID);
            if (!pConfig)
            {
                pConfig = new SGroupWorldConfig;
                InsertRecordAt2132(dwID, pConfig);
            }
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"TIMEDJOB_SUBJECT_FORCLIENT"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                pConfig->strSubject = strToken;
            }
            if (IsToken(strToken, L"TIMEDJOB_EXPANATION_FORCLIENT"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                pConfig->strExplanation = strToken;
            }
            if (IsToken(strToken, L"TIMEDJOB_ICONURL_FORCLIENT"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                pConfig->strIconUrl = WideToLString(strToken);
            }
            if (IsToken(strToken, L"TIMEDJOB_COOL_TIME_FORCLIENT"))
                pConfig->dwCoolTime = 60 * (DWORD)ReadIntColumn(pLine);
            break;
        }

        case 103:
            if (ReadIntColumn(pLine))
            {
                SSiegeBlessBuff* pBuff = new SSiegeBlessBuff;
                pBuff->dwID = (DWORD)ReadIntColumn(pLine);
                pBuff->dwKey = (DWORD)ReadIntColumn(pLine);
                pBuff->dwValue08 = (DWORD)ReadIntColumn(pLine);
                pBuff->dwValue0C = (DWORD)ReadIntColumn(pLine);
                pBuff->dwValue10 = (DWORD)ReadIntColumn(pLine);
                LMap<DWORD, LVector<SSiegeBlessBuff*>::Type>::Type::iterator it = m_mapSiegeBlessBuff.find(pBuff->dwKey);
                if (it == m_mapSiegeBlessBuff.end())
                {
                    LVector<SSiegeBlessBuff*>::Type vecBuffs;
                    vecBuffs.push_back(pBuff);
                    m_mapSiegeBlessBuff.insert(std::make_pair(pBuff->dwKey, vecBuffs));
                }
                else
                {
                    it->second.push_back(pBuff);
                }
            }
            break;

        case 55:
            if (ReadIntColumn(pLine))
            {
                // The zone by ID and by name (BARRICADE / HEADQUARTERS zones also in their own map),
                // and an empty structure record by ID.
                SEventZoneRecord* pZone = new SEventZoneRecord;
                DWORD dwID = pZone->Read(pLine, &separators);
                const LWString& strName = pZone->astrText50[1];
                if (pZone->strZoneType == L"BARRICADE")
                    m_mapBarricadeByName.insert(std::make_pair(strName, pZone));
                if (pZone->strZoneType == L"HEADQUARTERS")
                    m_mapHeadquartersByName.insert(std::make_pair(strName, pZone));
                m_mapEventZoneByName.insert(std::make_pair(strName, pZone));
                m_mapEventZone.insert(std::make_pair((BYTE)dwID, pZone));
                m_mapStructure.insert(std::make_pair((BYTE)dwID, new SStructNameRecord));
            }
            break;

        case 58:
            if (ReadIntColumn(pLine))
            {
                // One record per fortress; the entry is filed under its item, the item ID in the
                // record's list of its TypeID kind.
                SSiegeItemForgeEntry* pEntry = new SSiegeItemForgeEntry;
                pEntry->dwFortressID = (DWORD)ReadIntColumn(pLine);
                pEntry->dwItemID     = (DWORD)ReadIntColumn(pLine);
                pEntry->n64MakePrice = ReadIntColumn(pLine);
                pEntry->dwMakeGP     = (DWORD)ReadIntColumn(pLine);
                pEntry->dwMakeMinutes = (DWORD)ReadIntColumn(pLine);
                // A row of an unknown item is skipped (GetItemData asserts and returns NULL; the
                // original reads through it).
                const SItemRecord* pForgeItem = GetItemData(pEntry->dwItemID);
                if (!pForgeItem)
                {
                    delete pEntry;
                    break;
                }
                bool bTypeId3332 = pForgeItem->IsTypeId_3_3_3_2();
                LMap<DWORD, SSiegeItemForgeRecord*>::Type::iterator it = m_mapSiegeItemForge.find(pEntry->dwFortressID);
                if (it == m_mapSiegeItemForge.end())
                {
                    SSiegeItemForgeRecord* pRecord = new SSiegeItemForgeRecord;
                    pRecord->InsertEntry(pEntry->dwItemID, pEntry);
                    if (bTypeId3332)
                        pRecord->AddTypeId3332ItemId(pEntry->dwItemID);
                    else
                        pRecord->AddItemId(pEntry->dwItemID);
                    m_mapSiegeItemForge.insert(std::make_pair(pEntry->dwFortressID, pRecord));
                }
                else
                {
                    SSiegeItemForgeRecord* pRecord = it->second;
                    if (bTypeId3332)
                        pRecord->AddTypeId3332ItemId(pEntry->dwItemID);
                    else
                        pRecord->AddItemId(pEntry->dwItemID);
                    pRecord->InsertEntry(pEntry->dwItemID, pEntry);
                }
            }
            break;

        case 66:
            if (ReadIntColumn(pLine))
            {
                SMagicOptionAssign* pAssign = new SMagicOptionAssign;
                if (pAssign->Read(pLine, &separators))
                    m_listMagicOptionAssign.push_back(pAssign);
            }
            break;

        case 67:
            if (!m_pGhachaTree)
                m_pGhachaTree = new GhachaTree;     // 0x745030
            ReadCategoryHierarchy(m_pGhachaTree, pLine, &separators);
            break;

        case 74:
            if (ReadIntColumn(pLine))
            {
                // The record of column 3 gets the slot of column 4 (column 2 in it); every row makes
                // a level record for column 2 unless the key has one (the original makes a second
                // one, which is not filed and leaks).
                DWORD dwLevelKey   = (DWORD)ReadIntColumn(pLine);
                DWORD dwAbilityKey = (DWORD)ReadIntColumn(pLine);
                BYTE  byIndex      = (BYTE)ReadIntColumn(pLine);
                SItemOptAbilityRecord::SSlot slot;
                slot.byIndex = byIndex;
                slot.abyPad01[0] = slot.abyPad01[1] = slot.abyPad01[2] = 0;
                slot.dwValue = dwLevelKey;
                LMap<DWORD, SItemOptAbilityRecord*>::Type::iterator it = m_mapItemOptAbility.find(dwAbilityKey);
                if (it != m_mapItemOptAbility.end())
                {
                    it->second->SetSlot(&slot, byIndex);
                }
                else
                {
                    SItemOptAbilityRecord* pRecord = new SItemOptAbilityRecord;
                    pRecord->SetSlot(&slot, byIndex);
                    m_mapItemOptAbility.insert(std::make_pair(dwAbilityKey, pRecord));
                }
                if (m_mapItemOptLevel.find(dwLevelKey) == m_mapItemOptLevel.end())
                    m_mapItemOptLevel.insert(std::make_pair(dwLevelKey, new SItemOptLevelRecord));
            }
            break;

        case 75:
        {
            // No service column. Column 2 is in the set +0x684 and the level record of column 1.
            DWORD dwLevelKey = (DWORD)ReadIntColumn(pLine);
            DWORD dwValue    = (DWORD)ReadIntColumn(pLine);
            m_setItemOptSkill.insert(dwValue);
            LMap<DWORD, SItemOptLevelRecord*>::Type::iterator it = m_mapItemOptLevel.find(dwLevelKey);
            if (it != m_mapItemOptLevel.end())
                it->second->vecValueIds.push_back(dwValue);
            break;
        }

        case 76:
        {
            // No service column. The row goes by value to the level record of column 1.
            SItemOptMagicEntry entry;
            DWORD dwLevelKey = (DWORD)ReadIntColumn(pLine);
            entry.wValue00  = (WORD)ReadIntColumn(pLine);
            entry.wValue02  = (WORD)ReadIntColumn(pLine);
            entry.byValue04 = (BYTE)ReadIntColumn(pLine);
            entry.abyPad05[0] = entry.abyPad05[1] = entry.abyPad05[2] = 0;
            ReadTokenColumn(pLine, &entry.strText08, &separators);
            LMap<DWORD, SItemOptLevelRecord*>::Type::iterator it = m_mapItemOptLevel.find(dwLevelKey);
            if (it != m_mapItemOptLevel.end())
                it->second->vecEntries.push_back(entry);
            break;
        }

        case 99:
        {
            // A row with a zero service byte does not count (the original goes straight to the next
            // line).
            if (!(BYTE)ReadIntColumn(pLine))
                continue;
            LWString strCodeName;
            ReadTokenColumn(pLine, &strCodeName, &separators);
            ReadIntColumn(pLine);                                   // not used
            LHashMap<LWString, SRentItemRecord*>::Type::iterator it = m_hashRentItem.find(strCodeName);
            if (it == m_hashRentItem.end())
            {
                m_hashRentItem.insert(std::make_pair(strCodeName, new SRentItemRecord));
                it = m_hashRentItem.find(strCodeName);
            }
            SRentItemRecord* pRent = it->second;
            pRent->SetValue08((WORD)ReadIntColumn(pLine));
            pRent->SetValue0A((WORD)ReadIntColumn(pLine));
            DWORD dwFlags = (DWORD)ReadIntColumn(pLine);
            pRent->AddFlags(dwFlags);
            if (dwFlags & 1)
            {
                // The period: two "YYYY-MM-DD hh:mm:ss" columns.
                __time32_t atTime[2];
                for (int i = 0; i < 2; ++i)
                {
                    LWString strTime;
                    ReadTokenColumn(pLine, &strTime, &separators);
                    atTime[i] = ParseRentTime(strTime);
                }
                pRent->SetPeriod(atTime[0], atTime[1]);
            }
            if (dwFlags & 2)
            {
                // The duration: the rest split at blanks too; the fourth piece is minutes.
                STRING_SEPARATORS_W blankSeparators;
                blankSeparators.AddSeparator(0);
                blankSeparators.AddSeparator(L'\t');
                blankSeparators.AddSeparator(L'\r');
                blankSeparators.AddSeparator(L' ');
                LWString strToken;
                pLine->ReadToken(&strToken, &blankSeparators, true, false);
                pLine->ReadToken(&strToken, &blankSeparators, true, false);
                ReadIntColumn(pLine);                               // not used
                int nMinutes = ReadIntColumn(pLine);
                pRent->SetDuration((__int64)nMinutes * 60);
            }
            break;
        }

        case 102:
            if (ReadIntColumn(pLine))
            {
                SSiegeFortressReward* pReward = new SSiegeFortressReward;
                pReward->Read(pLine, &separators);
                DWORD dwFortressId = FindMapCategoryIdByName(pReward->strFortressCodeName);
                m_mapSiegeFortressReward.insert(std::make_pair(dwFortressId, pReward));
                m_hashSiegeFortressRewardId.insert(std::make_pair(pReward->strCodeName, dwFortressId));
            }
            break;

        case 104:
            if (ReadIntColumn(pLine))
            {
                // refsiegedungeon.txt: the world place of a fortress's reward.
                DWORD dwFortressId = (DWORD)ReadIntColumn(pLine);
                LMap<DWORD, SSiegeFortressReward*>::Type::iterator it = m_mapSiegeFortressReward.find(dwFortressId);
                if (it != m_mapSiegeFortressReward.end())
                {
                    WORD wRegionID = (WORD)ReadIntColumn(pLine);
                    int  nX = ReadIntColumn(pLine);
                    int  nY = ReadIntColumn(pLine);
                    int  nZ = ReadIntColumn(pLine);
                    it->second->SetWorldPosition(wRegionID, nX, nY, nZ);
                }
            }
            break;

        default:
            break;
        }
        ++dwRow;
    }

    // After the whole table.
    if (nDataType == 0)
    {
        AllocateMasterySlotTables();
    }
    else if (nDataType == 26)
    {
        // Every quest named by the rows gets the ids of the quests that name it. The walk visits each
        // entry, so a name filed n times is handled n times (the same list each time).
        LList<DWORD>::Type listReferrers;
        for (CQuestData::QuestRefMap::iterator it = mapQuestRefs.begin(); it != mapQuestRefs.end(); ++it)
        {
            LWString strName(it->first);
            std::pair<CQuestData::QuestRefMap::iterator, CQuestData::QuestRefMap::iterator> range =
                mapQuestRefs.equal_range(strName);
            for (CQuestData::QuestRefMap::iterator itRef = range.first; itRef != range.second; ++itRef)
                listReferrers.push_back(itRef->second);
            if (FindRecordIdByName(strName))
            {
                DWORD dwQuestId = FindRecordIdByName(strName);
                FindQuest(dwQuestId)->AssignReferenceList(listReferrers);
                listReferrers.clear();
            }
            else
            {
                // The original prints the ANSI name through an empty debug function (0x49D620).
                listReferrers.clear();
            }
        }
    }
    else if (nDataType == 31)
    {
        // Each gacha NPC gets the item sets of its gacha.
        m_mapGhachaNpcItems.clear();
        LList<SGhachaItemEntry>::Type listItems;
        for (LMap<DWORD, CGhachaNpcData*>::Type::iterator itNpc = m_mapGhachaNpc.begin();
             itNpc != m_mapGhachaNpc.end(); ++itNpc)
        {
            DWORD dwNpcID = itNpc->first;
            BYTE byGacha = itNpc->second->GetSelectionGachaID();
            listItems.clear();
            std::pair<LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator,
                      LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator> range =
                m_mapGhachaItemSet.equal_range(byGacha);
            for (LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator it = range.first; it != range.second; ++it)
            {
                SGhachaItemEntry entry;
                entry.dwToken = it->second->m_token08;
                entry.dwValue14 = it->second->m_dword14;
                entry.dwValue10 = it->second->m_dword10;
                listItems.push_back(entry);
            }
            m_mapGhachaNpcItems.insert(std::make_pair(dwNpcID, listItems));
        }
    }

    free(pText);   // operator new is malloc in this CRT
    if (nRecordFile == -1)
        pFM->Close(hFile);                                             // slot 17
    if (nFileList != 2)
        ResolveLinkedObjectIds(nDataType);
    return TRUE;
}

// 0x8CB960. At most the 0x300 bytes of the buffer are read (the original reads the whole file into
// it).
void CGlobalDataManager::LoadBinaryData(IFileManager* pFM, const char* pszPath)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    if (dwSize > sizeof(m_abSilkData))
        dwSize = sizeof(m_abSilkData);
    DWORD dwRead;
    pFM->Read(hFile, m_abSilkData, dwSize, &dwRead);                   // slot 18
    pFM->Close(hFile);                                                 // slot 17
}

// 0x9461A0. The character records first, then the items, then the teleport buildings (the item and
// character lookups use the ANSI code name).
SObjectDefinition* CGlobalDataManager::FindObjectRecordByCodeName(const LWString& strCodeName)
{
    LString strNarrow = WideToLString(strCodeName);
    if (CCharacterData* pCharacter = FindCharacterDataByNarrowName(strNarrow))
        return pCharacter->GetRecord();
    if (CItemData* pItem = FindItemDataByNarrowName(strNarrow))
        return pItem->GetRecord();
    if (!m_pTeleportBuildingByName)
        return NULL;
    LHashMap<LWString, CTeleportBuilding*>::Type::iterator it = m_pTeleportBuildingByName->find(strCodeName);
    if (it == m_pTeleportBuildingByName->end())
        return NULL;
    return it->second->GetRecord();
}

// 0x945AE0
CCharacterData* CGlobalDataManager::FindCharacterDataByCodeName(const LWString& strCodeName)
{
    return FindCharacterDataByNarrowName(WideToLString(strCodeName));
}

// 0x94CCA0
void CGlobalDataManager::BuildSkillAndMasteryIndexes()
{
    BuildSkillIndexes();
    PopulateMasterySkillSlots();
}

// 0x927620. Every force_addobject.txt row goes to the world (slot 45) with its ANSI code name.
void CGlobalDataManager::CreateRegisteredWorldObjects()
{
    for (LList<SForceAddObject*>::Type::iterator it = m_listForceAddObject.begin();
         it != m_listForceAddObject.end(); ++it)
    {
        SForceAddObject* pObject = *it;
        LString strCodeName = WideToLString(pObject->strCodeName);
        g_World.RegisterWorldObject(strCodeName.c_str(), MAKEWORD(pObject->byRegionX, pObject->byRegionZ),
                                    &pObject->vPos, pObject->fAngle, pObject->dwKey);
    }
}

// 0x936BF0. messagetipdata.txt: UTF-16 converted to ANSI first, one tip per row with a nonzero
// service column, filed under the ID Read returns. Only data type 22 files rows.
void CGlobalDataManager::LoadMessageTipData(IFileManager* pFM, const char* pszPath, int nDataType)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
    {
        if (!BSAssertDialog(__LINE__, __FILE__, "File Not Find. (LoadData) : \"%s\"", pszPath))
            __debugbreak();
        return;
    }

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    void* pFileData = ::operator new(dwSize);
    DWORD dwRead;
    pFM->Read(hFile, pFileData, dwSize, &dwRead);                      // slot 18
    int nLength;
    char* pszText = ConvertUtf16FileToAnsi(pFileData, dwSize, &nLength);
    free(pFileData);   // operator new is malloc in this CRT

    CStringLineReader reader(FALSE, TRUE);
    reader.Attach(pszText, nLength);
    STRING_SEPARATORS separators;
    separators.Add(0, 0);
    separators.Add('\t', 0);
    separators.Add('\r', 0);
    while (CStringProcess* pLine = reader.NextNonEmptyLine())
    {
        if (nDataType == 22 && pLine->ReadInt(NULL, true))
        {
            CMessageTipData* pTip = new CMessageTipData;
            DWORD dwID = pTip->Read(pLine, &separators);
            m_mapMessageTip.insert(std::make_pair(dwID, pTip));
        }
    }
    free(pszText);
    pFM->Close(hFile);                                                 // slot 17
}

namespace
{
    // The items of BuildSpecialItemIndex (all not bionic, TypeID1 3, TypeID2 3).
    bool IsSpecialIndexedItem(const SItemRecord* pRecord)
    {
        if (pRecord->Bionic() || pRecord->GetTID1() != 3 || pRecord->GetTID2() != 3)
            return false;
        BYTE byTID3 = pRecord->GetTID3();
        BYTE byTID4 = pRecord->GetTID4();
        if (byTID3 == 3 && byTID4 == 2)
            return true;
        if (byTID3 == 11 && (byTID4 == 3 || byTID4 == 4))
            return true;
        if (byTID3 == 1 && byTID4 == 10)
            return true;
        if (byTID3 == 13)
        {
            if (byTID4 == 1 || byTID4 == 2 || byTID4 == 3)
                return true;
            if (pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) != 0)
                return true;
        }
        return false;
    }
}

// 0x93A830. The special items (and TypeID 3/3/11/8) get the ids their records refer to
// (CItemData::CollectReferences), filed by item id at +0x638.
void CGlobalDataManager::BuildSpecialItemIndex()
{
    for (LMap<DWORD, CItemData*>::Type::iterator it = m_dsItemMap.begin(); it != m_dsItemMap.end(); ++it)
    {
        CItemData* pItem = it->second;
        SItemRecord* pRecord = pItem->GetRecord();
        if (IsSpecialIndexedItem(pRecord))
        {
            LVector<SItemReferenceEntry>::Type* pRefs = new LVector<SItemReferenceEntry>::Type;
            pItem->CollectReferences(pRefs);
            m_mapSpecialItemRefs.insert(std::make_pair(pRecord->dwID, pRefs));
        }
        if (!pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 3
            && pRecord->GetTID3() == 11 && pRecord->GetTID4() == 8)
        {
            LVector<SItemReferenceEntry>::Type* pRefs = new LVector<SItemReferenceEntry>::Type;
            pItem->CollectReferences(pRefs);
            m_mapSpecialItemRefs.insert(std::make_pair(pRecord->dwID, pRefs));
        }
    }
}

// ================================================================================================
// Construction / release
// ================================================================================================

CGlobalDataManager g_GlobalDataManager;     // 0xEEDF08 (static initialiser 0xD75CE0, atexit 0xD7CC80)

wchar_t* CGlobalDataManager::s_pszRecordBuffer = NULL;      // 0xEEDF00
DWORD    CGlobalDataManager::s_nRecordBufferChars = 0;      // 0xEEDF04

// 0x959410. The containers construct themselves; the three code-name hashes are heap objects
// (operator new(0x28) each), the separators of the on-demand rows are 0, '\t', '\r'.
CGlobalDataManager::CGlobalDataManager()
    : m_pSeekIFileMgr(NULL)
    , m_pMasterySlotTables(NULL)
    , m_pGhachaTree(NULL)
{
    m_pCharacterIdByName = new LHashMap<LString, DWORD>::Type;
    m_pTeleportBuildingByName = new LHashMap<LWString, CTeleportBuilding*>::Type;
    m_pItemIdByName = new LHashMap<LString, DWORD>::Type;
    m_separators.Add(0, 0);
    m_separators.Add(L'\t', 0);
    m_separators.Add(L'\r', 0);
    m_mapEventData.clear();
    m_pEventGuideManager = new CEventGuideManager;
}

// 0x951B90
CGlobalDataManager::~CGlobalDataManager()
{
    ReleaseAllData();
}

namespace
{
    // Delete every value of a record map, then empty it (most tables of ReleaseAllData).
    template <class TMap>
    void DeleteMapValues(TMap& map)
    {
        for (typename TMap::iterator it = map.begin(); it != map.end(); ++it)
            delete it->second;
        map.clear();
    }

    // The same with the assert of a NULL record (skills, masteries, magic options, quests).
    template <class TMap>
    void DeleteMapValuesChecked(TMap& map, int nLine, const char* pszExpr)
    {
        for (typename TMap::iterator it = map.begin(); it != map.end(); ++it)
        {
            if (it->second)
                delete it->second;
            else if (!BSAssertDialog(nLine, __FILE__, pszExpr))
                __debugbreak();
        }
        map.clear();
    }

    // Delete every value of a hash, then empty it.
    template <class THash>
    void DeleteHashValues(THash& hash)
    {
        for (typename THash::iterator it = hash.begin(); it != hash.end(); ++it)
            delete it->second;
        hash.clear();
    }

    // Delete every element of a vector of records, then empty it.
    template <class TVector>
    void DeleteVectorElements(TVector& vec)
    {
        for (size_t i = 0; i < vec.size(); ++i)
            delete vec[i];
        vec.clear();
    }

    // 0x7453A0 (index DestroyTableEntries, on the tree): the items of every category, then the
    // categories.
    void DestroyGhachaTree(CGlobalDataManager::GhachaTree* pTree)
    {
        for (CGlobalDataManager::GhachaTree::iterator it = pTree->begin(); it != pTree->end(); ++it)
        {
            SGhachaTreeCategory* pCategory = it->second;
            for (LMap<DWORD, SGhachaTreeItem*>::Type::iterator itItem = pCategory->mapItems.begin();
                 itItem != pCategory->mapItems.end(); ++itItem)
                delete itItem->second;
            delete pCategory;
        }
    }
}

// 0x94DC00. The plain value maps (+0x19C..+0x1B4, +0x5xx, ...) are left to the destructor.
void CGlobalDataManager::ReleaseAllData()
{
    // The mastery slot tables first: their count is the mastery map's size.
    for (size_t i = 0; i < m_mapMastery.size(); ++i)
        m_pMasterySlotTables[i].Reset();
    delete[] m_pMasterySlotTables;
    m_pMasterySlotTables = NULL;

    DeleteMapValuesChecked(m_mapSkill, 282, "pSkill");
    DeleteMapValuesChecked(m_mapMastery, 291, "pMastery");
    DeleteMapValues(m_dsItemMap);
    DeleteMapValues(m_mapWorldMapInfo);
    DeleteMapValues(m_mapWorldMapLocalInfo);
    DeleteMapValues(m_mapWorldMapInstanceInfo);
    DeleteMapValues(m_dsCharacterMap);
    DeleteMapValues(m_mapGameGuide);
    m_listGameGuide.clear();
    m_listUsableResObj.clear();
    m_vecUsableCharacterObj.clear();
    DeleteMapValues(m_mapLevel);
    DeleteMapValues(m_mapActionWnd);
    for (int i = 0; i < 4; ++i)
        DeleteMapValues(m_mapIdLists[i]);

    DeleteMapValues(m_mapRefShop);
    DeleteMapValues(m_mapRefShopGroup);
    m_mapRefShopGroupByName.clear();
    DeleteMapValues(m_mapRefShopTabGroup);
    DeleteMapValues(m_mapRefShopTab);
    DeleteMapValues(m_mapPackageItem);
    DeleteMapValues(m_mapScrapOfPackageItem);
    DeleteMapValues(m_mapPricePolicyOfItem);
    DeleteMapValues(m_mapAccessPermissionOfShop);
    DeleteMapValues(m_mapTreatItemOfShop);
    DeleteMapValues(m_mapRewardPolicyToSellPackageItem);
    DeleteMapValues(m_mapRewardPolicyToBuyScrapItem);
    DeleteMapValues(m_mapRewardPolicyToSellScrapItem);
    DeleteMapValues(m_mapConditionToSellPackageItem);
    DeleteMapValues(m_mapConditionToBuyScrapItem);
    DeleteMapValues(m_mapConditionToSellScrapItem);

    DeleteMapValues(m_mapTeleport);
    DeleteMapValues(m_mapTeleportLink);
    DeleteMapValues(m_mapTeleportBuilding);
    DeleteMapValues(m_mapNPCChat);
    DeleteMapValues(m_mapMessageTip);

    DeleteMapValues(m_mapSkillIdsByGroup);
    DeleteMapValues(m_mapSkillIdsByMastery);
    DeleteMapValues(m_mapSiegeFortressReward);
    DeleteMapValues(m_mapSpecialItemRefs);
    for (LList<SMagicOptionAssign*>::Type::iterator it = m_listMagicOptionAssign.begin();
         it != m_listMagicOptionAssign.end(); ++it)
        delete *it;
    m_listMagicOptionAssign.clear();
    for (LMap<WORD, LVector<CSkillGroupData*>::Type*>::Type::iterator it = m_mapSkillGroups.begin();
         it != m_mapSkillGroups.end(); ++it)
    {
        LVector<CSkillGroupData*>::Type* pGroups = it->second;
        for (size_t i = 0; i < pGroups->size(); ++i)
            delete (*pGroups)[i];
        delete pGroups;
    }
    m_mapSkillGroups.clear();

    DeleteMapValuesChecked(m_mapMagicOption, 652, "pMagicOption");
    DeleteMapValuesChecked(m_mapQuest, 661, "pQuestData");
    DeleteMapValues(m_mapLinkedIdCounts);
    DeleteMapValues(m_mapDropGold);
    DeleteMapValues(m_mapNPCPos);
    DeleteMapValues(m_mapGhachaItemSet);
    DeleteMapValues(m_mapGhachaNpc);
    if (m_pGhachaTree)
    {
        DestroyGhachaTree(m_pGhachaTree);
        delete m_pGhachaTree;
        m_pGhachaTree = NULL;
    }
    DeleteMapValues(m_mapMallItemMenu);
    DeleteMapValues(m_mapStockPeriod);
    DeleteMapValues(m_mapMallHotItem);
    DeleteMapValues(m_mapLevelGold);
    DeleteMapValues(m_mapFmnCategoryTree);
    DeleteMapValues(m_mapFmnTidGroup);
    DeleteMapValues(m_mapSiegeFortress);
    DeleteMapValues(m_mapEventZone);
    DeleteMapValues(m_mapStructure);
    DeleteMapValues(m_mapGameWorld);
    for (LMap<DWORD, SSiegeItemForgeRecord*>::Type::iterator it = m_mapSiegeItemForge.begin();
         it != m_mapSiegeItemForge.end(); ++it)
    {
        it->second->ClearEntries();
        delete it->second;
    }
    m_mapSiegeItemForge.clear();

    if (m_pCharacterIdByName)
    {
        m_pCharacterIdByName->clear();
        delete m_pCharacterIdByName;
        m_pCharacterIdByName = NULL;
    }
    if (m_pTeleportBuildingByName)
    {
        m_pTeleportBuildingByName->clear();
        delete m_pTeleportBuildingByName;
        m_pTeleportBuildingByName = NULL;
    }
    if (m_pItemIdByName)
    {
        m_pItemIdByName->clear();
        delete m_pItemIdByName;
        m_pItemIdByName = NULL;
    }

    DeleteMapValues(m_mapEventData);
    DeleteMapValues(m_mapItemOptAbility);
    DeleteMapValues(m_mapItemOptLevel);
    m_setItemOptSkill.clear();
    DeleteHashValues(m_hashNpcCustomization);
    DeleteMapValues(m_mapOptionalTeleport);
    m_mapOptionalTeleportByRegion.clear();
    if (m_pEventGuideManager)
    {
        delete m_pEventGuideManager;
        m_pEventGuideManager = NULL;
    }
    DeleteHashValues(m_hashSetItemGroup);
    DeleteVectorElements(m_vecSpecialNpc);
    m_setSpecialNpc.clear();
    ClearEntryMap764();
    DeleteVectorElements(m_vecGameWorldConfig);
    DeleteHashValues(m_hashGuideManager);
    DeleteHashValues(m_hashMonsterGuide);
    DeleteHashValues(m_hashAreaGuide);
    DeleteVectorElements(m_vecGuideSections);
    for (LHashMap<LWString, LVector<CWorldMapGuideData*>::Type*>::Type::iterator it = m_hashQuestGuides.begin();
         it != m_hashQuestGuides.end(); ++it)
    {
        it->second->clear();
        delete it->second;
    }
    m_hashQuestGuides.clear();
    for (LHashMap<DWORD, SSetItemList*>::Type::iterator it = m_hashSetItemList.begin(); it != m_hashSetItemList.end(); ++it)
        free(it->second);
    m_hashSetItemList.clear();
    DeleteMapValues(m_mapMagicOptGroup);
    DeleteHashValues(m_hashRentItem);
    DeleteMapValues(m_mapQuestReward);
    for (LMap<DWORD, LVector<SSiegeBlessBuff*>::Type>::Type::iterator it = m_mapSiegeBlessBuff.begin();
         it != m_mapSiegeBlessBuff.end(); ++it)
        DeleteVectorElements(it->second);
    m_mapSiegeBlessBuff.clear();
    DeleteMapValues(m_mapCollectionBookTheme);
    DeleteMapValues(m_mapCollectionBookItem);
    DeleteMapValues(m_mapGroupWorldConfig);
    ClearForceAddObjects();
    m_pSeekIFileMgr = NULL;
}

// 0x927740
void CGlobalDataManager::ClearForceAddObjects()
{
    for (LList<SForceAddObject*>::Type::iterator it = m_listForceAddObject.begin();
         it != m_listForceAddObject.end(); ++it)
        delete *it;
    m_listForceAddObject.clear();
}

// 0x93ADB0. A new entry is operator new memory (malloc in this CRT), freed with free by
// ClearEntryMap764.
void CGlobalDataManager::SetShrineSchedule(BYTE byShrine, BYTE byUnionKind, const BYTE* abyEntranceTime,
                                           const BYTE* abyPeriodStart)
{
    SShrineReputationEntry* pEntry;
    LMap<DWORD, void*>::Type::iterator it = m_map764.find(byShrine);
    if (it == m_map764.end())
    {
        pEntry = static_cast<SShrineReputationEntry*>(operator new(sizeof(SShrineReputationEntry)));
        memset(pEntry, 0, sizeof(SShrineReputationEntry));
        m_map764.insert(std::make_pair((DWORD)byShrine, (void*)pEntry));
    }
    else
    {
        pEntry = static_cast<SShrineReputationEntry*>(it->second);
    }
    pEntry->byUnionKind = byUnionKind;
    memcpy(pEntry->abyEntranceTime, abyEntranceTime, sizeof(pEntry->abyEntranceTime));
    memcpy(pEntry->abyPeriodStart, abyPeriodStart, sizeof(pEntry->abyPeriodStart));
}

// 0x93AEF0
void CGlobalDataManager::SetShrineUnionKind(BYTE byShrine, BYTE byUnionKind)
{
    LMap<DWORD, void*>::Type::iterator it = m_map764.find(byShrine);
    if (it == m_map764.end())
    {
        SShrineReputationEntry* pEntry = static_cast<SShrineReputationEntry*>(operator new(sizeof(SShrineReputationEntry)));
        memset(pEntry, 0, sizeof(SShrineReputationEntry));
        pEntry->byUnionKind = byUnionKind;
        m_map764.insert(std::make_pair((DWORD)byShrine, (void*)pEntry));
    }
    else
    {
        static_cast<SShrineReputationEntry*>(it->second)->byUnionKind = byUnionKind;
    }
}

// 0x93AFB0 (also called by 0x89A540)
void CGlobalDataManager::ClearEntryMap764()
{
    if (m_map764.empty())
        return;
    for (LMap<DWORD, void*>::Type::iterator it = m_map764.begin(); it != m_map764.end(); ++it)
        free(it->second);
    m_map764.clear();
}

// 0x925860 (CGame::ClearWorldObjects): the character, skill and item records.
void CGlobalDataManager::ClearReferenceObjects()
{
    DeleteMapValues(m_dsCharacterMap);
    DeleteMapValues(m_mapSkill);
    DeleteMapValues(m_dsItemMap);
}

// ================================================================================================
// On-demand records and the small finders
// ================================================================================================

// 0x93EF10. The row is read again from the kept file into the shared buffer; skilldataenc.txt rows
// are decoded when the file ends with the "\r\n//encrypt" marker.
BOOL CGlobalDataManager::LoadRecordOnDemand(DWORD nRecordFile, DWORD dwID)
{
    if (nRecordFile >= RECORD_FILE_COUNT
        && !BSAssertDialog(__LINE__, __FILE__, "dwLoadType < SEEKFILE_TYPE_NUM"))
        __debugbreak();

    LMap<DWORD, SRecordFileLocation>::Type::iterator it = m_mapRecordLocation[nRecordFile].find(dwID);
    if (it == m_mapRecordLocation[nRecordFile].end())
        return FALSE;
    const SRecordFileLocation& location = it->second;
    if (location.nSize == 0 && !BSAssertDialog(__LINE__, __FILE__, "info.dwSize > 0"))
        __debugbreak();

    DWORD nChars = ((DWORD)location.nSize >> 1) + 1;
    if (s_nRecordBufferChars < nChars)
    {
        if (s_pszRecordBuffer)
        {
            free(s_pszRecordBuffer);   // operator new is malloc in this CRT
            s_pszRecordBuffer = NULL;
        }
        s_pszRecordBuffer = (wchar_t*)::operator new(2 * nChars);
        s_nRecordBufferChars = nChars;
    }
    s_pszRecordBuffer[(DWORD)location.nSize >> 1] = 0;
    DWORD dwRead;
    m_pSeekIFileMgr->Seek(location.hFile, location.nOffset, FILE_BEGIN);           // slot 38
    m_pSeekIFileMgr->Read(location.hFile, s_pszRecordBuffer, location.nSize, &dwRead); // slot 18

    if (nRecordFile == RECORD_FILE_SKILL)
    {
        // The last 22 bytes of the file: the 10-character marker and its terminator.
        wchar_t szMarker[12] = { 0 };
        m_pSeekIFileMgr->Seek(location.hFile, -SKILLDATA_PLAIN_TAIL, FILE_END);
        m_pSeekIFileMgr->Read(location.hFile, szMarker, SKILLDATA_PLAIN_TAIL, &dwRead);
        if (wcscmp(szMarker, L"\r\n//encrypt") == 0)
            DecodeBuffer((BYTE*)s_pszRecordBuffer, location.nSize, SKILLDATA_KEY, location.nOffset);
    }

    CStringProcessW line;
    line.Attach(s_pszRecordBuffer);
    switch (nRecordFile)
    {
    case RECORD_FILE_CHARACTER: LoadCharacterRecord(&line);          break;
    case RECORD_FILE_SKILL:     CreateAndRegisterSkillRecord(&line); break;
    case RECORD_FILE_ITEM:      LoadItemRecord(&line);               break;
    }
    return TRUE;
}

// 0x93F2F0
CItemData* CGlobalDataManager::FindItemDataOnDemand(DWORD dwRefObjId)
{
    LMap<DWORD, CItemData*>::Type::iterator it = m_dsItemMap.find(dwRefObjId);
    if (it == m_dsItemMap.end())
    {
        if (!LoadRecordOnDemand(RECORD_FILE_ITEM, dwRefObjId))
            return NULL;
        it = m_dsItemMap.find(dwRefObjId);
    }
    return it->second;
}

// 0x93F5F0. The assert text is the original's CP949 bytes ("item:%d" in Korean).
SItemRecord* CGlobalDataManager::GetItemData(DWORD dwRefItemId)
{
    CItemData* pItem = FindItemDataOnDemand(dwRefItemId);
    if (pItem)
        return pItem->GetRecord();
    if (!BSAssertDialog(__LINE__, __FILE__, "\xBE\xC6\xC0\xCC\xC5\xDB:%d", dwRefItemId))
        __debugbreak();
    return NULL;
}

// 0x93F370
CCharacterData* CGlobalDataManager::FindCharacterDataOnDemand(DWORD dwRefObjId)
{
    LMap<DWORD, CCharacterData*>::Type::iterator it = m_dsCharacterMap.find(dwRefObjId);
    if (it == m_dsCharacterMap.end())
    {
        if (!LoadRecordOnDemand(RECORD_FILE_CHARACTER, dwRefObjId))
            return NULL;
        it = m_dsCharacterMap.find(dwRefObjId);
    }
    return it->second;
}

// 0x93F3F0
CCharacterData* CGlobalDataManager::FindCharacterDataByNarrowName(const LString& strCodeName)
{
    if (!m_pCharacterIdByName)
        return NULL;
    LHashMap<LString, DWORD>::Type::iterator it = m_pCharacterIdByName->find(strCodeName);
    if (it == m_pCharacterIdByName->end())
        return NULL;
    return FindCharacterDataOnDemand(it->second);
}

// 0x93F980
CItemData* CGlobalDataManager::FindItemDataByNarrowName(const LString& strCodeName)
{
    if (!m_pItemIdByName)
        return NULL;
    LHashMap<LString, DWORD>::Type::iterator it = m_pItemIdByName->find(strCodeName);
    if (it == m_pItemIdByName->end())
        return NULL;
    return FindItemDataOnDemand(it->second);
}

// 0x946300
CItemData* CGlobalDataManager::FindItemDataByWideName(LPCWSTR pszCodeName)
{
    return FindItemDataByNarrowName(WideToLString(pszCodeName));
}

// 0x946380
DWORD CGlobalDataManager::GetItemIdByWideName(LPCWSTR pszCodeName)
{
    CItemData* pItem = FindItemDataByWideName(pszCodeName);
    if (!pItem)
        return 0;
    return pItem->GetRecord()->dwID;
}

// 0x926560
CRefShopdata* CGlobalDataManager::FindShopByName(const LWString& strCodeName)
{
    for (LMap<DWORD, CRefShopdata*>::Type::iterator it = m_mapRefShop.begin(); it != m_mapRefShop.end(); ++it)
    {
        if (it->second->GetData()->strCodeName == strCodeName)
            return it->second;
    }
    return NULL;
}

// 0x926670
CRefShopTabGroupData* CGlobalDataManager::FindShopTabGroupByName(const LWString& strCodeName)
{
    for (LMap<DWORD, CRefShopTabGroupData*>::Type::iterator it = m_mapRefShopTabGroup.begin();
         it != m_mapRefShopTabGroup.end(); ++it)
    {
        if (it->second->GetData()->strCodeName == strCodeName)
            return it->second;
    }
    return NULL;
}

// 0x9260B0
SRefShopTabData* CGlobalDataManager::FindShopTabByName(const LWString& strCodeName)
{
    for (LMap<DWORD, CRefShopTabData*>::Type::iterator it = m_mapRefShopTab.begin(); it != m_mapRefShopTab.end(); ++it)
    {
        if (it->second->GetData()->strCodeName == strCodeName)
            return it->second->GetData();
    }
    return NULL;
}

// 0x926880
CRefPackageItemData* CGlobalDataManager::FindPackageByName(const LWString& strCodeName)
{
    for (LMap<DWORD, CRefPackageItemData*>::Type::iterator it = m_mapPackageItem.begin();
         it != m_mapPackageItem.end(); ++it)
    {
        if (it->second->GetData()->strCodeName == strCodeName)
            return it->second;
    }
    return NULL;
}

// ================================================================================================
// The quest finders (questcontentsdata.txt, SQuest)
// ================================================================================================

// 0x926990
DWORD CGlobalDataManager::FindTeleportIdByObjectId(DWORD dwRefObjId)
{
    for (LMap<DWORD, CTeleportData*>::Type::iterator it = m_mapTeleport.begin(); it != m_mapTeleport.end(); ++it)
    {
        if ((DWORD)it->second->GetData()->nAssocRefObjID == dwRefObjId)
            return (DWORD)it->second->GetData()->nID;
    }
    return 0;
}

// 0x926D50
CQuestData* CGlobalDataManager::FindQuestByCodeName(LWString strCodeName)
{
    for (LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.begin(); it != m_mapQuest.end(); ++it)
    {
        if (it->second->m_strCodeName == strCodeName)
            return it->second;
    }
    return NULL;
}

// 0x9271E0
SSiegeFortressRecord* CGlobalDataManager::FindSiegeFortressByText20(LWString strName)
{
    for (LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = m_mapSiegeFortress.begin();
         it != m_mapSiegeFortress.end(); ++it)
    {
        if (it->second && it->second->strText20 == strName)
            return it->second;
    }
    return NULL;
}

// 0x9370D0
CTeleportData* CGlobalDataManager::FindTeleportData(DWORD dwId)
{
    LMap<DWORD, CTeleportData*>::Type::iterator it = m_mapTeleport.find(dwId);
    return it != m_mapTeleport.end() ? it->second : NULL;
}

// 0x937130
CTeleportLink* CGlobalDataManager::FindTeleportLink(DWORD dwId)
{
    LMap<DWORD, CTeleportLink*>::Type::iterator it = m_mapTeleportLink.find(dwId);
    return it != m_mapTeleportLink.end() ? it->second : NULL;
}

// 0x937190
CTeleportBuilding* CGlobalDataManager::FindTeleportBuilding(DWORD dwId)
{
    LMap<DWORD, CTeleportBuilding*>::Type::iterator it = m_mapTeleportBuilding.find(dwId);
    return it != m_mapTeleportBuilding.end() ? it->second : NULL;
}

// 0x938140
CQuestData* CGlobalDataManager::FindQuest(DWORD dwQuestId)
{
    LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.find(dwQuestId);
    return it != m_mapQuest.end() ? it->second : NULL;
}

// 0x93B2D0
CQuestRewardData* CGlobalDataManager::FindQuestReward(DWORD dwRewardId)
{
    LMap<DWORD, CQuestRewardData*>::Type::iterator it = m_mapQuestReward.find(dwRewardId);
    return it != m_mapQuestReward.end() ? it->second : NULL;
}

// 0x926EC0
DWORD CGlobalDataManager::FindRecordIdByName(LWString strCodeName)
{
    for (LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.begin(); it != m_mapQuest.end(); ++it)
    {
        if (it->second->m_strCodeName == strCodeName)
            return it->second->m_dwId;
    }
    return 0;
}

// ================================================================================================
// The item option finders (CSOItem / CSOPackageItem)
// ================================================================================================

// 0x937FA0
CNPCChatData* CGlobalDataManager::FindNpcChatData(DWORD dwRefObjId)
{
    LMap<DWORD, CNPCChatData*>::Type::iterator it = m_mapNPCChat.find(dwRefObjId);
    if (it == m_mapNPCChat.end())
        return NULL;
    return it->second;
}

// 0x938000: the original looks the row up twice.
SNPCChatRecord* CGlobalDataManager::GetMessageTipData(DWORD dwRefObjId)
{
    if (!FindNpcChatData(dwRefObjId))
        return NULL;
    return FindNpcChatData(dwRefObjId)->GetData();
}

// 0x9380C0
CMagicOptionData* CGlobalDataManager::FindMagicOption(DWORD dwId)
{
    LMap<DWORD, CMagicOptionData*>::Type::iterator it = m_mapMagicOption.find(dwId);
    return it != m_mapMagicOption.end() ? it->second : NULL;
}

// 0x938120. NULL for an unknown id (the original dereferences FindMagicOption's NULL).
SMagicOptionRecord* CGlobalDataManager::GetMagicOptionRecord(DWORD dwId)
{
    CMagicOptionData* pOption = FindMagicOption(dwId);
    return pOption ? pOption->GetData() : NULL;
}

// 0x926A20
SMagicOptionRecord* CGlobalDataManager::FindMagicOptionByName(const LWString& strName)
{
    for (LMap<DWORD, CMagicOptionData*>::Type::iterator it = m_mapMagicOption.begin();
         it != m_mapMagicOption.end(); ++it)
    {
        if (it->second->GetData()->strMOptName128 == strName)
            return it->second->GetData();
    }
    return NULL;
}

// 0x926B30
SMagicOptionRecord* CGlobalDataManager::FindMagicOptionByNameAndLevel(const LWString& strName, int nLevel)
{
    for (LMap<DWORD, CMagicOptionData*>::Type::iterator it = m_mapMagicOption.begin();
         it != m_mapMagicOption.end(); ++it)
    {
        SMagicOptionRecord* pRecord = it->second->GetData();
        if (pRecord->strMOptName128 == strName && pRecord->nMLevel == nLevel)
            return pRecord;
    }
    return NULL;
}

// 0x926C50
SMagicOptionRecord* CGlobalDataManager::FindMagicOptionByParam1(int nParam1)
{
    for (LMap<DWORD, CMagicOptionData*>::Type::iterator it = m_mapMagicOption.begin();
         it != m_mapMagicOption.end(); ++it)
    {
        if (it->second->GetData()->anParam[0] == nParam1)
            return it->second->GetData();
    }
    return NULL;
}

// 0x926CD0
SMagicOptionAssign* CGlobalDataManager::FindMagicOptionAssign(BYTE byTID3, BYTE byTID4)
{
    for (LList<SMagicOptionAssign*>::Type::iterator it = m_listMagicOptionAssign.begin();
         it != m_listMagicOptionAssign.end(); ++it)
    {
        SMagicOptionAssign* pAssign = *it;
        if (pAssign->abyKey[1] == byTID3 && pAssign->abyKey[2] == byTID4)
            return pAssign;
    }
    return NULL;
}

// 0x937E60
CRefPackageItemData* CGlobalDataManager::FindPackageItem(DWORD dwPackageId)
{
    LMap<DWORD, CRefPackageItemData*>::Type::iterator it = m_mapPackageItem.find(dwPackageId);
    return it != m_mapPackageItem.end() ? it->second : NULL;
}

// 0x941280
SRefSetItemGroup* CGlobalDataManager::FindSetItemGroup(DWORD dwSetId)
{
    LHashMap<DWORD, SRefSetItemGroup*>::Type::iterator it = m_hashSetItemGroup.find(dwSetId);
    return it != m_hashSetItemGroup.end() ? it->second : NULL;
}

// 0x946D30
SSetItemList* CGlobalDataManager::GetOrCreateSetItemList(DWORD dwKey)
{
    LHashMap<DWORD, SSetItemList*>::Type::iterator it = m_hashSetItemList.find(dwKey);
    if (it != m_hashSetItemList.end())
        return it->second;

    // A raw operator new block (ReleaseAllData frees it with free); the key word is set after the
    // insert, the item slots before.
    SSetItemList* pList = (SSetItemList*)::operator new(sizeof(SSetItemList));
    memset(pList->adwItem, 0, sizeof(pList->adwItem));
    m_hashSetItemList.insert(std::make_pair(dwKey, pList));
    pList->dwKey = dwKey;
    return pList;
}

// 0x9412E0
void CGlobalDataManager::CollectMagicOptGroups(DWORD dwGroupId, LList<SMagicOptGroupRecord*>::Type* pOut)
{
    std::pair<LMultiMap<DWORD, SMagicOptGroupRecord*>::Type::iterator,
              LMultiMap<DWORD, SMagicOptGroupRecord*>::Type::iterator> range =
        m_mapMagicOptGroup.equal_range(dwGroupId);
    for (LMultiMap<DWORD, SMagicOptGroupRecord*>::Type::iterator it = range.first; it != range.second; ++it)
        pOut->push_back(it->second);
}

// 0x926340. A linear search over the by-name map, comparing the records' code names.
CRefShopGroupData* CGlobalDataManager::FindShopGroupByName(const LWString& strCodeName)
{
    for (LMap<LWString, CRefShopGroupData*>::Type::iterator it = m_mapRefShopGroupByName.begin();
         it != m_mapRefShopGroupByName.end(); ++it)
    {
        if (it->second->GetData()->strCodeName == strCodeName)
            return it->second;
    }
    return NULL;
}

// 0x9383E0
SEventZoneRecord* CGlobalDataManager::FindEventZone(BYTE byZoneId)
{
    LMap<BYTE, SEventZoneRecord*>::Type::iterator it = m_mapEventZone.find(byZoneId);
    if (it == m_mapEventZone.end())
        return NULL;
    return it->second;
}

// 0x9384C0
SSiegeItemForgeRecord* CGlobalDataManager::FindSiegeItemForge(BYTE byFortressId)
{
    LMap<DWORD, SSiegeItemForgeRecord*>::Type::iterator it = m_mapSiegeItemForge.find(byFortressId);
    return it != m_mapSiegeItemForge.end() ? it->second : NULL;
}

// 0x938A10
SStructNameRecord* CGlobalDataManager::FindStructure(BYTE byZoneId)
{
    LMap<BYTE, SStructNameRecord*>::Type::iterator it = m_mapStructure.find(byZoneId);
    if (it == m_mapStructure.end())
        return NULL;
    return it->second;
}

// 0x9417F0
CWorldMapGuideData* CGlobalDataManager::FindMonsterGuideByName(LWString strName)
{
    LHashMap<LWString, CWorldMapGuideData*>::Type::iterator it = m_hashMonsterGuide.find(strName);
    if (it == m_hashMonsterGuide.end())
        return NULL;
    return it->second;
}

// 0x93F670
STypeID CGlobalDataManager::GetTIDFromObjectID(DWORD dwRefObjId)
{
    if (CCharacterData* pCharacter = FindCharacterDataOnDemand(dwRefObjId))
        return STypeID(pCharacter->GetRecord()->wTypeBits);
    if (CItemData* pItem = FindItemDataOnDemand(dwRefObjId))
        return STypeID(pItem->GetRecord()->wTypeBits);
    if (CTeleportBuilding* pBuilding = FindTeleportBuilding(dwRefObjId))
        return STypeID(pBuilding->GetRecord()->wTypeBits);
    if (!BSAssertDialog(4976, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalDataManager.cpp",
                        "CGlobalDataManager::GetTIDFromObjectID ( 0x%X )", dwRefObjId))
        __debugbreak();
    return STypeID((WORD)0);
}

// 0x93F710
SObjectDefinition* CGlobalDataManager::FindObjectRecordById(DWORD dwRefObjId)
{
    if (CCharacterData* pCharacter = FindCharacterDataOnDemand(dwRefObjId))
        return pCharacter->GetRecord();
    if (CItemData* pItem = FindItemDataOnDemand(dwRefObjId))
        return pItem->GetRecord();
    if (CTeleportBuilding* pBuilding = FindTeleportBuilding(dwRefObjId))
        return pBuilding->GetRecord();
    return NULL;
}

// 0x941710 (the name is passed by value in the original)
CWorldMapGuideDataManager* CGlobalDataManager::FindNamedRecordAt1924(const LWString& strName)
{
    LHashMap<LWString, CWorldMapGuideDataManager*>::Type::iterator it = m_hashGuideManager.find(strName);
    if (it == m_hashGuideManager.end())
        return NULL;
    return it->second;
}

// 0x9419B0 (the name is passed by value in the original)
LWString CGlobalDataManager::GetNamedRecordText(const LWString& strName)
{
    LHashMap<LWString, CWorldMapGuideData*>::Type::iterator it = m_hashAreaGuide.find(strName);
    if (it == m_hashAreaGuide.end())
        return LWString(L"");
    return it->second->m_area.strText;
}

// 0x927350: a linear search of the fortresses by code name; 0 when none matches.
DWORD CGlobalDataManager::FindMapCategoryIdByName(LWString strCodeName)
{
    for (LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = m_mapSiegeFortress.begin();
         it != m_mapSiegeFortress.end(); ++it)
    {
        if (it->second->strCodeName == strCodeName)
            return it->second->dwID;
    }
    return 0;
}

// 0x9373B0
SGroupWorldConfig* CGlobalDataManager::FindRecordAt2132(DWORD dwId)
{
    LMap<DWORD, SGroupWorldConfig*>::Type::iterator it = m_mapGroupWorldConfig.find(dwId);
    if (it == m_mapGroupWorldConfig.end())
        return NULL;
    return it->second;
}

// 0x937410
void CGlobalDataManager::InsertRecordAt2132(DWORD dwId, SGroupWorldConfig* pRecord)
{
    m_mapGroupWorldConfig.insert(std::make_pair(dwId, pRecord));
}

// 0x946E80
void CGlobalDataManager::AppendReferenceId(DWORD dwRefObjId)
{
    m_vecMaxTradeScale.push_back(dwRefObjId);
}

// 0x945EE0. One table per mastery, in the mastery map's order: its ID and one row per UI line
// (the record's GroupNum).
void CGlobalDataManager::AllocateMasterySlotTables()
{
    if (m_pMasterySlotTables)
    {
        delete[] m_pMasterySlotTables;
        m_pMasterySlotTables = NULL;
    }
    m_pMasterySlotTables = new SMasterySlotTable[m_mapMastery.size()];
    SMasterySlotTable* pTable = m_pMasterySlotTables;
    for (LMap<DWORD, CMasteryData*>::Type::iterator it = m_mapMastery.begin(); it != m_mapMastery.end();
         ++it, ++pTable)
    {
        pTable->Reset();
        pTable->dwMasteryID = (DWORD)it->second->GetData()->nID;
        pTable->AllocateSlotGroups(it->second->GetData()->nGroupNum);
    }
}

// 0x93FB50. The OrgObjCodeName of every item (2), character (5) or teleport building (20) record
// becomes the ID of the record it names (dwOrgObjID); other data types do nothing. A known name whose
// record cannot be read again is skipped (the original reads through the NULL record).
void CGlobalDataManager::ResolveLinkedObjectIds(int nDataType)
{
    if (nDataType == 2)
    {
        for (LMap<DWORD, CItemData*>::Type::iterator it = m_dsItemMap.begin(); it != m_dsItemMap.end(); ++it)
        {
            SObjectDefinition* pRecord = it->second->GetRecord();
            if (pRecord->strOrgObjCodeName.empty())
                continue;
            LHashMap<LString, DWORD>::Type::iterator itName =
                m_pItemIdByName->find(WideToLString(pRecord->strOrgObjCodeName));
            if (itName == m_pItemIdByName->end())
                continue;
            if (CItemData* pOrg = FindItemDataOnDemand(itName->second))
                pRecord->dwOrgObjID = pOrg->GetRecord()->dwID;
        }
    }
    else if (nDataType == 5)
    {
        for (LMap<DWORD, CCharacterData*>::Type::iterator it = m_dsCharacterMap.begin();
             it != m_dsCharacterMap.end(); ++it)
        {
            SObjectDefinition* pRecord = it->second->GetRecord();
            if (pRecord->strOrgObjCodeName.empty())
                continue;
            LHashMap<LString, DWORD>::Type::iterator itName =
                m_pCharacterIdByName->find(WideToLString(pRecord->strOrgObjCodeName));
            if (itName == m_pCharacterIdByName->end())
                continue;
            if (CCharacterData* pOrg = FindCharacterDataOnDemand(itName->second))
                pRecord->dwOrgObjID = pOrg->GetRecord()->dwID;
        }
    }
    else if (nDataType == 20)
    {
        for (LMap<DWORD, CTeleportBuilding*>::Type::iterator it = m_mapTeleportBuilding.begin();
             it != m_mapTeleportBuilding.end(); ++it)
        {
            SObjectDefinition* pRecord = it->second->GetRecord();
            if (pRecord->strOrgObjCodeName.empty())
                continue;
            LHashMap<LWString, CTeleportBuilding*>::Type::iterator itName =
                m_pTeleportBuildingByName->find(pRecord->strOrgObjCodeName);
            if (itName != m_pTeleportBuildingByName->end())
                pRecord->dwOrgObjID = itName->second->GetRecord()->dwID;
        }
    }
}

// 0x94CCB0. Rows with a nonzero service column: the object code name (its ID goes to *pdwResult),
// two ANSI values and a priority, filed by the object's ID. A row naming an unknown object is
// skipped after the assert (the original reads through the NULL record).
void CGlobalDataManager::ParseObjectVariant(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators,
                                            DWORD* pdwResult)
{
    if (!ReadIntColumn(pLine))
        return;

    LWString strToken;
    ReadTokenColumn(pLine, &strToken, pSeparators);
    SObjectDefinition* pObjData = FindObjectRecordByCodeName(strToken);
    if (!pObjData && !BSAssertDialog(__LINE__, __FILE__, "pObjData"))
        __debugbreak();
    if (!pObjData)
        return;
    *pdwResult = pObjData->dwID;

    SObjectVariant variant;
    ReadTokenColumn(pLine, &strToken, pSeparators);
    variant.strValue1 = WideToLString(strToken);
    ReadTokenColumn(pLine, &strToken, pSeparators);
    variant.strValue2 = WideToLString(strToken);
    DWORD dwPriority = (DWORD)ReadIntColumn(pLine);
    if (dwPriority > 255 && !BSAssertDialog(__LINE__, __FILE__, "dwPriority <= 255"))
        __debugbreak();
    variant.byPriority = (BYTE)dwPriority;
    m_mapObjectVariant.insert(std::make_pair(*pdwResult, variant));
}

// ================================================================================================
// The skill, item and character rows (LoadData / LoadRecordOnDemand)
// ================================================================================================

// 0x936E40
DWORD CGlobalDataManager::CreateAndRegisterSkillRecord(CStringProcessW* pLine)
{
    CSkillData* pSkill = new CSkillData;
    DWORD dwID = pSkill->ParseRecord(pLine, &m_separators);
    if (!m_mapSkill.insert(std::make_pair(dwID, pSkill)).second)
        delete pSkill;
    return dwID;
}

// 0x93EDD0. A known OrgObjCodeName resolves to its ID at once (ResolveLinkedObjectIds does the rest
// after the table).
DWORD CGlobalDataManager::LoadItemRecord(CStringProcessW* pLine)
{
    CItemData* pItem = new CItemData;
    DWORD dwID = pItem->Parse(pLine, &m_separators);
    m_dsItemMap.insert(std::make_pair(dwID, pItem));
    SItemRecord* pRecord = pItem->GetRecord();
    if (!pRecord->strOrgObjCodeName.empty())
    {
        LHashMap<LString, DWORD>::Type::iterator it =
            m_pItemIdByName->find(WideToLString(pRecord->strOrgObjCodeName));
        if (it != m_pItemIdByName->end())
            pRecord->dwOrgObjID = it->second;
    }
    return dwID;
}

// 0x93EC90
DWORD CGlobalDataManager::LoadCharacterRecord(CStringProcessW* pLine)
{
    CCharacterData* pCharacter = new CCharacterData;
    pCharacter->Parse(pLine, &m_separators);
    DWORD dwID = pCharacter->GetRecord()->dwID;
    m_dsCharacterMap.insert(std::make_pair(dwID, pCharacter));
    SCharacterRecord* pRecord = pCharacter->GetRecord();
    if (!pRecord->strOrgObjCodeName.empty())
    {
        LHashMap<LString, DWORD>::Type::iterator it =
            m_pCharacterIdByName->find(WideToLString(pRecord->strOrgObjCodeName));
        if (it != m_pCharacterIdByName->end())
            pRecord->dwOrgObjID = it->second;
    }
    return dwID;
}

// ================================================================================================
// Skills: on-demand records, indexes, mastery slots, level links and chains
// ================================================================================================

// 0x9376F0
LVector<DWORD>::Type* CGlobalDataManager::FindSkillGroup(DWORD dwGroupId)
{
    LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = m_mapSkillIdsByGroup.find(dwGroupId);
    if (it == m_mapSkillIdsByGroup.end())
        return NULL;
    return it->second;
}

// 0x9371F0
SItemOptAbilityRecord* CGlobalDataManager::FindItemOptAbility(DWORD dwId)
{
    LMap<DWORD, SItemOptAbilityRecord*>::Type::iterator it = m_mapItemOptAbility.find(dwId);
    if (it == m_mapItemOptAbility.end())
        return NULL;
    return it->second;
}

// 0x937250
SItemOptLevelRecord* CGlobalDataManager::FindItemOptLevel(DWORD dwId)
{
    LMap<DWORD, SItemOptLevelRecord*>::Type::iterator it = m_mapItemOptLevel.find(dwId);
    if (it == m_mapItemOptLevel.end())
        return NULL;
    return it->second;
}

// 0x9372F0
CMallItemMenuListData* CGlobalDataManager::FindMallItemMenu(WORD wId)
{
    LMap<WORD, CMallItemMenuListData*>::Type::iterator it = m_mapMallItemMenu.find(wId);
    if (it == m_mapMallItemMenu.end())
        return NULL;
    return it->second;
}

// 0x937D40
CRefShopTabData* CGlobalDataManager::FindRefShopTab(DWORD dwTabId)
{
    LMap<DWORD, CRefShopTabData*>::Type::iterator it = m_mapRefShopTab.find(dwTabId);
    if (it == m_mapRefShopTab.end())
        return NULL;
    return it->second;
}

// 0x93FA10
SRefShopTabData* CGlobalDataManager::GetRefShopTabRecord(DWORD dwTabId)
{
    CRefShopTabData* pTab = FindRefShopTab(dwTabId);
    if (!pTab)
        return NULL;
    return &pTab->m_Data;   // 0x9849A0 (inline)
}

// 0x9372B0
bool CGlobalDataManager::IsItemOptSkill(DWORD dwSkillId)
{
    return m_setItemOptSkill.find(dwSkillId) != m_setItemOptSkill.end();
}

// 0x937E00
CLevelData* CGlobalDataManager::FindLevelData(BYTE byLevel)
{
    LMap<BYTE, CLevelData*>::Type::iterator it = m_mapLevel.find(byLevel);
    if (it == m_mapLevel.end())
        return NULL;
    return it->second;
}

// 0x937F20
SLevelRecord* CGlobalDataManager::GetLevelData(BYTE byLevel)
{
    CLevelData* pLevel = FindLevelData(byLevel);
    // NULL for an unknown level (the original calls GetData on the NULL, a pointer to address 8).
    if (pLevel == NULL)
        return NULL;
    return pLevel->GetData();
}

// 0x93F250
CSkillData* CGlobalDataManager::FindSkillDataOnDemand(DWORD dwSkillId)
{
    LMap<DWORD, CSkillData*>::Type::iterator it = m_mapSkill.find(dwSkillId);
    if (it == m_mapSkill.end())
    {
        if (!LoadRecordOnDemand(RECORD_FILE_SKILL, dwSkillId))
            return NULL;
        it = m_mapSkill.find(dwSkillId);
        if (it == m_mapSkill.end())
            return NULL;
        ResolveRelatedSkill(it->second);
    }
    return it->second;
}

// 0x93F770
CSkillData* CGlobalDataManager::FindSkillInGroupByLevel(DWORD dwGroupId, BYTE byLevel)
{
    LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = m_mapSkillIdsByGroup.find(dwGroupId);
    if (it == m_mapSkillIdsByGroup.end())
        return NULL;
    LVector<DWORD>::Type* pSkillIds = it->second;
    for (size_t i = 0; i < pSkillIds->size(); ++i)
    {
        CSkillData* pSkill = FindSkillDataOnDemand((*pSkillIds)[i]);
        if (pSkill->GetRecord()->byBasicLevel == byLevel)
            return pSkill;
    }
    return NULL;
}

// 0x93F5D0
SSkillRecord* CGlobalDataManager::GetSkillData(DWORD dwSkillId)
{
    return FindSkillDataOnDemand(dwSkillId)->GetRecord();
}

// 0x93F630
SCharacterRecord* CGlobalDataManager::GetCharacterData(DWORD dwRefObjId)
{
    return FindCharacterDataOnDemand(dwRefObjId)->GetRecord();
}

namespace
{
    // ResolveRelatedSkill: the imbue skill of map whose imbue value is nearest to dwValue (closer
    // than *pnBestDiff); every skill of the map is read on demand.
    void FindNearestImbueSkill(CGlobalDataManager* pMgr, LMap<DWORD, DWORD>::Type& mapImbue, DWORD dwValue,
                               CSkillData** ppBest, int* pnBestDiff)
    {
        for (LMap<DWORD, DWORD>::Type::iterator it = mapImbue.begin(); it != mapImbue.end(); ++it)
        {
            CSkillData* pSkill = pMgr->FindSkillDataOnDemand(it->second);
            int nDiff = abs((int)(it->first - dwValue));
            if (nDiff < *pnBestDiff)
            {
                *ppBest = pSkill;
                *pnBestDiff = nDiff;
            }
        }
    }

    // The code names of the skills ResolveRelatedSkill links: "T" or "H", then "SKIL".
    bool IsImbueLinkedSkill(const LWString& strCode)
    {
        const wchar_t* pszCode = strCode.c_str();
        return (pszCode[0] == L'T' || pszCode[0] == L'H') && wcsncmp(pszCode + 1, L"SKILL", 4) == 0;
    }
}

// 0x925B00. The nearest value over the cold (two slots), fire and lightning imbue tables, starting
// below 1000.
void CGlobalDataManager::ResolveRelatedSkill(CSkillData* pSkill)
{
    SSkillRecord* pRecord = pSkill->GetRecord();
    pRecord->dwIdleEffectId = 0;
    if (!IsImbueLinkedSkill(pRecord->strBasicCode))
        return;

    CSkillData* pBest = NULL;
    int nBestDiff = 1000;
    const SSkillParamPointers& params = pSkill->m_params;
    if (params.pColdImbue1)
        FindNearestImbueSkill(this, m_mapColdImbueSkills, *params.pColdImbue1, &pBest, &nBestDiff);
    if (params.pColdImbue2)
        FindNearestImbueSkill(this, m_mapColdImbueSkills, *params.pColdImbue2, &pBest, &nBestDiff);
    if (params.pFireImbue)
        FindNearestImbueSkill(this, m_mapFireImbueSkills, *params.pFireImbue, &pBest, &nBestDiff);
    if (params.pLightningImbue)
        FindNearestImbueSkill(this, m_mapLightningImbueSkills, *params.pLightningImbue, &pBest, &nBestDiff);
    if (pBest)
        pRecord->dwIdleEffectId = pBest->GetRecord()->dwID;
}

// 0x937010
CMasteryData* CGlobalDataManager::FindMasteryData(DWORD dwMasteryId)
{
    LMap<DWORD, CMasteryData*>::Type::iterator it = m_mapMastery.find(dwMasteryId);
    if (it == m_mapMastery.end())
        return NULL;
    return it->second;
}

// 0x936F90
CSkillGroupData* CGlobalDataManager::FindSkillGroupData(WORD wMasteryId, DWORD nRow)
{
    LMap<WORD, LVector<CSkillGroupData*>::Type*>::Type::iterator it = m_mapSkillGroups.find(wMasteryId);
    if ( it == m_mapSkillGroups.end() )
        return NULL;
    return (*it->second)[nRow];
}

// 0x937690
SSkillGroupRecord* CGlobalDataManager::GetSkillGroupRecord(WORD wMasteryId, DWORD nRow)
{
    return FindSkillGroupData(wMasteryId, nRow)->GetData();
}

// 0x9376B0
SMasteryRecord* CGlobalDataManager::GetMasteryRecord(DWORD dwMasteryId)
{
    return FindMasteryData(dwMasteryId)->GetData();
}

// 0x8D83A0: the tables are in the mastery map's order (AllocateMasterySlotTables).
SMasterySlotTable* CGlobalDataManager::FindMasterySlotTable(DWORD dwMasteryId)
{
    int nTables = (int)m_mapMastery.size();
    for (int i = 0; i < nTables; ++i)
    {
        if (m_pMasterySlotTables[i].dwMasteryID == dwMasteryId)
            return &m_pMasterySlotTables[i];
    }
    return NULL;
}

namespace
{
    // BuildSkillIndexes: the skill IDs of key in map (a new vector for a new key).
    void AppendSkillId(LMap<DWORD, LVector<DWORD>::Type*>::Type& map, DWORD dwKey, DWORD dwSkillId)
    {
        LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = map.find(dwKey);
        if (it == map.end())
        {
            LVector<DWORD>::Type* pIds = new LVector<DWORD>::Type;
            pIds->push_back(dwSkillId);
            map.insert(std::make_pair(dwKey, pIds));
        }
        else
        {
            it->second->push_back(dwSkillId);
        }
    }

    bool CodeContains(const LWString& strCode, const wchar_t* pszPart, size_t nLength)
    {
        return strCode.find(pszPart, 0, nLength) != LWString::npos;
    }
}

// 0x945B60. Every skill by its group and its first mastery; the imbue skills by their imbue value.
// Quirk: a skill with an imbue slot whose code lacks that imbue's name skips its later slots.
void CGlobalDataManager::BuildSkillIndexes()
{
    for (LMap<DWORD, CSkillData*>::Type::iterator it = m_mapSkill.begin(); it != m_mapSkill.end(); ++it)
    {
        CSkillData* pSkill = it->second;
        SSkillRecord* pRecord = pSkill->GetRecord();
        DWORD dwID = pRecord->dwID;
        AppendSkillId(m_mapSkillIdsByGroup, pRecord->dwGroupID, dwID);

        DWORD dwMastery = pRecord->adwReqCommonMastery[0];
        if (dwMastery)
        {
            LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator itMastery = m_mapSkillIdsByMastery.find(dwMastery);
            LVector<DWORD>::Type* pIds;
            if (itMastery == m_mapSkillIdsByMastery.end())
            {
                pIds = new LVector<DWORD>::Type;
                m_mapSkillIdsByMastery[dwMastery] = pIds;
            }
            else
            {
                pIds = itMastery->second;
            }
            pIds->push_back(pRecord->dwID);
        }

        if (!pRecord->dwGroupID)
            continue;
        const SSkillParamPointers& params = pSkill->m_params;
        if (params.pColdImbue1)
        {
            if (!CodeContains(pRecord->strBasicCode, L"COLD_GIGONGTA", 13))
                continue;
            m_mapColdImbueSkills.insert(std::make_pair(*params.pColdImbue1, pRecord->dwID));
        }
        if (params.pColdImbue2)
        {
            if (!CodeContains(pRecord->strBasicCode, L"COLD_GIGONGTA", 13))
                continue;
            m_mapColdImbueSkills.insert(std::make_pair(*params.pColdImbue2, pRecord->dwID));
        }
        if (params.pFireImbue)
        {
            if (!CodeContains(pRecord->strBasicCode, L"FIRE_GIGONGTA", 13))
                continue;
            m_mapFireImbueSkills.insert(std::make_pair(*params.pFireImbue, pRecord->dwID));
        }
        if (params.pLightningImbue)
        {
            if (CodeContains(pRecord->strBasicCode, L"LIGHTNING_GIGONGTA", 18))
                m_mapLightningImbueSkills.insert(std::make_pair(*params.pLightningImbue, pRecord->dwID));
        }
    }
}

// 0x946040. The skills in descending ID order (the first skill of a window cell keeps it).
void CGlobalDataManager::PopulateMasterySkillSlots()
{
    for (LMap<DWORD, CSkillData*>::Type::reverse_iterator it = m_mapSkill.rbegin(); it != m_mapSkill.rend(); ++it)
    {
        CSkillData* pSkill = it->second;
        SSkillRecord* pRecord = pSkill->GetRecord();
        CMasteryData* pMastery = FindMasteryData(pRecord->adwReqCommonMastery[0]);
        if (!pMastery)
            continue;
        SMasterySlotTable* pTable = FindMasterySlotTable((DWORD)pMastery->GetData()->nID);
        if (pTable && pSkill->IsEnabled())
            pTable->AddSlot(pRecord->dwUISkillColumn, pRecord->dwUISkillRow, pRecord->dwID,
                            pRecord->byBasicLevel, pRecord->dwGroupID);
    }
}

// 0x9512E0
void CGlobalDataManager::RebuildSkillLinks(SPlayerSkillLists* pLists)
{
    for (SPlayerSkillLists::EntryMap::iterator it = pLists->masteries.begin(); it != pLists->masteries.end(); ++it)
    {
        LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator itIds = m_mapSkillIdsByMastery.find(it->second->dwId);
        if (itIds == m_mapSkillIdsByMastery.end())
            continue;
        LVector<DWORD>::Type* pIds = itIds->second;
        for (size_t i = 0; i < pIds->size(); ++i)
            g_GlobalDataManager.FindSkillDataOnDemand((*pIds)[i])->ClearLevelLinks();
    }
    BuildSkillLevelLinks();
    BuildSkillChains();
}

// 0x9509B0. A required skill group without a learnable skill and a required skill whose mastery has
// no slot table are skipped (the original uses them unchecked).
void CGlobalDataManager::BuildSkillLevelLinks()
{
    // The learnable skills by group.
    SkillLines lines;
    for (LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = m_mapSkillIdsByGroup.begin();
         it != m_mapSkillIdsByGroup.end(); ++it)
    {
        LVector<DWORD>::Type* pIds = it->second;
        for (size_t i = 0; i < pIds->size(); ++i)
        {
            CSkillData* pSkill = FindSkillDataOnDemand((*pIds)[i]);
            SSkillRecord* pRecord = pSkill->GetRecord();
            if (!pSkill->IsEnabled())
                continue;
            SkillLines::iterator itLine = lines.find(pRecord->dwGroupID);
            if (itLine != lines.end())
            {
                itLine->second->insert(std::make_pair(pRecord->dwID, pSkill));
            }
            else
            {
                SkillsById* pLine = new SkillsById;
                pLine->insert(std::make_pair(pRecord->dwID, pSkill));
                lines.insert(std::make_pair(pRecord->dwGroupID, pLine));
            }
        }
    }

    // The required skills (group and level) are the previous levels; a required skill shown in its
    // mastery's window also gets this skill as a next level. Then the line one level lower.
    for (LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = m_mapSkillIdsByGroup.begin();
         it != m_mapSkillIdsByGroup.end(); ++it)
    {
        LVector<DWORD>::Type* pIds = it->second;
        for (size_t i = 0; i < pIds->size(); ++i)
        {
            CSkillData* pSkill = FindSkillDataOnDemand((*pIds)[i]);
            if (!pSkill->IsEnabled())
                continue;
            SSkillRecord* pRecord = pSkill->GetRecord();
            for (int nReq = 0; nReq < 3; ++nReq)
            {
                if (!pRecord->adwReqLearnSkill[nReq])
                    continue;
                SkillLines::iterator itLine = lines.find(pRecord->adwReqLearnSkill[nReq]);
                if (itLine == lines.end())
                    continue;
                SkillsById* pLine = itLine->second;
                for (SkillsById::iterator itReq = pLine->begin(); itReq != pLine->end(); ++itReq)
                {
                    CSkillData* pRequired = itReq->second;
                    SSkillRecord* pRequiredRecord = pRequired->GetRecord();
                    if (pRequiredRecord->byBasicLevel != pRecord->abyReqLearnSkillLevel[nReq])
                        continue;
                    pSkill->AddPreviousLevel(pRequired);
                    SMasterySlotTable* pTable = FindMasterySlotTable(pRequiredRecord->adwReqCommonMastery[0]);
                    if (pTable && pTable->ContainsSkill(pRequiredRecord->dwID))
                        pRequired->AddNextLevel(pSkill);
                }
            }
            LinkAdjacentSkillLevels(&lines, pSkill);
        }
    }

    for (SkillLines::iterator it = lines.begin(); it != lines.end(); ++it)
        delete it->second;
}

// 0x937850
void CGlobalDataManager::LinkAdjacentSkillLevels(SkillLines* pLines, CSkillData* pSkill)
{
    SSkillRecord* pRecord = pSkill->GetRecord();
    SkillsById* pLine = pLines->find(pRecord->dwGroupID)->second;
    for (SkillsById::iterator it = pLine->begin(); it != pLine->end(); ++it)
    {
        CSkillData* pOther = it->second;
        if (pRecord->byBasicLevel > 1 && pOther->GetRecord()->byBasicLevel == pRecord->byBasicLevel - 1)
        {
            pSkill->AddPreviousLevel(pOther);
            pOther->AddNextLevel(pSkill);
        }
    }
}

// 0x93F540. A skill with a chain code that no chain reached yet starts one.
void CGlobalDataManager::BuildSkillChains()
{
    for (LMap<DWORD, CSkillData*>::Type::iterator it = m_mapSkill.begin(); it != m_mapSkill.end(); ++it)
    {
        SSkillRecord* pRecord = it->second->GetRecord();
        if (pRecord->dwBasicChainCode && !pRecord->dwChainRootID)
        {
            pRecord->dwChainRootID = pRecord->dwID;
            PropagateSkillChainIds(pRecord->dwID, pRecord->dwID, pRecord->dwBasicChainCode);
        }
    }
}

// 0x9374A0. Only the loaded skills (no on-demand read); the walk ends at an unknown ID or a skill
// without a chain code.
void CGlobalDataManager::PropagateSkillChainIds(DWORD dwRootId, DWORD dwPrevId, DWORD dwNextId)
{
    for (;;)
    {
        LMap<DWORD, CSkillData*>::Type::iterator it = m_mapSkill.find(dwNextId);
        if (it == m_mapSkill.end())
            return;
        SSkillRecord* pRecord = it->second->GetRecord();
        pRecord->dwChainRootID = dwRootId;
        pRecord->dwChainPrevID = dwPrevId;
        if (!pRecord->dwBasicChainCode)
            return;
        dwPrevId = pRecord->dwID;
        dwNextId = pRecord->dwBasicChainCode;
    }
}

// ================================================================================================
// Item references, shops, siege fortresses and the small lookups
// ================================================================================================

// 0x941140. An item without a record is dereferenced (GetItemData asserts and returns NULL).
void CGlobalDataManager::AttachSpecialItemReferences()
{
    for (LMap<DWORD, LVector<SItemReferenceEntry>::Type*>::Type::iterator it = m_mapSpecialItemRefs.begin();
         it != m_mapSpecialItemRefs.end(); ++it)
        GetItemData(it->first)->pSpecialItemRefs = it->second;
}

// 0x926240: a linear search of the shop groups.
CRefShopGroupData* CGlobalDataManager::FindShopGroupByNpcId(DWORD dwNpcId)
{
    for (LMap<DWORD, CRefShopGroupData*>::Type::iterator it = m_mapRefShopGroup.begin();
         it != m_mapRefShopGroup.end(); ++it)
    {
        if (it->second->GetData()->dwNpcID == dwNpcId)
            return it->second;
    }
    return NULL;
}

// 0x9413F0. NPC -> shop group -> shops -> tab groups -> tabs -> goods (up to the first empty slot)
// -> package items. A special NPC without a shop group and an item id without a record are skipped
// (the original dereferences them unchecked).
void CGlobalDataManager::AssignShopNpcIdsToItems()
{
    for (size_t nNpc = 0; nNpc < m_vecSpecialNpc.size(); ++nNpc)
    {
        DWORD dwNpcId = *m_vecSpecialNpc[nNpc];
        CRefShopGroupData* pShopGroup = FindShopGroupByNpcId(dwNpcId);
        if (!pShopGroup)
            continue;
        LVector<CRefShopdata*>::Type& vecShops = pShopGroup->GetData()->vecShops;
        for (LVector<CRefShopdata*>::Type::iterator itShop = vecShops.begin(); itShop != vecShops.end(); ++itShop)
        {
            LVector<CRefShopTabGroupData*>::Type& vecTabGroups = (*itShop)->GetData()->vecTabGroups;
            for (LVector<CRefShopTabGroupData*>::Type::iterator itGroup = vecTabGroups.begin();
                 itGroup != vecTabGroups.end(); ++itGroup)
            {
                LVector<CRefShopTabData*>::Type& vecTabs = (*itGroup)->GetData()->vecTabs;
                for (LVector<CRefShopTabData*>::Type::iterator itTab = vecTabs.begin(); itTab != vecTabs.end(); ++itTab)
                {
                    LVector<CSOPackageItem*>::Type& vecGoods = (*itTab)->GetData()->vecGoods;
                    for (LVector<CSOPackageItem*>::Type::iterator itGoods = vecGoods.begin();
                         itGoods != vecGoods.end() && *itGoods; ++itGoods)
                    {
                        CSOPackageItem::ItemVec& vecItems = *(*itGoods)->GetItems();
                        for (size_t i = 0; i < vecItems.size(); ++i)
                        {
                            CItemData* pItemData = FindItemDataOnDemand(vecItems[i]->GetRefItemId());
                            if (pItemData)
                                pItemData->GetRecord()->dwShopNpcID = dwNpcId;
                        }
                    }
                }
            }
        }
    }
}

// 0x901AD0
LWString CGlobalDataManager::GetBattleRankTitle(BYTE byRank)
{
    // The text keys of ranks 1 .. 6.
    static const wchar_t* const s_apszRankKeys[] =
    {
        L"SN_SKILL_ASSAULTING_SOILDER",
        L"SN_SKILL_ELITE_ASSAULTING_SOILDER",
        L"SN_SKILL_CENTURION",
        L"SN_SKILL_ASSAULTING_LEADER",
        L"SN_SKILL_ELITE_IMPERIAL_GUARD",
        L"SN_SKILL_COMBAT_COMMANDER",
    };
    const int RANK_COUNT = sizeof(s_apszRankKeys) / sizeof(s_apszRankKeys[0]);

    LWString strTitle;
    if ( byRank >= 1 && byRank <= RANK_COUNT )
    {
        LWString strText;
        FormatWString(&strText, g_TextStringManager.GetText(s_apszRankKeys[byRank - 1])->c_str());
        strTitle = strText;
    }
    return strTitle;
}

// 0x90B070
void CGlobalDataManager::ClearFortressGuildNames()
{
    m_mapFortressGuildName.clear();
}

// 0x9274C0. The record's name key through the text table, its quotes resolved (0x8C7110).
LWString CGlobalDataManager::GetSiegeFortressName(DWORD dwFortressId)
{
    for (LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = m_mapSiegeFortress.begin();
         it != m_mapSiegeFortress.end(); ++it)
    {
        if (it->second->dwID == dwFortressId)
        {
            const LWString* pText = g_TextStringManager.GetText(it->second->strNameStrID);
            return WStringFromQuotedLine(pText->c_str());
        }
    }
    return LWString(L"");
}

// 0x9399B0
LWString CGlobalDataManager::GetGameWorldCodeName(WORD wWorldId)
{
    LMap<WORD, SGameWorldData*>::Type::iterator it = m_mapGameWorld.find(wWorldId);
    if (it == m_mapGameWorld.end())
        return LWString(L"");
    return it->second->strWorldCodeName;
}

// 0x939A60
BYTE CGlobalDataManager::IsFortressWarActive(DWORD dwFortressId)
{
    LMap<DWORD, BYTE>::Type::iterator it = m_mapFortressState.find(dwFortressId);
    if (it == m_mapFortressState.end())
        return 0;
    return it->second & 1;
}

// 0x939CF0
void CGlobalDataManager::SetMap5F0Value(DWORD dwKey, DWORD dwValue)
{
    LMap<DWORD, DWORD>::Type::iterator it = m_map5F0.find(dwKey);
    if (it == m_map5F0.end())
        m_map5F0.insert(LMap<DWORD, DWORD>::Type::value_type(dwKey, dwValue));
    else
        it->second = dwValue;
}

// 0x939D70
void CGlobalDataManager::ResetMap5E4And5F0Values()
{
    for (LMap<DWORD, DWORD>::Type::iterator it = m_map5E4.begin(); it != m_map5E4.end(); ++it)
        it->second = 0;
    for (LMap<DWORD, DWORD>::Type::iterator it = m_map5F0.begin(); it != m_map5F0.end(); ++it)
        it->second = 0;
}

// 0x939E20
void CGlobalDataManager::SetFortressStateFlag(BYTE byFlag, BOOL bSet)
{
    for (LMap<DWORD, BYTE>::Type::iterator it = m_mapFortressState.begin(); it != m_mapFortressState.end(); ++it)
    {
        if (bSet)
            it->second |= byFlag;
        else
            it->second &= (BYTE)~byFlag;
    }
}

// 0x939EA0 (GlobalDataManager.cpp line 7535)
void CGlobalDataManager::SetFortressGuildName(DWORD dwFortressId, LWString strGuildName)
{
    LMap<DWORD, LWString>::Type::iterator it = m_mapFortressGuildName.find(dwFortressId);
    if (it == m_mapFortressGuildName.end() && !BSAssertDialog(__LINE__, __FILE__, "it != m_mapOccupationGuild.end()"))
        __debugbreak();
    if (it == m_mapFortressGuildName.end())
        return;     // (the original goes on with the end iterator: the checked iterator faults)
    it->second.assign(strGuildName, 0, LWString::npos);
}

// 0x939F70
LWString CGlobalDataManager::GetFortressGuildName(DWORD dwFortressId)
{
    LMap<DWORD, LWString>::Type::iterator it = m_mapFortressGuildName.find(dwFortressId);
    if (it == m_mapFortressGuildName.end())
        return LWString(L"");
    return it->second;
}

// 0x93A010
void CGlobalDataManager::SetMapB70Text(DWORD dwFortressId, LWString strText)
{
    LMap<DWORD, LWString>::Type::iterator it = m_mapB70.find(dwFortressId);
    if (it == m_mapB70.end())
        m_mapB70.insert(LMap<DWORD, LWString>::Type::value_type(dwFortressId, strText));
    else
        it->second.assign(strText, 0, LWString::npos);
}

// 0x93A130
void CGlobalDataManager::SetStringById(DWORD dwFortressId, LWString strText)
{
    LMap<DWORD, LWString>::Type::iterator it = m_mapStringById.find(dwFortressId);
    if (it == m_mapStringById.end())
        m_mapStringById.insert(LMap<DWORD, LWString>::Type::value_type(dwFortressId, strText));
    else
        it->second.assign(strText, 0, LWString::npos);
}

// 0x93A390
LVector<SSiegeBlessBuff*>::Type* CGlobalDataManager::FindSiegeBlessBuffs(DWORD dwFortressId)
{
    LMap<DWORD, LVector<SSiegeBlessBuff*>::Type>::Type::iterator it = m_mapSiegeBlessBuff.find(dwFortressId);
    return it != m_mapSiegeBlessBuff.end() ? &it->second : NULL;
}

// 0x93A3F0 (the record through the folded "return this" 0x7531E0)
SGameWorldData* CGlobalDataManager::FindGameWorldData(WORD wWorldId)
{
    LMap<WORD, SGameWorldData*>::Type::iterator it = m_mapGameWorld.find(wWorldId);
    return it != m_mapGameWorld.end() ? it->second : NULL;
}

// 0x93A550
DWORD CGlobalDataManager::GetMap5E4Value(DWORD dwKey)
{
    LMap<DWORD, DWORD>::Type::iterator it = m_map5E4.find(dwKey);
    return it != m_map5E4.end() ? it->second : 0;
}

// 0x93A5B0
DWORD CGlobalDataManager::GetMap5F0Value(DWORD dwKey)
{
    LMap<DWORD, DWORD>::Type::iterator it = m_map5F0.find(dwKey);
    return it != m_map5F0.end() ? it->second : 0;
}

// 0x93A610. A fortress without an owner (empty name) never matches.
DWORD CGlobalDataManager::FindFortressIdByGuildName(LWString strGuildName)
{
    for (LMap<DWORD, LWString>::Type::iterator it = m_mapFortressGuildName.begin();
         it != m_mapFortressGuildName.end(); ++it)
    {
        LWString strOwner = it->second;
        if (!strOwner.empty() && strOwner == strGuildName)
            return it->first;
    }
    return 0;
}

// 0x940CD0
void CGlobalDataManager::SetFortressInfo(DWORD dwFortressId, LWString strGuildName, BYTE byState,
                                         DWORD dw5E4Value, DWORD dw5F0Value, LWString strB70Text,
                                         LWString strB7CText)
{
    LMap<DWORD, LWString>::Type::iterator itGuild = m_mapFortressGuildName.find(dwFortressId);
    if (itGuild == m_mapFortressGuildName.end())
        m_mapFortressGuildName.insert(LMap<DWORD, LWString>::Type::value_type(dwFortressId, strGuildName));
    else
        itGuild->second.assign(strGuildName, 0, LWString::npos);

    LMap<DWORD, BYTE>::Type::iterator itState = m_mapFortressState.find(dwFortressId);
    if (itState == m_mapFortressState.end())
        m_mapFortressState.insert(LMap<DWORD, BYTE>::Type::value_type(dwFortressId, byState));
    else
        itState->second = byState;

    LMap<DWORD, DWORD>::Type::iterator it5E4 = m_map5E4.find(dwFortressId);
    if (it5E4 == m_map5E4.end())
        m_map5E4.insert(LMap<DWORD, DWORD>::Type::value_type(dwFortressId, dw5E4Value));
    else
        it5E4->second = dw5E4Value;

    SetMap5F0Value(dwFortressId, dw5F0Value);
    SetMapB70Text(dwFortressId, strB70Text);
    SetStringById(dwFortressId, strB7CText);
}

// 0x93FA50 (the record through the folded GetData 0x985A30)
SRefShopTabGroupData* CGlobalDataManager::FindShopTabGroupData(DWORD dwId)
{
    LMap<DWORD, CRefShopTabGroupData*>::Type::iterator it = m_mapRefShopTabGroup.find(dwId);
    return it != m_mapRefShopTabGroup.end() ? it->second->GetData() : NULL;
}

// 0x941000. The title key through the text table (an unknown level gives the text of L"").
LWString CGlobalDataManager::GetHwanTitle(BYTE byHwanLevel, BYTE nIndex)
{
    LWString strTitle;
    LMap<BYTE, LVector<LWString>::Type>::Type::iterator it = m_mapHwanLevel.find(byHwanLevel);
    if (it != m_mapHwanLevel.end())
    {
        const LVector<LWString>::Type& vecTitles = it->second;
        if (nIndex < vecTitles.size())
            strTitle = vecTitles[nIndex];
    }
    strTitle = *g_TextStringManager.GetText(strTitle);
    return strTitle;
}

// 0x938A70. The value row of the world's config group (gameworldconfigdata.txt) named
// strValueCodeName.
LWString CGlobalDataManager::GetGameWorldConfigString(WORD wWorldId, LWString strValueCodeName)
{
    LMap<WORD, SGameWorldData*>::Type::iterator it = m_mapGameWorld.find(wWorldId);
    if (it == m_mapGameWorld.end())
        return LWString(L"");
    SGameWorldData* pWorld = it->second;
    for (LVector<SGameWorldConfigData*>::Type::iterator itConfig = m_vecGameWorldConfig.begin();
         itConfig != m_vecGameWorldConfig.end(); ++itConfig)
    {
        SGameWorldConfigData* pConfig = *itConfig;
        if (pWorld->strConfigGroupCodeName == pConfig->strGroupCodeName
            && strValueCodeName == pConfig->strValueCodeName)
            return pConfig->strValue;
    }
    return LWString(L"");
}

// 0x93F460
SNpcCustomizationRecord* CGlobalDataManager::FindNpcCustomization(LWString strCodeName)
{
    LHashMap<LWString, SNpcCustomizationRecord*>::Type::iterator it = m_hashNpcCustomization.find(strCodeName);
    if (it == m_hashNpcCustomization.end())
        return NULL;
    return it->second;
}

// 0x8CB810
LMap<DWORD, CItemData*>::Type* CGlobalDataManager::GetItemDataMap()
{
    return &m_dsItemMap;
}

// 0x8CB890
LVector<DWORD>::Type* CGlobalDataManager::GetUsableCharacterObjects(BYTE byCountry)
{
    if (byCountry == COUNTRY_CHINA)
        return &m_vecUsableCharacterObj;
    if (byCountry == COUNTRY_EUROPE)
        return &m_vecUsableCharacterObjEurope;
    return NULL;
}

// 0x8CB920
LMap<WORD, LWString>::Type* CGlobalDataManager::GetUnityServerMap()
{
    return &m_mapUnityServer;
}

// 0x8CBA20
int CGlobalDataManager::RequestLevelGuide(DWORD dwLevel)
{
    return RequestGuide(GUIDE_CATEGORY_LEVEL, dwLevel);
}

// 0x8CBA40
int CGlobalDataManager::RequestJobGuide(DWORD dwJobType)
{
    return RequestGuide(GUIDE_CATEGORY_JOB, dwJobType);
}

// 0x8CBA60
int CGlobalDataManager::RequestItemGuide(DWORD dwRefItemId)
{
    if (!m_pEventGuideManager)
        return 0;
    return m_pEventGuideManager->GetGuide(GUIDE_CATEGORY_ITEM, dwRefItemId);
}

// 0x8CBA80
int CGlobalDataManager::RequestQuestGuide(DWORD dwQuestId)
{
    return RequestGuide(GUIDE_CATEGORY_QUEST, dwQuestId);
}

// 0x8CBAA0
int CGlobalDataManager::RequestTargetGuide(DWORD dwRefObjId)
{
    return RequestGuide(GUIDE_CATEGORY_TARGET, dwRefObjId);
}

// 0x8CBAC0
int CGlobalDataManager::RequestWindowGuide(DWORD dwWndId)
{
    if (!m_pEventGuideManager)
        return 0;
    return m_pEventGuideManager->GetGuide(GUIDE_CATEGORY_WINDOW, dwWndId);
}

// 0x8CBAE0
int CGlobalDataManager::RequestStatusGuide(DWORD dwEvent)
{
    return RequestGuide(GUIDE_CATEGORY_STATUS, dwEvent);
}

// 0x8CBB00
int CGlobalDataManager::RequestHotkeyGuide(DWORD dwCommandId)
{
    return RequestGuide(GUIDE_CATEGORY_HOTKEY, dwCommandId);
}

// 0x8CBB20
int CGlobalDataManager::RequestGuide(DWORD dwCategory, DWORD dwArgument)
{
    if (!m_pEventGuideManager)
        return 0;
    return m_pEventGuideManager->GetGuide(dwCategory, dwArgument);
}

// 0x8CBB40
int CGlobalDataManager::RequestMoveGuide()
{
    return RequestGuide(GUIDE_CATEGORY_STALL, GUIDE_ACTION_MOVE);
}

// 0x8CBB60
int CGlobalDataManager::RequestMoveGuide2()
{
    return RequestGuide(GUIDE_CATEGORY_STALL, GUIDE_ACTION_MOVE_2);
}

// 0x8CBB80
int CGlobalDataManager::RequestActionGuide1()
{
    return RequestGuide(GUIDE_CATEGORY_STALL, GUIDE_ACTION_1);
}

// 0x8CBBA0
int CGlobalDataManager::RequestActionGuide4()
{
    return RequestGuide(GUIDE_CATEGORY_STALL, GUIDE_ACTION_4);
}

// 0x8CBBC0
int CGlobalDataManager::RequestStallGuide()
{
    if (!m_pEventGuideManager)
        return 0;
    return m_pEventGuideManager->GetGuide(GUIDE_CATEGORY_STALL, GUIDE_STALL_ENTERED);
}

// 0x8CBBE0
int CGlobalDataManager::RequestMentorGuide()
{
    return RequestGuide(GUIDE_CATEGORY_STALL, GUIDE_ACTION_MENTOR);
}

// 0x8CBC00
ULONGLONG CGlobalDataManager::GetShownGuideMask()
{
    if (!m_pEventGuideManager)
        return 0;
    return m_pEventGuideManager->qwMask;
}

// 0x8CBC20
void CGlobalDataManager::SetShownGuideMask(ULONGLONG qwMask)
{
    if (m_pEventGuideManager)
        m_pEventGuideManager->qwMask = qwMask;
}

// 0x8CBC40
void CGlobalDataManager::AddShownGuideMask(DWORD dwLow, DWORD dwHigh)
{
    if (m_pEventGuideManager)
        m_pEventGuideManager->qwMask |= ((ULONGLONG)dwHigh << 32) | dwLow;
}

// 0x8CBC60
void CGlobalDataManager::DisableEventGuides()
{
    if (m_pEventGuideManager)
        m_pEventGuideManager->nState = 0;
}

// 0x8CBC80
void CGlobalDataManager::EnableEventGuides()
{
    if (m_pEventGuideManager)
        m_pEventGuideManager->nState = 1;
}

// ============================================================================================
// The window lookups (shops, maps, quests, events, trade scales).
// ============================================================================================


namespace
{
    // The quest code names CollectQuestsUpToLevel offers only up to the player's level.
    const wchar_t* const s_apszPlayerLevelQuests[] =
    {
        L"QNO_TRADE_CH_SPECIAL2_1",     // 0xDDF658
        L"QNO_TRADE_WC_SPECIAL2_1",     // 0xDDF628
        L"QNO_TRADE_TK_SPECIAL_1",      // 0xDDF5F8
        L"QNO_TRADE_RM_SPECIAL_1",      // 0xDDF5C8
        L"QNO_TRADE_AM_SPECIAL_1",      // 0xDDF598
        L"QNO_CH_HWAN_1_1",             // 0xDDF578
        L"QNO_EU_HWAN_1_1",             // 0xDDF558
        L"QNO_CH_HWAN_2_1",             // 0xDDF538
        L"QNO_EU_HWAN_2_1",             // 0xDDF518
    };
    const wchar_t s_szPlayerLevelQuestPrefix[] = L"QSP";   // 0xDDF510
    const BYTE    kQuestCountryBoth = 3;
    const float   kFortressZoneMargin = 5.0f;

    // The value of the key in a map of pointers; NULL when the key is not there.
    template <class TMap>
    typename TMap::mapped_type FindMapValue(TMap& map, const typename TMap::key_type& key)
    {
        typename TMap::iterator it = map.find(key);
        return it != map.end() ? it->second : NULL;
    }

    // The local player's navigation place (+0x74 .. +0x8C).
    NavPlace GetLocalPlayerPlace()
    {
        NavPlace place;
        place.dw00      = g_pLocalPlayer->m_dwUnknown74;
        place.dw04      = g_pLocalPlayer->m_dwUnknown78;
        place.wRegionID = g_pLocalPlayer->m_wRegionId;
        place.w0A       = g_pLocalPlayer->m_wPad7E;
        place.pos.x     = g_pLocalPlayer->m_vLocalPos.x;
        place.pos.y     = g_pLocalPlayer->m_vLocalPos.y;
        place.pos.z     = g_pLocalPlayer->m_vLocalPos.z;
        return place;
    }

    // 0x940590 / 0x940930: the zones of zones (one of the fortress zone multimaps) filed under the
    // code name of the player's fortress world within fRadius - 5 of the player on which no marker of
    // *pExclude stands, appended to *pOut; true when *pOut has any.
    bool CollectNearbyFortressZones(CGlobalDataManager* pManager, LMultiMap<LWString, SEventZoneRecord*>::Type& zones,
                                    LList<SEventZoneRecord*>::Type* pOut, LList<SMapMarker*>::Type* pExclude,
                                    float fRadius)
    {
        const LWString strFortressValue = pManager->GetGameWorldConfigString((WORD)g_pLocalPlayer->GetAreaId(),
                                                                            LWString(L"REF_SIEGE_FORTRESS"));
        const LWString strWorld = pManager->FindGameWorldByConfigValue(strFortressValue, LWString(L"REF_SIEGE_FORTRESS"));
        const NavPlace place = GetLocalPlayerPlace();
        typedef LMultiMap<LWString, SEventZoneRecord*>::Type ZoneMap;
        std::pair<ZoneMap::iterator, ZoneMap::iterator> range = zones.equal_range(strWorld);
        for ( ZoneMap::iterator it = range.first; it != range.second; ++it )
        {
            SEventZoneRecord* pZone = it->second;
            const SNavCallBack* pObject = pZone->pZoneObject;
            const float fReach = fRadius - kFortressZoneMargin;
            if ( fReach * fReach < ComputeRegionDistanceSquared(&place.wRegionID, &place.pos.x, &pObject->m_wRegionID,
                                                                &pObject->m_fX, NULL) )
                continue;
            bool bTaken = false;
            for ( LList<SMapMarker*>::Type::iterator itMarker = pExclude->begin(); itMarker != pExclude->end(); ++itMarker )
            {
                const SMapMarker* pMarker = *itMarker;
                if ( pMarker->wRegion == pObject->m_wRegionID && pObject->m_fX == pMarker->vPos.x
                     && pObject->m_fY == pMarker->vPos.y && pObject->m_fZ == pMarker->vPos.z )
                    bTaken = true;
            }
            if ( !bTaken )
                pOut->push_back(pZone);
        }
        return !pOut->empty();
    }

    // 0x9463E0 / 0x9465C0 (part): pRecord's line into *pOut when its code name or name holds
    // pszText.
    void ListObjectIfMatching(LMap<LWString, LWString>::Type* pOut, const SObjectDefinition* pRecord, const wchar_t* pszText)
    {
        const size_t nLength = wcslen(pszText);
        if ( pRecord->strCodeName.find(pszText, 0, nLength) == LWString::npos
             && g_TextStringManager.GetText(pRecord->strNameStrID)->find(pszText, 0, nLength) == LWString::npos )
            return;
        wchar_t szLine[1024];
        swprintf_s(szLine, 1024, L"%-50s %s", pRecord->strCodeName.c_str(),
                   g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
        (*pOut)[pRecord->strCodeName].assign(szLine, wcslen(szLine));
    }
}

// 0x8D83F0
int CGlobalDataManager::GetTradeScaleCount()
{
    return (int)m_vecMaxTradeScale.size();
}

// 0x90B0B0
DWORD CGlobalDataManager::GetTradeScaleLimit(int nIndex)
{
    if ( (DWORD)nIndex >= m_vecMaxTradeScale.size() )
        return 0;
    return m_vecMaxTradeScale[nIndex];
}

// 0x925F90
SSkillRecord* CGlobalDataManager::FindSkillRecordByCodeName(const LWString& strCodeName)
{
    for ( LMap<DWORD, CSkillData*>::Type::iterator it = m_mapSkill.begin(); it != m_mapSkill.end(); ++it )
    {
        if ( it->second->GetRecord()->strBasicCode == strCodeName )
            return it->second->GetRecord();
    }
    return NULL;
}

// 0x9261C0
CShopData* CGlobalDataManager::FindShopByField40(int nValue)
{
    for ( LMap<DWORD, CShopData*>::Type::iterator it = m_mapShopData.begin(); it != m_mapShopData.end(); ++it )
    {
        CShopData* pShop = it->second;
        if ( pShop->m_Data.nField40 == nValue )   // the folded GetData 0x95E4C0
            return pShop;
    }
    return NULL;
}

// 0x9262C0
CRefShopGroupData* CGlobalDataManager::FindItemMallShopGroup()
{
    for ( LMap<DWORD, CRefShopGroupData*>::Type::iterator it = m_mapRefShopGroup.begin(); it != m_mapRefShopGroup.end();
          ++it )
    {
        CRefShopGroupData* pGroup = it->second;
        if ( pGroup->GetData()->bItemMall == 1 )
            return pGroup;
    }
    return NULL;
}

// 0x926780
CShopItemData* CGlobalDataManager::FindShopItemById(DWORD dwId)
{
    for ( LMap<DWORD, LList<CShopItemData*>::Type*>::Type::iterator it = m_mapShopItems.begin();
          it != m_mapShopItems.end(); ++it )
    {
        LList<CShopItemData*>::Type* pItems = it->second;
        for ( LList<CShopItemData*>::Type::iterator itItem = pItems->begin(); itItem != pItems->end(); ++itItem )
        {
            CShopItemData* pItem = *itItem;
            if ( pItem->GetData()->dwRefItemID == dwId )
                return pItem;
        }
    }
    return NULL;
}

// 0x9277F0
void CGlobalDataManager::ResetEventStates()
{
    for ( LMap<DWORD, SEventData*>::Type::iterator it = m_mapEventData.begin(); it != m_mapEventData.end(); ++it )
        it->second->dwID = 0;
}

// 0x927850
void CGlobalDataManager::BuildMapDisplayRecords(LList<SMapMarker*>::Type* pList)
{
    pList->clear();
    for ( LMap<DWORD, SOptionalTeleport*>::Type::iterator it = m_mapOptionalTeleport.begin();
          it != m_mapOptionalTeleport.end(); ++it )
    {
        SOptionalTeleport* pTeleport = it->second;
        if ( pTeleport->byValue54 != 1 )
            continue;
        SMapMarker* pMarker = new SMapMarker;   // operator new(0xC4), ctor 0x612670
        pMarker->dwID = pTeleport->dwID;
        pMarker->wRegion = pTeleport->wValue3C;
        pMarker->vPos.x = pTeleport->fX;
        pMarker->vPos.y = pTeleport->fY;
        pMarker->vPos.z = pTeleport->fZ;
        pList->push_back(pMarker);
    }
}

// 0x927940
int CGlobalDataManager::GetDungeonMapCount()
{
    return (int)m_mapWorldMapDungeonInfo.size();
}

// 0x937070
CGameGuideData* CGlobalDataManager::FindGameGuide(DWORD dwId)
{
    return FindMapValue(m_mapGameGuide, dwId);
}

// 0x937350
SCollectionBookItem* CGlobalDataManager::FindCollectionBookItem(DWORD dwObjectId)
{
    return FindMapValue(m_mapCollectionBookItem, dwObjectId);
}

// 0x937550
CWorldMap_MapInfo* CGlobalDataManager::FindWorldMapInfo(DWORD dwMapId)
{
    return FindMapValue(m_mapWorldMapInfo, dwMapId);
}

// 0x9375B0
CWorldMap_InstanceInfo* CGlobalDataManager::FindInstanceInfo(WORD wRegion)
{
    return FindMapValue(m_mapWorldMapInstanceInfo, (DWORD)wRegion);
}

// 0x937610
CDropGoldData* CGlobalDataManager::FindDropGold(BYTE byLevel)
{
    return FindMapValue(m_mapDropGold, byLevel);
}

// 0x937670
SDropGoldRecord* CGlobalDataManager::GetDropGoldRecord(BYTE byLevel)
{
    return FindDropGold(byLevel)->GetData();
}

// 0x9376D0
SGameGuideRecord* CGlobalDataManager::GetGameGuideRecord(DWORD dwId)
{
    return FindGameGuide(dwId)->GetData();
}

// 0x9377B0
LList<DWORD>::Type* CGlobalDataManager::FindIdList10(DWORD dwKey)
{
    return FindMapValue(m_mapIdLists[0], dwKey);
}

// 0x937960
LList<CShopItemData*>::Type* CGlobalDataManager::FindShopTabItems(DWORD dwTabId)
{
    return FindMapValue(m_mapShopItems, dwTabId);
}

// 0x9379C0
BYTE CGlobalDataManager::FindShopIndexInGroup(DWORD dwShopId)
{
    for ( LMap<DWORD, CRefShopGroupData*>::Type::iterator it = m_mapRefShopGroup.begin(); it != m_mapRefShopGroup.end();
          ++it )
    {
        LVector<CRefShopdata*>::Type* pShops = it->second->GetShops();
        BYTE byIndex = 0;
        for ( LVector<CRefShopdata*>::Type::iterator itShop = pShops->begin(); itShop != pShops->end(); ++itShop, ++byIndex )
        {
            if ( (DWORD)(*itShop)->GetData()->nID == dwShopId )
                return byIndex;
        }
    }
    return 0xFF;
}

// 0x937AF0
CRefShopdata* CGlobalDataManager::GetGroupShopByIndex(DWORD dwNpcId, BYTE byIndex)
{
    for ( LMap<DWORD, CRefShopGroupData*>::Type::iterator it = m_mapRefShopGroup.begin(); it != m_mapRefShopGroup.end();
          ++it )
    {
        CRefShopGroupData* pGroup = it->second;
        if ( pGroup->GetData()->dwNpcID != dwNpcId )
            continue;
        LVector<CRefShopdata*>::Type* pShops = pGroup->GetShops();
        if ( byIndex < pShops->size() )
            return (*pShops)[byIndex];
    }
    return NULL;
}

// 0x937C80
CShopGroupData* CGlobalDataManager::FindShopGroupData(DWORD dwId)
{
    return FindMapValue(m_mapShopGroupData, dwId);
}

// 0x937CE0
CRefShopTabGroupData* CGlobalDataManager::FindRefShopTabGroup(DWORD dwId)
{
    return FindMapValue(m_mapRefShopTabGroup, dwId);
}

// 0x937DA0
CShopTabData* CGlobalDataManager::FindShopTabData(DWORD dwId)
{
    return FindMapValue(m_mapShopTabData, dwId);
}

// 0x937EC0
CShopItemStockPeriod* CGlobalDataManager::FindStockPeriod(DWORD dwPackageId)
{
    return FindMapValue(m_mapStockPeriod, dwPackageId);
}

// 0x937F80: FindTeleportBuilding(dwRefObjId)->GetRecord() (no NULL check).
STeleportBuildingRecord* CGlobalDataManager::GetTeleportBuildingRecord(DWORD dwRefObjId)
{
    return FindTeleportBuilding(dwRefObjId)->GetRecord();
}

// 0x938030
CActionWndData* CGlobalDataManager::FindActionWnd(DWORD dwActionId)
{
    return FindMapValue(m_mapActionWnd, dwActionId);
}

// 0x938090
SActionWndRecord* CGlobalDataManager::GetActionWndRecord(DWORD dwActionId)
{
    if ( !FindActionWnd(dwActionId) )
        return NULL;
    return FindActionWnd(dwActionId)->GetData();
}

// 0x9381A0
DWORD* CGlobalDataManager::GetQuestRecord(DWORD dwQuestId)
{
    return FindQuest(dwQuestId)->GetData();
}

// 0x938260
NavPlace* CGlobalDataManager::GetNpcPosData(DWORD dwNpcId)
{
    LMap<DWORD, CNPCPosData*>::Type::iterator it = m_mapNPCPos.find(dwNpcId);
    if ( it == m_mapNPCPos.end() )
        return NULL;
    return it->second->GetPlace();
}

// 0x9382C0
void CGlobalDataManager::EraseServerName(WORD wServerId)
{
    LMap<WORD, LWString>::Type::iterator it = m_map4F0.find(wServerId);
    if ( it != m_map4F0.end() )
        m_map4F0.erase(it);
}

// 0x940400
void CGlobalDataManager::AddUnityServer(WORD wServerId, LWString strName)
{
    m_mapUnityServer[wServerId] = strName;
}

// 0x938310
SLevelGoldRecord* CGlobalDataManager::GetLevelGoldData(BYTE byLevel)
{
    LMap<BYTE, CLevelGoldData*>::Type::iterator it = m_mapLevelGold.find(byLevel);
    if ( it == m_mapLevelGold.end() )
        return NULL;
    return it->second->GetData();
}

// 0x938370
SFmnTidGroupMapRecord* CGlobalDataManager::FindFmnTidGroup(WORD wTypeBits)
{
    return FindMapValue(m_mapFmnTidGroup, (WORD)(wTypeBits & 0xFFFC));
}

// 0x938460
SSiegeFortressRecord* CGlobalDataManager::FindSiegeFortress(DWORD dwFortressId)
{
    return FindMapValue(m_mapSiegeFortress, dwFortressId);
}

// 0x938520
DWORD CGlobalDataManager::ResolveStructUpgrade(DWORD dwStructId, int nStep)
{
    LMap<DWORD, DWORD>::Type::iterator itBase = m_mapStructUpgrade.find(dwStructId);
    const DWORD dwKey = (nStep != -1) ? dwStructId + nStep : dwStructId + 0x40000000;
    LMap<DWORD, DWORD>::Type::iterator itStep = m_mapStructUpgrade.find(dwKey);
    if ( itStep != m_mapStructUpgrade.end() )
        return itStep->second;
    if ( itBase != m_mapStructUpgrade.end() )
        return itBase->second;
    return dwStructId;
}

// 0x9386E0
DWORD CGlobalDataManager::GetSiegeFortressValue98(DWORD dwFortressId)
{
    SSiegeFortressRecord* pFortress = FindSiegeFortress(dwFortressId);
    if ( !pFortress )
        return 0;
    return pFortress->dwValue98;
}

// 0x938C70
LWString CGlobalDataManager::FindGameWorldConfigValue(LWString strWorldCodeName, LWString strValueCodeName)
{
    for ( LMap<WORD, SGameWorldData*>::Type::iterator it = m_mapGameWorld.begin(); it != m_mapGameWorld.end(); ++it )
    {
        const SGameWorldData* pWorld = it->second;
        if ( pWorld->strWorldCodeName != strWorldCodeName )
            continue;
        for ( LVector<SGameWorldConfigData*>::Type::iterator itConfig = m_vecGameWorldConfig.begin();
              itConfig != m_vecGameWorldConfig.end(); ++itConfig )
        {
            const SGameWorldConfigData* pConfig = *itConfig;
            if ( pConfig->strGroupCodeName == pWorld->strConfigGroupCodeName
                 && pConfig->strValueCodeName == strValueCodeName )
                return pConfig->strValue;
        }
    }
    return LWString(L"");
}

// 0x939030
LWString CGlobalDataManager::FindGameWorldByConfigValue(LWString strValue, LWString strValueCodeName)
{
    for ( LVector<SGameWorldConfigData*>::Type::iterator itConfig = m_vecGameWorldConfig.begin();
          itConfig != m_vecGameWorldConfig.end(); ++itConfig )
    {
        const SGameWorldConfigData* pConfig = *itConfig;
        if ( pConfig->strValue != strValue
             || pConfig->strValueCodeName.compare(0, pConfig->strValueCodeName.size(), strValueCodeName) != 0 )
            continue;
        for ( LMap<WORD, SGameWorldData*>::Type::iterator it = m_mapGameWorld.begin(); it != m_mapGameWorld.end(); ++it )
        {
            if ( it->second->strConfigGroupCodeName == pConfig->strGroupCodeName )
                return it->second->strWorldCodeName;
        }
    }
    return LWString(L"");
}

// 0x939BE0
BYTE CGlobalDataManager::GetBattleRankForScore(DWORD dwScore)
{
    BYTE byRank = 0;
    for ( LMap<DWORD, BYTE>::Type::iterator it = m_mapBattleRank.begin(); it != m_mapBattleRank.end(); ++it )
    {
        if ( it->first <= dwScore )
            byRank = it->second;
    }
    return byRank;
}

// 0x939C50
LString CGlobalDataManager::GetBattleRankName(BYTE byRank)
{
    LMap<BYTE, LString>::Type::iterator it = m_mapBattleRankName.find(byRank);
    if ( it == m_mapBattleRankName.end() )
        return LString("");
    return it->second;
}

// 0x93A250
LWString CGlobalDataManager::GetStringB70(DWORD dwId)
{
    LMap<DWORD, LWString>::Type::iterator it = m_mapB70.find(dwId);
    if ( it == m_mapB70.end() )
        return LWString(L"");
    return it->second;
}

// 0x93A2F0
LWString CGlobalDataManager::GetStringById(DWORD dwId)
{
    LMap<DWORD, LWString>::Type::iterator it = m_mapStringById.find(dwId);
    if ( it == m_mapStringById.end() )
        return LWString(L"");
    return it->second;
}

// 0x93A450
bool CGlobalDataManager::DecrementCounters()
{
    bool bChanged = false;
    for ( LMap<DWORD, DWORD>::Type::iterator it = m_map5E4.begin(); it != m_map5E4.end(); ++it )
    {
        if ( it->second )
        {
            --it->second;
            bChanged = true;
        }
    }
    for ( LMap<DWORD, DWORD>::Type::iterator it = m_map5F0.begin(); it != m_map5F0.end(); ++it )
    {
        if ( it->second )
        {
            --it->second;
            bChanged = true;
        }
    }
    return bChanged;
}


// 0x93AB90
SEventData* CGlobalDataManager::FindEventData(DWORD dwEventId)
{
    return FindMapValue(m_mapEventData, dwEventId);
}

// 0x93ABF0: the event's first dword is its state (ResetEventStates clears it).
BOOL CGlobalDataManager::IsEventActive(DWORD dwEventId)
{
    LMap<DWORD, SEventData*>::Type::iterator it = m_mapEventData.find(dwEventId);
    if ( it == m_mapEventData.end() )
        return FALSE;
    return it->second->dwID & 1;
}

// 0x93AC50
SOptionalTeleport* CGlobalDataManager::FindOptionalTeleport(DWORD dwId)
{
    return FindMapValue(m_mapOptionalTeleport, dwId);
}

// 0x93ACB0
LWString* CGlobalDataManager::GetItemGroupingByTID(LWString* pOut, WORD wTypeBits)
{
    LMap<WORD, LWString>::Type::iterator it = m_mapItemGroupingByTID.find(wTypeBits);
    if ( it != m_mapItemGroupingByTID.end() )
        pOut->assign(it->second, 0, LWString::npos);
    return pOut;
}

// 0x93AD50
CWorldMap_DungeonMapInfo* CGlobalDataManager::FindDungeonMapInfo(DWORD dwMapId)
{
    return FindMapValue(m_mapWorldMapDungeonInfo, dwMapId);
}

// 0x93AE90
void CGlobalDataManager::SetShrineReputation(BYTE byShrine, DWORD dwValueA, DWORD dwValueB)
{
    LMap<DWORD, void*>::Type::iterator it = m_map764.find(byShrine);
    if ( it == m_map764.end() )
        return;
    SShrineReputationEntry* pEntry = static_cast<SShrineReputationEntry*>(it->second);
    pEntry->dwReputationA = dwValueA;
    pEntry->dwReputationB = dwValueB;
}

// 0x93B070
int CGlobalDataManager::FindMapIdByGuideName(LWString strName)
{
    if ( strcmp("field", WideToLString(strName).c_str()) == 0 )
        return 0;
    for ( LHashMap<LWString, CWorldMapGuideData*>::Type::iterator it = m_hashAreaGuide.begin();
          it != m_hashAreaGuide.end(); ++it )
    {
        const SAreaGuide& area = it->second->m_area;
        if ( !area.pGuide )
            continue;
        if ( strcmp(WideToLString(area.pGuide->guideName).c_str(), WideToLString(strName).c_str()) == 0 )
            return area.nE;
    }
    return -1;
}

// 0x93F830
SSkillRecord* CGlobalDataManager::FindSkillLineByGroupName(const LWString* pstrGroupName)
{
    for ( LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = m_mapSkillIdsByGroup.begin();
          it != m_mapSkillIdsByGroup.end(); ++it )
    {
        CSkillData* pSkill = FindSkillDataOnDemand(it->second->front());
        if ( pSkill->GetRecord()->strBasicGroup == *pstrGroupName )
            return pSkill->GetRecord();
    }
    return NULL;
}

// 0x93F9F0
SShopGroupRecord* CGlobalDataManager::GetShopGroupRecord(DWORD dwId)
{
    CShopGroupData* pGroup = FindShopGroupData(dwId);
    return pGroup ? pGroup->GetData() : NULL;
}

// 0x93FA30
SShopTabRecord* CGlobalDataManager::GetShopTabRecord(DWORD dwId)
{
    CShopTabData* pTab = FindShopTabData(dwId);
    return pTab ? pTab->GetData() : NULL;
}

// 0x93FA70
SRentItemRecord* CGlobalDataManager::FindRentItem(LWString strCodeName)
{
    LHashMap<LWString, SRentItemRecord*>::Type::iterator it = m_hashRentItem.find(strCodeName);
    return it != m_hashRentItem.end() ? it->second : NULL;
}

// 0x93FEF0
int CGlobalDataManager::CollectQuestsUpToLevel(BYTE byLevel, LList<CQuestData*>::Type* pOut)
{
    int nCount = 0;
    for ( LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.begin(); it != m_mapQuest.end(); ++it )
    {
        CQuestData* pQuest = it->second;
        if ( pQuest->m_byType > byLevel )   // m_byType: the quest's level
            continue;
        LWString strCodeName(pQuest->m_strCodeName);
        bool bPlayerLevelOnly = false;
        const int nNames = sizeof(s_apszPlayerLevelQuests) / sizeof(s_apszPlayerLevelQuests[0]);
        for ( int i = 0; i < nNames && !bPlayerLevelOnly; ++i )
            bPlayerLevelOnly = strCodeName == s_apszPlayerLevelQuests[i];
        if ( !bPlayerLevelOnly )
        {
            strCodeName.resize(3);
            bPlayerLevelOnly = strCodeName == s_szPlayerLevelQuestPrefix;
        }
        if ( bPlayerLevelOnly && pQuest->m_byType > g_pLocalPlayer->m_byLevel )
            continue;
        pOut->push_back(pQuest);
        ++nCount;
    }
    return nCount;
}

// 0x940210
int CGlobalDataManager::CollectAvailableQuests(BYTE byLevel, BYTE byCountry, LList<CQuestData*>::Type* pOut,
                                               BYTE byFreeLevel)
{
    int nCount = 0;
    // The ids of the quests the player has done (CQuestManager 0x8BA1D0 returns a copy).
    const CQuestManager::IdList listDone(g_pLocalPlayer->GetQuestManager()->m_listObjectiveIds);
    pOut->clear();
    for ( LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.begin(); it != m_mapQuest.end(); ++it )
    {
        CQuestData* pQuest = it->second;
        if ( pQuest->m_byType != byLevel )
            continue;
        if ( byLevel <= byFreeLevel && pQuest->m_byFlagA != kQuestCountryBoth && pQuest->m_byFlagA != byCountry )
            continue;
        bool bDone = false;
        for ( CQuestManager::IdList::const_iterator itDone = listDone.begin(); itDone != listDone.end(); ++itDone )
        {
            if ( *pQuest->GetData() == *itDone )
            {
                bDone = true;
                break;
            }
        }
        if ( bDone )
            continue;
        pOut->push_back(pQuest);
        ++nCount;
    }
    return nCount;
}

// 0x940480
void CGlobalDataManager::CopyUnityServerName(WORD wServerId)
{
    LMap<WORD, LWString>::Type::iterator it = m_mapUnityServer.find(wServerId);
    if ( it == m_mapUnityServer.end() )
        return;
    const LWString strName(it->second);
    m_map4F0[wServerId].assign(strName, 0, LWString::npos);
}

// 0x940590
bool CGlobalDataManager::CollectNearbyBarricades(LList<SEventZoneRecord*>::Type* pOut, LList<SMapMarker*>::Type* pExclude,
                                                 float fRadius)
{
    return CollectNearbyFortressZones(this, m_mapBarricadeByName, pOut, pExclude, fRadius);
}

// 0x940930
bool CGlobalDataManager::CollectNearbyHeadquarters(LList<SEventZoneRecord*>::Type* pOut,
                                                   LList<SMapMarker*>::Type* pExclude, float fRadius)
{
    return CollectNearbyFortressZones(this, m_mapHeadquartersByName, pOut, pExclude, fRadius);
}

// 0x9411D0
LWString* CGlobalDataManager::GetItemGroupingByName(LWString* pOut, const LWString* pCodeName)
{
    LHashMap<LWString, LWString>::Type::iterator it = m_hashItemGroupingByName.find(*pCodeName);
    if ( it != m_hashItemGroupingByName.end() )
        pOut->assign(it->second, 0, LWString::npos);
    return pOut;
}

// 0x941240
LWString* CGlobalDataManager::GetItemGroupingText(LWString* pOut, WORD wTypeBits, const LWString* pCodeName)
{
    GetItemGroupingByName(pOut, pCodeName);
    if ( pOut->empty() )
        GetItemGroupingByTID(pOut, (WORD)(wTypeBits & 0xFFFE));
    return pOut;
}

// 0x9416B0
WORD CGlobalDataManager::FindEventWordCode(const LWString* pCodeName)
{
    LHashMap<LWString, WORD>::Type::iterator it = m_hashEventWord.find(*pCodeName);
    return it != m_hashEventWord.end() ? it->second : 0;
}

// 0x9418D0
LVector<CWorldMapGuideData*>::Type* CGlobalDataManager::FindQuestGuides(LWString strCodeName)
{
    LHashMap<LWString, LVector<CWorldMapGuideData*>::Type*>::Type::iterator it = m_hashQuestGuides.find(strCodeName);
    return it != m_hashQuestGuides.end() ? it->second : NULL;
}

// 0x9463E0
void CGlobalDataManager::ListCharactersMatching(LMap<LWString, LWString>::Type* pOut, const wchar_t* pszText)
{
    for ( LHashMap<LString, DWORD>::Type::iterator it = m_pCharacterIdByName->begin(); it != m_pCharacterIdByName->end();
          ++it )
    {
        CCharacterData* pChar = FindCharacterDataOnDemand(it->second);
        if ( !pChar && !BSAssertDialog(6508, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalDataManager.cpp", "pChar") )
            __debugbreak();
        ListObjectIfMatching(pOut, pChar->GetRecord(), pszText);
    }
}

// 0x9465C0
void CGlobalDataManager::ListItemsAndQuestsMatching(LMap<LWString, LWString>::Type* pOut, const wchar_t* pszText)
{
    for ( LHashMap<LString, DWORD>::Type::iterator it = m_pItemIdByName->begin(); it != m_pItemIdByName->end(); ++it )
    {
        CItemData* pItem = FindItemDataOnDemand(it->second);
        if ( !pItem && !BSAssertDialog(6537, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalDataManager.cpp", "pItem") )
            __debugbreak();
        ListObjectIfMatching(pOut, pItem->GetRecord(), pszText);
    }
    const size_t nLength = wcslen(pszText);
    for ( LMap<DWORD, CQuestData*>::Type::iterator it = m_mapQuest.begin(); it != m_mapQuest.end(); ++it )
    {
        CQuestData* pQuest = it->second;
        if ( !pQuest->GetData() && !BSAssertDialog(6562, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalDataManager.cpp", "_psQuest") )
            __debugbreak();
        const LWString& strName = *g_TextStringManager.GetText(pQuest->m_str1);
        if ( strName.find(pszText, 0, nLength) == LWString::npos )
            continue;
        wchar_t szLine[1024];
        swprintf_s(szLine, 1024, L"%-50s %s", pQuest->m_strCodeName.c_str(), strName.c_str());
        (*pOut)[pQuest->m_strCodeName].assign(szLine, wcslen(szLine));
    }
}

// 0x946930: the skills by Basic_Code of the effect manager's registry (0x0110AB28).
void CGlobalDataManager::ListSkillsMatching(LMap<LWString, LWString>::Type* pOut, const wchar_t* pszText)
{
    LHashMap<LWString, DWORD>::Type* pSkills = GetSkillIdByCodeNameMap();
    for ( LHashMap<LWString, DWORD>::Type::iterator it = pSkills->begin(); it != pSkills->end(); ++it )
    {
        SSkillRecord* pSkill = GetSkillData(it->second);
        if ( !pSkill && !BSAssertDialog(6589, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalDataManager.cpp", "_psSkill") )
            __debugbreak();
        if ( pSkill->strBasicName.find(pszText, 0, wcslen(pszText)) == LWString::npos )
            continue;
        wchar_t szId[128];
        swprintf_s(szId, 128, L"%d", pSkill->dwID);
        const LWString strId(szId, wcslen(szId));
        wchar_t szLine[1024];
        swprintf_s(szLine, 1024, L"%-50s %s(%s)", pSkill->strBasicCode.c_str(), pSkill->strBasicName.c_str(), strId.c_str());
        (*pOut)[pSkill->strBasicCode].assign(szLine, wcslen(szLine));
    }
}

// 0x946B90
LVector<SEventZoneRecord*>::Type CGlobalDataManager::CollectEventZonesByName(LWString strName)
{
    LVector<SEventZoneRecord*>::Type vecZones;
    typedef LMultiMap<LWString, SEventZoneRecord*>::Type ZoneMap;
    std::pair<ZoneMap::iterator, ZoneMap::iterator> range = m_mapEventZoneByName.equal_range(strName);
    for ( ZoneMap::iterator it = range.first; it != range.second; ++it )
        vecZones.push_back(it->second);
    return vecZones;
}

// 0x946E20
void CGlobalDataManager::CollectSpecialNpcIds(LVector<DWORD>::Type* pOut)
{
    for ( size_t i = 0; i < m_vecSpecialNpc.size(); ++i )
        pOut->push_back(*m_vecSpecialNpc[i]);
}

// 0x94CF60
void CGlobalDataManager::CollectCollectionBookItems(DWORD dwThemeId, LVector<SCollectionBookItem*>::Type* pItems)
{
    pItems->clear();
    LMap<DWORD, SCollectionBookItem*>::Type mapSorted;
    for ( LMap<DWORD, SCollectionBookItem*>::Type::iterator it = m_mapCollectionBookItem.begin();
          it != m_mapCollectionBookItem.end(); ++it )
    {
        SCollectionBookItem* pItem = it->second;
        if ( pItem->dwValue20 == dwThemeId )
            mapSorted.insert(std::make_pair(pItem->dwValue24, pItem));
    }
    for ( LMap<DWORD, SCollectionBookItem*>::Type::iterator it = mapSorted.begin(); it != mapSorted.end(); ++it )
        pItems->push_back(it->second);
}

// 0x94D270
void CGlobalDataManager::GetOptionalTeleportsByRegion(DWORD dwRegion, LVector<DWORD>::Type* pIds)
{
    pIds->clear();
    LMap<DWORD, LVector<DWORD>::Type>::Type::iterator it = m_mapOptionalTeleportByRegion.find(dwRegion);
    if ( it != m_mapOptionalTeleportByRegion.end() )
        *pIds = it->second;
}
