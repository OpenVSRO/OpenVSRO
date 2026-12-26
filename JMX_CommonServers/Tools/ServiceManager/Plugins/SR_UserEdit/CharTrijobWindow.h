#pragma once

#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Fila de _CharTrijob de la respuesta (14 bytes) y valores de la petición de cambio (editor 7).
#pragma pack(push, 1)
struct CHAR_TRIJOB_DATA
{
    BYTE    byJobType;          // +0   0 None, 1 Trader, 2 Robber, 3 Hunter
    BYTE    byLevel;            // +1
    DWORD   dwExp;              // +2
    DWORD   dwContribution;     // +6
    DWORD   dwReward;           // +10
};
#pragma pack(pop)

// Pestaña "Occupation" (editor 7, plantilla 113): ocupación de un personaje.
class CCharTrijobWindow : public ServerFramework::CWin32Dialog
{
public:
    CCharTrijobWindow();
    virtual ~CCharTrijobWindow();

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

    HWND                m_shards;       // +124
    HWND                m_jobTypes;     // +128
    HWND                m_levels;       // +132
    WORD                m_shard;        // +136
    std::string         m_character;    // +140
    CHAR_TRIJOB_DATA    m_current;      // +168 la consultada
    CHAR_TRIJOB_DATA    m_edit;         // +182 la enviada
};
