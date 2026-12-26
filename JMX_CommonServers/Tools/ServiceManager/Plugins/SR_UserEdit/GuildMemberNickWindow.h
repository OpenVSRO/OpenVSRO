#pragma once

#include <map>
#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Pestaña "Guild Member Nick" (editor 13): apodos de los miembros de un gremio. Guarda una copia
// de las filas por nombre de personaje; el menú contextual de la lista abre CNickEditDlg.
class CGuildMemberNickWindow : public ServerFramework::CWin32Dialog
{
public:
    CGuildMemberNickWindow();
    virtual ~CGuildMemberNickWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void ResetControls();
    void Destroy();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    typedef std::map<std::string, std::string> MemberNickMap;

    void RefreshList();
    void OnNickUpdated();
    void EnableQuery(bool enabled);
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    void OnListContextMenu(int control);
    void EditNick(const std::string& nickname, const std::string& character);

    HWND m_members;               // +124
    HWND m_shards;                // +128
    WORD m_shard;                 // +132
    std::string m_guild;          // +136
    std::string m_character;      // +164
    std::string m_nickname;       // +192
    MemberNickMap m_nicknames;    // +220 CharName -> NickName
};
