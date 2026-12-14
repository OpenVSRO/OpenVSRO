#include "CharAttrWindow.h"

#include <commctrl.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "GameRefData.h"
#include "SR_UserEdit.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
    enum
    {
        EDIT_DELETE_CHARACTER = 2,
        EDIT_CHARACTER_STATS = 3,
        MAX_CHARACTER_NAME = 32,
        MAX_LEVEL = 140
    };
}

// 0x1000E490
CCharAttrWindow::~CCharAttrWindow()
{
}

// 0x1000E520
bool CCharAttrWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_ATTR_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CCharAttrWindow::OnSize);
    InsertCommandHandler(IDC_1002, &CCharAttrWindow::OnQuery);
    InsertCommandHandler(IDC_1047, &CCharAttrWindow::OnCalculate);
    InsertCommandHandler(IDC_1051, &CCharAttrWindow::OnValidate);
    InsertCommandHandler(IDC_1003, &CCharAttrWindow::OnDelete);
    InsertCommandHandler(IDC_1004, &CCharAttrWindow::OnUpdate);
    InsertCommandHandler(IDC_1006, &CCharAttrWindow::OnClear);
    m_shards = GetItem(IDC_1000);
    m_validation = GetItem(IDC_1005);
    FillUserEditShards(m_shards, 0);
    AddUserEditComboItem(m_validation, "Severe Validate", 0);
    AddUserEditComboItem(m_validation, "Simple Validate", 1);
    SendMessageA(m_validation, CB_SETCURSEL, 0, 0);
    return true;
}

// 0x1000E680
void CCharAttrWindow::Destroy()
{
    m_shard = 0;
    m_character.clear();
}

// 0x1000E6A0
void CCharAttrWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow;
    message >> hasRow;
    if (!hasRow)
    {
        // El texto nombra la pÃ¡gina (el original usa el del editor de gremios).
        SMLog(SM_LOG_FATAL, "Failed To Get Character Stat Information.");
        return;
    }
    BYTE end;
    message >> m_original >> end;
    m_edited = m_original;
    SetItemInt(IDC_1034, m_original.currentLevel, false);
    SetItemInt(IDC_1048, m_original.maximumLevel, false);
    SetItemInt(IDC_1036, m_original.strength, false);
    SetItemInt(IDC_1037, m_original.intellect, false);
    SetItemInt(IDC_1039, m_original.remainingStat, false);
    SetItemInt(IDC_1038, m_original.remainingSkill, false);
    char gold[256];
    _i64toa_s(m_original.gold, gold, sizeof(gold), 10);
    SetItemText(IDC_1070, gold);
    char experience[32];
    _i64toa_s(m_original.experience, experience, sizeof(experience), 10);
    SetItemText(IDC_1040, experience);
    SetItemInt(IDC_1035, m_edited.currentLevel, false);
    SetItemInt(IDC_1049, m_edited.maximumLevel, false);
    SetItemInt(IDC_1045, m_edited.strength, false);
    SetItemInt(IDC_1044, m_edited.intellect, false);
    SetItemInt(IDC_1042, m_edited.remainingStat, false);
    SetItemInt(IDC_1041, m_edited.remainingSkill, false);
    SetItemText(IDC_1071, gold);
    SetItemText(IDC_1043, experience);
    EnableEditing(true);
    EnableItem(IDC_1051, true);
    EnableItem(IDC_1003, true);
}

// 0x1000E920
void CCharAttrWindow::EnableEditing(bool enabled)
{
    const int controls[] = { IDC_1035, IDC_1049, IDC_1045, IDC_1044, IDC_1042,
                             IDC_1041, IDC_1071, IDC_1005 };
    for (size_t index = 0; index < _countof(controls); ++index)
        EnableItem(controls[index], enabled);
}

// 0x1000E9B0
void CCharAttrWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_1001, enabled);
    EnableItem(IDC_1002, enabled);
    EnableItem(IDC_1000, enabled);
    SetItemText(IDC_1051, "Validate!");
}

// 0x1000EA00
void CCharAttrWindow::EnableExperience(bool enabled)
{
    EnableItem(IDC_1043, enabled);
    EnableItem(IDC_1046, enabled);
    EnableItem(IDC_1047, enabled);
    EnableItem(IDC_1004, enabled);
}

// 0x1000EA40
void CCharAttrWindow::ResetControls()
{
    EnableQuery(true);
    EnableEditing(false);
    EnableExperience(false);
}

// 0x1000EA60
void CCharAttrWindow::OnDeleteReply(CMassiveMsg& message)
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
    message >> result >> end;
    if (result == 1)
    {
        SMLog(0, "Succeeded To Delete Character");
        EnableQuery(true);
        return;
    }
    const char* error = "Unknown Error!";
    switch (result)
    {
    case -1: error = "Not Existing Name"; break;
    case -2: error = "Not Existing User"; break;
    case -3: error = "Invalid Character Slot"; break;
    case -4: error = "Cannot Delete Guild Master Character"; break;
    case -10001: error = "Failed To Delete Inventory Slots"; break;
    case -10002: error = "Failed To Delete Cos Data"; break;
    case -10003: error = "Failed To Delete From Guild"; break;
    case -10004: error = "Failed To Delete From _DeletedChar"; break;
    case -10005: error = "Failed To Delete From _User"; break;
    case -10006: error = "Failed To Delete From _Char"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Delete Character: %s", error);
}

// 0x1000EC80
void CCharAttrWindow::OnUpdateReply(CMassiveMsg& message)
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
    message >> result >> end;
    if (result == 1)
    {
        OnClear(0, 0);
        EnableQuery(true);
        return;
    }
    SMLog(SM_LOG_FATAL, "Failed To Edit Character: %s",
          result == -1 ? "Character NOT Exists" : "Unknown Error!");
}

// Prefijo de las peticiones de 0x1000EDD0, 0x1000F7C0 y 0x1000F8B0.
CMsg* CCharAttrWindow::AllocRequest(BYTE operation, BYTE editor)
{
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "Cannot find shard information");
        return NULL;
    }
    CMsg* message = g_pSMNet->AllocMsg(0x7203);
    *message << shard->wManagerID << WORD(0x4007) << operation << editor << m_character;
    return message;
}

// 0x1000EDC0
LRESULT CCharAttrWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x1000EDD0
LRESULT CCharAttrWindow::OnQuery(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_character = GetItemText(IDC_1001);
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
    CMsg* message = AllocRequest(0, EDIT_CHARACTER_STATS);
    if (message)
    {
        g_pSMNet->SendMsg(message);
        EnableQuery(false);
    }
    return 0;
}

// 0x1000EF60
LRESULT CCharAttrWindow::OnCalculate(WPARAM, LPARAM)
{
    BYTE percent;
    if (!ReadUserEditNumber(GetItemText(IDC_1046), percent) || percent > 100)
    {
        SMLog(SM_LOG_WARNING, "Invalid Percentage Value: 0~100");
        return 0;
    }
    __int64 maximum = 0;
    if (!ReadUserEditNumber(GetItemText(IDC_1050), maximum) || maximum <= 0)
        return 0;
    const __int64 value = (maximum / 100) * percent + (maximum % 100) * percent / 100;
    char text[32];
    _i64toa_s(value, text, sizeof(text), 10);
    SetItemText(IDC_1043, text);
    return 0;
}

// 0x1000F0C0
bool CCharAttrWindow::ValidateExperience()
{
    __int64 maximum = 0;
    return ReadUserEditNumber(GetItemText(IDC_1050), maximum) && maximum > 0
        && ReadUserEditNumber(GetItemText(IDC_1043), m_edited.experience)
        && m_edited.experience >= 0 && m_edited.experience <= maximum;
}

// 0x1000F1D0
bool CCharAttrWindow::ValidateAttributes(bool severe) const
{
    if (m_edited.currentLevel > MAX_LEVEL)
        SMLog(SM_LOG_WARNING, "Invalid Current Level!");
    else if (m_edited.maximumLevel > MAX_LEVEL)
        SMLog(SM_LOG_WARNING, "Invalid Max Level!");
    else if (m_edited.currentLevel > m_edited.maximumLevel)
        SMLog(SM_LOG_WARNING, "Current Level must be smaller than Max Level!");
    else
    {
        const int remaining = 5 * m_edited.currentLevel - 5 + 40
                              - m_edited.strength - m_edited.intellect;
        if (!severe || m_edited.remainingStat == remaining)
            return true;
        SMLog(SM_LOG_WARNING, "Remain Stat Point must be %d!", remaining);
    }
    return false;
}

// Lectura de campos de 0x1000F280.
bool CCharAttrWindow::ReadAttributes()
{
    return ReadUserEditNumber(GetItemText(IDC_1035), m_edited.currentLevel)
        && ReadUserEditNumber(GetItemText(IDC_1049), m_edited.maximumLevel)
        && ReadUserEditNumber(GetItemText(IDC_1045), m_edited.strength)
        && ReadUserEditNumber(GetItemText(IDC_1044), m_edited.intellect)
        && ReadUserEditNumber(GetItemText(IDC_1042), m_edited.remainingStat)
        && ReadUserEditNumber(GetItemText(IDC_1041), m_edited.remainingSkill)
        && ReadUserEditNumber(GetItemText(IDC_1071), m_edited.gold);
}

// 0x1000F280
void CCharAttrWindow::Lock()
{
    SetItemText(IDC_1051, "Unlock!");
    EnableItem(IDC_1005, false);
    EnableEditing(false);
    if (!ReadAttributes() || !ValidateAttributes(ComboBox_GetCurSelData(m_validation) == 0))
    {
        SetItemText(IDC_1051, "Validate!");
        EnableEditing(true);
        EnableExperience(false);
        return;
    }
    CGameRefData* data = CGameRefData::GetInstance();
    const RefLevelExpOffset* level = data ? data->GetRefLevelExpOffset(m_edited.currentLevel) : NULL;
    if (!level || level->Exp_C <= 1)
    {
        Unlock();
        return;
    }
    char maximum[32];
    _i64toa_s(level->Exp_C - 1, maximum, sizeof(maximum), 10);
    SetItemText(IDC_1050, maximum);
    SetItemInt(IDC_1046, 0, true);
    EnableExperience(true);
}

// 0x1000F660
void CCharAttrWindow::Unlock()
{
    SetItemText(IDC_1051, "Validate!");
    EnableItem(IDC_1003, true);
    EnableItem(IDC_1051, true);
    EnableItem(IDC_1005, true);
    EnableEditing(true);
    EnableExperience(false);
    SendMessageA(m_validation, CB_SETCURSEL, 0, 0);
}

// 0x1000F6D0
LRESULT CCharAttrWindow::OnValidate(WPARAM, LPARAM)
{
    if (GetItemText(IDC_1051) == "Unlock!")
        Unlock();
    else
        Lock();
    return 0;
}

// 0x1000F7C0
LRESULT CCharAttrWindow::OnDelete(WPARAM, LPARAM)
{
    if (MessageBoxA(NULL, "CAUTION: Do you want delete this character permanantly ?",
                    "Character Delete", MB_YESNO | MB_ICONWARNING) != IDYES)
        return 0;
    CMsg* message = AllocRequest(1, EDIT_DELETE_CHARACTER);
    if (message)
    {
        g_pSMNet->SendMsg(message);
        EnableEditing(false);
        EnableExperience(false);
        EnableItem(IDC_1003, false);
    }
    return 0;
}

// 0x1000F8B0
LRESULT CCharAttrWindow::OnUpdate(WPARAM, LPARAM)
{
    if (!ValidateExperience())
    {
        SMLog(SM_LOG_WARNING, "Invalid experience for the selected level");
        return 0;
    }
    CMsg* message = AllocRequest(1, EDIT_CHARACTER_STATS);
    if (message)
    {
        EnableExperience(false);
        *message << m_edited.currentLevel << m_edited.maximumLevel
                 << m_edited.strength << m_edited.intellect << m_edited.remainingStat
                 << m_edited.remainingSkill << m_edited.gold << m_edited.experience;
        g_pSMNet->SendMsg(message);
    }
    return 0;
}

// 0x1000FA80
LRESULT CCharAttrWindow::OnClear(WPARAM, LPARAM)
{
    const int controls[] = { IDC_1034, IDC_1048, IDC_1036, IDC_1037, IDC_1039, IDC_1038,
                             IDC_1070, IDC_1040, IDC_1035, IDC_1049, IDC_1045, IDC_1044,
                             IDC_1042, IDC_1041, IDC_1071, IDC_1043, IDC_1046, IDC_1050 };
    for (size_t index = 0; index < _countof(controls); ++index)
        SetItemText(controls[index], "");
    EnableEditing(false);
    EnableExperience(false);
    EnableQuery(true);
    EnableItem(IDC_1003, false);
    SetItemText(IDC_1051, "Validate!");
    return 0;
}
