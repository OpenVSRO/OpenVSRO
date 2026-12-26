#pragma once

#include <string>

#include "ServerFramework/Win32Dialog.h"

// "Edit Nickname" (diálogo modal 117, vftable 0x100BA4B4, 18 ranuras, 208 bytes): nombre del
// personaje y apodo actual de solo lectura; OK guarda el apodo nuevo. Lo abre
// CGuildMemberNickWindow desde el menú contextual de la lista.
class CNickEditDlg : public ServerFramework::CWin32Dialog
{
public:
    // 0x1001E8C0
    CNickEditDlg();
    // 0x1001EA40 (destructor con borrado 0x1001EA20, ranura 0)
    virtual ~CNickEditDlg();

    // 0x1002CA50: copia los textos a los tres campos.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);                     // 2
    // 0x1002CAE0: guarda el apodo nuevo.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);                             // 3

    // 0x1001E9B0
    std::string GetNewNickname() const;

public:
    std::string m_character;      // +124
    std::string m_oldNickname;    // +152
    std::string m_newNickname;    // +180
};
