#include "ItemEditDlg.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "GameRefData.h"
#include "ItemMagOptDlg.h"
#include "ItemUtil.h"
#include "ItemVarianceDlg.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
    // 0x10023CB0
    std::string DescribeMagic(const RefMagicOption& option, LONG value)
    {
        static const struct Description
        {
            const char* name;
            const char* text;
        } descriptions[] =
        {
            {"MATTR_STR", "STR +%d"}, {"MATTR_INT", "INT +%d"},
            {"MATTR_RESIST_FROSTBITE", "Frozen Time -%d%%"},
            {"MATTR_RESIST_ESHOCK", "Electric Shock -%d%%"},
            {"MATTR_RESIST_BURN", "Burning Time -%d%%"},
            {"MATTR_RESIST_POISON", "Poisoned Time -%d%%"},
            {"MATTR_RESIST_ZOMBIE", "Zombied Time -%d%%"},
            {"MATTR_ATHANASIA", "Athanasia(%d Times)"}, {"MATTR_SOLID", "Solid(%d Times)"},
            {"MATTR_LUCK", "Luck(%d Times)"}, {"MATTR_DUR", "Dur +%d%%"}, {"MATTR_HR", "HR +%d%%"},
            {"MATTR_EVADE_BLOCK", "Evade Block +%d%%"},
            {"MATTR_EVADE_CRITICAL", "Evade Critical +%d%%"},
            {"MATTR_ER", "Er +%d%%"}, {"MATTR_HP", "HP +%d"}, {"MATTR_MP", "MP +%d"},
            {"MATTR_ASTRAL", "Astral +%d"}, {"MATTR_REPAIR", "Rep +%d"},
            {"MATTR_AVATAR_STR", "Avatar STR +%d"}, {"MATTR_AVATAR_INT", "Avatar INT +%d"},
            {"MATTR_AVATAR_HR", "Avatar HR +%d%%"}, {"MATTR_AVATAR_ER", "Avatar ER +%d%%"},
            {"MATTR_AVATAR_HP", "Avatar HP +%d"}, {"MATTR_AVATAR_MP", "Avatar MP +%d"},
            {"MATTR_AVATAR_DRUA", "Avatar Damage Rate Up +%d%%"},
            {"MATTR_AVATAR_DARA", "Avatar Damage Absorption Rate Up +%d%%"},
            {"MATTR_AVATAR_MDIA", "Avatar Monster Defence Ignore %d Percentage"},
            {"MATTR_AVATAR_HPRG", "Avatar HP Regeneration Ratio +%d%%"},
            {"MATTR_AVATAR_MPRG", "Avatar MP Regeneration Ratio +%d%%"},
            {"MATTR_STR_AVATAR", "Avatar Extra MP Regeneration Ratio +%d%%"},
            {"MATTR_INT_AVATAR", "Avatar Extra MP Regeneration Ratio +%d%%"}
        };
        char text[256];
        if (option.AttrType.find('+') == std::string::npos)
        {
            if (option.AttrType.find('-') == std::string::npos)
                return "Unknown";
            if (IsUserEditMagicOption(option, "MATTR_DEC_MAXDUR"))
                // El valor de la opciÃ³n (el original pasa la direcciÃ³n de una cadena a %d).
                sprintf_s(text, sizeof(text), "Max Dura -%d%%", value);
            else if (IsUserEditMagicOption(option, "MATTR_NOT_REPARABLE"))
                sprintf_s(text, sizeof(text), "Unrepairable (Max Dura +%d%%)", option.Param[2]);
            else
                return "Unknown";
            return text;
        }
        if (IsUserEditMagicOption(option, "MATTR_REINFORCE_ITEM"))
        {
            const DWORD milliseconds = value;
            if (milliseconds < 60000)
                sprintf_s(text, sizeof(text), "Reinforce +%d (%d Sec)", option.Param[2],
                          milliseconds / 1000);
            else
                sprintf_s(text, sizeof(text), "Reinforce +%d (%d Min %d Sec)", option.Param[2],
                          milliseconds / 60000, milliseconds % 60000 / 1000);
            return text;
        }
        for (size_t index = 0; index < _countof(descriptions); ++index)
        {
            const Description& description = descriptions[index];
            if (IsUserEditMagicOption(option, description.name))
            {
                sprintf_s(text, sizeof(text), description.text, value);
                return text;
            }
        }
        return "Unknown";
    }
}

enum
{
    IDD_ITEM_EDIT = 108,
    ADD_ENTRY = 1,
    REMOVE_ENTRY,
    MODIFY_ENTRY
};

// 0x100110E0
CItemEditDlg::CItemEditDlg() : m_reference(NULL), m_varianceBits(0)
{
    m_dwParam = IDD_ITEM_EDIT;
    memset(&m_item, 0, sizeof(m_item));
}

// 0x100111B0
CItemEditDlg::~CItemEditDlg()
{
}

// 0x10024610
LRESULT CItemEditDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    m_variances = GetItem(IDC_1059);
    m_magic = GetItem(IDC_1058);
    SendMessageA(m_variances, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, 33);
    SendMessageA(m_magic, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, 33);
    const UserEditColumn varianceColumns[] = { {"Slot", 40, 0}, {"VarName", 200, 0}, {"Value", 40, 0} };
    const UserEditColumn magicColumns[] =
    {
        {"Idx", 30, 0}, {"ID", 25, 2}, {"OptName", 140, 0}, {"Desc", 110, 0}, {"Value", 60, 0}
    };
    AddUserEditColumns(m_variances, varianceColumns, _countof(varianceColumns));
    AddUserEditColumns(m_magic, magicColumns, _countof(magicColumns));
    InsertCommandHandler(IDC_1069, &CItemEditDlg::ValidateEnhancement);
    InsertCommandHandler(IDC_1065, &CItemEditDlg::ValidateVariance);
    InsertCommandHandler(IDC_1066, &CItemEditDlg::ValidateMagic);
    InsertCommandHandler(IDC_1071, &CItemEditDlg::ValidateCount);
    InsertCommandHandler(IDC_1074, &CItemEditDlg::ApplyVariance);
    InsertCommandHandler(IDC_1003, &CItemEditDlg::Refresh);
    InsertMsgHandler(WM_NOTIFY, &CItemEditDlg::OnNotify);
    CGameRefData* data = CGameRefData::GetInstance();
    m_reference = data ? data->GetRefObjItem(m_item.refItemID) : NULL;
    return Refresh(0, 0);
}

// 0x100248A0
LRESULT CItemEditDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    if (!m_reference)
        return 0;
    // Only equipment goes through the enhancement and variance controls in Refresh.
    const RefTypeID& type = m_reference->TypeID;
    if (!type.Bionic && type.TypeID1 == 3 && type.TypeID2 == 1
        && (!ReadUserEditNumber(GetItemText(IDC_1064), m_item.enhancement)
            || !ReadUserEditNumber(GetItemText(IDC_1063), m_item.variance)))
        return 0;
    if (!ReadUserEditNumber(GetItemText(IDC_1068), m_item.countOrDurability))
        return 0;
    CGameRefData* data = CGameRefData::GetInstance();
    m_item.magicCount = 0;
    for (size_t index = 0; index < m_options.size(); ++index)
    {
        UserEditMagicOption option = m_options[index];
        if (!option.id)
            continue;
        const RefMagicOption* reference = data ? data->GetRefMagicOption(option.id) : NULL;
        if (reference && IsUserEditMagicOption(*reference, "MATTR_REPAIR"))
            ++option.value;
        m_item.magic[m_item.magicCount++] = option;
    }
    strcpy_s(m_item.creator, 17, GetItemText(IDC_1067).c_str());
    if (MessageBoxA(NULL, "CAUTION: Are you want to modify this item permanantly?",
                    "Item modify", MB_YESNO | MB_ICONWARNING) != IDYES)
        return 0;
    return CWin32Dialog::OnOK(wParam, lParam);
}

// 0x10024860
LRESULT CItemEditDlg::Refresh(WPARAM, LPARAM)
{
    ShowBasicFields();
    ListView_DeleteAllItems(m_variances);
    ListView_DeleteAllItems(m_magic);
    if (!m_reference)
    {
        EnableStage(0);
        return 0;
    }
    const RefTypeID& type = m_reference->TypeID;
    if (type.Bionic || type.TypeID1 != 3 || type.TypeID2 != 1)
    {
        UpdateMaximum();
        EnableStage(4);
        return 0;
    }
    m_varianceBits = m_item.variance;
    char variance[32];
    _i64toa_s(m_item.variance, variance, sizeof(variance), 10);
    SetItemText(IDC_1061, variance);
    SetItemText(IDC_1063, variance);
    SetItemInt(IDC_1062, m_item.enhancement, true);
    SetItemInt(IDC_1064, m_item.enhancement, true);
    m_options.assign(_countof(m_item.magic), UserEditMagicOption());
    CGameRefData* data = CGameRefData::GetInstance();
    for (size_t index = 0; index < m_options.size() && index < m_item.magicCount; ++index)
    {
        m_options[index] = m_item.magic[index];
        const RefMagicOption* option = data ? data->GetRefMagicOption(m_options[index].id) : NULL;
        if (option && IsUserEditMagicOption(*option, "MATTR_REPAIR"))
            --m_options[index].value;
    }
    ShowVariance();
    ShowMagic();
    EnableStage(1);
    return 0;
}

// 0x10025320
void CItemEditDlg::ShowBasicFields()
{
    SetItemInt(IDC_1056, static_cast<UINT>(m_item.id), true);
    SetItemText(IDC_1070, GetUserEditItemName(m_item.refItemID).c_str());
    SetItemInt(IDC_1055, m_item.slot, true);
    SetItemText(IDC_1054, std::string(m_item.owner, strnlen(m_item.owner, sizeof(m_item.owner))).c_str());
    const std::string creator(m_item.creator, strnlen(m_item.creator, sizeof(m_item.creator)));
    SetItemText(IDC_1057, creator.c_str());
    SetItemInt(IDC_1060, m_item.countOrDurability, true);
    SetItemText(IDC_1067, creator.c_str());
    SendMessageA(GetItem(IDC_1067), EM_SETLIMITTEXT, 16, 0);
    SetItemInt(IDC_1068, m_item.countOrDurability, true);
    SetItemText(IDC_1072, "");
}

// Dibujo de las filas de 0x10025470 y 0x10025A20.
void CItemEditDlg::ShowVariance()
{
    ListView_DeleteAllItems(m_variances);
    for (BYTE slot = 0; slot < 12; ++slot)
    {
        const int value = static_cast<int>((m_varianceBits >> (5 * slot)) & 31);
        if (!value)
            continue;
        const int row = static_cast<int>(ListView_AppendItemText(m_variances, "", slot));
        ListView_SetItemTextF(m_variances, row, 0, "%d", slot);
        ListView_SetItemTextF(m_variances, row, 1, "%s", GetUserEditVarianceName(*m_reference, slot));
        ListView_SetItemTextF(m_variances, row, 2, "%d", value);
    }
}

// 0x100256B0. Las opciones se muestran en el orden de sus ranuras.
void CItemEditDlg::ShowMagic()
{
    ListView_DeleteAllItems(m_magic);
    CGameRefData* data = CGameRefData::GetInstance();
    for (size_t slot = 0; slot < m_options.size(); ++slot)
    {
        const UserEditMagicOption& value = m_options[slot];
        if (!value.id)
            continue;
        const RefMagicOption* option = data ? data->GetRefMagicOption(value.id) : NULL;
        const int row = static_cast<int>(ListView_AppendItemText(m_magic, "", slot));
        ListView_SetItemTextF(m_magic, row, 0, "%d", slot);
        ListView_SetItemTextF(m_magic, row, 1, "%d", static_cast<WORD>(value.id));
        ListView_SetItemTextF(m_magic, row, 2, "%s", option ? option->MOptName128.c_str() : "");
        if (option)
            ListView_SetItemTextF(m_magic, row, 3, "%s", DescribeMagic(*option, value.value).c_str());
        ListView_SetItemTextF(m_magic, row, 4, "%d", value.value);
    }
}

// 0x10025930, 0x10025960, 0x100259B0 y 0x100259E0.
void CItemEditDlg::EnableStage(unsigned stage)
{
    EnableItem(IDC_1064, stage == 1);
    EnableItem(IDC_1069, stage == 1);
    EnableItem(IDC_1063, stage == 2);
    EnableItem(IDC_1059, stage == 2);
    EnableItem(IDC_1065, stage == 2);
    EnableItem(IDC_1074, stage == 2);
    EnableItem(IDC_1058, stage == 3);
    EnableItem(IDC_1066, stage == 3);
    EnableItem(IDC_1067, stage == 4);
    EnableItem(IDC_1068, stage == 4);
    EnableItem(IDC_1071, stage == 4);
    EnableItem(IDOK, stage == 5);
}

// 0x10024CB0
LRESULT CItemEditDlg::ValidateEnhancement(WPARAM, LPARAM)
{
    BYTE enhancement;
    if (ReadUserEditNumber(GetItemText(IDC_1064), enhancement))
        EnableStage(2);
    else
        SMLog(SM_LOG_WARNING, "Invalid OptLvl Value, OptLvl : 0 ~ 255");
    return 0;
}

// 0x10024D80
LRESULT CItemEditDlg::ValidateVariance(WPARAM, LPARAM)
{
    __int64 bits;
    if (ReadUserEditNumber(GetItemText(IDC_1063), bits))
        EnableStage(3);
    return 0;
}

// 0x100250E0
LRESULT CItemEditDlg::ValidateMagic(WPARAM, LPARAM)
{
    EnableStage(4);
    UpdateMaximum();
    return 0;
}

// 0x10025100
LRESULT CItemEditDlg::ValidateCount(WPARAM, LPARAM)
{
    if (!m_reference)
        return 0;
    const RefTypeID& type = m_reference->TypeID;
    if (!type.Bionic && type.TypeID1 == 3 && type.TypeID2 == 1
        && (type.TypeID3 == 5 || type.TypeID3 == 7 || type.TypeID3 == 12 || type.TypeID3 == 13))
    {
        EnableStage(5);
        return 0;
    }
    LONG maximum;
    LONG count;
    if (!ReadUserEditNumber(GetItemText(IDC_1072), maximum)
        || !ReadUserEditNumber(GetItemText(IDC_1068), count))
        return 0;
    if (count <= 0)
        SMLog(SM_LOG_WARNING, "Count/Duration must be lager than 0");
    else if (count > maximum)
        SMLog(SM_LOG_WARNING, "Count/Duration is lager than maximum");
    else
        EnableStage(5);
    return 0;
}

// 0x10024DA0 y 0x10024430.
void CItemEditDlg::UpdateMaximum()
{
    const RefTypeID& type = m_reference->TypeID;
    int maximum = m_reference->MaxStack;
    if (!type.Bionic && type.TypeID1 == 3 && type.TypeID2 == 1)
    {
        if (type.TypeID3 == 5 || type.TypeID3 == 12)
        {
            SetItemInt(IDC_1072, 0, true);
            SetItemInt(IDC_1060, 0, true);
            SetItemInt(IDC_1068, 0, true);
            EnableItem(IDC_1068, false);
            return;
        }
        __int64 bits = 0;
        if (!ReadUserEditNumber(GetItemText(IDC_1063), bits))
            return;
        const float base = static_cast<float>(m_reference->Dur_L
                          + (bits & 31) * (m_reference->Dur_U - m_reference->Dur_L) / 32.0);
        maximum = static_cast<int>(base);
        CGameRefData* data = CGameRefData::GetInstance();
        for (size_t index = 0; data && index < m_options.size(); ++index)
        {
            const UserEditMagicOption& value = m_options[index];
            const RefMagicOption* option = value.id ? data->GetRefMagicOption(value.id) : NULL;
            if (!option)
                continue;
            double percent;
            if (IsUserEditMagicOption(*option, "MATTR_DEC_MAXDUR"))
                percent = -static_cast<double>(static_cast<DWORD>(value.value));
            else if (IsUserEditMagicOption(*option, "MATTR_INC_MAXDUR"))
                percent = static_cast<DWORD>(value.value);
            else if (IsUserEditMagicOption(*option, "MATTR_NOT_REPARABLE"))
                percent = static_cast<DWORD>(option->Param[2]);
            else
                continue;
            maximum = static_cast<int>(static_cast<float>(base + percent * base / 100.0));
            break;
        }
    }
    SetItemInt(IDC_1072, maximum, true);
    SetItemInt(IDC_1060, m_item.countOrDurability, true);
    SetItemInt(IDC_1068, m_item.countOrDurability, true);
}

// 0x10025A20
LRESULT CItemEditDlg::ApplyVariance(WPARAM, LPARAM)
{
    if (!m_reference)
        return 0;
    __int64 bits = 0;
    if (!ReadUserEditNumber(GetItemText(IDC_1063), bits))
        return 0;
    m_varianceBits = bits;
    ShowVariance();
    return 0;
}

// 0x10025C40 y 0x10025C70.
LRESULT CItemEditDlg::OnNotify(WPARAM control, LPARAM data)
{
    const NMHDR* header = reinterpret_cast<const NMHDR*>(data);
    if (!m_reference || header->code != NM_RCLICK || (control != IDC_1058 && control != IDC_1059))
        return 0;
    const HWND list = header->hwndFrom;
    LVITEMA item = {0};
    item.mask = LVIF_PARAM;
    item.iItem = static_cast<int>(ListView_GetFirstSelectedItem(list));
    CWin32Control_PopupMenu menu;
    menu.AppendItemF(MF_STRING, ADD_ENTRY, "Add New");
    int slot = -1;
    if (item.iItem != -1 && SendMessageA(list, LVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item)))
    {
        slot = static_cast<int>(item.lParam);
        menu.AppendItemF(MF_STRING, REMOVE_ENTRY, "Remove Selected");
        menu.AppendItemF(MF_STRING, MODIFY_ENTRY, "Modify Selected");
    }
    const int command = menu.TrackAtCursor(m_hWnd);
    if (command && control == IDC_1059)
        EditVariance(command, slot);
    else if (command)
        EditMagic(command, slot);
    return 0;
}

// 0x10025ED0, 0x10026120, 0x10026180 y 0x10026420.
void CItemEditDlg::EditVariance(int command, int slot)
{
    BYTE value = 0;
    if (command != REMOVE_ENTRY)
    {
        const BYTE initial = slot < 0 ? 0 : static_cast<BYTE>((m_varianceBits >> (5 * slot)) & 31);
        CItemVarianceDlg dialog(*m_reference, command == ADD_ENTRY ? 255 : static_cast<BYTE>(slot),
                                command == ADD_ENTRY ? 0 : initial);
        dialog.m_hInstance = m_hInstance;
        dialog.m_hParent = m_hParent;
        if (dialog.DoModal() != IDOK)
            return;
        slot = dialog.GetSlot();
        value = dialog.GetValue();
        if (command == ADD_ENTRY && ((m_varianceBits >> (slot * 5)) & 31)
            && MessageBoxA(NULL, "Same Slot Exists! Overwrite?", "Variance Slot",
                           MB_YESNO | MB_ICONWARNING) != IDYES)
            return;
    }
    if (slot < 0 || slot >= 12)
        return;
    const unsigned shift = 5 * slot;
    const unsigned __int64 mask = 31;
    m_varianceBits = (m_varianceBits & ~(mask << shift)) | (static_cast<unsigned __int64>(value) << shift);
    char text[32];
    _i64toa_s(m_varianceBits, text, sizeof(text), 10);
    SetItemText(IDC_1063, text);
    ShowVariance();
}

// 0x100265B0, 0x10026A70 y 0x10026AD0.
void CItemEditDlg::EditMagic(int command, int slot)
{
    UserEditMagicOption option = {0, 0};
    if (command == ADD_ENTRY)
    {
        slot = 0;
        while (slot < static_cast<int>(m_options.size()) && m_options[slot].id)
            ++slot;
    }
    if (slot < 0 || slot >= static_cast<int>(m_options.size()))
        return;
    if (command != REMOVE_ENTRY)
    {
        option = m_options[slot];
        CItemMagOptDlg dialog(*m_reference, option, m_options);
        dialog.m_hInstance = m_hInstance;
        dialog.m_hParent = m_hParent;
        if (dialog.DoModal() != IDOK)
            return;
        option = dialog.GetOption();
    }
    m_options[slot] = option;
    ShowMagic();
}
