#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Framework/TabWindow.h"
#include "DirectGMCallWindow.h"
#include "GMCallSearchWindow.h"
#include "ProcessWindow.h"
#include "SearchWindow.h"
#include "StatisticsWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// The window message a chat dialog posts to the plugin's window when it has been destroyed
// (wParam: the session); the window deletes it (CGMCallManager::Remove).
enum
{
    CAS_WM_REMOVE_GMCALL = WM_USER + 0x75,  // 0x475
};

class __single_inheritance CMainWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CMainWindow::*PFN_CAS_MSG_HANDLER)(CMsg* pMsg,
                                                 ServerFramework::CMassiveMsg* pMassive);

// The plugin's tab page (vftable 0x1007F0A0, 2 slots, 0x403F4 bytes): a window "CAS" holding a
// tab window with the pages "CAS Process", "Direct GM Call", "Search Previous", "GMCall Search"
// and, with the permission "CAS_Statistics", "Statistics". The window keeps the table of message
// handlers and passes each message to its page or to the GM calls (CGMCallManager).
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10009960
    CMainWindow();
    // 0x10009AE0 (deleting 0x10009AC0)
    virtual ~CMainWindow();

    // 0x10009BD0: registers the window class "CAS" (no cursor) and creates the window (child of
    // hParent), the tab window and the pages; keeps the window in g_hCASWnd.
    bool Create(HINSTANCE hInstance, HWND hParent, const std::string& strUserID);
    // 0x10009DE0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10009DB0: empties the lists of the process, search and GM call search pages and closes
    // the GM calls.
    void Destroy();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10009E20 WM_SIZE
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x10009E70 WM_ERASEBKGND
    LRESULT OnRemoveGMCall(WPARAM wParam, LPARAM lParam);   // 0x10009E80 CAS_WM_REMOVE_GMCALL

    // The message handlers.
    void OnRelayed(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);             // 0x10009EE0
    void OnQueryWaitListAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x10009EA0
    void OnUpdateItemNotify(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x10009EC0
    void OnGMCallAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);           // 0x10009F70
    void OnGMCallNotify(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);        // 0x10009F90
    void OnSaveChatLogAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);      // 0x10009FB0
    void OnSearchAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);           // 0x10009FC0
    void OnStatisticsAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);       // 0x10009FE0
    void OnGMCallSearchAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x1000A000
    void OnCharOnlineStatusAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive); // 0x10009F00
    void OnOnlineCharJIDAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x10009F20

public:
    PFN_CAS_MSG_HANDLER     m_aHandler[0xFFFF];     // +70
    std::string             m_strUserID;            // +4006C kept, never read
    CTabWindow              m_TabWindow;            // +40088
    CProcessWindow          m_Process;              // +40118
    CSearchWindow           m_Search;               // +401B4
    CDirectGMCallWindow     m_DirectGMCall;         // +40250
    CStatisticsWindow       m_Statistics;           // +402D4
    CGMCallSearchWindow     m_GMCallSearch;         // +4035C
};
