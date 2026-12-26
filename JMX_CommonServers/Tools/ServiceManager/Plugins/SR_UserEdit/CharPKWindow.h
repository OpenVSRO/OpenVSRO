#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Datos PK de un personaje (DailyPK, TotalPK, PKPenaltyPoint de _Char), 7 bytes sin relleno
// tal como van en los mensajes del editor 6.
#pragma pack(push, 1)
struct CHAR_PK_DATA
{
    BYTE byDailyPK;
    WORD wTotalPK;
    DWORD dwPKPenaltyPoint;
};
#pragma pack(pop)

// Página "Char PK" (diálogo 105).
class CCharPKWindow : public ServerFramework::CWin32Dialog
{
public:
    CCharPKWindow();
    virtual ~CCharPKWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnUpdate(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    void EnableQuery(bool enabled);
    void EnableUpdate(bool enabled);

    HWND m_shards;              // +124
    WORD m_shard;               // +128
    std::string m_character;    // +132
    CHAR_PK_DATA m_current;     // +160 valores consultados
    CHAR_PK_DATA m_edit;        // +167 valores a enviar
};
