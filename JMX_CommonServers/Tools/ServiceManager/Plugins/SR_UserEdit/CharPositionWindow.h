#pragma once

#include <list>
#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Registro de un punto de Setting\gmwpfort.dat (20 bytes, tal cual en el archivo): región,
// posición y mundo. La página los manda como los dos WORD y los tres float de la petición de
// posición (editor 0).
struct CHAR_POSITION_WAYPOINT
{
    WORD    wRegionID;  // +0   "ID" del texto del combo
    float   fX;         // +4
    float   fY;         // +8
    float   fZ;         // +12
    WORD    wWorldID;   // +16
};

// Elemento de la lista de puntos: el dato del elemento del combo y el registro.
struct CHAR_POSITION_WAYPOINT_ITEM
{
    int                     nIndex;     // +0
    CHAR_POSITION_WAYPOINT  waypoint;   // +4
};

// Pestaña "Char Pos." (editor 0, plantilla 101): consulta la posición de un personaje y la cambia
// por uno de los puntos de gmwpfort.dat.
class CCharPositionWindow : public ServerFramework::CWin32Dialog
{
public:
    CCharPositionWindow();
    virtual ~CCharPositionWindow();

    // La ventana padre es la CTabWindow de CMainWindow.
    bool Create(HINSTANCE instance, ServerFramework::CWindowBase* parent);
    void ResetControls();
    void Destroy();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    void EnableQuery(bool enabled);
    void EnableUpdate(bool enabled);
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnUpdate(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    LRESULT OnLoadWaypoints(WPARAM, LPARAM);
    bool LoadWaypoints(const char* path);

    HWND                                    m_shards;       // +124
    HWND                                    m_waypoints;    // +128
    WORD                                    m_shard;        // +132
    std::string                             m_character;    // +136
    std::list<CHAR_POSITION_WAYPOINT_ITEM>  m_waypointList; // +164
    CHAR_POSITION_WAYPOINT                  m_requested;    // +176 último punto enviado
};
