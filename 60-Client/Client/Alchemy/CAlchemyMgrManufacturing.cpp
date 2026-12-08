#include "CAlchemyMgrManufacturing.h"
#include "Client/CGlobalDataManager.h"         // g_GlobalDataManager
#include "Client/Item/CIFInventory.h"
#include "Client/Interface/Controls/CIFSlotWithHelp.h"
#include "Client/Interface/Controls/CNIFButton.h"
#include "Client/Item/CSOItem.h"
#include "Client/CTextStringManager.h"         // g_TextStringManager
#include "Client/Interface/CInterfaceNetSender.h"    // g_InterfaceNetSender
#include "Client/Object/TypeID.h"
#include "Client/Data/CItemData.h"             // SItemRecord, SItemReferenceEntry
#include "Client/Util/WStringFormat.h"               // FormatWString (0x653A20)


namespace
{
    const wchar_t* const s_szButtonText  = L"UIIT_CTL_ALCHEMYBOX_BUTTON_MANUFACTURING";
    const wchar_t* const s_szElementTip  = L"UIIT_STT_ALCHEMYBOX_TIP_MANUFACTURING_ELEMENT_SLOT";
}

// 0x574E40
CAlchemyMgrManufacturing::CAlchemyMgrManufacturing()
{
    m_astrHelpKey[0] = L"UIIT_STT_ALCHEMYBOX_HELP_MANUFACTURING_2";
    m_astrHelpKey[1] = L"UIIT_STT_ALCHEMYBOX_HELP_MANUFACTURING_1";
    m_astrHelpKey[2] = L"";
    m_fEffectStep = 0.12f;
    m_fDuration = 0.5f;
}

// 0x574FD0
CAlchemyMgrManufacturing::~CAlchemyMgrManufacturing()
{
}

// slot 38 (0x577630)
void CAlchemyMgrManufacturing::StartOperation()
{
    CollectLoadedSlots(false, false);
    g_InterfaceNetSender.SendManufacturing(2, &m_vecLoadedSlots);
    m_pActionButton->SetEnabled(false);
    ClearGauge();
}

// slot 39 (0x577730): the tablet slot empties the page; an element slot only itself.
void CAlchemyMgrManufacturing::ResetSlot(CIFSlotWithHelp* pSlot)
{
    if ( pSlot == GetSlot(0) )
    {
        ResetSlots();
        return;
    }
    pSlot->ClearSlot();
    pSlot->SetTooltipText(g_TextStringManager.GetText(s_szElementTip));
}

// slot 40 (0x56F010): nothing to cancel.
void CAlchemyMgrManufacturing::SendCancelRequest()
{
}

// slot 41 (0x575060): every slot empty with the empty-slot picture; the tablet slot without a picture
// and flagged, with its tooltip.
void CAlchemyMgrManufacturing::ResetSlots()
{
    LWString strNoTooltip;
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        pSlot->ClearSlot();
        pSlot->SetPrimaryTextureName(LString(s_szEmptySlotPicture), 0, 0);
        pSlot->SetFlag64(0);
        pSlot->SetTooltipText(&strNoTooltip);
    }
    CIFSlotWithHelp* pTabletSlot = SlotOf(m_pSlotHosts->begin()->second);
    pTabletSlot->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_MANUFACTURING_MAIN_SLOT"));
    pTabletSlot->SetPrimaryTextureName(LString(""), 0, 0);
    pTabletSlot->SetFlag64(1);
}

// slot 42 (0x570800)
void CAlchemyMgrManufacturing::InitializeOperation()
{
    ResetSlots();
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
    m_pActionButton->SetEnabled(false);
    m_pActionButton->SetStyle(0x80);
    m_pActionButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_MANUFACTURING_BUTTON"));
    ClearGauge();
    SetProcessing(0);
}

// slot 43 (0x577A80): a loaded tablet opens the element slots.
void CAlchemyMgrManufacturing::OnSlotLoaded(CIFSlotWithHelp* pSlot)
{
    if ( pSlot != GetSlot(0) )
        return;
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pElementSlot = SlotOf(it->second);
        pElementSlot->SetPrimaryTextureName(LString(""), 0, 0);
        pElementSlot->SetFlag64(1);
        pElementSlot->SetTooltipText(g_TextStringManager.GetText(s_szElementTip));
    }
}

// slot 44 (0x5708A0)
void CAlchemyMgrManufacturing::SetIdleButtonText()
{
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
}

// slot 45 (0x56F020)
void CAlchemyMgrManufacturing::OnOperationAnswer(int /*nParam*/)
{
    m_bPending = 0;
}

// slot 46 (0x56F030)
void CAlchemyMgrManufacturing::ResetOperation()
{
    SetIdleButtonText();
    m_bPending = 0;
    ClearGauge();
}

// slot 47 (0x577790): over the tablet slot.
void CAlchemyMgrManufacturing::UpdateEffectPosition()
{
    CIFSlotWithHelp* pSlot = GetSlot(0);
    POINT pt;
    pSlot->GetPosition(&pt);
    m_nEffectX = pt.x - 32;
    pSlot->GetPosition(&pt);
    m_nEffectY = pt.y - 32;
}

// slot 48 (0x56F070)
void CAlchemyMgrManufacturing::CompleteOperation()
{
    RefreshLoadedItems();
}

// slot 49 (0x56F080)
void CAlchemyMgrManufacturing::Activate()
{
    InitializeOperation();
}

// slot 50 (0x575220, index HasRequiredElements): every slot loaded and each of the tablet's elements
// loaded in the count it requires.
bool CAlchemyMgrManufacturing::CanStart()
{
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        if ( SlotOf(it->second)->HasNoIcon() )
            return false;
    }

    // BUG(CL-1946): the original leaves the loaded counts uninitialised; an element without a
    // loaded slot compares a stack garbage value. They start at 0 here.
    DWORD adwLoaded[ELEMENT_COUNT] = { 0, 0, 0, 0 };
    CIFInventory* pInventory = GetInventory();
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        CSOItem* pItem = pInventory->GetItemAt(SlotOf(it->second)->GetSourceSlot());
        SItemRecord* pRecord = pItem->GetRefObjData();
        for ( int i = 0; i < ELEMENT_COUNT; ++i )
        {
            if ( pRecord->strNameStrID == m_astrElementNames[i] )
                adwLoaded[i] = pItem->GetOverlapCount();
        }
    }
    for ( int i = 0; i < ELEMENT_COUNT; ++i )
    {
        if ( adwLoaded[i] < m_adwElementCounts[i] )
            return false;
    }
    return true;
}

// slot 51 (0x56F060)
BYTE CAlchemyMgrManufacturing::IsPending()
{
    return m_bPending;
}

// slot 52 (0x577520): slot 0 takes a tablet (6); the element slots an element (3/3/11/5) that is one of
// the four params of the loaded tablet (7).
int CAlchemyMgrManufacturing::ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget)
{
    CIFSlotWithHelp* pTabletSlot = GetSlot(0);
    SItemRecord* pRecord = GetInventoryRecord(pSource->GetSourceIndex());
    if ( pTarget == pTabletSlot )
    {
        if ( pTarget->HasNoIcon() && !STypeID(pRecord->wTypeBits).IsTypeId_3_3_11_3() )
            return 6;
        return 0;
    }

    SItemRecord* pTabletRecord = GetInventoryRecord(pTabletSlot->GetSourceSlot());
    if ( !STypeID(pRecord->wTypeBits).IsTypeId_3_3_11_5() )
        return 7;
    for ( int i = 0; i < ELEMENT_COUNT; ++i )
    {
        if ( pRecord->strCodeName == pTabletRecord->astrParam[i] )
            return 0;
    }
    return 7;
}

// slot 53 (0x577B90): without a tablet key 1; else the element names and counts of the tablet are
// read from its special-item references and key 0 is formatted with the four (name, count) pairs.
LWString* CAlchemyMgrManufacturing::GetStatusText()
{
    CIFSlotWithHelp* pTabletSlot = GetSlot(0);
    if ( pTabletSlot->HasNoIcon() )
    {
        m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[1])->c_str();
        return &m_strStatusText;
    }

    CSOItem* pTablet = GetInventory()->GetItemAt(pTabletSlot->GetSourceSlot());
    LVector<SItemReferenceEntry>::Type* pRefs = pTablet->GetRefObjData()->pSpecialItemRefs;
    for ( LVector<SItemReferenceEntry>::Type::iterator it = pRefs->begin(); it != pRefs->end(); ++it )
    {
        // BUG(CL-1947): the original walks all five ids of an entry, so an element at index 4 writes
        // one name and one count past the four-element arrays (over m_adwElementCounts and the end of
        // the object). Only the four that fit are stored here.
        for ( int i = 0; i < ELEMENT_COUNT; ++i )
        {
            DWORD dwRefId = it->adwRefObjIds[i];
            if ( !dwRefId )
                continue;
            SItemRecord* pElement = g_GlobalDataManager.GetItemData(dwRefId);
            if ( !STypeID(pElement->wTypeBits).IsTypeId_3_3_11_5() )
                continue;
            m_astrElementNames[i] = pElement->strNameStrID.c_str();
            m_adwElementCounts[i] = pTablet->GetRefObjData()->adwParamType[i];
        }
    }

    const wchar_t* pszName3 = g_TextStringManager.GetText(m_astrElementNames[3].c_str())->c_str();
    const wchar_t* pszName2 = g_TextStringManager.GetText(m_astrElementNames[2].c_str())->c_str();
    const wchar_t* pszName1 = g_TextStringManager.GetText(m_astrElementNames[1].c_str())->c_str();
    const wchar_t* pszName0 = g_TextStringManager.GetText(m_astrElementNames[0].c_str())->c_str();
    LWString strText;
    FormatWString(&strText, g_TextStringManager.GetText(m_astrHelpKey[0].c_str())->c_str(),
                  pszName0, m_adwElementCounts[0], pszName1, m_adwElementCounts[1],
                  pszName2, m_adwElementCounts[2], pszName3, m_adwElementCounts[3]);
    m_strStatusText = strText;
    return &m_strStatusText;
}

// slot 54 (0x5777F0): a tablet goes into slot 0; an element onto the slot already holding the same
// element (when a tablet is loaded), else the first empty slot, else the last slot.
CIFSlotWithHelp* CAlchemyMgrManufacturing::FindTargetSlot(CIFSlotWithHelp* pSource)
{
    SItemRecord* pRecord = GetInventoryRecord(pSource->GetSourceIndex());
    STypeID type(pRecord->wTypeBits);
    if ( type.IsTypeId_3_3_11_3() )
        return GetSlot(0);

    if ( type.IsTypeId_3_3_11_5() && !GetSlot(0)->HasNoIcon() )
    {
        for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
        {
            CIFSlotWithHelp* pSlot = SlotOf(it->second);
            if ( pSlot->HasNoIcon() )
                continue;
            if ( pRecord->strCodeName == GetInventoryRecord(pSlot->GetSourceSlot())->strCodeName )
                return pSlot;
        }
    }

    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->HasNoIcon() )
            return pSlot;
    }
    LMap<BYTE, CNIFWnd*>::Type::iterator last = m_pSlotHosts->end();
    --last;
    return SlotOf(last->second);
}
