#pragma once

#include "ServerFramework/Win32Dialog.h"
#include <string>

namespace ServerFramework { class CMassiveMsg; }

#pragma pack(push, 1)
struct CharAttributeRecord
{
    BYTE currentLevel;
    BYTE maximumLevel;
    WORD strength;
    WORD intellect;
    WORD remainingStat;
    DWORD remainingSkill;
    __int64 gold;
    __int64 experience;
};
#pragma pack(pop)

class CMsg;

class CCharAttrWindow : public ServerFramework::CWin32Dialog
{
public:
    virtual ~CCharAttrWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnDeleteReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnCalculate(WPARAM, LPARAM);
    LRESULT OnValidate(WPARAM, LPARAM);
    LRESULT OnDelete(WPARAM, LPARAM);
    LRESULT OnUpdate(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    void EnableQuery(bool enabled);
    void EnableEditing(bool enabled);
    void EnableExperience(bool enabled);
    bool ReadAttributes();
    bool ValidateAttributes(bool severe) const;
    bool ValidateExperience();
    void Lock();
    void Unlock();
    CMsg* AllocRequest(BYTE operation, BYTE editor);

    HWND m_shards;
    HWND m_validation;
    WORD m_shard;
    std::string m_character;
    CharAttributeRecord m_original;
    CharAttributeRecord m_edited;
};
