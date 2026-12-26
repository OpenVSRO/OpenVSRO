#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Plugins/Common/TabWindow2010.h"
#include "UserWindow.h"
#include "CharacterWindow.h"
#include "ItemWindow.h"
#include "SkillWindow.h"
#include "GuildWindow.h"
#include "QuestWindow.h"
#include "PetWindow.h"
#include "GuildItemWindow.h"
#include "TrijobRankingWindow.h"
#include "TrainingCampWindow.h"
#include "SiegeFortressWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// The plugin's tab page (vftable 0x100A5D78, 2 slots): a window "SR_UserData" holding the 2010
// tab window (cyan selected header) with the eleven pages, and the table of the answers'
// handlers by opcode (0x8002, 0x8008, 0x800C, 0x8010 and 0xB203).
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10001120
    CMainWindow();
    // 0x100012B0 (deleting 0x10001290)
    virtual ~CMainWindow();

    // 0x100013D0: registers the window class "SR_UserData" (no cursor) and creates the window
    // (child of hParent), the tab window, the pages (each on the tab window with the module of
    // the window) and the reference data (GetRefDataMgr, whose failure is only logged).
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10001660: frees the reference data and the lists of the USER, ITEM and GUILD ITEM pages.
    void Destroy();
    // 0x100016B0: the handler of the message's opcode; true when there is one (or when there
    // is no message at all).
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x100016F0 WM_SIZE
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x10001740 WM_ERASEBKGND

    // 0x10001750: "query error : ^2..." of the error code of a failed answer.
    static void LogQueryError(BYTE byError);

    // The answers (massive messages relayed by the division manager).
    void OnCharDataAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x10001840 0x8002
    void OnSiegeDataAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x10001B30 0x8010
    void OnTrijobRankingAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);// 0x10001C10 0x800C
    void OnUserDataAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x10001CE0 0x8008
    void OnRelayFailed(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x10001DC0 0xB203

private:
    // Enables the query controls of every page again (in line in each answer handler).
    void EnableAllQuery()
    {
        m_UserWindow.EnableQuery();
        m_CharacterWindow.EnableQuery();
        m_ItemWindow.EnableQuery();
        m_SkillWindow.EnableQuery();
        m_GuildWindow.EnableQuery();
        m_QuestWindow.EnableQuery();
        m_PetWindow.EnableQuery();
        m_GuildItemWindow.EnableQuery();
        m_TrijobRankingWindow.EnableQuery();
        m_TrainingCampWindow.EnableQuery();
        m_SiegeFortressWindow.EnableQuery();
    }

public:
    typedef void (CMainWindow::*PFN_UD_MSG_HANDLER)(CMsg*, ServerFramework::CMassiveMsg*);
    PFN_UD_MSG_HANDLER      m_aHandler[0xFFFF];         // +70
    CTabWindow              m_TabWindow;                // +4006C
    CUserWindow             m_UserWindow;               // +40120
    CCharacterWindow        m_CharacterWindow;          // +401B4
    CItemWindow             m_ItemWindow;               // +40238
    CSkillWindow            m_SkillWindow;              // +402E0
    CGuildWindow            m_GuildWindow;              // +40368
    CQuestWindow            m_QuestWindow;              // +403F0
    CPetWindow              m_PetWindow;                // +40490
    CGuildItemWindow        m_GuildItemWindow;          // +40518
    CTrijobRankingWindow    m_TrijobRankingWindow;      // +405AC
    CTrainingCampWindow     m_TrainingCampWindow;       // +40638
    CSiegeFortressWindow    m_SiegeFortressWindow;      // +406C0
};
