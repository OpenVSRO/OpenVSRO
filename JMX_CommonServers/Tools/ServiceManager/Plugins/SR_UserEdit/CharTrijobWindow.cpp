#include "CharTrijobWindow.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "SR_UserEdit.h"
#include "resource.h"

using ServerFramework::CMassiveMsg;
using ServerFramework::CWindowBase;

enum
{
    OP_RELAY_TO_BODY = 0x7203,
    OP_EDIT_CHARACTER = 0x4007,
    EDIT_CHARACTER_TRIJOB = 7
};

// 0x1001B130
static std::string GetTrijobTypeName(BYTE jobType)
{
    switch (jobType)
    {
    case 0: return "None";
    case 1: return "Trader";
    case 2: return "Robber";
    case 3: return "Hunter";
    default: return "";
    }
}

// 0x1001B200
static std::string GetTrijobLevelName(BYTE level)
{
    switch (level)
    {
    case 1: return "1";
    case 2: return "2";
    case 3: return "3";
    case 4: return "4";
    case 5: return "5";
    case 6: return "6";
    case 7: return "7";
    default: return "";
    }
}

// 0x1001AFD0
CCharTrijobWindow::CCharTrijobWindow()
{
    C_ASSERT(FIELD_OFFSET(CCharTrijobWindow, m_shard) == 136);
    C_ASSERT(FIELD_OFFSET(CCharTrijobWindow, m_character) == 140);
    C_ASSERT(FIELD_OFFSET(CCharTrijobWindow, m_current) == 168);
    C_ASSERT(FIELD_OFFSET(CCharTrijobWindow, m_edit) == 182);
    C_ASSERT(sizeof(CCharTrijobWindow) == 196);
    m_shard = 0;
    memset(&m_current, 0, sizeof(m_current));
    memset(&m_edit, 0, sizeof(m_edit));
}

// 0x1001B0A0
CCharTrijobWindow::~CCharTrijobWindow()
{
}

// 0x1001B300
bool CCharTrijobWindow::Create(HINSTANCE instance, CWindowBase* parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_TRIJOB_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CCharTrijobWindow::OnSize);
    InsertCommandHandler(IDC_1002, &CCharTrijobWindow::OnQuery);
    InsertCommandHandler(IDC_1004, &CCharTrijobWindow::OnUpdate);
    InsertCommandHandler(IDC_1003, &CCharTrijobWindow::OnClear);
    m_shards = GetItem(IDC_1000);
    FillUserEditShards(m_shards, 0);

    m_jobTypes = GetItem(IDC_1086);
    for (BYTE jobType = 0; jobType < 4; ++jobType)
        AddUserEditComboItem(m_jobTypes, GetTrijobTypeName(jobType).c_str(), jobType);
    SelectUserEditComboString(m_jobTypes, GetTrijobTypeName(0).c_str());

    m_levels = GetItem(IDC_1085);
    for (BYTE level = 1; level <= 7; ++level)
        AddUserEditComboItem(m_levels, GetTrijobLevelName(level).c_str(), level);
    SelectUserEditComboString(m_levels, GetTrijobLevelName(1).c_str());

    EnableUpdate(false);
    return true;
}

// 0x1001B930
void CCharTrijobWindow::ResetControls()
{
    EnableUpdate(false);
    EnableQuery(true);
}

// 0x1001B950
void CCharTrijobWindow::Destroy()
{
    m_shard = 0;
    m_character.clear();
}

// 0x1001B970
void CCharTrijobWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow = 0;
    message >> hasRow;
    if (!hasRow)
    {
        SMLog(SM_LOG_FATAL, "Failed To Get Character Trijob Information.");
        return;
    }
    BYTE end = 0;
    message >> m_current >> end;
    m_edit = m_current;
    SetItemText(IDC_1036, GetTrijobTypeName(m_current.byJobType).c_str());
    SetItemInt(IDC_1081, m_current.byLevel, false);
    SetItemInt(IDC_1082, m_current.dwExp, false);
    SetItemInt(IDC_1088, m_current.dwContribution, false);
    SetItemInt(IDC_1090, m_current.dwReward, false);
    SelectUserEditComboString(m_jobTypes, GetTrijobTypeName(m_current.byJobType).c_str());
    SelectUserEditComboString(m_levels, GetTrijobLevelName(m_current.byLevel).c_str());
    SetItemInt(IDC_1084, m_current.dwExp, false);
    SetItemInt(IDC_1089, m_current.dwContribution, false);
    SetItemInt(IDC_1091, m_current.dwReward, false);
    EnableUpdate(true);
    EnableQuery(false);
}

// 0x1001BBF0
void CCharTrijobWindow::OnUpdateReply(CMassiveMsg& message)
{
    BYTE executed = 0;
    message >> executed;
    if (!executed)
    {
        SMLog(SM_LOG_FATAL, "Failed To Execute Query");
        return;
    }
    LONG status = 0;
    BYTE end = 0;
    message >> status >> end;
    if (status == 1)
    {
        SetItemText(IDC_1036, GetTrijobTypeName(m_edit.byJobType).c_str());
        SetItemText(IDC_1081, GetTrijobLevelName(m_edit.byLevel).c_str());
        SetItemText(IDC_1082, GetItemText(IDC_1084).c_str());
        SetItemText(IDC_1088, GetItemText(IDC_1089).c_str());
        SetItemText(IDC_1090, GetItemText(IDC_1091).c_str());
        EnableUpdate(true);
        EnableQuery(true);
        return;
    }
    std::string error;
    if (status == -1)
        error = "Not Existing Name";
    else
        error = "Unknown Error!";
    // El texto nombra la ocupación (el original usa el de la página Char PK).
    SMLog(SM_LOG_FATAL, "Failed To Update Character Occupation: %s", error.c_str());
}

// 0x1001BF10
void CCharTrijobWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_1001, enabled);
    EnableItem(IDC_1002, enabled);
    EnableItem(IDC_1000, enabled);
}

// 0x1001BF50
void CCharTrijobWindow::EnableUpdate(bool enabled)
{
    EnableItem(IDC_1086, enabled);
    EnableItem(IDC_1085, enabled);
    EnableItem(IDC_1084, enabled);
    EnableItem(IDC_1089, enabled);
    EnableItem(IDC_1091, enabled);
    EnableItem(IDC_1004, enabled);
}

// 0x1001BFC0
LRESULT CCharTrijobWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x1001BFD0
LRESULT CCharTrijobWindow::OnQuery(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_character = GetItemText(IDC_1001);
    if (m_character.empty() || !m_shard)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (m_character.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 32);
        return 0;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_CHARACTER_TRIJOB) << m_character;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x1001C160 (el tercer campo lo valida 0x1001C4F0, copia de 0x100100B0).
LRESULT CCharTrijobWindow::OnUpdate(WPARAM, LPARAM)
{
    m_edit.byJobType = static_cast<BYTE>(ComboBox_GetCurSelData(m_jobTypes));
    m_edit.byLevel = static_cast<BYTE>(ComboBox_GetCurSelData(m_levels));
    if (!ReadUserEditNumber(GetItemText(IDC_1084), m_edit.dwExp) ||
        !ReadUserEditNumber(GetItemText(IDC_1089), m_edit.dwContribution) ||
        !ReadUserEditNumber(GetItemText(IDC_1091), m_edit.dwReward))
        return 0;
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_CHARACTER_TRIJOB) << m_character
             << m_edit.byJobType << m_edit.byLevel << m_edit.dwExp << m_edit.dwContribution
             << m_edit.dwReward;
    g_pSMNet->SendMsg(message);
    EnableUpdate(false);
    return 0;
}

// 0x1001C3E0
LRESULT CCharTrijobWindow::OnClear(WPARAM, LPARAM)
{
    EnableUpdate(false);
    EnableQuery(true);
    SetItemText(IDC_1001, "");
    SetItemText(IDC_1036, "");
    SetItemText(IDC_1081, "");
    SetItemText(IDC_1082, "");
    SetItemText(IDC_1088, "");
    SetItemText(IDC_1090, "");
    SendMessageA(m_jobTypes, CB_SETCURSEL, 0, 0);
    // El elemento 0, el nivel "1" (el original elige el 1, que es el nivel "2").
    SendMessageA(m_levels, CB_SETCURSEL, 0, 0);
    SetItemText(IDC_1084, "");
    SetItemText(IDC_1089, "");
    SetItemText(IDC_1091, "");
    memset(&m_edit, 0, sizeof(m_edit));
    return 0;
}
