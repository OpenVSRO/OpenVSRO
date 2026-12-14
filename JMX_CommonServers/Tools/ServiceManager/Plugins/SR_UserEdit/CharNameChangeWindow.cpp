#include "CharNameChangeWindow.h"

#include <commctrl.h>
#include <stdlib.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "SR_UserEdit.h"
#include "resource.h"

using namespace ServerFramework;

enum
{
    OP_QUERY_ACCOUNT = 0x7411,
    OP_RELAY_TO_BODY = 0x7203,
    OP_EDIT_CHARACTER = 0x4007,
    EDIT_CHARACTER_NAME = 1,
    ACCOUNT_ERROR_NOT_FOUND = 1,
    IDC_SHARDS = IDC_1000,
    IDC_QUERY_CHARACTERS = IDC_1002,
    IDC_SELECT_CHARACTER = IDC_1003,
    IDC_RENAME = IDC_1004,
    IDC_ACCOUNT_NAME = IDC_1014,
    IDC_CHARACTERS = IDC_1016,
    IDC_SELECTED_NAME = IDC_1019,
    IDC_NEW_NAME = IDC_1020,
    IDC_QUERY_ACCOUNT = IDC_1021,
    IDC_CLEAR = IDC_1022
};

// 0x10014FC0
CCharNameChangeWindow::CCharNameChangeWindow()
{
    m_shards = NULL;
    m_characters = NULL;
    m_shard = 0;
    m_characterId = 0;
    m_accountId = 0;
    m_row = -1;
}

// 0x10015090 (0x10015070, destructor con borrado)
CCharNameChangeWindow::~CCharNameChangeWindow()
{
}

// 0x10015150
bool CCharNameChangeWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_NAME_CHANGE_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CCharNameChangeWindow::OnSize);
    InsertCommandHandler(IDC_QUERY_ACCOUNT, &CCharNameChangeWindow::OnQueryAccount);
    InsertCommandHandler(IDC_QUERY_CHARACTERS, &CCharNameChangeWindow::OnQueryCharacters);
    InsertCommandHandler(IDC_SELECT_CHARACTER, &CCharNameChangeWindow::OnSelectCharacter);
    InsertCommandHandler(IDC_RENAME, &CCharNameChangeWindow::OnRename);
    InsertCommandHandler(IDC_CLEAR, &CCharNameChangeWindow::OnClear);
    m_shards = GetItem(IDC_SHARDS);
    m_characters = GetItem(IDC_CHARACTERS);
    FillUserEditShards(m_shards, 0);
    SendMessageA(m_characters, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    SendMessageA(m_characters, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | LVS_EX_GRIDLINES);
    const UserEditColumn columns[] = { { "CharID", 100, 0 }, { "CharName", 200, 0 } };
    AddUserEditColumns(m_characters, columns, _countof(columns));
    SendMessageA(m_shards, CB_SETCURSEL, 0, 0);
    EnableItem(IDC_RENAME, false);
    EnableItem(IDC_SELECT_CHARACTER, false);
    EnableItem(IDC_CHARACTERS, false);
    EnableItem(IDC_NEW_NAME, false);
    EnableItem(IDC_QUERY_CHARACTERS, false);
    EnableItem(IDC_SHARDS, false);
    SetFocus(GetItem(IDC_ACCOUNT_NAME));
    return true;
}

// 0x10015350
void CCharNameChangeWindow::ResetControls()
{
    SendMessageA(m_shards, CB_SETCURSEL, 0, 0);
    EnableItem(IDC_RENAME, false);
    EnableItem(IDC_SELECT_CHARACTER, false);
    EnableItem(IDC_CHARACTERS, false);
    EnableItem(IDC_NEW_NAME, false);
    EnableItem(IDC_QUERY_CHARACTERS, false);
    EnableItem(IDC_SHARDS, false);
    EnableItem(IDC_ACCOUNT_NAME, true);
    EnableItem(IDC_QUERY_ACCOUNT, true);
    SetFocus(GetItem(IDC_ACCOUNT_NAME));
    ListView_DeleteAllItems(m_characters);
}

// 0x10015410
void CCharNameChangeWindow::Destroy()
{
    m_row = -1;
    m_accountId = 0;
    m_shard = 0;
    m_characterId = 0;
    m_accountName.clear();
    m_newName.clear();
}

// 0x10015460: respuesta 0xB411 {status, JID} o {2, error}.
void CCharNameChangeWindow::OnAccountReply(CMsg& message)
{
    BYTE status;
    message >> status;
    if (status == 2)
    {
        BYTE error;
        message >> error;
        SMLog(SM_LOG_WARNING, "Failed To Get User JID [%s, %s]", m_accountName.c_str(),
              error == ACCOUNT_ERROR_NOT_FOUND ? "cannot find user" : "internal error");
        EnableItem(IDC_ACCOUNT_NAME, true);
        EnableItem(IDC_QUERY_ACCOUNT, true);
        SetFocus(GetItem(IDC_ACCOUNT_NAME));
        return;
    }
    message >> m_accountId;
    EnableItem(IDC_SHARDS, true);
    EnableItem(IDC_QUERY_CHARACTERS, true);
}

// 0x10015590: lista de personajes {BYTE hay fila, CHAR_NAME_ROW}..., terminada por un 0.
void CCharNameChangeWindow::OnCharacterList(CMassiveMsg& message)
{
    ListView_DeleteAllItems(m_characters);
    int index = 0;
    BYTE hasRow;
    message >> hasRow;
    while (hasRow)
    {
        CHAR_NAME_ROW character;
        message >> character;
        if (character.nCharID)
        {
            const int row = static_cast<int>(ListView_AppendItemText(m_characters, "", index++));
            ListView_SetItemTextF(m_characters, row, 0, "%d", character.nCharID);
            // El nombre se termina en su búfer de 64 bytes (el binario no lo termina).
            character.szCharName[sizeof(character.szCharName) - 1] = 0;
            ListView_SetItemTextF(m_characters, row, 1, "%s", character.szCharName);
        }
        message >> hasRow;
    }
    EnableItem(IDC_SELECT_CHARACTER, true);
    EnableItem(IDC_CHARACTERS, true);
}

// 0x100156A0
void CCharNameChangeWindow::OnRenameReply(CMassiveMsg& message)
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
        EnableItem(IDC_SELECT_CHARACTER, true);
        EnableItem(IDC_CHARACTERS, true);
        ListView_SetItemTextF(m_characters, m_row, 1, "%s", m_newName.c_str());
        return;
    }
    const char* error;
    switch (result)
    {
    case -4: error = "Failed To Rename"; break;
    case -3: error = "Same Name Exists"; break;
    case -2: error = "Not Existing Name"; break;
    case -1: error = "Invalid Name Length"; break;
    default: error = "Unknown Error!"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Update Character Name: %s", error);
}

// 0x10015870
LRESULT CCharNameChangeWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10015880
LRESULT CCharNameChangeWindow::OnClear(WPARAM, LPARAM)
{
    Destroy();
    ResetControls();
    return 0;
}

// 0x10015990
LRESULT CCharNameChangeWindow::OnQueryAccount(WPARAM, LPARAM)
{
    m_accountName = GetItemText(IDC_ACCOUNT_NAME);
    if (m_accountName.empty())
        SMLog(SM_LOG_WARNING, "please type user name");
    else if (m_accountName.size() > 128)
        SMLog(SM_LOG_WARNING, "user name is under 128 bytes");
    else
    {
        CMsg* message = g_pSMNet->AllocMsg(OP_QUERY_ACCOUNT);
        *message << m_accountName;
        g_pSMNet->SendMsg(message);
        EnableItem(IDC_ACCOUNT_NAME, false);
        EnableItem(IDC_QUERY_ACCOUNT, false);
    }
    return 0;
}

// 0x10015AB0
LRESULT CCharNameChangeWindow::OnQueryCharacters(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    if (!m_shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "cannot find shard information.");
        return 0;
    }
    EnableItem(IDC_SHARDS, false);
    EnableItem(IDC_ACCOUNT_NAME, false);
    EnableItem(IDC_QUERY_CHARACTERS, false);

    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_CHARACTER_NAME) << m_accountId;
    g_pSMNet->SendMsg(message);
    return 0;
}

// 0x10015BE0
LRESULT CCharNameChangeWindow::OnSelectCharacter(WPARAM, LPARAM)
{
    const int selected = static_cast<int>(ListView_GetFirstSelectedItem(m_characters));
    if (selected == -1)
        return 0;
    m_row = selected;
    const std::string id = ListView_GetItemTextString(m_characters, selected, 0);
    const std::string name = ListView_GetItemTextString(m_characters, selected, 1);
    m_characterId = atol(id.c_str());
    SetItemText(IDC_SELECTED_NAME, name.c_str());
    EnableItem(IDC_RENAME, true);
    EnableItem(IDC_NEW_NAME, true);
    SetFocus(GetItem(IDC_NEW_NAME));
    return 0;
}

// 0x10015D60: petición {JID, 0, CharID, nombre actual, nombre nuevo}.
LRESULT CCharNameChangeWindow::OnRename(WPARAM, LPARAM)
{
    EnableItem(IDC_SELECT_CHARACTER, false);
    EnableItem(IDC_CHARACTERS, false);
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "cannot find shard information.");
        return 0;
    }
    m_newName = GetItemText(IDC_NEW_NAME);
    const std::string selectedName = GetItemText(IDC_SELECTED_NAME);
    SMLog(SM_LOG_NOTIFY, "Updating CharName: %s -> %s", selectedName.c_str(), m_newName.c_str());
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_CHARACTER_NAME) << m_accountId << DWORD(0)
             << m_characterId << selectedName.c_str() << m_newName;
    g_pSMNet->SendMsg(message);
    return 0;
}
