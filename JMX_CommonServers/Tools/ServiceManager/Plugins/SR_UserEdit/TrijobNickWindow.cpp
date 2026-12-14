#include "TrijobNickWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "SR_UserEdit.h"
#include "resource.h"

using ServerFramework::CMassiveMsg;

enum
{
    OP_RELAY_TO_BODY = 0x7203,
    OP_EDIT_CHARACTER = 0x4007,
    EDIT_OCCUPATION_NICK = 14,
    MAX_CHARACTER_NAME = 32,
    IDC_SHARDS = IDC_1000,
    IDC_CHARACTER = IDC_1001,
    IDC_QUERY = IDC_1002,
    IDC_CLEAR = IDC_1003,
    IDC_UPDATE = IDC_1004,
    IDC_CURRENT_NICK = IDC_1090,
    IDC_NEW_NICK = IDC_1091
};

// 0x10030910 (m_shards queda sin inicializar, como en el original).
CTrijobNickWindow::CTrijobNickWindow()
{
    m_shard = 0;
}

// 0x100309C0 (0x100309A0, destructor con borrado)
CTrijobNickWindow::~CTrijobNickWindow()
{
}

// 0x10030A80
bool CTrijobNickWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_TRIJOB_NICK_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CTrijobNickWindow::OnSize);
    InsertCommandHandler(IDC_QUERY, &CTrijobNickWindow::OnQuery);
    InsertCommandHandler(IDC_UPDATE, &CTrijobNickWindow::OnUpdate);
    InsertCommandHandler(IDC_CLEAR, &CTrijobNickWindow::OnClear);
    m_shards = GetItem(IDC_SHARDS);
    FillUserEditShards(m_shards, 0);
    EnableUpdate(false);
    return true;
}

// 0x10030B60
void CTrijobNickWindow::ResetControls()
{
    EnableUpdate(false);
    EnableQuery(true);
}

// 0x10030B80
void CTrijobNickWindow::Destroy()
{
    m_shard = 0;
    m_character.clear();
    m_nickname.clear();
}

// 0x10030BB0: {BYTE hay fila, char[17] apodo, BYTE}.
void CTrijobNickWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow;
    message >> hasRow;
    if (!hasRow)
    {
        SMLog(SM_LOG_FATAL, "Failed To Get Character Trijob Nickname.");
        return;
    }
    char nickname[17];
    BYTE end;
    message >> nickname;
    message >> end;
    // El apodo se termina en su búfer de 17 bytes (el binario no lo termina).
    nickname[sizeof(nickname) - 1] = 0;
    m_nickname.assign(nickname, strlen(nickname));
    if (m_nickname.empty())
    {
        SMLog(SM_LOG_WARNING, "This character does not have any trijob nickname!");
        return;
    }
    SetItemText(IDC_CURRENT_NICK, m_nickname.c_str());
    SetItemText(IDC_NEW_NICK, m_nickname.c_str());
    EnableUpdate(true);
    EnableQuery(false);
}

// 0x10030CD0: {BYTE ejecutada, LONG resultado, BYTE}.
void CTrijobNickWindow::OnUpdateReply(CMassiveMsg& message)
{
    BYTE executed;
    message >> executed;
    if (!executed)
    {
        SMLog(SM_LOG_FATAL, "Failed To Execute Query");
        return;
    }
    LONG result;
    BYTE end;
    message >> result;
    message >> end;
    if (result == 1)
    {
        // El apodo original también (el original deja el de la consulta anterior).
        SetItemText(IDC_CURRENT_NICK, m_nickname.c_str());
        SetItemText(IDC_NEW_NICK, m_nickname.c_str());
        EnableUpdate(true);
        EnableQuery(true);
        return;
    }
    const char* error;
    if (result == -2)
        error = "Failed to update Nick Name";
    else if (result == -1)
        error = "Dulplicated Nick Name";
    else
        error = "Unknown Error!";
    SMLog(SM_LOG_FATAL, "Failed To Update Character Trijob Nickname: %s", error);
}

// 0x10030E40
void CTrijobNickWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_CHARACTER, enabled);
    EnableItem(IDC_QUERY, enabled);
    EnableItem(IDC_SHARDS, enabled);
}

// 0x10030E80
void CTrijobNickWindow::EnableUpdate(bool enabled)
{
    EnableItem(IDC_NEW_NICK, enabled);
    EnableItem(IDC_UPDATE, enabled);
}

// 0x10030EB0
LRESULT CTrijobNickWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10030EC0
LRESULT CTrijobNickWindow::OnQuery(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_character = GetItemText(IDC_CHARACTER);
    if (m_character.empty() || !m_shard)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (m_character.size() > MAX_CHARACTER_NAME)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", MAX_CHARACTER_NAME);
        return 0;
    }
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_OCCUPATION_NICK) << m_character.c_str();
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x10031060: {nombre, apodo nuevo}.
LRESULT CTrijobNickWindow::OnUpdate(WPARAM, LPARAM)
{
    m_nickname = GetItemText(IDC_NEW_NICK);
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_OCCUPATION_NICK) << m_character.c_str()
             << m_nickname.c_str();
    g_pSMNet->SendMsg(message);
    EnableUpdate(false);
    return 0;
}

// 0x100311E0
LRESULT CTrijobNickWindow::OnClear(WPARAM, LPARAM)
{
    EnableUpdate(false);
    EnableQuery(true);
    m_character.clear();
    m_nickname.clear();
    SetItemText(IDC_CHARACTER, "");
    SetItemText(IDC_CURRENT_NICK, "");
    SetItemText(IDC_NEW_NICK, "");
    return 0;
}
