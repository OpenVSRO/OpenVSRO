#include "CAlchemyMgrReinforce.h"
#include "Client/CGlobalDataManager.h"         // g_GlobalDataManager
#include "Client/Item/CIFInventory.h"
#include "Client/Interface/Controls/CIFSlotWithHelp.h"
#include "Client/Interface/Controls/CNIFButton.h"
#include "Client/CTextStringManager.h"         // g_TextStringManager
#include "Client/Interface/CInterfaceNetSender.h"    // g_InterfaceNetSender
#include "Client/Object/TypeID.h"
#include "Client/Data/CItemData.h"             // SItemRecord
#include "Client/Data/MagicOptionData.h"       // SMagicOptionRecord
#include "Client/Data/SObjectDefinition.h"     // SplitToken

namespace
{
    const wchar_t* const s_szButtonText = L"UIIT_CTL_ALCHEMYBOX_BUTTON_STRENGTHENING";
    const wchar_t* const s_szItemTip    = L"UIIT_STT_ALCHEMYBOX_TIP_STRENGTHENING_ITEM_SLOT";
    const wchar_t* const s_szItemTip2   = L"UIIT_STT_ALCHEMYBOX_TIP_STRENGTHENING_ITEM_SLOT2";

    // The equipment degree of an item record ((degree byte - 1) / 3 + 1; the elixirs name it in
    // their first param).
    BYTE EquipmentClass(const SItemRecord* pRecord)
    {
        return (BYTE)((pRecord->byExt1D0 - 1) / 3 + 1);
    }

    // One of the four bytes of dw is by.
    bool DwordHasByte(DWORD dw, BYTE by)
    {
        for ( int i = 0; i < 4; ++i )
        {
            if ( (BYTE)(dw >> (8 * i)) == by )
                return true;
        }
        return false;
    }

    bool HasGroup(const LSet<LWString>::Type& groups, const wchar_t* pszGroup)
    {
        return groups.find(LWString(pszGroup)) != groups.end();
    }

    // The equipment (pItem, record pRecord) belongs to one of the item groups an ingredient may be
    // used on: the special group pszSpecialGroup of an item with a repair param, "weapon", "shield",
    // "armor" or the armor piece, "accessory" or the accessory piece, and (bAvatarArmlet) the
    // "avatar_special_armlet" of a 3/1/14 item. (Inlined twice in ValidateItem 0x578AC0.)
    bool MatchesItemGroups(const LSet<LWString>::Type& groups, CSOItem* pItem, const SItemRecord* pRecord,
                           const wchar_t* pszSpecialGroup, bool bAvatarArmlet)
    {
        STypeID type(pRecord->wTypeBits);
        if ( pItem->HasRepairParam() && HasGroup(groups, pszSpecialGroup) )
            return true;
        if ( pRecord->IsWeapon() && HasGroup(groups, L"weapon") )
            return true;
        if ( type.IsShield() && HasGroup(groups, L"shield") )
            return true;
        if ( type.IsArmor() )
        {
            if ( HasGroup(groups, L"armor") )
                return true;
            switch ( type.GetTID4() )
            {
            case 1: return HasGroup(groups, L"helm");
            case 2: return HasGroup(groups, L"shoulderguard");
            case 3: return HasGroup(groups, L"mail");
            case 4: return HasGroup(groups, L"pants");
            case 5: return HasGroup(groups, L"gauntlet");
            case 6: return HasGroup(groups, L"boots");
            default: return false;
            }
        }
        if ( type.IsAccessory() )
        {
            if ( HasGroup(groups, L"accessory") )
                return true;
            switch ( type.GetTID4() )
            {
            case 1: return HasGroup(groups, L"earring");
            case 2: return HasGroup(groups, L"necklace");
            case 3: return HasGroup(groups, L"ring");
            default: return false;
            }
        }
        if ( bAvatarArmlet && type.IsTypeId_3_1_14() )
            return HasGroup(groups, L"avatar_special_armlet");
        return false;
    }
}

// 0x575550
CAlchemyMgrReinforce::CAlchemyMgrReinforce()
{
    m_astrHelpKey[0] = L"UIIT_STT_ALCHEMYBOX_HELP_STRENGTHENING4";
    m_astrHelpKey[1] = L"UIIT_STT_ALCHEMYBOX_HELP_STRENGTHENING4";
    m_astrHelpKey[2] = L"UIIT_STT_ALCHEMYBOX_HELP_STRENGTHENING4";
    m_fEffectStep = 0.025f;
    m_fDuration = 3.0f;
}

// 0x5756E0
CAlchemyMgrReinforce::~CAlchemyMgrReinforce()
{
}

// 0x57A390
void CAlchemyMgrReinforce::UpdateEquipmentSnapshot()
{
    CIFSlotWithHelp* pEquipmentSlot = GetSlot(0);
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    CSOItem* pItem = pEquipmentSlot->GetSlotObject();
    if ( !pItem )
        return;
    m_snapshotItem = *pItem;
    m_snapshotItem.SetRefItemId(pItem->GetRefItemId());
    m_snapshotItem.SetVariance(pItem->GetVariance());
    m_snapshotItem.ApplyAllStatRolls(pItem->GetRefObjData()->wTypeBits);
    m_dwSnapshotOptLevel = m_snapshotItem.GetOptLevel();
    m_dwSnapshotDurability = m_snapshotItem.GetDurability();
    m_strIngredientParam = pIngredientSlot->GetSlotObject()->GetRefObjData()->astrParam[0];
}

// slot 38 (0x57A810): send the loaded slots with the request of the ingredient's kind, take the
// snapshot; the button becomes "cancel".
void CAlchemyMgrReinforce::StartOperation()
{
    CollectLoadedSlots(false, true);
    STypeID type(GetInventoryRecord(GetSlot(1)->GetSourceSlot())->wTypeBits);
    if ( type.IsTypeId_3_3_10_1() || type.IsTypeId_3_2_3_1() )
    {
        m_byReinforceKind = KIND_ELIXIR;
        g_InterfaceNetSender.SendReinforcement(&m_vecLoadedSlots, 3);
    }
    if ( type.IsTypeId_3_3_10_4() )
    {
        m_byReinforceKind = KIND_ELIXIR;
        g_InterfaceNetSender.SendReinforcement(&m_vecLoadedSlots, 8);
    }
    else if ( type.IsTypeId_3_3_11_2() )
    {
        m_byReinforceKind = KIND_MAGIC_STONE;
        g_InterfaceNetSender.SendStoneReinforcement(&m_vecLoadedSlots, 2);
    }
    else if ( type.IsTypeId_3_3_11_1() || type.IsTypeId_3_3_11_7() )
    {
        m_byReinforceKind = KIND_ATTRIBUTE_STONE;
        g_InterfaceNetSender.SendStoneReinforcement(&m_vecLoadedSlots, 1);
    }
    UpdateEquipmentSnapshot();
    m_pActionButton->SetText(g_TextStringManager.GetText(L"UIO_COMMON_CTL_CANCEL")->c_str());
    ClearGauge();
}

// slot 39 (0x577F20): the equipment slot empties the page; the ingredient slot also empties the
// powder slot.
void CAlchemyMgrReinforce::ResetSlot(CIFSlotWithHelp* pSlot)
{
    CIFSlotWithHelp* pEquipmentSlot = GetSlot(0);
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    CIFSlotWithHelp* pPowderSlot = GetSlot(2);
    if ( pSlot == pEquipmentSlot )
    {
        ResetSlots();
        return;
    }
    pSlot->ClearSlot();
    if ( pSlot == pIngredientSlot )
    {
        pSlot->SetTooltipText(g_TextStringManager.GetText(s_szItemTip));
        pPowderSlot->ClearSlot();
        pPowderSlot->SetPrimaryTextureName(LString(s_szEmptySlotPicture), 0, 0);
        pPowderSlot->SetFlag64(0);
        LWString strNoTooltip(L"");
        pPowderSlot->SetTooltipText(&strNoTooltip);
    }
    else
    {
        pSlot->SetTooltipText(g_TextStringManager.GetText(s_szItemTip2));
    }
}

// slot 40 (0x578090): cancel the reinforcement of the loaded ingredient's kind.
void CAlchemyMgrReinforce::SendCancelRequest()
{
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    if ( pIngredientSlot->HasNoIcon() )
        return;
    STypeID type(GetInventoryRecord(pIngredientSlot->GetSourceSlot())->wTypeBits);
    if ( type.IsTypeId_3_3_10_1() || type.IsTypeId_3_2_3_1() )
        m_byReinforceKind = KIND_ELIXIR;
    else if ( type.IsTypeId_3_3_11_2() )
        m_byReinforceKind = KIND_MAGIC_STONE;
    else if ( type.IsTypeId_3_3_11_1() || type.IsTypeId_3_3_11_7() )
        m_byReinforceKind = KIND_ATTRIBUTE_STONE;
    g_InterfaceNetSender.SendAlchemyCancel(m_byReinforceKind);
}

// slot 41 (0x5757A0): every slot empty with the empty-slot picture; the equipment slot without a
// picture and flagged, with its tooltip.
void CAlchemyMgrReinforce::ResetSlots()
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
    CIFSlotWithHelp* pEquipmentSlot = SlotOf(m_pSlotHosts->begin()->second);
    pEquipmentSlot->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_STRENGTHENING_EQUIPMENT_SLOT"));
    pEquipmentSlot->SetPrimaryTextureName(LString(""), 0, 0);
    pEquipmentSlot->SetFlag64(1);
}

// slot 42 (0x5708F0)
void CAlchemyMgrReinforce::InitializeOperation()
{
    ResetSlots();
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
    m_pActionButton->SetEnabled(false);
    m_pActionButton->SetStyle(0x80);
    m_pActionButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_STRENGTHENING_BUTTON"));
    ClearGauge();
    SetProcessing(0);
}

// slot 43 (0x578500): loaded equipment opens the ingredient slot; a loaded elixir the powder slot.
void CAlchemyMgrReinforce::OnSlotLoaded(CIFSlotWithHelp* pSlot)
{
    CIFSlotWithHelp* pEquipmentSlot = GetSlot(0);
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    CIFSlotWithHelp* pPowderSlot = GetSlot(2);
    if ( pSlot == pEquipmentSlot )
    {
        pIngredientSlot->SetPrimaryTextureName(LString(""), 0, 0);
        pIngredientSlot->SetFlag64(1);
        pIngredientSlot->SetTooltipText(g_TextStringManager.GetText(s_szItemTip));
    }
    else if ( pSlot == pIngredientSlot )
    {
        STypeID type(GetInventoryRecord(pSlot->GetSourceSlot())->wTypeBits);
        if ( type.IsTypeId_3_3_10_1() || type.IsTypeId_3_2_3_1() || type.IsTypeId_3_3_10_4() )
        {
            pPowderSlot->SetPrimaryTextureName(LString(""), 0, 0);
            pPowderSlot->SetFlag64(1);
            pPowderSlot->SetTooltipText(g_TextStringManager.GetText(s_szItemTip2));
        }
    }
}

// slot 44 (0x570990)
void CAlchemyMgrReinforce::SetIdleButtonText()
{
    m_pActionButton->SetText(g_TextStringManager.GetText(s_szButtonText)->c_str());
}

// slot 45 (0x56F090)
void CAlchemyMgrReinforce::OnOperationAnswer(int /*nParam*/)
{
    m_bPending = 0;
}

// slot 46 (0x56F0A0)
void CAlchemyMgrReinforce::ResetOperation()
{
    SetIdleButtonText();
    m_bPending = 0;
    ClearGauge();
}

// slot 47 (0x578190): over the equipment slot.
void CAlchemyMgrReinforce::UpdateEffectPosition()
{
    CIFSlotWithHelp* pSlot = GetSlot(0);
    POINT pt;
    pSlot->GetPosition(&pt);
    m_nEffectX = pt.x - 32;
    pSlot->GetPosition(&pt);
    m_nEffectY = pt.y - 32;
}

// slot 48 (0x56F0E0)
void CAlchemyMgrReinforce::CompleteOperation()
{
    RefreshLoadedItems();
}

// slot 49 (0x56F0F0)
void CAlchemyMgrReinforce::Activate()
{
    InitializeOperation();
}

// slot 50 (0x578670): equipment and ingredient loaded.
bool CAlchemyMgrReinforce::CanStart()
{
    CIFSlotWithHelp* pEquipmentSlot = GetSlot(0);
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    return !pEquipmentSlot->HasNoIcon() && !pIngredientSlot->HasNoIcon();
}

// slot 51 (0x56F0D0)
BYTE CAlchemyMgrReinforce::IsPending()
{
    return 0;
}

// slot 52 (0x578AC0): the codes of ShowValidationError:
//  equipment slot: equipment that is no job suit (3/1/7), avatar item (3/1/13) or 3/1/6/16 weapon (8);
//    a 3/1/14 item needs its param 1 (14).
//  powder slot: only with an elixir loaded (9), a 3/3/10/2 powder of the equipment's class (11).
//  ingredient slot: an elixir 3/3/10/1, 3/2/3/1 (with an amount) or 3/3/10/4 of at least the
//    equipment's class whose first / fifth param bytes list the equipment's TypeID3 (10); a 3/3/10/4
//    elixir not on advanced equipment (17) and of the equipment's rarity class (10), or too low (16);
//    a magic stone 3/3/11/2 / attribute stone 3/3/11/1, 3/3/11/7 of the equipment's class (12) whose
//    item groups include the equipment (13); anything else (9).
int CAlchemyMgrReinforce::ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget)
{
    CIFSlotWithHelp* pEquipmentSlot = GetSlot(0);
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    CIFSlotWithHelp* pPowderSlot = GetSlot(2);
    CIFInventory* pInventory = GetInventory();
    CSOItem* pSourceItem = pInventory->GetItemAt(pSource->GetSourceIndex());
    SItemRecord* pRecord = pSourceItem->GetRefObjData();
    STypeID type(pRecord->wTypeBits);

    if ( pTarget == pEquipmentSlot )
    {
        if ( pTarget->HasNoIcon() )
        {
            if ( !pRecord->IsEquipment() || type.IsTypeId_3_1_7() || type.IsTypeId_3_1_13()
              || type.IsTypeId_3_1_6_16() )
                return 8;
            if ( type.IsTypeId_3_1_14() && !pRecord->adwParamType[1] )
                return 14;
        }
        return 0;
    }

    if ( pTarget != pIngredientSlot )
    {
        if ( pTarget == pPowderSlot )
        {
            SItemRecord* pEquipmentRecord = GetInventoryRecord(pEquipmentSlot->GetSourceSlot());
            STypeID ingredientType(GetInventoryRecord(pIngredientSlot->GetSourceSlot())->wTypeBits);
            if ( !ingredientType.IsTypeId_3_3_10_1() && !ingredientType.IsTypeId_3_2_3_1() )
                return 9;
            if ( !type.IsTypeId_3_3_10_2() )
                return 11;
            if ( pRecord->adwParamType[0] != EquipmentClass(pEquipmentRecord) )
                return 11;
        }
        return 0;
    }

    CSOItem* pEquipmentItem = pInventory->GetItemAt(pEquipmentSlot->GetSourceSlot());
    SItemRecord* pEquipmentRecord = pEquipmentItem->GetRefObjData();
    BYTE byEquipmentClass = EquipmentClass(pEquipmentRecord);

    bool bElixir = false;
    if ( type.IsTypeId_3_3_10_1() )
        bElixir = true;
    else if ( type.IsTypeId_3_2_3_1() && pSourceItem->m_dwGoldAmount != 0 && pSourceItem->m_dwGoldAmount != (DWORD)-1 )
        bElixir = true;
    else if ( type.IsTypeId_3_3_10_4() && pRecord->byExt1D0 >= byEquipmentClass )
        bElixir = true;

    if ( bElixir )
    {
        // (Unreachable in practice: a 3/2/3/1 elixir without an amount does not get here.)
        if ( type.IsTypeId_3_2_3_1() && ( pSourceItem->m_dwGoldAmount == 0 || pSourceItem->m_dwGoldAmount == (DWORD)-1 ) )
            return 15;
        BYTE byTid3 = STypeID(pEquipmentRecord->wTypeBits).GetTID3();
        if ( !DwordHasByte(pRecord->adwParamType[0], byTid3) && !DwordHasByte(pRecord->adwParamType[4], byTid3) )
            return 10;
        if ( type.IsTypeId_3_3_10_4() )
        {
            if ( pEquipmentItem->m_byAdvancedLevel )
                return 17;
            if ( CSOItem::IsRarity2Or6(pRecord) != CSOItem::IsRarity2Or6(pEquipmentRecord) )
                return 10;
        }
        return 0;
    }

    if ( type.IsTypeId_3_3_11_2() )
    {
        // The magic stone: its fourth param lists the item groups it may be used on.
        if ( pRecord->adwParamType[0] != byEquipmentClass )
            return 12;
        LSet<LWString>::Type groups;
        LWString strGroup;
        size_t nPos = 0;
        while ( SplitToken(pRecord->astrParam[3], &strGroup, L",", &nPos) )
            groups.insert(strGroup);
        return MatchesItemGroups(groups, pEquipmentItem, pEquipmentRecord, L"weapon", false) ? 0 : 13;
    }

    if ( type.IsTypeId_3_3_11_1() || type.IsTypeId_3_3_11_7() )
    {
        // The attribute stone: the item groups of its magic option (the first param); the repair
        // option only goes on "honor" items.
        if ( pRecord->adwParamType[0] != byEquipmentClass )
            return 12;
        SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOptionByName(pRecord->astrParam[0]);
        LSet<LWString>::Type groups;
        for ( int i = 0; i < 10; ++i )
        {
            if ( pOption )
                groups.insert(pOption->astrAvailItemGroup[i]);
        }
        // BUG(CL-1948): the original reads the option's name without checking that the option exists
        // (a NULL record for an unknown first param).
        if ( pOption && pOption->strMOptName128 == L"MATTR_REPAIR" )
        {
            groups.clear();
            groups.insert(LWString(L"honor"));
        }
        return MatchesItemGroups(groups, pEquipmentItem, pEquipmentRecord, L"honor", true) ? 0 : 13;
    }

    if ( !type.IsTypeId_3_3_10_4() )
        return 9;
    // A 3/3/10/4 elixir below the equipment's class.
    return 16;
}

// slot 53 (0x5786E0): with an ingredient loaded key 2; else key 0 (equipment loaded) or key 1.
LWString* CAlchemyMgrReinforce::GetStatusText()
{
    CIFSlotWithHelp* pIngredientSlot = GetSlot(1);
    if ( !pIngredientSlot->HasNoIcon() && pIngredientSlot->m_primaryTextureName != s_szEmptySlotPicture )
        return &m_astrHelpKey[2];
    if ( GetSlot(0)->HasNoIcon() )
        m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[1])->c_str();
    else
        m_strStatusText = g_TextStringManager.GetText(m_astrHelpKey[0])->c_str();
    return &m_strStatusText;
}

// slot 54 (0x5781F0): equipment (not 3/1/7, 3/1/13) goes into slot 0; an elixir or stone into slot 1
// and a powder into slot 2 once the slots before are loaded; else the first empty slot.
CIFSlotWithHelp* CAlchemyMgrReinforce::FindTargetSlot(CIFSlotWithHelp* pSource)
{
    SItemRecord* pRecord = GetInventoryRecord(pSource->GetSourceIndex());
    STypeID type(pRecord->wTypeBits);
    if ( pRecord->IsEquipment() && type.GetTID3() != 7 && type.GetTID3() != 13 )
        return GetSlot(0);

    if ( type.IsTypeId_3_3_10_1() || type.IsTypeId_3_2_3_1() || type.IsTypeId_3_3_10_4()
      || type.IsTypeId_3_3_11_2() || type.IsTypeId_3_3_11_1() || type.IsTypeId_3_3_11_7() )
    {
        if ( !GetSlot(0)->HasNoIcon() )
            return GetSlot(1);
    }
    else if ( type.IsTypeId_3_3_10_2() )
    {
        if ( !GetSlot(0)->HasNoIcon() && !GetSlot(1)->HasNoIcon() )
            return GetSlot(2);
    }

    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_pSlotHosts->begin(); it != m_pSlotHosts->end(); ++it )
    {
        CIFSlotWithHelp* pSlot = SlotOf(it->second);
        if ( pSlot->HasNoIcon() )
            return pSlot;
    }
    return NULL;
}
