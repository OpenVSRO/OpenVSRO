#pragma once

#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Pestaña "TrainingCamp" (editores 15 y 16): datos del campo de entrenamiento de un personaje
// (rango, graduados, puntos de evaluación) y su borrado.
class CTrainingCampWindow : public ServerFramework::CWin32Dialog
{
public:
    CTrainingCampWindow();
    virtual ~CTrainingCampWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);
    void OnDeleteReply(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnDelete(WPARAM, LPARAM);
    LRESULT OnUpdate(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    static bool ConfirmEdit();

    HWND m_shards;                // +124
    WORD m_shard;                 // +128
    std::string m_character;      // +132
};
