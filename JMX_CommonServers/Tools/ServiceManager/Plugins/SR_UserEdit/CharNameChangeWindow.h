#pragma once

#include "ServerFramework/Win32Dialog.h"

class CMsg;
namespace ServerFramework { class CMassiveMsg; }

// Fila de la lista de personajes de la respuesta del editor 1 (68 bytes).
struct CHAR_NAME_ROW
{
    LONG nCharID;
    char szCharName[64];
};

// Página "Char Name" (diálogo 103): cambio de nombre de un personaje de una cuenta.
class CCharNameChangeWindow : public ServerFramework::CWin32Dialog
{
public:
    CCharNameChangeWindow();
    virtual ~CCharNameChangeWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void OnAccountReply(CMsg& message);
    void OnCharacterList(ServerFramework::CMassiveMsg& message);
    void OnRenameReply(ServerFramework::CMassiveMsg& message);
    void ResetControls();

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    LRESULT OnQueryAccount(WPARAM, LPARAM);
    LRESULT OnQueryCharacters(WPARAM, LPARAM);
    LRESULT OnSelectCharacter(WPARAM, LPARAM);
    LRESULT OnRename(WPARAM, LPARAM);

    HWND m_shards;              // +124
    HWND m_characters;          // +128
    WORD m_shard;               // +132
    int m_row;                  // +136
    DWORD m_accountId;          // +140
    DWORD m_characterId;        // +144
    std::string m_newName;      // +148
    std::string m_accountName;  // +176
};
