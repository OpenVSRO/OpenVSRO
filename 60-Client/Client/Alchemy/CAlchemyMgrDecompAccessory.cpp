#include "CAlchemyMgrDecompAccessory.h"
#include "Client/Interface/Controls/CIFSlotWithHelp.h"
#include "Client/Interface/Controls/CNIFButton.h"
#include "Client/Item/CSOItem.h"
#include "Client/CTextStringManager.h"         // g_TextStringManager
#include "Client/Interface/CInterfaceNetSender.h"    // g_InterfaceNetSender
#include "Client/Object/TypeID.h"
#include "Client/Data/CItemData.h"             // SItemRecord
#include "Client/Util/WStringFormat.h"               // FormatWString (0x653A20)


namespace
{
    const wchar_t* const s_szButtonText = L"UIIT_CTL_ALCHEMYBOX_BUTTON_DISJOINTING_ALLSLOT";
    const wchar_t* const s_szSlotTip    = L"UIIT_STT_ALCHEMYBOX_TIP_DISJOINTING_BYPRODUCT_SLOT";
}

// 0x5743E0
CAlchemyMgrDecompAccessory::CAlchemyMgrDecompAccessory()
{
    m_astrHelpKey[0] = L"UIIT_STT_ALCHEMYBOX_HELP_DISJOINTING_2";
    m_astrHelpKey[1] = L"UIIT_STT_ALCHEMYBOX_HELP_DISJOINTING_3";
    m_astrHelpKey[2] = L"UIIT_STT_ALCHEMYBOX_HELP_DISJOINTING_1";
    m_nLoadedQuantity = 0;
    m_fEffectStep = 0.12f;
    m_bProcessing = 0;
    m_fDuration = 0.5f;
}

// 0x571920
CAlchemyMgrDecompAccessory::~CAlchemyMgrDecompAccessory()
{
}

// 0x574730
int CAlchemyMgrDecompAccessory::CalculateRequiredRondo()
{
    int nRequired = 0;
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->HasNoIcon() )
            continue;
        CSOItem* pItem = pSlot->GetSlotObject();
        nRequired += (int)(pItem->GetRefObjData()->qwPrice / 1000 + 1) * pItem->GetOverlapCount();
    }
    return nRequired;
}

// 0x579F70
void CAlchemyMgrDecompAccessory::LoadRondo()
{
    if ( !CountRondo01Items() )
        return;
    CIFSlotWithHelp* pTarget = SlotOf(m_pSlotHosts->begin()->second);
    pTarget->ClearSlot();
    CIFSlotWithHelp* pSource = FindRondo01Slot();
    if ( pSource && pTarget )
        LoadSlotFrom(pTarget, pSource);
}

// slot 38 (0x576B60): send the inventory slots of the loaded stones; the button becomes "cancel"
// while more than one stack is disjointed.
void CAlchemyMgrDecompAccessory::StartOperation()
{
    CollectLoadedSlots(true, false);
    g_InterfaceNetSender.SendAccessoryDecomposition(2, &m_vecLoadedSlots);
    if ( m_vecLoadedSlots.size() == 1 )
        m_pActionButton->SetEnabled(false);
    else if ( m_vecLoadedSlots.size() > 1 )
        m_pActionButton->SetText(g_TextStringManager.GetText(L"UIO_COMMON_CTL_CANCEL")->c_str());
    ClearGauge();
}

// slot 39 (0x56EE80)
void CAlchemyMgrDecompAccessory::ResetSlot(CIFSlotWithHelp* pSlot)
{
    pSlot->ClearSlot();
    pSlot->SetTooltipText(g_TextStringManager.GetText(s_szSlotTip));
}

// slot 40 (0x56EEB0)
void CAlchemyMgrDecompAccessory::SendCancelRequest()
{
    g_InterfaceNetSender.SendAccessoryDecomposition(1, NULL);
}

// slot 41 (0x574880)
void CAlchemyMgrDecompAccessory::ResetSlots()
{
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        pSlot->ClearSlot();
        pSlot->SetFlag64(1);
        pSlot->SetTooltipText(g_TextStringManager.GetText(s_szSlotTip));
    }
}

// slot 42 (0x57A6B0)
void CAlchemyMgrDecompAccessory::InitializeOperation()
{
    ResetSlots();
    LoadRondo();
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
    m_pActionButton->SetEnabled(false);
    m_pActionButton->SetStyle(0x80);
    m_pActionButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_DISJOINTING_ALLSLOT_BUTTON"));
    ClearGauge();
    SetProcessing(0);
}

// slot 43 (0x56EF00): nothing depends on a loaded slot.
void CAlchemyMgrDecompAccessory::OnSlotLoaded(CIFSlotWithHelp* /*pSlot*/)
{
}

// slot 44 (0x570760)
void CAlchemyMgrDecompAccessory::SetIdleButtonText()
{
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
}

// slot 45 (0x574560): remember the answer's quantity, refresh the loaded stones and total their
// stacks; with a single stack left the button is disabled.
void CAlchemyMgrDecompAccessory::OnOperationAnswer(int nParam)
{
    m_nAnswerQuantity = nParam;
    m_nLoadedQuantity = 0;
    int nLoaded = 0;
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        CSOItem* pItem = pSlot->GetSlotObject();
        if ( !pItem )
            continue;
        pSlot->RefreshQuantityState();
        m_nLoadedQuantity += pItem->GetOverlapCount();
        ++nLoaded;
    }
    if ( nLoaded == 1 )
    {
        m_pActionButton->SetEnabled(false);
        SetIdleButtonText();
    }
    ClearGauge();
}

// slot 46 (0x56EEC0)
void CAlchemyMgrDecompAccessory::ResetOperation()
{
    SetIdleButtonText();
    m_pActionButton->SetEnabled(false);
    m_bPending = 0;
    ClearGauge();
}

// slot 47 (0x574660): the effect plays over the first loaded stone (0, 0 without one).
void CAlchemyMgrDecompAccessory::UpdateEffectPosition()
{
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( !pSlot->HasNoIcon() )
        {
            POINT pt;
            pSlot->GetPosition(&pt);
            m_nEffectX = pt.x - 32;
            pSlot->GetPosition(&pt);
            m_nEffectY = pt.y - 32;
            return;
        }
        m_nEffectX = 0;
        m_nEffectY = 0;
    }
}

// slot 48 (0x57A160)
void CAlchemyMgrDecompAccessory::CompleteOperation()
{
    RefreshLoadedItems();
    LoadRondo();
}

// slot 49 (0x56EF50)
void CAlchemyMgrDecompAccessory::Activate()
{
    InitializeOperation();
}

// slot 50 (0x574910): enough rondos for the loaded stones, not running, and a stone loaded.
bool CAlchemyMgrDecompAccessory::CanStart()
{
    if ( (unsigned int)CountRondo01Items() < (unsigned int)CalculateRequiredRondo() )
        return false;
    if ( m_bProcessing == 1 )
        return false;
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        if ( !SlotOf(it->second)->HasNoIcon() )
            return true;
    }
    return false;
}

// slot 51 (0x56EF10): pending while the loaded stack total differs from the answered quantity.
BYTE CAlchemyMgrDecompAccessory::IsPending()
{
    m_bPending = ( m_nLoadedQuantity != m_nAnswerQuantity && m_nAnswerQuantity && m_nLoadedQuantity ) ? 1 : 0;
    return m_bPending;
}

// slot 52 (0x576980): slot 0 takes only a rondo stack (2); the other slots take 3/3/11/4 stones (3),
// each inventory stack once (1).
int CAlchemyMgrDecompAccessory::ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget)
{
    int nResult = 0;
    CIFSlotWithHelp* pMainSlot = GetSlot(0);
    SItemRecord* pRecord = GetInventoryRecord(pSource->GetSourceIndex());
    STypeID type(pRecord->wTypeBits);

    if ( pTarget == pMainSlot )
    {
        if ( pTarget->HasNoIcon() )
        {
            if ( !type.IsTypeId_3_3_11_6() )
                nResult = 2;
            if ( pRecord->strCodeName != L"ITEM_ETC_ARCHEMY_RONDO_01" )
                return 2;
        }
        return nResult;
    }

    if ( !type.IsTypeId_3_3_11_4() )
        return 3;
    // The original walks the slots up to the first empty one and then all of them again; every slot
    // is compared either way.
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        if ( SlotOf(it->second)->GetSourceSlot() == pSource->GetSourceIndex() )
            nResult = 1;
    }
    return nResult;
}

// slot 53 (0x576CC0): with a stone loaded: key 2 formatted with the rondo count and cost; else
// key 0 (rondo loaded) or key 1 (empty).
LWString* CAlchemyMgrDecompAccessory::GetStatusText()
{
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        if ( SlotOf(it->second)->HasNoIcon() )
            continue;
        int nRondo = CountRondo01Items();
        int nRequired = CalculateRequiredRondo();
        LWString strText;
        FormatWString(&strText, g_TextStringManager.GetText(m_astrHelpKey[2].c_str())->c_str(), nRondo, nRequired);
        m_strStatusText = strText;
        return &m_strStatusText;
    }
    if ( GetSlot(0)->HasNoIcon() )
        m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[1])->c_str();
    else
        m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[0])->c_str();
    return &m_strStatusText;
}

// slot 54 (0x574800): the first empty slot.
CIFSlotWithHelp* CAlchemyMgrDecompAccessory::FindTargetSlot(CIFSlotWithHelp* /*pSource*/)
{
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->HasNoIcon() )
            return pSlot;
    }
    return NULL;
}
