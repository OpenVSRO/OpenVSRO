#include "CharPositionWindow.h"

#include <commdlg.h>
#include <stdio.h>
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
    EDIT_CHARACTER_POSITION = 0
};

// 0x10017FF0: abre HKLM\SOFTWARE\Joymax\Silkroad o, si no existe, Silkroad_TestIn. Una clave
// reciÃ©n creada no cuenta: se borra.
static bool OpenSilkroadKey(HKEY* key)
{
    DWORD disposition;
    LONG result = RegCreateKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Joymax\\Silkroad", 0, NULL, 0,
                                  KEY_READ, NULL, key, &disposition);
    if (result == ERROR_SUCCESS && disposition != REG_CREATED_NEW_KEY)
        return true;
    // Solo se borra (y se cierra) una clave reciÃ©n creada (el original tambiÃ©n borra la clave
    // que no pudo abrir y, si falla la segunda apertura, cierra otra vez la primera clave).
    if (result != ERROR_SUCCESS)
        return false;
    RegDeleteKeyA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Joymax\\Silkroad");
    RegCloseKey(*key);
    result = RegCreateKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Joymax\\Silkroad_TestIn", 0, NULL,
                             0, KEY_READ, NULL, key, &disposition);
    if (result != ERROR_SUCCESS)
        return false;
    if (disposition != REG_CREATED_NEW_KEY)
        return true;
    RegDeleteKeyA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Joymax\\Silkroad_TestIn");
    RegCloseKey(*key);
    return false;
}

// 0x10017E10: la ruta de Setting\gmwpfort.dat bajo el InstallPath del cliente (MAX_PATH).
static bool FindWaypointFile(char* path)
{
    HKEY key = NULL;
    if (!OpenSilkroadKey(&key))
        return false;
    DWORD type;
    BYTE installPath[MAX_PATH + 1];
    DWORD size = MAX_PATH; // el binario la deja sin inicializar
    memset(installPath, 0, sizeof(installPath));
    LONG result = RegQueryValueExA(key, "InstallPath", NULL, &type, installPath, &size);
    RegCloseKey(key);
    if (result != ERROR_SUCCESS)
        return false;
    _snprintf_s(path, MAX_PATH, MAX_PATH, "%s\\%s", reinterpret_cast<const char*>(installPath),
                "Setting\\gmwpfort.dat");
    return true;
}

// 0x10016F20
CCharPositionWindow::CCharPositionWindow()
{
    C_ASSERT(FIELD_OFFSET(CCharPositionWindow, m_character) == (sizeof(void*) == 8 ? 232 : 136));
    C_ASSERT(FIELD_OFFSET(CCharPositionWindow, m_waypointList) == (sizeof(void*) == 8 ? 264 : 164));
    C_ASSERT(FIELD_OFFSET(CCharPositionWindow, m_requested) == (sizeof(void*) == 8 ? 280 : 176));
    C_ASSERT(sizeof(CCharPositionWindow) == (sizeof(void*) == 8 ? 304 : 196));
    m_requested.fX = 0.0f;
    m_requested.wRegionID = 0;
    m_requested.fY = 0.0f;
    m_requested.wWorldID = 0;
    m_requested.fZ = 0.0f;
}

// 0x10016FF0
CCharPositionWindow::~CCharPositionWindow()
{
}

// 0x10017090
bool CCharPositionWindow::Create(HINSTANCE instance, CWindowBase* parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_POSITION_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CCharPositionWindow::OnSize);
    InsertCommandHandler(IDC_1002, &CCharPositionWindow::OnQuery);
    InsertCommandHandler(IDC_1008, &CCharPositionWindow::OnUpdate);
    InsertCommandHandler(IDC_1009, &CCharPositionWindow::OnClear);
    InsertCommandHandler(IDC_1080, &CCharPositionWindow::OnLoadWaypoints);
    m_shards = GetItem(IDC_1000);
    m_waypoints = GetItem(IDC_1007);
    FillUserEditShards(m_shards, 0);
    ShowWindow(GetItem(IDC_1080), SW_SHOW);

    char path[MAX_PATH + 1] = { 0 };
    if (!FindWaypointFile(path))
    {
        SMLog(SM_LOG_NOTIFY, "SR_UserEdit : SilkRoad Client is not Installed");
        return true;
    }
    SendMessageA(m_waypoints, CB_RESETCONTENT, 0, 0);
    m_waypointList.clear();
    if (!LoadWaypoints(path))
        SMLog(SM_LOG_NOTIFY, "SR_UserEdit : Cannot load waypoint file");
    return true;
}

// 0x10017280
void CCharPositionWindow::ResetControls()
{
    EnableQuery(true);
}

// 0x10017290
void CCharPositionWindow::Destroy()
{
    m_requested.fX = 0.0f;
    m_requested.fY = 0.0f;
    m_requested.fZ = 0.0f;
    m_requested.wRegionID = 0;
    m_requested.wWorldID = 0;
    m_shard = 0;
    m_character.clear();
    m_waypointList.clear();
}

// 0x10017310
void CCharPositionWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow = 0;
    message >> hasRow;
    if (!hasRow)
    {
        SMLog(SM_LOG_WARNING, "Failed To Get Character Position Data");
        return;
    }
    WORD region = 0;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    message >> region >> x >> y >> z;
    SetItemInt(IDC_1003, region, true);
    char text[260];
    sprintf_s(text, 0xFF, "%f", x);
    SetItemText(IDC_1006, text);
    sprintf_s(text, 0xFF, "%f", y);
    SetItemText(IDC_1005, text);
    sprintf_s(text, 0xFF, "%f", z);
    SetItemText(IDC_1004, text);
    EnableUpdate(true);
    EnableQuery(true);
}

// 0x10017470
void CCharPositionWindow::OnUpdateReply(CMassiveMsg& message)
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
        SetItemInt(IDC_1003, m_requested.wRegionID, true);
        char text[260];
        sprintf_s(text, 0xFF, "%f", m_requested.fX);
        SetItemText(IDC_1006, text);
        sprintf_s(text, 0xFF, "%f", m_requested.fY);
        SetItemText(IDC_1005, text);
        sprintf_s(text, 0xFF, "%f", m_requested.fZ);
        SetItemText(IDC_1004, text);
        EnableUpdate(true);
        EnableQuery(true);
        return;
    }
    std::string error;
    switch (status)
    {
    case -4: error = "Failed To Modify"; break;
    case -3: error = "Same Name Exists"; break;
    case -2: error = "Not Existing Name"; break;
    case -1: error = "Invalid Name Length"; break;
    default: error = "Unknown Error!"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Update Character Position: %s", error.c_str());
}

// 0x100176E0
void CCharPositionWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_1001, enabled);
    EnableItem(IDC_1002, enabled);
    EnableItem(IDC_1000, enabled);
}

// 0x10017720
void CCharPositionWindow::EnableUpdate(bool enabled)
{
    EnableItem(IDC_1008, enabled);
    EnableItem(IDC_1007, enabled);
}

// 0x10017750
LRESULT CCharPositionWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10017760
LRESULT CCharPositionWindow::OnQuery(WPARAM, LPARAM)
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
             << BYTE(0) << BYTE(EDIT_CHARACTER_POSITION) << m_character;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x100178F0: manda el punto elegido en el combo (el dato del elemento es nIndex).
LRESULT CCharPositionWindow::OnUpdate(WPARAM, LPARAM)
{
    if (SendMessageA(m_waypoints, CB_GETCURSEL, 0, 0) == CB_ERR)
    {
        SMLog(SM_LOG_WARNING, "Please select a waypoint");
        return 0;
    }
    const int index = static_cast<int>(ComboBox_GetCurSelData(m_waypoints));
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
        return 0;
    for (std::list<CHAR_POSITION_WAYPOINT_ITEM>::const_iterator it = m_waypointList.begin();
         it != m_waypointList.end(); ++it)
    {
        if (it->nIndex != index)
            continue;
        const CHAR_POSITION_WAYPOINT& waypoint = it->waypoint;
        CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
        *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
                 << BYTE(1) << BYTE(EDIT_CHARACTER_POSITION) << m_character
                 << waypoint.wRegionID << waypoint.fX << waypoint.fY << waypoint.fZ
                 << waypoint.wWorldID;
        m_requested = waypoint;
        g_pSMNet->SendMsg(message);
        // El original desactiva dos veces.
        EnableUpdate(false);
        EnableUpdate(false);
        return 0;
    }
    return 0;
}

// 0x10017BB0
LRESULT CCharPositionWindow::OnClear(WPARAM, LPARAM)
{
    SetItemText(IDC_1003, "");
    SetItemText(IDC_1006, "");
    SetItemText(IDC_1005, "");
    SetItemText(IDC_1004, "");
    SendMessageA(m_waypoints, CB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    EnableQuery(true);
    EnableUpdate(false);
    return 0;
}

// 0x10017C20: count (DWORD) y, por punto, la longitud del nombre (DWORD), el nombre y el
// registro de 20 bytes. AÃ±ade cada punto a la lista y al combo.
bool CCharPositionWindow::LoadWaypoints(const char* path)
{
    FILE* file = NULL;
    // Solo lectura (el original lo abre para lectura y escritura y falla en una carpeta
    // protegida).
    if (fopen_s(&file, path, "rb"))
        return false;
    char name[MAX_PATH + 1] = { 0 };
    DWORD count = 0;
    fread(&count, 4, 1, file);
    int index = static_cast<int>(m_waypointList.size());
    for (DWORD loaded = 0; loaded < count; ++loaded)
    {
        DWORD length = 0;
        fread(&length, 4, 1, file);
        memset(name, 0, sizeof(name));
        // La longitud se limita al bÃºfer y el resto del nombre se salta (el binario lee la
        // longitud del archivo entera en el bÃºfer de la pila).
        DWORD stored = length < sizeof(name) ? length : sizeof(name) - 1;
        fread(name, 1, stored, file);
        if (stored < length)
            fseek(file, (long)(length - stored), SEEK_CUR);
        CHAR_POSITION_WAYPOINT waypoint;
        fread(&waypoint, sizeof(waypoint), 1, file);
        CHAR_POSITION_WAYPOINT_ITEM item;
        item.nIndex = index;
        item.waypoint = waypoint;
        m_waypointList.push_back(item);
        ServerFramework::ComboBox_AddStringFmtWithData(
            m_waypoints, index++, "< ID : %d, Name : %s, X:%f, Y:%f, Z:%f , WorldID : %d>",
            waypoint.wRegionID, name, waypoint.fX, waypoint.fY, waypoint.fZ, waypoint.wWorldID);
    }
    fclose(file);
    return true;
}

// 0x10017EE0: elige otro gmwpfort.dat y lo carga en lugar del actual.
LRESULT CCharPositionWindow::OnLoadWaypoints(WPARAM, LPARAM)
{
    char path[MAX_PATH + 1] = { 0 };
    OPENFILENAMEA dialog;
    memset(&dialog, 0, sizeof(dialog));
    dialog.lStructSize = OPENFILENAME_SIZE_VERSION_400A;
    dialog.hwndOwner = m_hWnd;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = "Position file(gmwpfort.dat)\0gmwpfort.dat\0";
    dialog.Flags = OFN_READONLY;
    if (GetOpenFileNameA(&dialog))
    {
        SendMessageA(m_waypoints, CB_RESETCONTENT, 0, 0);
        m_waypointList.clear();
        if (!LoadWaypoints(path))
            SMLog(SM_LOG_FATAL, "SR_UserEdit : Cannot load waypoint file");
    }
    return 0;
}
