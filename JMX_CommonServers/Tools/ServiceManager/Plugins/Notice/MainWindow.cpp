#include "MainWindow.h"

#include <commctrl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Notice.h"
#include "resource.h"

using namespace ServerFramework;

// Commands of the article list's popup menu.
enum
{
    NOTICE_MENU_ADD     = 1,
    NOTICE_MENU_EDIT    = 2,
    NOTICE_MENU_DELETE  = 3,
};

// The list columns.
enum
{
    NOTICE_COLUMN_SUBJECT,
    NOTICE_COLUMN_EDIT_DATE,
};

// 0x1000BCE0 (framework of the plugin, not in the port's GdiUtil): the formatted text (4 KB) as
// the text of a list view cell (LVM_SETITEMA).
static LRESULT ListView_SetItemTextF(HWND hList, int nItem, int nSubItem, const char* pszFormat,
                                     ...)
{
    char szText[4096];
    va_list args;
    va_start(args, pszFormat);
    int nLen = _vsnprintf_s(szText, sizeof(szText), sizeof(szText) - 1, pszFormat, args);
    va_end(args);
    if (nLen < 0 || nLen >= (int)sizeof(szText) - 1)
        szText[sizeof(szText) - 1] = 0;

    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = nItem;
    item.iSubItem = nSubItem;
    item.pszText = szText;
    item.cchTextMax = (int)strlen(szText);
    return SendMessageA(hList, LVM_SETITEMA, 0, (LPARAM)&item);
}

// 0x1000C460: selects the item of the combo box.
static LRESULT ComboBox_SetCurSel(HWND hCombo, int nItem)
{
    return SendMessageA(hCombo, CB_SETCURSEL, nItem, 0);
}

// 0x1000C470: the item data of the selected item of the combo box, 0 when none is selected.
static LPARAM ComboBox_GetCurSelData(HWND hCombo)
{
    LRESULT nItem = ComboBox_GetCurSel(hCombo);
    if (nItem == CB_ERR)
        return 0;
    return SendMessageA(hCombo, CB_GETITEMDATA, nItem, 0);
}

// 0x10003720: WORD length and the characters of a massive message.
static void ReadMassiveString(CMassiveMsg* pMassive, std::string& str)
{
    WORD wLen = 0;
    pMassive->Read(&wLen, 2);
    if (wLen > 0)
    {
        str.resize(wLen);
        pMassive->Read(&str[0], wLen);
    }
    else
    {
        str.erase(str.begin(), str.end());
    }
}

// 0x10001000
CMainWindow::CMainWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
}

// 0x10001090
CMainWindow::~CMainWindow()
{
}

// 0x100010E0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_NOTICE, hParent))
        return false;
    m_hContent = GetItem(IDC_CONTENT);
    m_hArticleList = GetItem(IDC_ARTICLE_LIST);
    m_hSubject = GetItem(IDC_SUBJECT);
    m_hArticleText = GetItem(IDC_ARTICLE_TEXT);
    SendMessageA(m_hArticleList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    // Left, right and top of the list kept; the article edit follows the bottom as well.
    AddAnchor(m_hArticleList, 7);
    AddAnchor(m_hArticleText, 0xF);

    CertContentList* pContentList = g_pSMArch->GetCurrentContentList();
    for (CertContentList::iterator it = pContentList->begin(); it != pContentList->end(); ++it)
    {
        CERT_CONTENT* pContent = *it;
        ComboBox_AddStringFmtWithData(m_hContent, (LPARAM)pContent, "[%d] %s", pContent->byID,
                                      pContent->szName);
    }
    ComboBox_SetCurSel(m_hContent, 0);

    EnableItem(IDC_SUBJECT, false);
    EnableItem(IDC_ARTICLE_TEXT, false);
    EnableItem(IDC_UPDATE, false);
    EnableItem(IDC_CANCEL_EDIT, false);
    EnableItem(IDC_ADD, false);
    ListView_InsertColumnA_2(m_hArticleList, NOTICE_COLUMN_SUBJECT, "Subject", 500, 0);
    ListView_InsertColumnA_2(m_hArticleList, NOTICE_COLUMN_EDIT_DATE, "EditDate", 250, 0);

    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CMainWindow::OnNotify);
    InsertCommandHandler(IDC_QUERY, &CMainWindow::OnQuery);
    InsertCommandHandler(IDC_UPDATE, &CMainWindow::OnUpdate);
    // The virtual OnCancel (a vcall thunk, 0x10002780).
    InsertCommandHandler(IDC_CANCEL_EDIT, &CMainWindow::OnCancel);
    InsertCommandHandler(IDC_ADD, &CMainWindow::OnAdd);
    Show(SW_SHOW);
    Update();

    m_aHandler[NOTICE_OP_QUERY_ARTICLE_ACK] = &CMainWindow::OnQueryArticleAck;
    m_aHandler[NOTICE_OP_ADD_ARTICLE_ACK] = &CMainWindow::OnAddArticleAck;
    m_aHandler[NOTICE_OP_DELETE_ARTICLE_ACK] = &CMainWindow::OnDeleteArticleAck;
    m_aHandler[NOTICE_OP_EDIT_ARTICLE_ACK] = &CMainWindow::OnEditArticleAck;
    return true;
}

// 0x10001340
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_NOTICE_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_NOTICE_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10001A90
void CMainWindow::ClearArticles()
{
    // Every row's article is freed (the binary walks the *selected* rows, LVNI_SELECTED, so
    // only the selected row's article is freed and the others leak).
    LRESULT nItem = SendMessageA(m_hArticleList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_ALL);
    while (nItem != -1)
    {
        NOTICE_ARTICLE* pArticle = (NOTICE_ARTICLE*)ListView_GetItemParam(m_hArticleList,
                                                                         (int)nItem);
        if (pArticle)
            delete pArticle;
        nItem = SendMessageA(m_hArticleList, LVM_GETNEXTITEM, nItem, LVNI_ALL);
    }
    SendMessageA(m_hArticleList, LVM_DELETEALLITEMS, 0, 0);
}

// 0x10001380
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// Inlined in the original's query, add, delete and edit answers.
void CMainWindow::SendQueryArticle()
{
    CMsg* pMsg = g_pSMNet->AllocMsg(NOTICE_OP_QUERY_ARTICLE_REQ);
    *pMsg << m_byContentID;
    g_pSMNet->SendMsg(pMsg);
}

// Inlined in the original's add and edit answers and in OnCancel (0x10001F00).
void CMainWindow::EndArticleEdit()
{
    EnableItem(IDC_SUBJECT, false);
    EnableItem(IDC_ARTICLE_TEXT, false);
    EnableItem(IDC_UPDATE, false);
    EnableItem(IDC_CANCEL_EDIT, false);
    EnableItem(IDC_ADD, false);
    EnableItem(IDC_QUERY, true);
    EnableItem(IDC_ARTICLE_LIST, true);
}

// 0x10001390
LRESULT CMainWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    CERT_CONTENT* pContent = (CERT_CONTENT*)ComboBox_GetCurSelData(m_hContent);
    if (!pContent)
    {
        SMLog(SM_LOG_WARNING, "select content ..");
        return 0;
    }
    m_byContentID = pContent->byID;
    SendQueryArticle();
    EnableItem(IDC_QUERY, false);
    EnableItem(IDC_ARTICLE_LIST, false);
    return 0;
}

// 0x10001420: massive {BYTE result; 2 failed, else (BYTE 1, the article row)..., BYTE 0}.
void CMainWindow::OnQueryArticleAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    EnableItem(IDC_QUERY, true);
    EnableItem(IDC_ARTICLE_LIST, true);
    BYTE byResult;
    pMassive->Read(&byResult, 1);
    if (byResult == NOTICE_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "query article failed...");
        return;
    }
    ClearArticles();

    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore)
    {
        NOTICE_ARTICLE* pArticle = new NOTICE_ARTICLE;
        pMassive->Read(&pArticle->dwArticleID, 4);
        pMassive->Read(&pArticle->byContentID, 1);
        ReadMassiveString(pMassive, pArticle->strSubject);
        ReadMassiveString(pMassive, pArticle->strArticle);
        pMassive->Read(&pArticle->EditDate, sizeof(pArticle->EditDate));

        int nItem = (int)ListView_AppendItemText(m_hArticleList, "", (LPARAM)pArticle);
        ListView_SetItemTextF(m_hArticleList, nItem, NOTICE_COLUMN_SUBJECT, "%s",
                              pArticle->strSubject.c_str());
        SYSTEMTIME stEdit;
        stEdit.wYear = pArticle->EditDate.year;
        stEdit.wMonth = pArticle->EditDate.month;
        stEdit.wDayOfWeek = 0;
        stEdit.wDay = pArticle->EditDate.day;
        stEdit.wHour = pArticle->EditDate.hour;
        stEdit.wMinute = pArticle->EditDate.minute;
        stEdit.wSecond = pArticle->EditDate.second;
        stEdit.wMilliseconds = 0;
        std::string strEditDate = Time_FormatLocalDateTime(&stEdit);
        ListView_SetItemTextF(m_hArticleList, nItem, NOTICE_COLUMN_EDIT_DATE, "%s",
                              strEditDate.c_str());

        pMassive->Read(&byMore, 1);
    }
    SMLog(SM_LOG_NOTIFY, "query article success : %d",
          (int)SendMessageA(m_hArticleList, LVM_GETITEMCOUNT, 0, 0));
}

// 0x10001730: {BYTE result}.
void CMainWindow::OnAddArticleAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == NOTICE_RESULT_OK)
    {
        SMLog(SM_LOG_NOTIFY, "add article success");
        SendQueryArticle();
        EnableItem(IDC_QUERY, false);
    }
    else
    {
        SMLog(SM_LOG_FATAL, "add article failed ....");
    }
    EndArticleEdit();
}

// 0x10001870: {BYTE result}.
void CMainWindow::OnDeleteArticleAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == NOTICE_RESULT_OK)
    {
        SMLog(SM_LOG_NOTIFY, "delete article success");
        SendQueryArticle();
        EnableItem(IDC_QUERY, false);
    }
    else
    {
        SMLog(SM_LOG_FATAL, "delete article failed ....");
    }
}

// 0x10001950: {BYTE result}.
void CMainWindow::OnEditArticleAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == NOTICE_RESULT_OK)
    {
        SMLog(SM_LOG_NOTIFY, "edit article success");
        SendQueryArticle();
        EnableItem(IDC_QUERY, false);
    }
    else
    {
        SMLog(SM_LOG_FATAL, "edit article failed ....");
    }
    EndArticleEdit();
}

// 0x10001BC0: the article list. A changed row shows its article in the edits; a right click
// opens the menu Add / Edit / Delete.
LRESULT CMainWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_ARTICLE_LIST)
        return 0;
    NMHDR* pHeader = (NMHDR*)lParam;
    if (pHeader->code == LVN_ITEMCHANGED)
    {
        int nItem = (int)ListView_GetFirstSelectedItem(m_hArticleList);
        if (nItem == -1)
            return 0;
        NOTICE_ARTICLE* pArticle = (NOTICE_ARTICLE*)ListView_GetItemParam(m_hArticleList, nItem);
        m_dwArticleID = pArticle->dwArticleID;
        SetItemText(IDC_SUBJECT, pArticle->strSubject.c_str());
        SetItemText(IDC_ARTICLE_TEXT, pArticle->strArticle.c_str());
        return 0;
    }
    if (pHeader->code != NM_RCLICK)
        return 0;

    int nItem = (int)ListView_GetFirstSelectedItem(m_hArticleList);
    CWin32Control_PopupMenu menu;
    menu.AppendItemF(0, NOTICE_MENU_ADD, "Add");
    if (nItem != -1)
    {
        NOTICE_ARTICLE* pArticle = (NOTICE_ARTICLE*)ListView_GetItemParam(m_hArticleList, nItem);
        m_dwArticleID = pArticle->dwArticleID;
        menu.AppendSeparator();
        menu.AppendItemF(0, NOTICE_MENU_EDIT, "Edit %s", pArticle->strSubject.c_str());
        menu.AppendItemF(0, NOTICE_MENU_DELETE, "Delete %s", pArticle->strSubject.c_str());
    }
    switch (menu.TrackAtCursor(m_hWnd))
    {
    case NOTICE_MENU_ADD:
        EnableItem(IDC_QUERY, false);
        EnableItem(IDC_ARTICLE_LIST, false);
        EnableItem(IDC_UPDATE, false);
        EnableItem(IDC_SUBJECT, true);
        EnableItem(IDC_ARTICLE_TEXT, true);
        EnableItem(IDC_CANCEL_EDIT, true);
        EnableItem(IDC_ADD, true);
        SetItemText(IDC_SUBJECT, "");
        SetItemText(IDC_ARTICLE_TEXT, "");
        SetFocus(m_hSubject);
        break;
    case NOTICE_MENU_EDIT:
        EnableItem(IDC_QUERY, false);
        EnableItem(IDC_ARTICLE_LIST, false);
        EnableItem(IDC_ADD, false);
        EnableItem(IDC_SUBJECT, true);
        EnableItem(IDC_ARTICLE_TEXT, true);
        EnableItem(IDC_UPDATE, true);
        EnableItem(IDC_CANCEL_EDIT, true);
        SetFocus(m_hSubject);
        break;
    case NOTICE_MENU_DELETE:
        if (MessageBoxA(m_hWnd, "are you sure?", "notice", MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            CMsg* pMsg = g_pSMNet->AllocMsg(NOTICE_OP_DELETE_ARTICLE_REQ);
            *pMsg << m_dwArticleID;
            g_pSMNet->SendMsg(pMsg);
        }
        break;
    }
    return 0;
}

// 0x10001F00
LRESULT CMainWindow::OnCancel(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    EndArticleEdit();
    return 0;
}

// 0x10001F80: the edited article of the selected row (0x7209).
LRESULT CMainWindow::OnUpdate(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strSubject = GetItemText(IDC_SUBJECT);
    std::string strArticle = GetItemText(IDC_ARTICLE_TEXT);
    if (strSubject.size() > NOTICE_SUBJECT_MAX)
    {
        SMLog(SM_LOG_WARNING, "subject text length must be under 80 bytes");
        return 0;
    }
    if (strArticle.size() > NOTICE_ARTICLE_MAX)
    {
        SMLog(SM_LOG_WARNING, "article text length must be under 1024 bytes");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(NOTICE_OP_EDIT_ARTICLE_REQ);
    *pMsg << m_dwArticleID;
    *pMsg << strSubject.c_str();
    *pMsg << strArticle.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableItem(IDC_UPDATE, false);
    return 0;
}

// 0x10002170: a new article of the content of the last query (0x7207).
LRESULT CMainWindow::OnAdd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strSubject = GetItemText(IDC_SUBJECT);
    std::string strArticle = GetItemText(IDC_ARTICLE_TEXT);
    if (strSubject.size() > NOTICE_SUBJECT_MAX)
    {
        SMLog(SM_LOG_WARNING, "subject text length must be under 80 bytes");
        return 0;
    }
    if (strArticle.size() > NOTICE_ARTICLE_MAX)
    {
        SMLog(SM_LOG_WARNING, "article text length must be under 1024 bytes");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(NOTICE_OP_ADD_ARTICLE_REQ);
    *pMsg << m_byContentID;
    *pMsg << strSubject.c_str();
    *pMsg << strArticle.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableItem(IDC_ADD, false);
    return 0;
}
