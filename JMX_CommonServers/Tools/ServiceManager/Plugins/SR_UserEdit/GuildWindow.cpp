#include "GuildWindow.h"

#include <stdio.h>
#include <stdlib.h>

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
    EDIT_GUILD = 4,
    // Argumento de la consulta (CDS_FLAG_GUILD del ShardManager): 1 el nombre es de un
    // personaje, otro valor el del gremio.
    GUILD_QUERY_BY_CHAR_NAME = 1,
    GUILD_QUERY_BY_GUILD_NAME = 2,
    // Elementos del combo "Edit Type".
    GUILD_EDIT_NAME = 0,
    GUILD_EDIT_STAT = 1
};

// 0x100227B0: los textos del cambio antes de mandarlo.
static bool ValidateGuildValues(const std::string& level, const std::string& newName,
                                const std::string& gatheredSP, const std::string& lastCrestRev,
                                const std::string& curCrestRev)
{
    if (newName.size() < 2 || newName.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "Invalid Guild Name Length! [2~%d]", 32);
        return false;
    }
    if (level.find_first_not_of("0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "Guild Level must be numeric!");
        return false;
    }
    long levelValue = atol(level.c_str());
    if (levelValue > 5 || !levelValue)
    {
        SMLog(SM_LOG_WARNING, "Invalid Guild Level!");
        return false;
    }
    if (gatheredSP.find_first_not_of("0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "Guild SP Point must be numeric!");
        return false;
    }
    if (lastCrestRev.find_first_not_of("0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "Last Crest Rev. must be numeric!");
        return false;
    }
    if (curCrestRev.find_first_not_of("0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "Current Crest Rev. must be numeric!");
        return false;
    }
    return true;
}

// 0x100228E0
static bool ConfirmGuildEdit()
{
    return MessageBoxA(NULL, "Don't Edit Guild Information In Service Time. Proceed ?",
                       "Guild Edit Warning", MB_YESNO | MB_ICONWARNING) == IDYES;
}

// 0x100212E0
CGuildWindow::CGuildWindow()
{
    C_ASSERT(FIELD_OFFSET(CGuildWindow, m_shard) == 132);
    C_ASSERT(FIELD_OFFSET(CGuildWindow, m_name) == 136);
    C_ASSERT(sizeof(CGuildWindow) == 164);
}

// 0x10021370
CGuildWindow::~CGuildWindow()
{
}

// 0x10021400
bool CGuildWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_GUILD_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CGuildWindow::OnSize);
    InsertCommandHandler(IDC_1024, &CGuildWindow::OnQueryByCharName);
    InsertCommandHandler(IDC_1025, &CGuildWindow::OnQueryByGuildName);
    InsertCommandHandler(IDC_1004, &CGuildWindow::OnUpdate);
    InsertCommandHandler(IDC_1003, &CGuildWindow::OnClear);
    InsertCommandHandlerWithCode(this, IDC_1079, CBN_SELCHANGE, &CGuildWindow::OnEditTypeChange);
    m_shards = GetItem(IDC_1000);
    FillUserEditShards(m_shards, 0);
    m_editTypes = GetItem(IDC_1079);
    AddUserEditComboItem(m_editTypes, "Update Guild Name", GUILD_EDIT_NAME);
    AddUserEditComboItem(m_editTypes, "Update Guild Stat", GUILD_EDIT_STAT);
    SendMessageA(m_editTypes, CB_SETCURSEL, 0, 0);
    return true;
}

// 0x10021550
void CGuildWindow::Destroy()
{
    m_shard = 0;
    m_name.clear();
}

// 0x10021570
void CGuildWindow::ResetControls()
{
    EnableItem(IDC_1000, true);
    EnableItem(IDC_1023, true);
    EnableItem(IDC_1025, true);
    EnableItem(IDC_1024, true);
    SetFocus(GetItem(IDC_1023));
}

// 0x100215D0: "Update Guild Name" deja editar el nombre nuevo; "Update Guild Stat", los datos.
LRESULT CGuildWindow::OnEditTypeChange(WPARAM, LPARAM)
{
    if (ComboBox_GetCurSelData(m_editTypes) == GUILD_EDIT_NAME)
    {
        EnableItem(IDC_1030, true);
        EnableItem(IDC_1032, false);
        EnableItem(IDC_1031, false);
        EnableItem(IDC_1036, false);
        EnableItem(IDC_1035, false);
    }
    else
    {
        EnableItem(IDC_1030, false);
        EnableItem(IDC_1032, true);
        EnableItem(IDC_1031, true);
        EnableItem(IDC_1036, true);
        EnableItem(IDC_1035, true);
    }
    return 0;
}

// 0x10021680
void CGuildWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow = 0;
    message >> hasRow;
    if (!hasRow)
    {
        SMLog(SM_LOG_FATAL, "Failed To Get Guild Information.");
        return;
    }
    GUILD_EDIT_ROW row;
    BYTE end = 0;
    message >> row >> end;
    SetItemText(IDC_1027, row.szName);
    SetItemText(IDC_1030, row.szName);
    char text[256];
    sprintf_s(text, 0xFF, "%d", row.byLevel);
    SetItemText(IDC_1029, text);
    SetItemText(IDC_1032, text);
    sprintf_s(text, 0xFF, "%d", row.dwGatheredSP);
    SetItemText(IDC_1028, text);
    SetItemText(IDC_1031, text);
    sprintf_s(text, 0xFF, "%d", row.dwLastCrestRev);
    SetItemText(IDC_1034, text);
    SetItemText(IDC_1036, text);
    sprintf_s(text, 0xFF, "%d", row.dwCurCrestRev);
    SetItemText(IDC_1033, text);
    SetItemText(IDC_1035, text);
    SendMessageA(m_editTypes, CB_SETCURSEL, 0, 0);
    EnableItem(IDC_1030, true);
    EnableItem(IDC_1032, false);
    EnableItem(IDC_1031, false);
    EnableItem(IDC_1004, true);
    EnableItem(IDC_1079, true);
    EnableItem(IDC_1035, false);
    EnableItem(IDC_1036, false);
    SetFocus(GetItem(IDC_1030));
}

// 0x100218D0
void CGuildWindow::OnUpdateReply(CMassiveMsg& message)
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
        SMLog(SM_LOG_NOTIFY, "Succeeded To Update Guild");
        EnableItem(IDC_1030, false);
        EnableItem(IDC_1032, false);
        EnableItem(IDC_1031, false);
        std::string newName = GetItemText(IDC_1030);
        std::string level = GetItemText(IDC_1032);
        std::string gatheredSP = GetItemText(IDC_1031);
        SetItemText(IDC_1027, newName.c_str());
        SetItemText(IDC_1029, level.c_str());
        // El SP original (1028); el original reescribe el campo nuevo (1031).
        SetItemText(IDC_1028, gatheredSP.c_str());
        std::string lastCrestRev = GetItemText(IDC_1036);
        std::string curCrestRev = GetItemText(IDC_1035);
        SetItemText(IDC_1034, lastCrestRev.c_str());
        SetItemText(IDC_1033, curCrestRev.c_str());
        ResetControls();
        return;
    }
    std::string error;
    switch (status)
    {
    case -4: error = "Failed To Rename"; break;
    case -3: error = "Same Name Exists"; break;
    case -2: error = "Not Existing Name"; break;
    case -1: error = "Invalid Name Length"; break;
    default: error = "Unknown Error!"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Update Guild: %s", error.c_str());
}

// 0x10021CE0
LRESULT CGuildWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10021CF0
LRESULT CGuildWindow::OnQueryByCharName(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_name = GetItemText(IDC_1023);
    if (m_name.empty() || !m_shard)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (m_name.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 32);
        return 0;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_GUILD) << BYTE(GUILD_QUERY_BY_CHAR_NAME) << m_name;
    g_pSMNet->SendMsg(message);
    EnableItem(IDC_1000, false);
    EnableItem(IDC_1023, false);
    EnableItem(IDC_1025, false);
    EnableItem(IDC_1024, false);
    EnableItem(IDC_1030, false);
    EnableItem(IDC_1032, false);
    EnableItem(IDC_1031, false);
    EnableItem(IDC_1035, false);
    EnableItem(IDC_1036, false);
    return 0;
}

// 0x10021F20
LRESULT CGuildWindow::OnQueryByGuildName(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_name = GetItemText(IDC_1023);
    if (m_name.empty() || !m_shard)
    {
        SMLog(SM_LOG_WARNING, "please type guild name or select shard");
        return 0;
    }
    if (m_name.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "guild name is under %d bytes", 32);
        return 0;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_GUILD) << BYTE(GUILD_QUERY_BY_GUILD_NAME) << m_name;
    g_pSMNet->SendMsg(message);
    EnableItem(IDC_1000, false);
    EnableItem(IDC_1023, false);
    EnableItem(IDC_1025, false);
    EnableItem(IDC_1024, false);
    EnableItem(IDC_1035, false);
    EnableItem(IDC_1036, false);
    return 0;
}

// 0x10022120: manda el nombre mostrado (1027), el nuevo (1030) y los datos; el ShardManager
// cambia los datos si los dos nombres son iguales y, si no, renombra el gremio.
LRESULT CGuildWindow::OnUpdate(WPARAM, LPARAM)
{
    if (!ConfirmGuildEdit())
        return 0;
    std::string name = GetItemText(IDC_1027);
    std::string newName = GetItemText(IDC_1030);
    std::string level = GetItemText(IDC_1032);
    std::string gatheredSP = GetItemText(IDC_1031);
    std::string lastCrestRev = GetItemText(IDC_1036);
    std::string curCrestRev = GetItemText(IDC_1035);
    if (!ValidateGuildValues(level, newName, gatheredSP, lastCrestRev, curCrestRev))
    {
        MessageBoxA(NULL, "Invalid Values!!", "Guild Edit Warning", MB_ICONWARNING);
        return 0;
    }
    BYTE levelValue = static_cast<BYTE>(atol(level.c_str()));
    DWORD gatheredSPValue = atol(gatheredSP.c_str());
    DWORD lastCrestRevValue = atol(lastCrestRev.c_str());
    DWORD curCrestRevValue = atol(curCrestRev.c_str());
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER) << BYTE(1) << BYTE(EDIT_GUILD)
             << name.c_str() << newName.c_str() << levelValue << gatheredSPValue
             << lastCrestRevValue << curCrestRevValue;
    g_pSMNet->SendMsg(message);
    return 0;
}

// 0x10022640
LRESULT CGuildWindow::OnClear(WPARAM, LPARAM)
{
    EnableItem(IDC_1004, false);
    EnableItem(IDC_1030, false);
    EnableItem(IDC_1032, false);
    EnableItem(IDC_1031, false);
    EnableItem(IDC_1025, true);
    EnableItem(IDC_1024, true);
    EnableItem(IDC_1023, true);
    EnableItem(IDC_1000, true);
    SetItemText(IDC_1030, "");
    SetItemText(IDC_1031, "");
    SetItemText(IDC_1032, "");
    SetItemText(IDC_1027, "");
    SetItemText(IDC_1028, "");
    SetItemText(IDC_1029, "");
    EnableItem(IDC_1035, false);
    EnableItem(IDC_1036, false);
    SetItemText(IDC_1035, "");
    SetItemText(IDC_1033, "");
    SetItemText(IDC_1036, "");
    SetItemText(IDC_1034, "");
    return 0;
}
