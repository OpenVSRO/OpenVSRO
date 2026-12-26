#pragma once

#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Fila de _Guild de la respuesta de consulta (77 bytes).
#pragma pack(push, 1)
struct GUILD_EDIT_ROW
{
    char    szName[64];         // +0
    BYTE    byLevel;            // +64
    DWORD   dwGatheredSP;       // +65
    DWORD   dwLastCrestRev;     // +69
    DWORD   dwCurCrestRev;      // +73
};
#pragma pack(pop)

// Pestaña "Guild" (editor 4, plantilla 104): nombre y datos de un gremio, buscado por el nombre
// de un personaje o por el del gremio.
class CGuildWindow : public ServerFramework::CWin32Dialog
{
public:
    CGuildWindow();
    virtual ~CGuildWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnEditTypeChange(WPARAM, LPARAM);
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQueryByCharName(WPARAM, LPARAM);
    LRESULT OnQueryByGuildName(WPARAM, LPARAM);
    LRESULT OnUpdate(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);

    HWND        m_shards;       // +124
    HWND        m_editTypes;    // +128
    WORD        m_shard;        // +132
    std::string m_name;         // +136 nombre buscado (personaje o gremio)
};
