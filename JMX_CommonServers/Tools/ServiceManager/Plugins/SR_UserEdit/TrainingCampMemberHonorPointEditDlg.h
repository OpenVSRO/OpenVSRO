#pragma once

#include <string>

#include "ServerFramework/Win32Dialog.h"

// "TrainingCamp Member HonorPoint Edit" (diÃ¡logo modal 121, vftable 0x100BB62C, 18 ranuras,
// 160 bytes): nombre del miembro y puntos actuales de solo lectura; OK lee los puntos nuevos. Lo
// abre CTrainingCampMemberWindow desde el menÃº contextual de la lista.
class CTrainingCampMemberHonorPointEditDlg : public ServerFramework::CWin32Dialog
{
public:
    // 0x1002CCD0
    CTrainingCampMemberHonorPointEditDlg();
    // 0x1002CDB0 (destructor con borrado 0x1002CD90, ranura 0)
    virtual ~CTrainingCampMemberHonorPointEditDlg();

    // 0x1002CB90: copia el nombre y los puntos actuales a los campos.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);                     // 2
    // 0x1002CC00: lee los puntos nuevos y avisa si pasan de 2000000000.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);                             // 3

    // 0x1002CD80
    DWORD GetNewHonorPoint() const;

public:
    std::string m_memberName;     // +124
    DWORD m_honorPoint;           // +152
    DWORD m_newHonorPoint;        // +156
};

C_ASSERT(sizeof(CTrainingCampMemberHonorPointEditDlg) == (sizeof(void*) == 8 ? 248 : 160));
