#pragma once

#include <windows.h>
#include <map>
#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// The page "Direct GM Call" (vftable 0x1007EB14, 18 slots, 0x84 bytes): the dialog 109 with a
// shard and a character name. "Create GM Call" asks the shard manager of the shard for the
// online character's JID (0x7203 with 0x400A {2, name}); with the answer (0x800A {2}) the GM
// call is opened (CGMCallManager::Invite, without CAS item). It replaces only the destructor of
// CWin32Dialog.
class CDirectGMCallWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001C60
    CDirectGMCallWindow();
    // 0x10001CE0 (deleting 0x10001CC0)
    virtual ~CDirectGMCallWindow();

    // 0x10001D30: the dialog (owner: the tab window), its handlers and the shards of the
    // console in the combo box (through "%s").
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10001FB0: 0x800A {2, string character, DWORD JID or -1}.
    void OnOnlineCharJIDAck(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10001E20 WM_SIZE
    LRESULT OnCreateGMCall(WPARAM wParam, LPARAM lParam);   // 0x10001E30 "Create GM Call"

public:
    typedef std::map<std::string, WORD> PendingCalls;
    PendingCalls* m_pPending; // +7C  original unused slot
    HWND    m_hShard;   // +80
};

C_ASSERT(FIELD_OFFSET(CDirectGMCallWindow, m_hShard) == (sizeof(void*) == 8 ? 216 : 0x80));
C_ASSERT(sizeof(CDirectGMCallWindow) == (sizeof(void*) == 8 ? 224 : 0x84));
