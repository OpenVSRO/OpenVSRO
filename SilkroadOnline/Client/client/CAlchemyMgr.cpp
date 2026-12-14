#include "CAlchemyMgr.h"
#include "CGame.h"                      // g_Game (server time)
#include "CGInterface.h"                // g_pCGInterface
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CIFSlotWithHelp.h"
#include "CNIFGauge.h"
#include "CSOItem.h"
#include "CTextStringManager.h"         // g_TextStringManager
#include "CIFSlotWithHelpEx.h"        // CIFSlotWithHelpEx host of an item slot
#include "Data/CItemData.h"             // SItemRecord

const char* const CAlchemyMgr::s_szEmptySlotPicture = "interface\\skill\\skl_mastery_nothing.ddj";

namespace
{
    // The inventory code names of the rondo stacks.
    const wchar_t* const s_szRondo01 = L"ITEM_ETC_ARCHEMY_RONDO_01";
    const wchar_t* const s_szRondo02 = L"ITEM_ETC_ARCHEMY_RONDO_02";

    // The number of items with the code name pszCodeName in the inventory (0x570D20 / 0x570E40).
    int CountInventoryItems(const wchar_t* pszCodeName)
    {
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        int nCount = 0;
        int nSlots = pInventory->GetItemListSize();
        for ( int i = 0; i < nSlots; ++i )
        {
            if ( pInventory->GetSlotWnd(i)->HasNoIcon() )
                continue;
            CSOItem* pItem = pInventory->GetItemAt(i);
            if ( pItem->GetRefObjData()->strCodeName == pszCodeName )
                nCount += pItem->GetOverlapCount();
        }
        return nCount;
    }

    // The first inventory slot holding an item with the code name pszCodeName (0x570DC0 / 0x570EE0).
    CIFSlotWithHelp* FindInventorySlot(const wchar_t* pszCodeName)
    {
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        int nSlots = pInventory->GetItemListSize();
        for ( int i = 0; i < nSlots; ++i )
        {
            CIFSlotWithHelp* pSlot = pInventory->GetSlotWnd(i);
            if ( pSlot->HasNoIcon() )
                continue;
            if ( pInventory->GetItemAt(i)->GetRefObjData()->strCodeName == pszCodeName )
                return pSlot;
        }
        return NULL;
    }
}

// 0x574270
CAlchemyMgr::CAlchemyMgr()   // : CGWnd() (0xB9E270)
    : m_pGauge(NULL), m_pActionButton(NULL), m_pHelpLabel(NULL),
      m_pSlotHosts(NULL),
      m_nEffectX(0),
      m_nEffectY(0),
      m_fEffectStep(0.0f),
      m_fLastTime(0.0f),
      m_fDuration(0.0f),
      m_fElapsed(0.0f), m_bPending(0), m_bProcessing(0)
{
}

// 0x571830: the loaded-slot vector, the status text and the three help keys, then ~CGWnd.
CAlchemyMgr::~CAlchemyMgr()
{
}

// --- inventory helpers ---

int CAlchemyMgr::CountRondo01Items()
{
    return CountInventoryItems(s_szRondo01);
}

CIFSlotWithHelp* CAlchemyMgr::FindRondo01Slot()
{
    return FindInventorySlot(s_szRondo01);
}

int CAlchemyMgr::CountRondo02Items()
{
    return CountInventoryItems(s_szRondo02);
}

CIFSlotWithHelp* CAlchemyMgr::FindRondo02Slot()
{
    return FindInventorySlot(s_szRondo02);
}

CIFSlotWithHelp* CAlchemyMgr::SlotOf(CNIFWnd* pHost)
{
    return static_cast<CIFSlotWithHelpEx*>(pHost)->m_pSlot;
}

CIFSlotWithHelp* CAlchemyMgr::GetSlot(BYTE byIndex)
{
    return SlotOf((*m_pSlotHosts)[byIndex]);
}

CIFInventory* CAlchemyMgr::GetInventory()
{
    return g_pCGInterface->GetMainPopup()->GetInventory();
}

SItemRecord* CAlchemyMgr::GetInventoryRecord(int nSlot)
{
    return GetInventory()->GetItemAt(nSlot)->GetRefObjData();
}

void CAlchemyMgr::LoadSlotFrom(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource)
{
    CSOItem* pSourceItem = pSource->GetSlotObject();
    CSOItem item;
    item = *pSourceItem;
    item.SetQuantity(pSourceItem->GetOverlapCount());
    item.SetRefItemId(pSourceItem->GetRefItemId());

    pTarget->SetSlotObject(pSourceItem);
    pTarget->m_slotItem = item;
    pTarget->m_slotItem.SetRefItemId(item.GetRefItemId());
    pTarget->SetSourceSlot(pSource->GetSourceIndex());
    pTarget->SetPrimaryTextureName(pSource->m_primaryTextureName, 0, 0);
    pTarget->SetSubKind(pSource->GetSlotKind());
    pTarget->SetHelpTarget(pSource->GetHelpTargetId());
    pTarget->SetHelpKind(pSource->GetHelpKind());
    pSource->SetAlpha(255);
    OnSlotLoaded(pTarget);
}

void CAlchemyMgr::CollectLoadedSlots(bool bSkipFirst, bool bSkipPlaceholders)
{
    m_vecLoadedSlots.clear();
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    if ( bSkipFirst && it != m_pSlotHosts->end() )
        ++it;
    for ( ; it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->HasNoIcon() )
            continue;
        if ( bSkipPlaceholders && pSlot->m_primaryTextureName == s_szEmptySlotPicture )
            continue;
        m_vecLoadedSlots.push_back((BYTE)pSlot->GetSourceSlot());
    }
}

void CAlchemyMgr::ClearGauge()
{
    m_pGauge->m_fCurrent = 0.0f;
    m_pGauge->m_fTarget = 0.0f;
}

// 0x57A490
int CAlchemyMgr::TryLoadItem(CIFSlotWithHelp* pSource)
{
    if (!pSource || !pSource->GetSlotObject() || !pSource->GetSlotObject()->IsValid()
        || !pSource->GetSlotObject()->GetRefObjData() || !m_pSlotHosts)
        return 100;
    CIFSlotWithHelp* pTarget = FindTargetSlot(pSource);
    if ( !pTarget )
        return 100;

    int nError = ValidateItem(pSource, pTarget);
    if ( nError )
    {
        ShowValidationError(nError);
        return nError;
    }
    if ( !pSource )
        return 0;

    if ( pTarget == GetSlot(0) )
        ResetSlots();
    LoadSlotFrom(pTarget, pSource);
    return 0;
}

// --- base slots ---

// slot 55 (0x570400)
void CAlchemyMgr::SetStatusText(const LWString& strText)
{
    m_pHelpLabel->SetText(strText.c_str());
}

// slot 56 (0x56ED30)
BYTE CAlchemyMgr::SetProcessing(BYTE bProcessing)
{
    m_bProcessing = bProcessing;
    return bProcessing;
}

// slot 57 (0x570430)
void CAlchemyMgr::ShowValidationError(int nCode)
{
    const wchar_t* pszKey;
    switch ( nCode )
    {
    case 2:  pszKey = L"UIIT_MSG_ENCHANT_LOAD_RONDO1_FIRST_2";       break;
    case 3:  pszKey = L"UIIT_MSG_ENCHANT_NOT_LOAD_MATERIAL";         break;
    case 4:  pszKey = L"UIIT_MSG_ENCHANT_LOAD_RONDO2_FIRST_2";       break;
    case 5:  pszKey = L"UIIT_MSG_ENCHANT_NOT_LOAD_EQUIP";            break;
    case 6:  pszKey = L"UIIT_MSG_ENCHANT_LOAD_TABLET_FIRST";         break;
    case 7:  pszKey = L"UIIT_MSG_ENCHANT_LOAD_ELEMENT_FIRST";        break;
    case 8:  pszKey = L"UIIT_MSG_ENCHANT_LOAD_EQUIP_FIRST";          break;
    case 9:  pszKey = L"UIIT_MSG_REINFORCE_NOT_LOAD_INGREDIENT";     break;
    case 10: pszKey = L"UIIT_MSG_REINFORCERR_RECIPE_MISMATCH";       break;
    case 11: pszKey = L"UIIT_MSG_ENCHANT_NOT_LOAD_INGREDIENT2";      break;
    case 12: pszKey = L"UIIT_MSG_ENCHANT_EQUIPCLASS_MISMATCH";       break;
    case 13: pszKey = L"UIIT_STRGERR_CANNOT_BE_USED_TO_TARGET";      break;
    case 14: pszKey = L"UIIT_STT_NASRUN_EVENTNASRUN_NOT_UPGRADE";    break;
    case 15: pszKey = L"UIIT_MSG_REINFORCERR_RECIPE_NOT_LOADED";     break;
    case 16: pszKey = L"UIIT_MSG_REINFORCERR_RECIPE_LEVEL_MISMATCH"; break;
    case 17: pszKey = L"UIIT_MSG_REINFORCERR_ALREADY_DONE";          break;
    default:
        return;
    }
    g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(pszKey)->c_str());
}

// slot 58 (0x574330)
void CAlchemyMgr::RefreshLoadedItems()
{
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->HasNoIcon() || pSlot->m_primaryTextureName == s_szEmptySlotPicture )
            continue;
        CSOItem* pItem = pSlot->GetSlotObject();
        if ( pItem && pItem->GetOverlapCount() == 0 )
            ResetSlot(pSlot);
    }
}

// slot 59 (0x56EE20)
void CAlchemyMgr::ResetProgress()
{
    m_fLastTime = 0.0f;
    m_fElapsed = 0.0f;
    ClearGauge();
}

// slot 60 (0x56ED70)
bool CAlchemyMgr::UpdateProgress()
{
    if ( m_fLastTime == 0.0f )
        m_fLastTime = g_Game.GetServerTimeSeconds();
    float fNow = g_Game.GetServerTimeSeconds();
    m_fElapsed += fNow - m_fLastTime;
    float fFill = m_fElapsed / m_fDuration;
    m_fLastTime = fNow;
    m_pGauge->m_fCurrent = fFill;
    m_pGauge->m_fTarget = fFill;

    bool bComplete = IsProgressComplete();
    if ( bComplete )
    {
        m_fLastTime = 0.0f;
        m_fElapsed = 0.0f;
    }
    return bComplete;
}

// slot 61 (0x56EE50)
bool CAlchemyMgr::IsProgressComplete()
{
    return m_pGauge->m_fCurrent >= 1.0f;
}

// slot 62 (0x56EE70)
BYTE CAlchemyMgr::IsProcessing()
{
    return m_bProcessing;
}
