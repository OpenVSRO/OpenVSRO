#pragma once

#include <map>
#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

#pragma pack(push, 1)
// Fila de la respuesta de consulta (selector 17 de CCharDataSelector: 73 bytes).
struct TrainingCampMemberRow
{
    DWORD campId;         // +0
    char name[64];        // +4
    BYTE memberClass;     // +68 0 Mentor, 1 SubMentor, 2 Apprentice
    DWORD honorPoint;     // +69
};
#pragma pack(pop)

// Pestaña "TrainingCampMember" (editores 17 y 18): miembros del campo de entrenamiento de un
// personaje. Guarda una copia de las filas por nombre; el menú contextual de la lista cambia los
// puntos de honor (CTrainingCampMemberHonorPointEditDlg) o borra al miembro.
class CTrainingCampMemberWindow : public ServerFramework::CWin32Dialog
{
public:
    CTrainingCampMemberWindow();
    virtual ~CTrainingCampMemberWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void ResetControls();
    void Destroy();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);
    void OnDeleteReply(ServerFramework::CMassiveMsg& message);

private:
    typedef std::map<std::string, TrainingCampMemberRow> MemberMap;

    void AddMemberRow(const TrainingCampMemberRow& member);
    void RefreshList();
    void EnableQuery(bool enabled);
    void OnHonorPointUpdated();
    void OnMemberDeleted();
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    void OnListContextMenu(int control);
    void DeleteMember(const std::string& name, int campId);
    void EditHonorPoint(const std::string& name, int campId, DWORD honorPoint);

    HWND m_members;               // +124
    HWND m_shards;                // +128
    WORD m_shard;                 // +132
    std::string m_character;      // +136 consulta, después el miembro elegido en la lista
    DWORD m_honorPoint;           // +164 puntos de honor pedidos para m_character
    MemberMap m_rows;             // +168
};
