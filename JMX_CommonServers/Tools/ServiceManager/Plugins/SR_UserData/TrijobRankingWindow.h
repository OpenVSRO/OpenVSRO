#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Row of the ranking answer 0x800C (23 bytes, read whole; 0x1001C360 is its unreferenced
// CMassiveMsg::operator>>).
#pragma pack(push, 1)
struct UD_TRIJOB_RANK_ROW
{
    BYTE    byRank;         // +0
    char    szNickName[17]; // +1
    BYTE    byJobLevel;     // +12
    DWORD   dwValue;        // +13 experience or contribution ("%u")
};
#pragma pack(pop)

// Page "Trijob Ranking" (dialog 111, 0x8C bytes): the ranking of a job type on a shard (request
// 0x400C over the relay 0x7203, answer 0x800C). vftable 18 slots, of which only the destructor is
// replaced.
class CTrijobRankingWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x1001BBB0
    CTrijobRankingWindow();
    // 0x1001BC30 (scalar deleting destructor 0x1001BC10)
    virtual ~CTrijobRankingWindow();

    // 0x1001BC80: the dialog (child of pParent), its handlers, the list and the three combo boxes.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x1001C0C0: EnableControls(true).
    void EnableQuery();
    // 0x1001C0D0: the three combo boxes, "Query", "Clear" and "CopyToClipboard".
    void EnableControls(bool bEnable);
    // 0x1001C140: the answer 0x800C after its result byte.
    void ReadRankingData(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x1001BFC0 WM_SIZE
    LRESULT OnClear(WPARAM wParam, LPARAM lParam);      // 0x1001BFD0 "Clear" (1054)
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x1001C000 "Query" (1001)
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);       // 0x1001C340 "CopyToClipboard" (1053)

public:
    HWND    m_hList;        // +7C  ranking list (1096)
    HWND    m_hShard;       // +80  shard combo box (1045)
    HWND    m_hJobType;     // +84  trijob combo box (1046)
    HWND    m_hRankType;    // +88  type combo box (1047)
};
