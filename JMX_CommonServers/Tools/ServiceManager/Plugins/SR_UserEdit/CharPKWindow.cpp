#include "CharPKWindow.h"

#include <commctrl.h>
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
    EDIT_CHARACTER_PK = 6,
    MAX_CHARACTER_NAME = 32,
    IDC_SHARDS = IDC_1000,
    IDC_CHARACTER = IDC_1001,
    IDC_QUERY = IDC_1002,
    IDC_CLEAR = IDC_1003,
    IDC_UPDATE = IDC_1004,
    IDC_DAILY_PK = IDC_1048,
    IDC_TOTAL_PK = IDC_1049,
    IDC_PENALTY_POINT = IDC_1050,
    IDC_NEW_DAILY_PK = IDC_1051,
    IDC_NEW_PENALTY_POINT = IDC_1052,
    IDC_NEW_TOTAL_PK = IDC_1053
};

// 0x10016400 (m_shards queda sin inicializar, como en el original).
CCharPKWindow::CCharPKWindow()
{
    m_shard = 0;
    memset(&m_current, 0, sizeof(m_current));
    memset(&m_edit, 0, sizeof(m_edit));
}

// 0x100164C0 (0x100164A0, destructor con borrado)
CCharPKWindow::~CCharPKWindow()
{
}

// 0x10016550
bool CCharPKWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_PKWINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CCharPKWindow::OnSize);
    InsertCommandHandler(IDC_QUERY, &CCharPKWindow::OnQuery);
    InsertCommandHandler(IDC_UPDATE, &CCharPKWindow::OnUpdate);
    InsertCommandHandler(IDC_CLEAR, &CCharPKWindow::OnClear);
    m_shards = GetItem(IDC_SHARDS);
    FillUserEditShards(m_shards, 0);
    EnableUpdate(false);
    return true;
}

// 0x10016630
void CCharPKWindow::ResetControls()
{
    EnableUpdate(false);
    EnableQuery(true);
}

// 0x10016650
void CCharPKWindow::Destroy()
{
    m_shard = 0;
    m_character.clear();
}

// 0x10016670: {BYTE hay fila, CHAR_PK_DATA, BYTE}.
void CCharPKWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow;
    message >> hasRow;
    if (!hasRow)
    {
        SMLog(SM_LOG_FATAL, "Failed To Get PK Information.");
        return;
    }
    BYTE end;
    message >> m_current;
    message >> end;
    m_edit = m_current;
    SetItemInt(IDC_DAILY_PK, m_current.byDailyPK, false);
    SetItemInt(IDC_TOTAL_PK, m_current.wTotalPK, false);
    SetItemInt(IDC_PENALTY_POINT, m_current.dwPKPenaltyPoint, false);
    SetItemInt(IDC_NEW_DAILY_PK, m_edit.byDailyPK, false);
    SetItemInt(IDC_NEW_TOTAL_PK, m_edit.wTotalPK, false);
    SetItemInt(IDC_NEW_PENALTY_POINT, m_edit.dwPKPenaltyPoint, false);
    EnableUpdate(true);
    EnableQuery(false);
}

// 0x10016780: {BYTE ejecutada, LONG resultado, BYTE}.
void CCharPKWindow::OnUpdateReply(CMassiveMsg& message)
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
    if (result != 1)
    {
        SMLog(SM_LOG_FATAL, "Failed To Update Character PK Data: %s",
              result == -1 ? "Not Existing Name" : "Unknown Error!");
        return;
    }
    SetItemText(IDC_DAILY_PK, GetItemText(IDC_NEW_DAILY_PK).c_str());
    SetItemText(IDC_TOTAL_PK, GetItemText(IDC_NEW_TOTAL_PK).c_str());
    SetItemText(IDC_PENALTY_POINT, GetItemText(IDC_NEW_PENALTY_POINT).c_str());
    EnableUpdate(true);
    EnableQuery(true);
}

// 0x100169E0
void CCharPKWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_CHARACTER, enabled);
    EnableItem(IDC_QUERY, enabled);
    EnableItem(IDC_SHARDS, enabled);
}

// 0x10016A20
void CCharPKWindow::EnableUpdate(bool enabled)
{
    EnableItem(IDC_NEW_DAILY_PK, enabled);
    EnableItem(IDC_NEW_TOTAL_PK, enabled);
    EnableItem(IDC_NEW_PENALTY_POINT, enabled);
    EnableItem(IDC_UPDATE, enabled);
}

// 0x10016A70
LRESULT CCharPKWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10016A80
LRESULT CCharPKWindow::OnQuery(WPARAM, LPARAM)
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
             << BYTE(0) << BYTE(EDIT_CHARACTER_PK) << m_character;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x1000FE90, 0x10010000 y 0x100100B0 (BYTE, WORD y DWORD): ReadUserEditNumber, en
// DialogControls.h.

// 0x10016C10: {nombre, CHAR_PK_DATA} con los valores escritos en los campos nuevos.
LRESULT CCharPKWindow::OnUpdate(WPARAM, LPARAM)
{
    if (!ReadUserEditNumber(GetItemText(IDC_NEW_DAILY_PK), m_edit.byDailyPK))
        return 0;
    if (!ReadUserEditNumber(GetItemText(IDC_NEW_TOTAL_PK), m_edit.wTotalPK))
        return 0;
    if (!ReadUserEditNumber(GetItemText(IDC_NEW_PENALTY_POINT), m_edit.dwPKPenaltyPoint))
        return 0;
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_CHARACTER_PK) << m_character
             << m_edit.byDailyPK << m_edit.wTotalPK << m_edit.dwPKPenaltyPoint;
    g_pSMNet->SendMsg(message);
    EnableUpdate(false);
    return 0;
}

// 0x10016E60: no vacía el nombre guardado ni los valores consultados.
LRESULT CCharPKWindow::OnClear(WPARAM, LPARAM)
{
    EnableUpdate(false);
    EnableQuery(true);
    SetItemText(IDC_CHARACTER, "");
    SetItemText(IDC_DAILY_PK, "");
    SetItemText(IDC_TOTAL_PK, "");
    SetItemText(IDC_PENALTY_POINT, "");
    SetItemText(IDC_NEW_DAILY_PK, "");
    SetItemText(IDC_NEW_TOTAL_PK, "");
    SetItemText(IDC_NEW_PENALTY_POINT, "");
    memset(&m_edit, 0, sizeof(m_edit));
    return 0;
}
