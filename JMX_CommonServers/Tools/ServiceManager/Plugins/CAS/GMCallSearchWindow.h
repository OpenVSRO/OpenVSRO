#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <map>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

#pragma pack(push, 1)
// A saved GM call chat as 0xB41B lists it (0x100E bytes; the value of the page's map, by
// serial).
struct GMCALL_LOG_ROW
{
    DWORD               dwSerial;           // +0
    char                szGM[20];           // +4
    WORD                wShardID;           // +24
    char                szCharName[64];     // +26
    DWORD               dwCASSerial;        // +90   0 for a direct call
    char                szChatLog[4000];    // +94
    TIMESTAMP_STRUCT    timeIssued;         // +4094
};
#pragma pack(pop)

typedef std::map<DWORD, GMCALL_LOG_ROW> GMCallLogMap;

// The page "GMCall Search" (vftable 0x1007EFFC, 18 slots, 0x98 bytes): the dialog 112. The saved
// GM call chats of a period and a shard, by GM, character or CAS serial ("Search", 0x741B /
// 0xB41B); a click on a row shows its chat. "Search" stays off until "Clear". It replaces only
// the destructor of CWin32Dialog.
class CGMCallSearchWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x100077A0
    CGMCallSearchWindow();
    // 0x10007890 (deleting 0x10007820)
    virtual ~CGMCallSearchWindow();

    // 0x10007900: the dialog (owner: the tab window), its handlers, the list columns, the shards
    // and the kinds of query, then "Clear".
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10007B70: empties the rows and the list.
    LRESULT ClearRows();
    // 0x100082C0: 0xB41B {(BYTE 1, DWORD serial, string GM, WORD shard, string character,
    // DWORD CAS serial, string chat, TIMESTAMP_STRUCT)..., BYTE 0}.
    void OnSearchAck(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x10007BC0 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);     // 0x10008540 WM_NOTIFY
    LRESULT OnClear(WPARAM wParam, LPARAM lParam);      // 0x10007BF0 "Clear"
    LRESULT OnSearch(WPARAM wParam, LPARAM lParam);     // 0x10007F10 "Search"

private:
    // 0x10007D30: a row, and the chat into the map (a chat already there stays).
    void AddRow(const GMCALL_LOG_ROW* pRow);
    // 0x10008260: the chat of the row.
    void ShowChatLog(DWORD dwSerial);

public:
    HWND            m_hList;        // +7C
    HWND            m_hShard;       // +80   combo box 1040
    HWND            m_hQueryBy;     // +84   combo box 1043: GM, character, CAS serial
    int             m_nColumns;     // +88
    GMCallLogMap    m_mapRow;       // +8C
};
