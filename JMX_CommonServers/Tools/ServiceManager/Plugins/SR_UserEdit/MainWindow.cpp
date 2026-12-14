#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "GameRefData.h"

using ServerFramework::CMassiveMsg;

enum
{
    OP_EDIT_REPLY = 0x8007,     // respuesta de los editores (0x4007 relevado por 0x7203)
    OP_RELAY_ACK = 0xB203,      // petición relevada sin manejador en el gestor
    OP_ACCOUNT_REPLY = 0xB411   // JID de la cuenta (respuesta de 0x7411)
};

// 0x10001000
CMainWindow::CMainWindow()
{
    C_ASSERT(FIELD_OFFSET(CMainWindow, m_msgHandlers) == 112);
    C_ASSERT(FIELD_OFFSET(CMainWindow, m_tabs) == 262252);
    memset(m_msgHandlers, 0, sizeof(m_msgHandlers));
    m_msgHandlers[OP_RELAY_ACK] = &CMainWindow::OnRelayAck;
    m_msgHandlers[OP_EDIT_REPLY] = &CMainWindow::OnEditReply;
    m_msgHandlers[OP_ACCOUNT_REPLY] = &CMainWindow::OnAccountReply;
}

// 0x100011A0 (0x10001180, destructor con borrado)
CMainWindow::~CMainWindow()
{
}

// 0x100012E0 (creacion de ventana y pestanas).
bool CMainWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!SMC_RegisterWindowClass(instance, NULL, "SR_UserEdit", (HBRUSH)(COLOR_MENU + 1)))
        return false;

    const RECT bounds = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "SR_UserEdit", "SR_UserEdit",
                           WS_CHILD | WS_VISIBLE, parent, instance, bounds, NULL))
        return false;

    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBackground);
    if (!m_tabs.Create(m_hWnd, instance))
        return false;
    m_tabs.SetColors(RGB(0, 255, 255), GetSysColor(COLOR_BTNFACE));

    if (!m_charPosition.Create(instance, &m_tabs))
        return false;
    m_tabs.AddTab("Char Pos.", m_charPosition.m_hWnd);

    if (!m_charNameChange.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Char Name", m_charNameChange.m_hWnd);

    if (!m_charAttr.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Char Stat.", m_charAttr.m_hWnd);

    if (!m_charPK.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Char PK", m_charPK.m_hWnd);

    if (!m_charItem.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Char Item", m_charItem.m_hWnd);

    if (!m_charTimedJob.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Char TimedJob", m_charTimedJob.m_hWnd);

    if (!m_charTrijob.Create(instance, &m_tabs))
        return false;
    m_tabs.AddTab("Occupation", m_charTrijob.m_hWnd);

    if (!m_trijobNick.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Occupation Nick", m_trijobNick.m_hWnd);

    if (!m_guild.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Guild", m_guild.m_hWnd);

    if (!m_guildItem.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Guild Item", m_guildItem.m_hWnd);

    if (!m_guildMemberNick.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("Guild Member Nick", m_guildMemberNick.m_hWnd);

    if (!m_trainingCamp.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("TrainingCamp", m_trainingCamp.m_hWnd);

    if (!m_trainingCampMember.Create(instance, m_tabs.m_hWnd))
        return false;
    m_tabs.AddTab("TrainingCampMember", m_trainingCampMember.m_hWnd);

    Show(SW_SHOW);
    Update();
    // Crea y carga los datos de referencia (el resultado no se mira).
    CGameRefData::GetInstance();
    return true;
}

// 0x100015C0.
void CMainWindow::Destroy()
{
    CGameRefData::DestroyInstance();
    m_charPosition.Destroy();
    m_charNameChange.Destroy();
    m_charAttr.Destroy();
    m_charPK.Destroy();
    m_charItem.Destroy();
    m_guild.Destroy();
    m_charTimedJob.Destroy();
    m_charTrijob.Destroy();
    m_trijobNick.Destroy();
    m_guildItem.Destroy();
    m_guildMemberNick.Destroy();
    m_trainingCamp.Destroy();
    m_trainingCampMember.Destroy();
}

// 0x10001680: despacha por la tabla de manejadores (+112), CMsg y CMassiveMsg por igual.
bool CMainWindow::OnMsg(CMsg* message, CMassiveMsg* massive)
{
    if (message)
    {
        // El opcode 0xFFFF se rechaza (el binario lee fuera de la tabla), aquí y abajo.
        if (message->GetOpcode() >= _countof(m_msgHandlers))
            return false;
        PFN_USEREDIT_MSG_HANDLER handler = m_msgHandlers[message->GetOpcode()];
        if (!handler)
            return false;
        (this->*handler)(message, NULL);
        return true;
    }
    if (massive)
    {
        if (massive->GetOpcode() >= _countof(m_msgHandlers))
            return false;
        PFN_USEREDIT_MSG_HANDLER handler = m_msgHandlers[massive->GetOpcode()];
        if (!handler)
            return false;
        (this->*handler)(NULL, massive);
    }
    return true;
}

// 0x10001720: respuesta 0xB411 (JID de la cuenta) para Char Name.
void CMainWindow::OnAccountReply(CMsg* message, CMassiveMsg*)
{
    // Un CMassiveMsg 0xB411 se ignora (el binario lee el message NULL).
    if (!message)
        return;
    m_charNameChange.OnAccountReply(*message);
}

// 0x10001740: 0xB203 (petición relevada sin manejador en el gestor): se descarta el resto.
void CMainWindow::OnRelayAck(CMsg* message, CMassiveMsg*)
{
    if (message)
        message->SkipRemaining();
}

// 0x10001760
static void LogEditError(BYTE error)
{
    switch (error)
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
    case 14:
        SMLog(SM_LOG_FATAL, "query error : ^2User in Game");
        break;
    case 15:
        SMLog(SM_LOG_FATAL, "query error : ^2Servers are in standby state!");
        break;
    default:
        SMLog(SM_LOG_FATAL, "query error : ^2Unknown..");
        break;
    }
}

// 0x100018A0: respuesta 0x8007 de los editores del gestor de shard.
void CMainWindow::OnEditReply(CMsg*, CMassiveMsg* massive)
{
    // Un CMsg 0x8007 se ignora (el binario lee el massive NULL).
    if (!massive)
        return;
    CMassiveMsg& message = *massive;
    BYTE status;
    message >> status;
    if (status == 2)
    {
        BYTE error;
        message >> error;
        LogEditError(error);
        m_charPosition.ResetControls();
        m_charNameChange.ResetControls();
        m_charAttr.ResetControls();
        m_charPK.ResetControls();
        m_charItem.ResetControls();
        m_guild.ResetControls();
        m_charTrijob.ResetControls();
        m_trijobNick.ResetControls();
        m_guildItem.ResetControls();
        m_charTimedJob.ResetControls();
        m_guildMemberNick.ResetControls();
        m_trainingCamp.ResetControls();
        m_trainingCampMember.ResetControls();
        return;
    }
    BYTE operation;
    BYTE editor;
    message >> operation;
    message >> editor;
    switch (editor)
    {
    case 0:
        if (operation)
            m_charPosition.OnUpdateReply(message);
        else
            m_charPosition.OnQueryReply(message);
        break;
    case 1:
        if (operation)
            m_charNameChange.OnRenameReply(message);
        else
            m_charNameChange.OnCharacterList(message);
        break;
    case 2:
        m_charAttr.OnDeleteReply(message);
        break;
    case 3:
        if (operation)
            m_charAttr.OnUpdateReply(message);
        else
            m_charAttr.OnQueryReply(message);
        break;
    case 4:
        if (operation)
            m_guild.OnUpdateReply(message);
        else
            m_guild.OnQueryReply(message);
        break;
    case 6:
        if (operation)
            m_charPK.OnUpdateReply(message);
        else
            m_charPK.OnQueryReply(message);
        break;
    case 7:
        if (operation)
            m_charTrijob.OnUpdateReply(message);
        else
            m_charTrijob.OnQueryReply(message);
        break;
    case 9:
    case 10:
    case 19:
        if (operation)
            m_charItem.OnUpdateReply(message);
        else
            m_charItem.OnQueryReply(message);
        break;
    case 11:
        if (operation)
            m_guildItem.OnUpdateReply(message);
        else
            m_guildItem.OnQueryReply(message);
        break;
    case 12:
        if (!operation)
            m_charTimedJob.OnQueryReply(message);
        break;
    case 13:
        if (operation)
            m_guildMemberNick.OnUpdateReply(message);
        else
            m_guildMemberNick.OnQueryReply(message);
        break;
    case 14:
        if (operation)
            m_trijobNick.OnUpdateReply(message);
        else
            m_trijobNick.OnQueryReply(message);
        break;
    case 15:
        if (operation)
            m_trainingCamp.OnUpdateReply(message);
        else
            m_trainingCamp.OnQueryReply(message);
        break;
    case 16:
        if (operation == 1)
            m_trainingCamp.OnDeleteReply(message);
        break;
    case 17:
        if (operation)
            m_trainingCampMember.OnUpdateReply(message);
        else
            m_trainingCampMember.OnQueryReply(message);
        break;
    case 18:
        if (operation == 1)
            m_trainingCampMember.OnDeleteReply(message);
        break;
    }
}

// 0x100016C0
LRESULT CMainWindow::OnSize(WPARAM, LPARAM)
{
    RECT bounds;
    GetClientRect(&bounds);
    MoveWindow(m_tabs.m_hWnd, 0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top, FALSE);
    return 0;
}

// 0x10001710
LRESULT CMainWindow::OnEraseBackground(WPARAM, LPARAM)
{
    return 1;
}
