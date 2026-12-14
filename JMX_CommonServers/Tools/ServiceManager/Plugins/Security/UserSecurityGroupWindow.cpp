#include "UserSecurityGroupWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "Security.h"
#include "resource.h"

using namespace ServerFramework;

// The list columns.
enum
{
    UG_COLUMN_SERIAL,
    UG_COLUMN_USER_ID,
    UG_COLUMN_PASSWORD,
    UG_COLUMN_NAME,
    UG_COLUMN_SSNUMBER1,
    UG_COLUMN_SSNUMBER2,
    UG_COLUMN_ORGANIZATION,
    UG_COLUMN_ROLE,
    UG_COLUMN_PRIMARY_GROUP,
    UG_COLUMN_CONTENT_GROUP,
    UG_COLUMN_GRANTED_IP,
};

// Commands of the list's popup menu.
enum
{
    UG_MENU_ADD_USER            = 1,
    UG_MENU_DELETE_USER         = 2,
    UG_MENU_CHANGE_PASSWORD     = 3,
    UG_MENU_CHANGE_GROUP        = 4,
};

// Most accounts the division manager sends for one query.
enum
{
    UG_QUERY_USER_LIMIT     = 100,
};

// The name of a security group of the console.
static const char* GroupName(BYTE byGroupID)
{
    // An empty text for an unknown group (the binary returns NULL + 1).
    CERT_DATA_GROUP* pGroup = g_pSMArch->FindSecurityGroup(byGroupID);
    return pGroup ? (const char*)pGroup + 1 : "";
}

// 0x10004B90
CUserSecurityGroupWindow::CUserSecurityGroupWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[SEC_OP_QUERY_USER_ACK] = &CUserSecurityGroupWindow::OnQueryUserAck;
    m_aHandler[SEC_OP_ADD_USER_ACK] = &CUserSecurityGroupWindow::OnAddUserAck;
    m_aHandler[SEC_OP_DELETE_USER_ACK] = &CUserSecurityGroupWindow::OnDeleteUserAck;
    m_aHandler[SEC_OP_MODIFY_USER_ACK] = &CUserSecurityGroupWindow::OnModifyUserAck;
}

// 0x10004C60
CUserSecurityGroupWindow::~CUserSecurityGroupWindow()
{
    ClearUsers();
}

// 0x10004CD0
bool CUserSecurityGroupWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_USER_SECURITY_GROUP, pParent))
        return false;
    m_hList = GetItem(IDC_UG_LIST);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    // The list follows every border; the query text and its button keep their place.
    AddAnchor(m_hList, 0x0F);
    AddAnchor(GetItem(IDC_UG_QUERY_TEXT), 0x05);
    AddAnchor(GetItem(IDC_UG_QUERY), 0x05);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_SERIAL, "Serial", 50, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_USER_ID, "UserID", 100, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_PASSWORD, "Password", 50, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_NAME, "Name", 80, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_SSNUMBER1, "SSNumber1", 50, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_SSNUMBER2, "SSNumber2", 50, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_ORGANIZATION, "Organization", 90, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_ROLE, "RoleDesc", 110, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_PRIMARY_GROUP, "PrimarySecurityID", 130, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_CONTENT_GROUP, "ContentSecurityID", 130, 0);
    ListView_InsertColumnA_2(m_hList, UG_COLUMN_GRANTED_IP, "GrantedSecurityIP", 130, 0);
    InsertMsgHandler(WM_SIZE, &CUserSecurityGroupWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CUserSecurityGroupWindow::OnNotify);
    InsertCommandHandler(IDC_UG_QUERY, &CUserSecurityGroupWindow::OnQuery);
    InsertCommandHandler(IDC_UG_COPY, &CUserSecurityGroupWindow::OnCopy);
    return true;
}

// 0x10004EC0
bool CUserSecurityGroupWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_SEC_USER_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_SEC_USER_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10005480
LRESULT CUserSecurityGroupWindow::ClearUsers()
{
    for (SecSMCUserList::iterator it = m_listUser.begin(); it != m_listUser.end(); ++it)
        delete *it;
    m_listUser.clear();
    return SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
}

// 0x10004F00
LRESULT CUserSecurityGroupWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10004F10: the accounts that match the text (0x7400); the page stays disabled until the
// answer.
LRESULT CUserSecurityGroupWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strQuery = GetItemText(IDC_UG_QUERY_TEXT);
    if (strQuery.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "pleaze type query statement");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_QUERY_USER_REQ);
    *pMsg << strQuery.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableWindow(m_hWnd, FALSE);
    return 0;
}

// 0x10005520: right click on the list.
LRESULT CUserSecurityGroupWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_UG_LIST || ((const NMHDR*)lParam)->code != NM_RCLICK)
        return 0;

    CWin32Control_PopupMenu menu;
    menu.AppendItemF(0, UG_MENU_ADD_USER, "Add User");
    SEC_SMC_USER* pUser = NULL;
    LRESULT nItem = ListView_GetFirstSelectedItem(m_hList);
    if (nItem != -1)
    {
        pUser = (SEC_SMC_USER*)ListView_GetItemParam(m_hList, (int)nItem);
        menu.AppendSeparator();
        menu.AppendItemF(0, UG_MENU_DELETE_USER, "Delete User [%s]", pUser->szUserID);
        menu.AppendItemF(0, UG_MENU_CHANGE_PASSWORD, "ChangePassword User [%s]",
                         pUser->szUserID);
        menu.AppendItemF(0, UG_MENU_CHANGE_GROUP, "ChangeSecurityGroup User [%s]",
                         pUser->szUserID);
    }

    WORD wOpcode;
    BYTE byMode;
    switch (menu.TrackAtCursor(m_hWnd))
    {
    case UG_MENU_ADD_USER:
        wOpcode = SEC_OP_ADD_USER_REQ;
        byMode = UP_MODE_ADD;
        pUser = NULL;
        break;
    case UG_MENU_DELETE_USER:
        if (MessageBoxA(m_hWnd, "are you sure?", "warnning", MB_YESNO | MB_ICONEXCLAMATION)
            == IDYES)
        {
            CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_DELETE_USER_REQ);
            pMsg->WriteBytes(&pUser->dwID, 4);
            g_pSMNet->SendMsg(pMsg);
        }
        return 0;
    case UG_MENU_CHANGE_PASSWORD:
        wOpcode = SEC_OP_MODIFY_USER_REQ;
        byMode = UP_MODE_CHANGE_PASSWORD;
        break;
    case UG_MENU_CHANGE_GROUP:
        wOpcode = SEC_OP_MODIFY_USER_REQ;
        byMode = UP_MODE_CHANGE_GROUP;
        break;
    default:
        return 0;
    }

    // When editing, the dialog writes into the list's own record.
    CUserPropertyDlg dlg(this, m_hInstance, byMode, pUser);
    if (dlg.DoModal() == IDOK)
    {
        CMsg* pMsg = g_pSMNet->AllocMsg(wOpcode);
        pMsg->WriteBytes(dlg.m_pUser, sizeof(SEC_SMC_USER));
        g_pSMNet->SendMsg(pMsg);
    }
    return 0;
}

// 0x100057A0: the accounts as text (a header line, then one line per account, tab separated,
// the hashes as "###"), colour codes dropped.
LRESULT CUserSecurityGroupWindow::OnCopy(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (!m_listUser.size())
    {
        SMLog(SM_LOG_WARNING, "there is no data to copy to clipboard");
        return 0;
    }
    std::string strText;
    strText.append("Serial", 6);
    strText.append("\tUserID", 7);
    strText.append("\tPassword", 9);
    strText.append("\tName", 5);
    strText.append("\tSSNumber1", 10);
    strText.append("\tSSNumber2", 10);
    strText.append("\tOrganization", 13);
    strText.append("\tRole", 5);
    strText.append("\tPrimarySecurityGroup", 21);
    strText.append("\tContentSecurityGroup", 21);
    strText.append("\tGrantedSecurityIP\r\n", 20);
    for (SecSMCUserList::iterator it = m_listUser.begin(); it != m_listUser.end(); ++it)
    {
        const SEC_SMC_USER* pUser = *it;
        char szText[260];
        sprintf_s(szText, sizeof(szText), "%d", pUser->dwID);
        strText.append(szText, strlen(szText));
        strText.append("\t", 1);
        strText.append(pUser->szUserID, strlen(pUser->szUserID));
        strText.append("\t", 1);
        strText.append("###", 3);
        strText.append("\t", 1);
        strText.append(pUser->szName, strlen(pUser->szName));
        strText.append("\t", 1);
        strText.append("###", 3);
        strText.append("\t", 1);
        strText.append("###", 3);
        strText.append("\t", 1);
        strText.append(pUser->szOrganization, strlen(pUser->szOrganization));
        strText.append("\t", 1);
        strText.append(pUser->szRole, strlen(pUser->szRole));
        const char* pszPrimary = GroupName(pUser->byPrimaryGroup);
        strText.append("\t", 1);
        strText.append(pszPrimary, strlen(pszPrimary));
        const char* pszContent = GroupName(pUser->byContentGroup);
        strText.append("\t", 1);
        strText.append(pszContent, strlen(pszContent));
        strText.append("\t", 1);
        strText.append(pUser->szGrantedIP, strlen(pUser->szGrantedIP));
        strText.append("\r\n", 2);
    }
    Clipboard_SetTextStripColorCodes(strText.c_str());
    SMLog(SM_LOG_NOTIFY, "user list copy to clipboard");
    return 0;
}

// 0x10005020: the previous accounts are freed first. A failed query is logged and the reading
// goes on.
void CUserSecurityGroupWindow::OnQueryUserAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    ClearUsers();
    BYTE byValue;
    pMassive->Read(&byValue, 1);
    if (byValue == 2)
    {
        pMassive->Read(&byValue, 1);
        SMLog(SM_LOG_FATAL, "query user fail [%d]", byValue);
        // The failure answer {2, 1} ends here (the binary reads on past its end).
        return;
    }
    pMassive->Read(&byValue, 1);
    while (byValue)
    {
        SEC_SMC_USER* pUser = new SEC_SMC_USER;
        pMassive->Read(pUser, sizeof(SEC_SMC_USER));
        pMassive->Read(&byValue, 1);
        int nItem = (int)ListView_AppendItemText(m_hList, pUser->szUserID, (LPARAM)pUser);
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_SERIAL, "%d", pUser->dwID);
        // The texts go through "%s" (the binary passes them as the format).
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_USER_ID, "%s", pUser->szUserID);
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_PASSWORD, "###");
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_NAME, "%s", pUser->szName);
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_SSNUMBER1, "###");
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_SSNUMBER2, "###");
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_ORGANIZATION, "%s", pUser->szOrganization);
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_ROLE, "%s", pUser->szRole);
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_PRIMARY_GROUP, "%s",
                              GroupName(pUser->byPrimaryGroup));
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_CONTENT_GROUP, "%s",
                              GroupName(pUser->byContentGroup));
        ListView_SetItemTextF(m_hList, nItem, UG_COLUMN_GRANTED_IP, "%s", pUser->szGrantedIP);
        m_listUser.push_back(pUser);
    }
    if (m_listUser.size() == UG_QUERY_USER_LIMIT)
        SMLog(SM_LOG_WARNING, "query user count is limited : ^2100");
    SMLog(SM_LOG_NOTIFY, "^4%d^0 user found", m_listUser.size());
    EnableWindow(m_hWnd, TRUE);
}

// Inlined in the three answers: {BYTE result; 2: BYTE error}.
static void LogUserJobAck(CMsg* pMsg, const char* pszSuccess, const char* pszFailure)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult != 2)
    {
        SMLog(SM_LOG_NOTIFY, pszSuccess);
        return;
    }
    BYTE byError;
    *pMsg >> byError;
    SMLog(SM_LOG_FATAL, pszFailure, byError);
}

// 0x100052A0
void CUserSecurityGroupWindow::OnAddUserAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    LogUserJobAck(pMsg, "^4add user^0 succeeded", "add user fail [%d]");
}

// 0x10005340
void CUserSecurityGroupWindow::OnDeleteUserAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    LogUserJobAck(pMsg, "^4delete user^0 succeeded", "delete user fail [%d]");
}

// 0x100053E0
void CUserSecurityGroupWindow::OnModifyUserAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    LogUserJobAck(pMsg, "^4modify user^0 succeeded", "modify user fail [%d]");
}
