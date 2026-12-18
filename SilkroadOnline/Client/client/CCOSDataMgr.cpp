#include "CCOSDataMgr.h"
#include "CIFMainPopup.h"
#include "CGInterface.h"                      // g_pCGInterface (the main popup, window 25)
#include "CIFInventory.h"                     // the job / trade COS summon item
#include "Data/RefShopLookups.h"                // g_GlobalDataManager.GetCharacterData (0x93F630)
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "BSLib/BSDebug.h"   // BSDebugOutput (0x49D640)

#include <intrin.h>                 // __debugbreak
#include <utility>                  // std::make_pair

#include "EngineCommon/MemPool.h"   // CMemPool
#include "client/MsgStreamBuffer.h" // CMsgStreamBuffer (ReadBytes 0x4F7220, already ported)
#include "client/StringConvert.h"   // MultiToWide (0x4FC700, already ported)
#include "client/TypeID.h"           // STypeID: the COS type predicates (0x666C40 / 0x666C00 / 0x69A470)
#include "client/CIGIDObject.h"      // GetGidObject (0x9C3220)
#include "client/CICharactor.h"      // the COS object (health / mana)
#include "client/CGame.h"            // g_Game.m_settings
#include "client/Data/CSkillData.h"  // CSkillData::m_params
#include "client/Data/LevelData.h"   // SLevelRecord
#include "client/CICPlayer.h"        // g_pLocalPlayer (OnCosHungerChanged)
#include "client/CIFCOS.h"           // the COS window and its info page (OnCosHungerChanged)

namespace
{
    const int WND_COS = 120;   // CIFCOS (0x799350)
}

// ===================================================================================================
// Foreign dependencies (owners not yet ported; typed views / externs, address in a comment). Each is
// unresolved in the FAST client_lib until its owner lands, matching the rest of the client port.
// ===================================================================================================

// The global COS001 object pool. ReadCosInfo takes records from it with New(); the destructor,
// DeleteCos and DeleteAllCos return them with Delete(). Its own static ctor/dtor are the pool's, not
// this class's.
CMemPool<0x434F533030310000ui64, SCOSInfo, 1, 1> g_poolCosInfo;   // 0xEEEF18 "COS001" (static initialiser 0xD75DA0)


// The 'att' parameter block of a COS skill (CSkillData::m_params.pAtt, five values): the stat kind
// bits and the two values RefreshCosStats takes.
struct SCosSkillAttParam
{
    DWORD dwFlags;    // +00  bit 2 (0x4) -> dwField38/3C, bit 3 (0x8) -> dwField40/44
    DWORD dwValue1;   // +04
    DWORD dwValue2;   // +08
    DWORD dwValue3;   // +0C
    DWORD dwValue4;   // +10
};



// ===================================================================================================

// 0x9a1610
CCOSDataMgr::CCOSDataMgr()
    : m_dwCurrentCosId(0)
{
    // m_mapCos default-constructs (allocates its tree head node, size 0). m_dwField14 (+0x14) is
    // deliberately left uninitialised to match the original ctor, which never writes it; the value is
    // read later by the CIFMain handler 0x8116F0.
}

// 0x9a1720 (scalar deleting dtor 0x9a2030 = this body then free(this) when flags & 1).
CCOSDataMgr::~CCOSDataMgr()
{
    // Unlike CPartyRegDataMgr, this destructor DOES return every owned record to the pool.
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        if (it->second)
            g_poolCosInfo.Delete(it->second);
        // quirk: the trace runs for every node, even a NULL value.
        BSDebugOutput("g_sPoolSCOSInfo Free(");
    }
    m_mapCos.clear();
}

// 0x9a1900
DWORD* CCOSDataMgr::ReadCosInfo(DWORD* pCosIdOut, CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(pCosIdOut, 4);
    DWORD dwRefId = 0;
    pMsg->ReadBytes(&dwRefId, 4);

    SCharacterRecord* pCharData = g_GlobalDataManager.GetCharacterData(dwRefId);
    if (!pCharData &&
        !BSAssertDialog(569, "D:\\vss-od\\Silkroad\\Client\\client\\COSDataMgr.cpp", "pCharData"))
    {
        __debugbreak();
    }

    // COS type from the CharData classification flags (+0x00).
    BYTE byType = 0;
    {
        WORD f = pCharData->wTypeBits;
        bool bClassified = false;
        if ((f & 2) != 0 && (f & 0x1C) == 4 && (f & 0x60) == 0x40 && (f & 0x780) == 0x180)
        {
            if ((f & 0xF800) == 0x1000) { byType = 1; bClassified = true; }
            else if ((f & 0xF800) == 0x800) { byType = 0; bClassified = true; }
        }
        if (!bClassified)
        {
            if (STypeID(pCharData->wTypeBits).IsTypeId_1_2_3_4())        byType = 2;
            else if (STypeID(pCharData->wTypeBits).IsTypeId_1_2_3_3()) byType = 3;
            else if (STypeID(pCharData->wTypeBits).IsTypeId_1_2_3_5()) byType = 4;
        }
    }

    DWORD dwField08 = 0;
    DWORD dwField0C = 0;
    pMsg->ReadBytes(&dwField08, 4);
    pMsg->ReadBytes(&dwField0C, 4);

    DWORD dwQwordLo = 0;
    DWORD dwQwordHi = 0;
    BYTE  byField12 = 0;
    WORD  wHunger = 0;
    LWString strName;   // wide COS name (default lookup or packet-supplied)
    LString  strNarrow; // packet narrow name (type 2/3), converted into strName

    if (byType == 3)
    {
        // The original (0x9A1900) reads the qword into two adjacent stack DWORDs. Here they are
        // separate locals, so it is read into a qword: read into dwQwordLo, its high half
        // overwrote the local the compiler placed next (the COS ref id: no pet icon or HP, and
        // RefreshCosStats read address 0x218 on login; or this: a crash) for a pet with experience.
        ULONGLONG qwExp = 0;
        pMsg->ReadBytes(&qwExp, 8);
        dwQwordLo = (DWORD)qwExp;
        dwQwordHi = (DWORD)(qwExp >> 32);
        pMsg->ReadBytes(&byField12, 1);
        pMsg->ReadBytes(&wHunger, 2);
    }
    else
    {
        wHunger = 10000;
        if (byType != 2)
            strName.assign(*g_TextStringManager.GetText(pCharData->strNameStrID),
                           0, LWString::npos);
    }

    // High-flag (type 3/4) extra dword, else 0.
    DWORD dwField163A8 = 0;
    {
        WORD f = pCharData->wTypeBits;
        if ((f & 2) != 0 && (f & 0x1C) == 4 && (f & 0x60) == 0x40 && (f & 0x780) == 0x180 &&
            ((f >> 11) == 3 || (f >> 11) == 4))
        {
            pMsg->ReadBytes(&dwField163A8, 4);
        }
    }

    if (byType == 2 || byType == 3)
    {
        *pMsg >> strNarrow;     // 0x4F7A70
        MultiToWide(strNarrow.c_str(), &strName);
    }

    BYTE byItemCount = 0;
    pMsg->ReadBytes(&byItemCount, 1);

    if (FindCos(*pCosIdOut) == NULL)
    {
        SCOSInfo* pCos = g_poolCosInfo.New();
        pCos->dwRefId     = dwRefId;
        pCos->dwCosId     = *pCosIdOut;
        pCos->byType      = byType;
        pCos->dwField08   = dwField08;
        pCos->dwField0C   = dwField0C;
        pCos->wHunger     = wHunger;
        pCos->dwItemCount = byItemCount;
        pCos->strName.assign(strName, 0, LWString::npos);
        pCos->dwField163A8 = dwField163A8;
        pCos->byField12    = byField12;
        pCos->dwField50    = dwQwordLo;
        pCos->dwField54    = dwQwordHi;
        if (byType == 3)
        {
            // The experience of the COS level byField12 (CGlobalDataManager::GetLevelData 0x937F20).
            SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(byField12);
            pCos->dwField58 = (DWORD)pLevel->nExp_C;
            pCos->dwField5C = (DWORD)(pLevel->nExp_C >> 32);
        }

        m_mapCos.insert(std::make_pair(*pCosIdOut, pCos));

        // Item slots: the item-count byte only gates; the slot loop uses its own count.
        if (byItemCount != 0)
        {
            BYTE byNumSlots = 0;
            pMsg->ReadBytes(&byNumSlots, 1);
            for (int i = 0; i < byNumSlots; ++i)
            {
                BYTE bySlotIndex = 0;
                pMsg->ReadBytes(&bySlotIndex, 1);
                CSOItem* pItem = pCos->GetInventorySlotByIndex(bySlotIndex);
                pItem->Read(pMsg, 1);
            }
        }

        // Types 1/2/3 carry one extra dword that is consumed but dropped.
        if (pCos->byType != 0 && pCos->byType != 4)
        {
            DWORD dwDropped = 0;
            pMsg->ReadBytes(&dwDropped, 4);
        }

        // Job / trade COS (type 2 or 3): raise the inventory-options popup.
        if (pCos->byType == 2 || pCos->byType == 3)
        {
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            BYTE byPopupSlot = 0;
            pMsg->ReadBytes(&byPopupSlot, 1);
            byPopupSlot -= 13;
            // The summon item of the inventory slot (packet slot - 13) learns its COS (0x6B43E0).
            pInventory->SetPetItemInfo(byPopupSlot, pCos->dwCosId, pCos->dwRefId, pCos->strName);
        }
    }
    // quirk: for an already-known id the item list and the fields above are NOT re-consumed (the reads
    // live inside the create branch), so the stream cursor is left where it was; only the refresh below
    // runs. Reproduced faithfully.

    SetCosRefId(*pCosIdOut, dwRefId);

    if (CICharactor* pCosObject = static_cast<CICharactor*>(CIGIDObject::GetGidObject(*pCosIdOut)))
    {
        pCosObject->m_dwUnknown450 = dwField08;     // inline setter 0x9C7870
        pCosObject->SetHealth(dwField08);
        pCosObject->m_dwMana = dwField0C;
    }

    return pCosIdOut;
}

// 0x9a1e40
void CCOSDataMgr::DeleteCos(DWORD dwCosId)
{
    CosMap::iterator it = m_mapCos.find(dwCosId);
    if (it != m_mapCos.end())
    {
        if (it->second)
            g_poolCosInfo.Delete(it->second);
        BSDebugOutput("g_sPoolSCOSInfo Free (DelMyCos)");
        // An absent id is not erased (the original erases end(), which the checked STL refuses;
        // CIFCOSManager::RemoveCOS calls DeleteCos after FindCos returned NULL).
        m_mapCos.erase(it);
    }
}

// 0x9a1ec0
void CCOSDataMgr::DeleteAllCos()
{
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        if (it->second)
            g_poolCosInfo.Delete(it->second);
        // quirk: the trace runs for every node, even a NULL value.
        BSDebugOutput("g_sPoolSCOSInfo Free (DelAllCOS)");
    }
    m_mapCos.clear();
    m_dwCurrentCosId = 0;
}

// 0x9a1010
void CCOSDataMgr::SetCosRefId(DWORD dwCosId, DWORD dwRefId)
{
    if (SCOSInfo* pCos = FindCos(dwCosId))
    {
        pCos->dwRefId = dwRefId;
        RefreshCosStats(dwCosId);
    }
}

// 0x99f890
SCOSInfo* CCOSDataMgr::FindCosByType(BYTE byType)
{
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;
        if (pCos && pCos->byType == byType)
            return pCos;
    }
    return NULL;
}

// 0x99f900
BYTE CCOSDataMgr::CountCosByType(BYTE byType)
{
    BYTE byCount = 0;   // wraps at 256, as in the original
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;
        if (pCos && pCos->byType == byType)
            ++byCount;
    }
    return byCount;
}

// 0x99f970
bool CCOSDataMgr::HasCosOfType(BYTE byType)
{
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;
        if (pCos && pCos->byType == byType)
            return true;
    }
    return false;
}

// 0x9a0b80
SCOSInfo* CCOSDataMgr::FindCos(DWORD dwCosId)
{
    CosMap::iterator it = m_mapCos.find(dwCosId);
    if (it == m_mapCos.end())
        return NULL;
    return it->second;
}

// 0x9a0be0
void CCOSDataMgr::RefreshCosStats(DWORD dwCosId)
{
    SCOSInfo* pCos = FindCos(dwCosId);
    if (!pCos)
        return;
    if (pCos->byType != 3)   // only the type-3 COS carries these stats
        return;

    bool bHungry = (pCos->wHunger <= 3000);
    SCharacterRecord* pCharData = g_GlobalDataManager.GetCharacterData(pCos->dwRefId);
    if (!pCharData)
        return;

    bool bFoundFlag4 = false;
    bool bFoundFlag8 = false;
    for (int i = 0; i < 10 && pCharData->adwItemList[i] != 0; ++i)
    {
        // The COS skills (FindSkillDataOnDemand 0x93F250) and their 'att' parameter blocks.
        const SCosSkillAttParam* pRecord = reinterpret_cast<const SCosSkillAttParam*>(
            g_GlobalDataManager.FindSkillDataOnDemand(pCharData->adwItemList[i])->m_params.pAtt);
        if (pRecord)
        {
            if ((pRecord->dwFlags & 4) != 0)
            {
                DWORD dwA = pRecord->dwValue2; if (bHungry) dwA >>= 1; pCos->dwField38 = dwA;
                DWORD dwB = pRecord->dwValue3; if (bHungry) dwB >>= 1; pCos->dwField3C = dwB;
                bFoundFlag4 = true;
            }
            else if ((pRecord->dwFlags & 8) != 0)
            {
                DWORD dwA = pRecord->dwValue2; if (bHungry) dwA >>= 1; pCos->dwField40 = dwA;
                DWORD dwB = pRecord->dwValue3; if (bHungry) dwB >>= 1; pCos->dwField44 = dwB;
                bFoundFlag8 = true;
            }
        }
        if (bFoundFlag4 && bFoundFlag8)
            break;
    }

    int s48 = (int)pCharData->adwStat1DC[1]; if (bHungry) s48 /= 2; pCos->wStat48 = (WORD)s48;
    int s4A = (int)pCharData->adwStat1DC[2]; if (bHungry) s4A /= 2; pCos->wStat4A = (WORD)s4A;
    int s4C = (int)pCharData->adwStat1DC[7]; if (bHungry) s4C /= 2; pCos->wStat4C = (WORD)s4C;
    int s4E = (int)pCharData->adwStat1DC[5]; if (bHungry) s4E /= 2; pCos->wStat4E = (WORD)s4E;

    if (pCharData->adwExt264[3] != 0)
    {
        if (g_Game.m_settings.dwLanguage == 3)   // the settings accessor 0x4F9CA0 (+0x160)
            pCos->fHungerRate = 1.0f;
        else
            pCos->fHungerRate = 100.0f / (float)(60 * pCharData->adwExt264[3]);
    }
    else
    {
        pCos->fHungerRate = 0.0f;
    }
    pCos->fHungerAccum = 0.0f;
}

// 0x9a0d70 (callers pass the local player's manager in ECX; the body fetches it again itself)
void CCOSDataMgr::OnCosHungerChanged(DWORD dwCosId, BYTE bHungry)
{
    if ( bHungry )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_COSPETERR_HGP_30LOW")->c_str());
    g_pLocalPlayer->GetCosDataMgr()->RefreshCosStats(dwCosId);

    // The COS window showing this COS redraws its info page's stats.
    CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(WND_COS, true));   // 0x799350
    if ( !pCosWnd )
        return;
    DWORD dwShownCosId;
    if ( *pCosWnd->GetCosId(&dwShownCosId) != dwCosId )
        return;
    if ( pCosWnd->GetInfoWnd() )
        pCosWnd->GetInfoWnd()->UpdateStatTexts();
}

// 0x9a0e00
void CCOSDataMgr::ResetCosFromCharData(DWORD dwCosId)
{
    SCOSInfo* pCos = FindCos(dwCosId);
    if (!pCos)
        return;
    SCharacterRecord* pCharData = g_GlobalDataManager.GetCharacterData(pCos->dwRefId);
    if (!pCharData)
        return;
    pCos->dwField08 = pCharData->dwExt1C8;
    pCos->dwField0C = pCharData->dwExt1CC;
    if (pCos->byType == 3)
        pCos->wHunger = 10000;
}

// 0x9a0e50
bool CCOSDataMgr::IsCurrentCosType(BYTE byType)
{
    SCOSInfo* pCos = FindCos(m_dwCurrentCosId);
    return pCos != NULL && pCos->byType == byType;
}
