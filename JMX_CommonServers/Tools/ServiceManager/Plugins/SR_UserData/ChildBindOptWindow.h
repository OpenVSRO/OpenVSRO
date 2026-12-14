#pragma once

#include <string>
#include <vector>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// A binding option of an item (0x50 bytes): a row of the answer 0x8002 kind 18 (the shard's
// _BindingOptionWithItem: bOptType, nSlot, nOptID, nOptLvl, nOptValue, nParam1, nParam2) and the
// names the reference data give it.
struct UD_BIND_OPTION
{
    // 0x10013180 (compiled with the ITEM page): every field 0 and both strings empty.
    UD_BIND_OPTION();

    BYTE        bySlot;         // +0
    BYTE        byOptType;      // +1   1 socket (skill), 2 upper reinforce (item)
    DWORD       dwOptID;        // +4
    BYTE        byOptLvl;       // +8   replaced by the level of the reference record
    DWORD       dwOptValue;     // +C
    DWORD       dwParam1;       // +10
    DWORD       dwParam2;       // +14
    std::string strOptType;     // +18  "Socket" / "Upper Reinforce"
    std::string strOptName;     // +34  code name of the skill or item
};

C_ASSERT(FIELD_OFFSET(UD_BIND_OPTION, byOptLvl) == 8);
C_ASSERT(FIELD_OFFSET(UD_BIND_OPTION, dwParam2) == 0x14);
C_ASSERT(FIELD_OFFSET(UD_BIND_OPTION, strOptType) == 0x18);
C_ASSERT(FIELD_OFFSET(UD_BIND_OPTION, strOptName) == 0x34);
C_ASSERT(sizeof(UD_BIND_OPTION) == 0x50);

// Modal dialog "BindOptionList" (dialog 118, 0x94 bytes) that CMainWindow::OnCharDataAck builds on
// the stack for the answer 0x8002 kind 18: the binding options of an item in a list view.
// vftable 0x100A5D24, 20 slots: the destructor, OnInitDialog and OnOK are replaced, and two
// virtual handlers are added (18 OnSize, 19 OnCopy).
class CChildBindOptWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001000: template 118.
    CChildBindOptWindow();
    // 0x10001080 (scalar deleting destructor 0x10001100)
    virtual ~CChildBindOptWindow();

    // 0x10014530: the list (1140), the handlers, the columns and the rows.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);    // 2
    // 0x10014930: empties the options and ends the dialog.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);            // 3
    // 0x100148F0 WM_SIZE
    virtual LRESULT OnSize(WPARAM wParam, LPARAM lParam);          // 18
    // 0x10014900 "CopyToClipboard" (1136)
    virtual LRESULT OnCopy(WPARAM wParam, LPARAM lParam);          // 19

    // 0x10014820: WORD count and the options of the answer 0x8002 kind 18.
    void ReadBindOptions(ServerFramework::CMassiveMsg* pMassive);
    // 0x100143F0: one option and its names from the reference data.
    static void ReadBindOption(ServerFramework::CMassiveMsg* pMassive, UD_BIND_OPTION* pOption);
    // 0x10014650: the rows of the list view.
    void UpdateList();

public:
    HWND                        m_hList;        // +7C  list view (1140)
    std::vector<UD_BIND_OPTION> m_vecOption;    // +80
    // The number of columns, 6 (the original never initializes it).
    int                         m_nColumn;      // +90
};

C_ASSERT(FIELD_OFFSET(CChildBindOptWindow, m_hList) == 0x7C);
C_ASSERT(FIELD_OFFSET(CChildBindOptWindow, m_vecOption) == 0x80);
C_ASSERT(FIELD_OFFSET(CChildBindOptWindow, m_nColumn) == 0x90);
C_ASSERT(sizeof(CChildBindOptWindow) == 0x94);
