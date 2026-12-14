#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CNIFWnd;

// CBattleArenaMgr (RTTI .?AVCBattleArenaMgr@@; vftable slot 0 is the scalar deleting destructor
// 0x4DE740): the battle arena windows of the interface. One instance, created on demand by
// CGInterface::GetOrCreateBattleArena (0x7793C0, operator new 0x18) into CGInterface +0x81C and
// deleted by CGInterface::DestroyBattleArena (0x779430). The three windows are NIF layouts loaded
// under the interface and kept registered (CNInterfaceResource::KeepInterface).
class CBattleArenaMgr
{
public:
    // 0x4DE400
    CBattleArenaMgr();
    // 0x4DE730 (body 0x4DE620; deleting 0x4DE740): remove the three windows, hide the arena window.
    virtual ~CBattleArenaMgr();

    // 0x4DE420: load res_ui\arena_game_rank.2dt (a second call only reports the assert text).
    void CreateRankWindow();
    // 0x4DE470: load res_ui\arena_game_score.2dt (likewise).
    void CreateScoreWindow();
    // 0x4DE5C0: the score window, after the rank window unless the arena type is 2.
    void EnsureScoreWindow();
    // 0x4DE4F0: load res_ui\arena_game_result.2dt once.
    void EnsureResultWindow();
    // 0x4DE530
    void SetArenaMode(BYTE byMode, BYTE byType) { m_byArenaMode = byMode; m_byArenaType = byType; }
    // 0x4DE4C0: the mode and type into *pMode / *pType; FALSE when either pointer is NULL.
    BOOL GetArenaMode(BYTE* pMode, BYTE* pType) const;
    // 0x4DE5E0: show / hide the rank and score windows and the interface's arena window (410).
    void SetWindowsVisible(BYTE bVisible);
    // 0x4DE550 (this unused): show / hide the interface's arena window (control 410) when it exists.
    static void SetArenaWindowVisible(BYTE bVisible);
    // 0x4DE6A0 (this unused, retn 4): the hit number of an acquired arena score over the local player
    // (a result record with only the damage and flag 1 set, spawned like a hit, delay 1.0).
    void PlayArenaEffect(DWORD dwScore);

public:
    DWORD    m_dwEndTime;      // +0x04 the arena end time (set by the 0x34D2 handlers, not by the manager)
    BYTE     m_byArenaMode;    // +0x08 0xFF until SetArenaMode
    BYTE     m_byArenaType;    // +0x09 0xFF until SetArenaMode; 2: no rank window
    BYTE     abyPad0A[2];
    CNIFWnd* m_pScoreWnd;      // +0x0C res_ui\arena_game_score.2dt
    CNIFWnd* m_pRankWnd;       // +0x10 res_ui\arena_game_rank.2dt
    CNIFWnd* m_pResultWnd;     // +0x14 res_ui\arena_game_result.2dt (NIF 181)

private:
    CBattleArenaMgr(const CBattleArenaMgr&);              // not defined
    CBattleArenaMgr& operator=(const CBattleArenaMgr&);   // not defined
};

C_ASSERT(sizeof(CBattleArenaMgr) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(CBattleArenaMgr, m_byArenaMode) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(CBattleArenaMgr, m_byArenaType) == (sizeof(void*) == 8 ? 13 : 0x09));
C_ASSERT(offsetof(CBattleArenaMgr, m_pScoreWnd) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CBattleArenaMgr, m_pRankWnd) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CBattleArenaMgr, m_pResultWnd) == (sizeof(void*) == 8 ? 32 : 0x14));
