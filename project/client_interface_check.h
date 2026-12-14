#pragma once

#include "CIFExchange.h"
#include "CNIFAlchemySubWnd.h"
#include "CNIFGauge.h"
#include "SNIFSilkCaptionHostView.h"
#include "CNGFontCharManager.h"
#include "CIFEquipment.h"
#include "CIFEquipSkillSlotWnd.h"
#include "CIFPartyJoinProgress.h"
#include "TypeID.h"

inline int RunClientInterfaceCheck()
{
    const int exchangeResult = CIFExchange::RunContractCheck();
    if (exchangeResult)
        return exchangeResult;
    {
        const LWString requester(L"Applicant");
        const LWString master(L"Leader");
        if (CIFPartyJoinProgress::FormatPartyMatchMessage(L"Hey [%s]! You [%s] want to join.", requester, master)
            != L"Hey [Leader]! You [Applicant] want to join."
            || CIFPartyJoinProgress::FormatPartyMatchMessage(L"[%s] is waiting.", requester, master)
            != L"[Applicant] is waiting.")
            return 14;
    }
    {
        CIFEquipment equipment;
        CSOItem empty;
        if (equipment.GetAvatarSlotItem(-1) || equipment.GetAvatarSlotItem(CIFEquipment::AVATAR_SLOT_COUNT))
            return 10;
        if (equipment.GetAvatarSlotIndex(STypeID(0,3,1,13,4).wValue) != 3
            || equipment.GetAvatarSlotIndex(STypeID(0,3,1,14,1).wValue) != 4
            || equipment.GetAvatarSlotIndex(STypeID(0,3,1,13,5).wValue) != 0xFF)
            return 11;
        // A Devil Spirit can occupy any storage slot while its display slot remains four.
        for (int slot = 0; slot < CIFEquipment::AVATAR_SLOT_COUNT; ++slot)
            if (equipment.GetAvatarItemIndex(equipment.GetAvatarSlotItem(slot)) != slot)
                return 12;
        if (equipment.GetAvatarItemIndex(&empty) != -1 || equipment.GetAvatarItemIndex(NULL) != -1)
            return 13;
        equipment.SetAvatarSlotItem(CIFEquipment::AVATAR_SLOT_COUNT, &empty);
        equipment.SetAvatarSlotItem(0, &empty);
        CIFEquipSkillSlotWnd skills;
        skills.SetSkill(1, CIFEquipSkillSlotWnd::SKILL_SLOT_COUNT);
    }
    int result = 0;
    g_NGFontCharManager.m_fonts.push_back(NULL);
    {
        CIFWnd caption;
        SNIFSilkCaptionHostView host;
        CNIFGauge gauge;
        CNIFAlchemySubWnd page;
        host.pCaption = &caption;
        host.m_nControlId = 18;
        gauge.m_nControlId = 21;
        page.AppendChildReference(&host);
        page.AppendChildReference(&gauge);
        page.OnBindControls(NULL, NULL);
        if (page.m_pHelpLabel != &caption || page.m_pGauge != &gauge)
            result = 5;
        else
            page.SetHelpText(LWString(L""));
        page.RemoveChildReference(&host);
        page.RemoveChildReference(&gauge);
    }
    g_NGFontCharManager.m_fonts.clear();
    return result;
}
