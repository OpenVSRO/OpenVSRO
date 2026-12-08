#include "CAlchemyMgrDecompEquipment.h"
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
    const wchar_t* const s_szButtonText    = L"UIIT_CTL_ALCHEMYBOX_BUTTON_DISMANTLING";
    const wchar_t* const s_szEquipmentTip  = L"UIIT_STT_ALCHEMYBOX_TIP_DISMANTLING_EQUIPMENT_SLOT";
}

// 0x5749C0
CAlchemyMgrDecompEquipment::CAlchemyMgrDecompEquipment()
{
    m_astrHelpKey[0] = L"UIIT_STT_ALCHEMYBOX_HELP_DISMANTLING_2";
    m_astrHelpKey[1] = L"UIIT_STT_ALCHEMYBOX_HELP_DISMANTLING_3";
    m_astrHelpKey[2] = L"UIIT_STT_ALCHEMYBOX_HELP_DISMANTLING_1";
    m_fEffectStep = 0.12f;
    m_fDuration = 0.5f;
}

// 0x574B30
CAlchemyMgrDecompEquipment::~CAlchemyMgrDecompEquipment()
{
}

// 0x577240
int CAlchemyMgrDecompEquipment::CalculateRequiredRondo()
{
    CIFSlotWithHelp* pSlot = GetSlot(1);
    if ( pSlot->HasNoIcon() )
        return 0;
    return (int)(pSlot->GetSlotObject()->GetRefObjData()->qwPrice / 20000 + 1);
}

// 0x57A180
void CAlchemyMgrDecompEquipment::LoadRondo()
{
    if ( !CountRondo02Items() )
        return;
    CIFSlotWithHelp* pTarget = SlotOf(m_pSlotHosts->begin()->second);
    pTarget->ClearSlot();
    CIFSlotWithHelp* pSource = FindRondo02Slot();
    if ( pSource && pTarget )
        LoadSlotFrom(pTarget, pSource);
}

// slot 38 (0x5770B0)
void CAlchemyMgrDecompEquipment::StartOperation()
{
    CollectLoadedSlots(true, true);
    g_InterfaceNetSender.SendEquipmentDecomposition(&m_vecLoadedSlots);
    m_pActionButton->SetEnabled(false);
    ClearGauge();
}

// slot 39 (0x56EF60)
void CAlchemyMgrDecompEquipment::ResetSlot(CIFSlotWithHelp* pSlot)
{
    pSlot->ClearSlot();
    pSlot->SetTooltipText(g_TextStringManager.GetText(s_szEquipmentTip));
}

// slot 40 (0x56EF90): nothing to cancel.
void CAlchemyMgrDecompEquipment::SendCancelRequest()
{
}

// slot 41 (0x574C20): every slot empty with the empty-slot picture; slot 0 (rondo) and slot 1
// (equipment, with its tooltip) without a picture and flagged.
void CAlchemyMgrDecompEquipment::ResetSlots()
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
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    CIFSlotWithHelp* pRondoSlot = SlotOf(it->second);
    pRondoSlot->SetPrimaryTextureName(LString(""), 0, 0);
    pRondoSlot->SetFlag64(1);
    ++it;
    CIFSlotWithHelp* pEquipmentSlot = SlotOf(it->second);
    pEquipmentSlot->SetPrimaryTextureName(LString(""), 0, 0);
    pEquipmentSlot->SetTooltipText(g_TextStringManager.GetText(s_szEquipmentTip));
    pEquipmentSlot->SetFlag64(1);
}

// slot 42 (0x57A760)
void CAlchemyMgrDecompEquipment::InitializeOperation()
{
    ResetSlots();
    LoadRondo();
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
    m_pActionButton->SetEnabled(false);
    m_pActionButton->SetStyle(0x80);
    m_pActionButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_DISMANTLING_BUTTON"));
    ClearGauge();
    SetProcessing(0);
}

// slot 43 (0x56EFE0)
void CAlchemyMgrDecompEquipment::OnSlotLoaded(CIFSlotWithHelp* /*pSlot*/)
{
}

// slot 44 (0x5707B0)
void CAlchemyMgrDecompEquipment::SetIdleButtonText()
{
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
}

// slot 45 (0x574B70): refresh the loaded items; nothing pending.
void CAlchemyMgrDecompEquipment::OnOperationAnswer(int /*nParam*/)
{
    LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin();
    for ( ++it; it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->GetSlotObject() )
            pSlot->RefreshQuantityState();
    }
    m_bPending = 0;
}

// slot 46 (0x56EFA0)
void CAlchemyMgrDecompEquipment::ResetOperation()
{
    SetIdleButtonText();
    m_pActionButton->SetEnabled(false);
    m_bPending = 0;
    ClearGauge();
}

// slot 47 (0x5771E0): over the equipment slot.
void CAlchemyMgrDecompEquipment::UpdateEffectPosition()
{
    CIFSlotWithHelp* pSlot = GetSlot(1);
    POINT pt;
    pSlot->GetPosition(&pt);
    m_nEffectX = pt.x - 32;
    pSlot->GetPosition(&pt);
    m_nEffectY = pt.y - 32;
}

// slot 48 (0x57A370)
void CAlchemyMgrDecompEquipment::CompleteOperation()
{
    RefreshLoadedItems();
    LoadRondo();
}

// slot 49 (0x56F000)
void CAlchemyMgrDecompEquipment::Activate()
{
    InitializeOperation();
}

// slot 50 (0x577320): equipment loaded and enough rondos 02.
bool CAlchemyMgrDecompEquipment::CanStart()
{
    if ( GetSlot(1)->HasNoIcon() )
        return false;
    return (unsigned int)CountRondo02Items() >= (unsigned int)CalculateRequiredRondo();
}

// slot 51 (0x56EFF0)
BYTE CAlchemyMgrDecompEquipment::IsPending()
{
    return m_bPending;
}

// slot 52 (0x576EC0): slot 0 takes only a rondo 02 stack (4); the other slots equipment that is not a
// job suit (3/1/7) or avatar item (3/1/13) (5), each inventory stack once (1).
int CAlchemyMgrDecompEquipment::ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget)
{
    int nResult = 0;
    CIFSlotWithHelp* pMainSlot = GetSlot(0);
    SItemRecord* pRecord = GetInventoryRecord(pSource->GetSourceIndex());
    STypeID type(pRecord->wTypeBits);

    if ( pTarget == pMainSlot )
    {
        if ( pTarget->HasNoIcon()
          && ( !type.IsTypeId_3_3_11_6() || pRecord->strCodeName != L"ITEM_ETC_ARCHEMY_RONDO_02" ) )
            return 4;
        return nResult;
    }

    if ( !pRecord->IsEquipment() || type.IsTypeId_3_1_7() || type.IsTypeId_3_1_13() )
        return 5;
    // Every slot is compared (see CAlchemyMgrDecompAccessory::ValidateItem).
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        if ( SlotOf(it->second)->GetSourceSlot() == pSource->GetSourceIndex() )
            nResult = 1;
    }
    return nResult;
}

// slot 53 (0x577370): with equipment loaded: key 2 formatted with the rondo count and cost; else key
// 0 (rondo loaded) or key 1 (empty).
LWString* CAlchemyMgrDecompEquipment::GetStatusText()
{
    if ( GetSlot(1)->HasNoIcon() )
    {
        if ( GetSlot(0)->HasNoIcon() )
            m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[1])->c_str();
        else
            m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[0])->c_str();
        return &m_strStatusText;
    }
    int nRondo = CountRondo02Items();
    int nRequired = CalculateRequiredRondo();
    LWString strText;
    FormatWString(&strText, g_TextStringManager.GetText(m_astrHelpKey[2].c_str())->c_str(), nRondo, nRequired);
    m_strStatusText = strText;
    return &m_strStatusText;
}

// slot 54 (0x5772B0): slot 0 or 1 when empty, else slot 1.
CIFSlotWithHelp* CAlchemyMgrDecompEquipment::FindTargetSlot(CIFSlotWithHelp* /*pSource*/)
{
    for ( BYTE i = 0; i < 2; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->HasNoIcon() )
            return pSlot;
    }
    return GetSlot(1);
}
