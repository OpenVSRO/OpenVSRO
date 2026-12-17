#include "InsertIPDlg.h"

#include <commctrl.h>

#include "Tools/ServiceManager/Framework/SMLog.h"
#include "IPString.h"

using namespace ServerFramework;

// 0x10002040
CInsertIPDlg::CInsertIPDlg()
{
    m_dwParam = IDD_INSERT_IP;
}

// 0x10002170
CInsertIPDlg::~CInsertIPDlg()
{
}

// 0x100012E0
LRESULT CInsertIPDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    m_hIPBegin = GetItem(IDC_IP_BEGIN);
    m_hIPEnd = GetItem(IDC_IP_END);
    SendMessageA(m_hIPBegin, IPM_SETADDRESS, 0, 0);    // 0x465: the original shows 0.0.0.0, not an empty field
    SendMessageA(m_hIPEnd, IPM_SETADDRESS, 0, 0);    // 0x465: the original shows 0.0.0.0, not an empty field
    m_strIPBegin = "";
    m_strIPEnd = "";
    return 0;
}

// 0x10001370
LRESULT CInsertIPDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    DWORD dwIPBegin;
    DWORD dwIPEnd;
    SendMessageA(m_hIPBegin, IPM_GETADDRESS, 0, (LPARAM)&dwIPBegin);
    SendMessageA(m_hIPEnd, IPM_GETADDRESS, 0, (LPARAM)&dwIPEnd);
    m_strIPBegin = IP_ToString(dwIPBegin);
    m_strIPEnd = IP_ToString(dwIPEnd);
    m_strISPName = GetItemText(IDC_ISP_NAME);
    m_strDescription = GetItemText(IDC_DESCRIPTION);
    if (m_strISPName.size() > INSERT_IP_ISP_NAME_MAX)
    {
        SMLog(SM_LOG_WARNING, "Too long ISP Name!");
        return 0;
    }
    if (m_strDescription.size() > INSERT_IP_DESCRIPTION_MAX)
    {
        SMLog(SM_LOG_WARNING, "Too long Description!");
        return 0;
    }
    return CWin32Dialog::OnOK(wParam, lParam);
}

// 0x10002110
const std::string& CInsertIPDlg::GetIPBegin() const
{
    return m_strIPBegin;
}

// 0x10002120
const std::string& CInsertIPDlg::GetIPEnd() const
{
    return m_strIPEnd;
}

// 0x10002130
const std::string& CInsertIPDlg::GetISPName() const
{
    return m_strISPName;
}

// 0x10002140
const std::string& CInsertIPDlg::GetDescription() const
{
    return m_strDescription;
}
