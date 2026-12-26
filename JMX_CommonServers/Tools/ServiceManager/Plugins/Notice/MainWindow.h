#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <string>

#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CMainWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CMainWindow::*PFN_NOTICE_MSG_HANDLER)(CMsg* pMsg,
                                                    ServerFramework::CMassiveMsg* pMassive);

// Opcodes of the plugin's conversation with the division manager (GlobalManager). The requests
// go to the division manager; the answers come back through the console (ISMPlugin::OnMsg).
enum
{
    NOTICE_OP_QUERY_ARTICLE_REQ     = 0x7206,   // BYTE content
    NOTICE_OP_ADD_ARTICLE_REQ       = 0x7207,   // BYTE content, subject, article
    NOTICE_OP_DELETE_ARTICLE_REQ    = 0x7208,   // DWORD article
    NOTICE_OP_EDIT_ARTICLE_REQ      = 0x7209,   // DWORD article, subject, article

    NOTICE_OP_QUERY_ARTICLE_ACK     = 0xB206,   // massive
    NOTICE_OP_ADD_ARTICLE_ACK       = 0xB207,
    NOTICE_OP_DELETE_ARTICLE_ACK    = 0xB208,
    NOTICE_OP_EDIT_ARTICLE_ACK      = 0xB209,
};

// Result byte of the answers.
enum
{
    NOTICE_RESULT_OK    = 1,
    NOTICE_RESULT_FAIL  = 2,
};

// Limits the window checks before it sends an article (the columns of _Notice).
enum
{
    NOTICE_SUBJECT_MAX  = 80,
    NOTICE_ARTICLE_MAX  = 1024,
};

// An article of the list (0x50 bytes, operator new; the item data of its list row). The fields
// are a row of _Notice as the division manager sends it in 0xB206.
struct NOTICE_ARTICLE
{
    DWORD               dwArticleID;    // +0
    BYTE                byContentID;    // +4
    std::string         strSubject;     // +8
    std::string         strArticle;     // +24
    TIMESTAMP_STRUCT    EditDate;       // +40
};

// The plugin's tab page (vftable 0x1006CBB4, 18 slots, 0x40090 bytes): the dialog 101 with the
// content combo box, the article list and the subject and article edits, and the table of the
// handlers of the division manager's messages by opcode. It replaces only the destructor and
// OnCancel (slot 4, the "Cancel" button) of CWin32Dialog.
class CMainWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001000
    CMainWindow();
    // 0x10001090 (deleting 0x10001070)
    virtual ~CMainWindow();

    // 0x10001F00: "Cancel" of an add or an edit: back to the list.
    virtual LRESULT OnCancel(WPARAM wParam, LPARAM lParam);                 // 4

    // 0x100010E0: the dialog (child of hParent), its controls and handlers; fills the combo box
    // with the contents of the division.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10001340: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10001A90 (CNotice::Destroy 0x10001330 jumps here): frees the articles and empties the
    // list.
    void ClearArticles();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10001380 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x10001BC0 WM_NOTIFY
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);          // 0x10001390 "Query"
    LRESULT OnUpdate(WPARAM wParam, LPARAM lParam);         // 0x10001F80 "Update"
    LRESULT OnAdd(WPARAM wParam, LPARAM lParam);            // 0x10002170 "Add"

    // Handlers of the division manager's messages.
    void OnQueryArticleAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x10001420
    void OnAddArticleAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);       // 0x10001730
    void OnDeleteArticleAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x10001870
    void OnEditArticleAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);      // 0x10001950

private:
    // The controls of the article edits back to their list state (the end of the add and edit
    // answers and of OnCancel).
    void EndArticleEdit();
    // Asks for the articles of the content of the last query (0x7206).
    void SendQueryArticle();

public:
    PFN_NOTICE_MSG_HANDLER  m_aHandler[0xFFFF];     // +7C
    HWND                    m_hContent;             // +40078 combo box of the contents
    HWND                    m_hArticleList;         // +4007C
    HWND                    m_hSubject;             // +40080
    HWND                    m_hArticleText;         // +40084
    BYTE                    m_byContentID;          // +40088 content of the last query
    DWORD                   m_dwArticleID;          // +4008C article of the selected row
};
