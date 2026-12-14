#include "ChildBindOptWindow.h"

#include <commctrl.h>

#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "RefDataMgr.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// 0x10013180
UD_BIND_OPTION::UD_BIND_OPTION()
    : bySlot(0), byOptType(0), dwOptID(0), byOptLvl(0), dwOptValue(0), dwParam1(0), dwParam2(0)
{
}

// Controls of the dialog 118.
enum
{
    CBO_OK_ALIAS    = 1135,     // no such control: a second "OK" handler that never fires
    CBO_COPY        = 1136,     // "CopyToClipboard"
    CBO_LIST        = 1140,
};

// 0x10001000
CChildBindOptWindow::CChildBindOptWindow()
{
    m_dwParam = 118;
    m_nColumn = 6;
}

// 0x10001080
CChildBindOptWindow::~CChildBindOptWindow()
{
}

// 0x100143F0: BYTE type, BYTE slot, DWORD ID, BYTE level, DWORD value, DWORD, DWORD; then the
// name: the skill's (socket) or the item's code (upper reinforce) with its level.
void CChildBindOptWindow::ReadBindOption(CMassiveMsg* pMassive, UD_BIND_OPTION* pOption)
{
    UserDataReadBytes(*pMassive, &pOption->byOptType, 1);
    UserDataReadBytes(*pMassive, &pOption->bySlot, 1);
    UserDataReadBytes(*pMassive, &pOption->dwOptID, 4);
    UserDataReadBytes(*pMassive, &pOption->byOptLvl, 1);
    UserDataReadBytes(*pMassive, &pOption->dwOptValue, 4);
    UserDataReadBytes(*pMassive, &pOption->dwParam1, 4);
    UserDataReadBytes(*pMassive, &pOption->dwParam2, 4);
    switch (pOption->byOptType)
    {
    case 1:
    {
        pOption->strOptType = "Socket";
        CRefDataMgr* pMgr = GetRefDataMgr();
        RefSkill* pSkill = pMgr ? pMgr->FindSkill(pOption->dwOptID) : NULL;
        if (pSkill)
        {
            // The UI name unless it is the placeholder "xxx".
            pOption->strOptName = (pSkill->m_strUI_SkillName.compare("xxx") == 0)
                                      ? pSkill->m_strBasic_Name : pSkill->m_strUI_SkillName;
            pOption->byOptLvl = pSkill->m_byBasic_Level;
        }
        else
        {
            pOption->strOptName = "empty socket";
        }
        break;
    }
    case 2:
    {
        pOption->strOptType = "Upper Reinforce";
        CRefDataMgr* pMgr = GetRefDataMgr();
        RefObjItem* pItem = pMgr ? pMgr->FindItem(pOption->dwOptID) : NULL;
        if (pItem)
        {
            pOption->strOptName = pItem->m_strNameStrID128;
            pOption->byOptLvl = pItem->m_byItemClass;
        }
        else
        {
            SMLog(SM_LOG_FATAL, "^2Can not find Upper reinforce code name!!! (Item ID : %d)^0",
                  pOption->dwOptID);
        }
        break;
    }
    }
}

// 0x10014530
LRESULT CChildBindOptWindow::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    m_hList = GetItem(CBO_LIST);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    // The virtual handlers (vcall thunks 0x10015A00, 0x10015A10, 0x100159F0).
    InsertMsgHandler(WM_SIZE, &CChildBindOptWindow::OnSize);
    InsertCommandHandler(CBO_OK_ALIAS, &CChildBindOptWindow::OnOK);
    InsertCommandHandler(CBO_COPY, &CChildBindOptWindow::OnCopy);
    AddAnchor(m_hList, 0xF);
    ListView_InsertColumnA_2(m_hList, 0, "BindType", 100, 0);
    ListView_InsertColumnA_2(m_hList, 1, "Slot", 50, 0);
    ListView_InsertColumnA_2(m_hList, 2, "BindOptName", 200, 0);
    ListView_InsertColumnA_2(m_hList, 3, "BindOptLv", 100, 0);
    ListView_InsertColumnA_2(m_hList, 4, "BindOptValue", 100, 0);
    ListView_InsertColumnA_2(m_hList, 5, "Description", 200, 0);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_HEADERDRAGDROP | LVS_EX_FULLROWSELECT);
    UpdateList();
    return 0;
}

// 0x10014650: type, slot, name, level and value of every option ("Description" stays empty).
void CChildBindOptWindow::UpdateList()
{
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    int nCount = (int)m_vecOption.size();
    m_vecOption.resize(nCount);
    for (int i = 0; i < nCount; ++i)
    {
        UD_BIND_OPTION* pOption = &m_vecOption[i];
        int nItem = (int)ListView_AppendItemText(m_hList, pOption->strOptName.c_str(),
                                                 (LPARAM)pOption);
        ListView_SetItemTextF(m_hList, nItem, 0, "%s", pOption->strOptType.c_str());
        ListView_SetItemTextF(m_hList, nItem, 1, "%d", pOption->bySlot);
        ListView_SetItemTextF(m_hList, nItem, 2, "%s", pOption->strOptName.c_str());
        ListView_SetItemTextF(m_hList, nItem, 3, "%d", pOption->byOptLvl);
        ListView_SetItemTextF(m_hList, nItem, 4, "%d", pOption->dwOptValue);
    }
    SMLog(SM_LOG_NOTIFY, "^4%d exists^0", nCount);
}

// 0x10014820
void CChildBindOptWindow::ReadBindOptions(CMassiveMsg* pMassive)
{
    WORD wCount;
    UserDataReadBytes(*pMassive, &wCount, 2);
    m_vecOption.resize(wCount);
    for (int i = 0; i < wCount; ++i)
        ReadBindOption(pMassive, &m_vecOption[i]);
}

// 0x100148F0
LRESULT CChildBindOptWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10014900
LRESULT CChildBindOptWindow::OnCopy(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    // m_nColumn is the 6 of the constructor (the original leaves it uninitialized).
    ListView_CopyAllToClipboard(m_hList, m_nColumn);
    SMLog(SM_LOG_NOTIFY, "Log data copy to clipboard");
    return 0;
}

// 0x10014930
LRESULT CChildBindOptWindow::OnOK(WPARAM wParam, LPARAM lParam)
{
    m_vecOption.clear();
    return CWin32Dialog::OnOK(wParam, lParam);
}
