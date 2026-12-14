#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "ChildBindOptWindow.h"
#include "RefDataMgr.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// 0x10001120
CMainWindow::CMainWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[UD_CHARACTER_RESPONSE] = &CMainWindow::OnCharDataAck;      // 0x8002
    m_aHandler[UD_BODY_STATE] = &CMainWindow::OnRelayFailed;              // 0xB203
    m_aHandler[UD_USER_RESPONSE] = &CMainWindow::OnUserDataAck;           // 0x8008
    m_aHandler[UD_RANKING_RESPONSE] = &CMainWindow::OnTrijobRankingAck;   // 0x800C
    m_aHandler[UD_SIEGE_RESPONSE] = &CMainWindow::OnSiegeDataAck;         // 0x8010
}

// 0x100012B0
CMainWindow::~CMainWindow()
{
}

// 0x100013D0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    // Background brush 5 (system colour 4, COLOR_MENU).
    if (!SMC_RegisterWindowClass(hInstance, NULL, "SR_UserData", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "SR_UserData", "SR_UserData",
                           WS_CHILD | WS_VISIBLE, hParent, hInstance, rc, NULL))
        return false;
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBkgnd);
    // The module the window was created with (m_hInstance), not the argument, for the tab
    // window and for every page.
    if (!m_TabWindow.Create(m_hWnd, m_hInstance))
        return false;
    m_TabWindow.SetColors(RGB(0, 255, 255), GetSysColor(COLOR_BTNFACE));
    if (!m_UserWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("USER", m_UserWindow.m_hWnd);
    if (!m_CharacterWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("CHARACTER", m_CharacterWindow.m_hWnd);
    if (!m_ItemWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("ITEM - Equip,Inventory,Chest,COS", m_ItemWindow.m_hWnd);
    if (!m_SkillWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("SKILL & MASTERY", m_SkillWindow.m_hWnd);
    if (!m_GuildWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("GUILD", m_GuildWindow.m_hWnd);
    if (!m_GuildItemWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("GUILD ITEM", m_GuildItemWindow.m_hWnd);
    if (!m_TrainingCampWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("TRAINING CAMP", m_TrainingCampWindow.m_hWnd);
    if (!m_QuestWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("QUEST", m_QuestWindow.m_hWnd);
    if (!m_PetWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("PET", m_PetWindow.m_hWnd);
    if (!m_TrijobRankingWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("Trijob Ranking", m_TrijobRankingWindow.m_hWnd);
    if (!m_SiegeFortressWindow.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("Siege Fortress", m_SiegeFortressWindow.m_hWnd);
    Show(SW_SHOW);
    Update();
    // The reference data are loaded now; a failure is only logged (0x1000A4C0).
    GetRefDataMgr();
    return true;
}

// 0x10001660
void CMainWindow::Destroy()
{
    ReleaseRefDataMgr();
    m_UserWindow.Clear();
    m_ItemWindow.Clear();
    m_GuildItemWindow.Clear();
}

// 0x100016B0. The opcode is checked before the table is indexed (the binary does not).
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        const WORD opcode = pMsg->GetOpcode();
        if (opcode != UD_BODY_STATE)
            return false;
        PFN_UD_MSG_HANDLER pfn = m_aHandler[opcode];
        if (!pfn)
            return false;
        (this->*pfn)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        const WORD opcode = pMassive->GetOpcode();
        if (opcode >= _countof(m_aHandler) || opcode == UD_BODY_STATE)
            return false;
        PFN_UD_MSG_HANDLER pfn = m_aHandler[opcode];
        if (!pfn)
            return false;
        try
        {
            (this->*pfn)(NULL, pMassive);
        }
        catch (const CMsgException&)
        {
            LogQueryError(5);
            EnableAllQuery();
        }
    }
    return true;
}

// 0x100016F0: the tab window fills the client area.
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_TabWindow.m_hWnd, 0, 0, rc.right - rc.left, rc.bottom - rc.top, FALSE);
    return 0;
}

// 0x10001740: the tab window covers the client area.
LRESULT CMainWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x10001750. The codes are the ones of the shard manager's answers (result 2); others are not
// logged.
void CMainWindow::LogQueryError(BYTE byError)
{
    switch (byError)
    {
    case 2:
        SMLog(SM_LOG_FATAL, "query error : ^2unknown");
        break;
    case 3:
        SMLog(SM_LOG_FATAL, "query error : ^2invalid operation");
        break;
    case 4:
        SMLog(SM_LOG_FATAL, "query error : ^2cannot find target");
        break;
    case 5:
        SMLog(SM_LOG_FATAL, "query error : ^2invalid req msg");
        break;
    case 6:
        SMLog(SM_LOG_FATAL, "query error : ^2cannot find character");
        break;
    case 7:
        SMLog(SM_LOG_FATAL, "query error : ^2db query failed");
        break;
    case 8:
        SMLog(SM_LOG_FATAL, "query error : ^2invalid session id");
        break;
    case 9:
        SMLog(SM_LOG_FATAL, "query error : ^2invalid overlap id");
        break;
    case 12:
        SMLog(SM_LOG_FATAL, "query error : ^2invalid storage type");
        break;
    }
}

// 0x10001840: BYTE result (2: BYTE error), BYTE kind of data, the data.
void CMainWindow::OnCharDataAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byResult;
    UserDataReadBytes(*pMassive, &byResult, 1);
    if (byResult == 2)
    {
        BYTE byError;
        UserDataReadBytes(*pMassive, &byError, 1);
        LogQueryError(byError);
        EnableAllQuery();
        return;
    }
    BYTE byKind;
    UserDataReadBytes(*pMassive, &byKind, 1);
    switch (byKind)
    {
    case 1:
        m_CharacterWindow.ReadCharData(pMassive);
        break;
    case 2:
    case 3:
    case 4:
    case 7:
    case 14:
        m_ItemWindow.ReadItems(*pMassive, byKind);
        break;
    case 5:
        m_QuestWindow.ReadQuestList(pMassive);
        break;
    case 6:
        m_SkillWindow.ReadSkillList(pMassive);
        break;
    case 8:
        m_GuildWindow.ReadGuildData(pMassive);
        break;
    case 9:
    case 10:
        m_PetWindow.ReadPetData(pMassive, byKind);
        break;
    case 11:
        m_GuildItemWindow.ReadItems(*pMassive);
        break;
    case 12:
        m_TrainingCampWindow.ReadTrainingCampData(pMassive);
        break;
    case 18:
    {
        // The bind options of a child item: a modal dialog of this module over this window.
        CChildBindOptWindow dlg;
        dlg.ReadBindOptions(pMassive);
        dlg.m_hInstance = m_hInstance;
        dlg.m_hParent = m_hWnd;
        dlg.DoModal();
        break;
    }
    }
}

// 0x10001B30: BYTE result (2: BYTE error), BYTE kind (1: the fortresses).
void CMainWindow::OnSiegeDataAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byResult;
    UserDataReadBytes(*pMassive, &byResult, 1);
    if (byResult == 2)
    {
        BYTE byError;
        UserDataReadBytes(*pMassive, &byError, 1);
        LogQueryError(byError);
        EnableAllQuery();
        return;
    }
    BYTE byKind;
    UserDataReadBytes(*pMassive, &byKind, 1);
    if (byKind == 1)
        m_SiegeFortressWindow.ReadSiegeData(pMassive);
}

// 0x10001C10: BYTE result (2: BYTE error), the ranking.
void CMainWindow::OnTrijobRankingAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byResult;
    UserDataReadBytes(*pMassive, &byResult, 1);
    if (byResult != 2)
    {
        m_TrijobRankingWindow.ReadRankingData(pMassive);
        return;
    }
    BYTE byError;
    UserDataReadBytes(*pMassive, &byError, 1);
    LogQueryError(byError);
    EnableAllQuery();
}

// 0x10001CE0: BYTE result (2: BYTE error), BYTE kind (not checked), the users.
void CMainWindow::OnUserDataAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byResult;
    UserDataReadBytes(*pMassive, &byResult, 1);
    if (byResult == 2)
    {
        BYTE byError;
        UserDataReadBytes(*pMassive, &byError, 1);
        LogQueryError(byError);
        EnableAllQuery();
        return;
    }
    BYTE byKind;
    UserDataReadBytes(*pMassive, &byKind, 1);
    m_UserWindow.ReadUserData(pMassive);
}

// 0xB203 (0x10001DC0): the division manager could not relay a request; the rest of the message
// is skipped and every page can query again.
void CMainWindow::OnRelayFailed(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    if (pMsg)
        pMsg->SkipRemaining();
    EnableAllQuery();
}
