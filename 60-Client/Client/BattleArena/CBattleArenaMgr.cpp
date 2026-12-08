#include "CBattleArenaMgr.h"
#include "Client/Object/CIDamageText.h"                        // SpawnHitNumberEffect (0xA47BF0)
#include <string.h>
#include "Client/Interface/CGInterface.h"           // g_pCGInterface (the windows' parent, the arena window 410)
#include "Client/Interface/CNInterfaceResource.h"   // g_NInterfaceResource
#include "Client/Interface/CNIFWnd.h"
#include "Client/Object/Character/CICPlayer.h"           // g_pLocalPlayer
#include "Client/Skill/SSkillResult.h"

// 0xA56130 (index ReleaseHandle, thiscall; unported): drops one reference of a result's handle.

namespace
{
    const DWORD NIF_ARENA_RESULT = 181;
    const BYTE  ARENA_TYPE_NO_RANK = 2;
    const int   SYSTEM_MESSAGE_ASSERT = 0;
}

// 0x4DE400
CBattleArenaMgr::CBattleArenaMgr()
    : m_byArenaMode(0xFF), m_byArenaType(0xFF), m_pScoreWnd(NULL), m_pRankWnd(NULL), m_pResultWnd(NULL)
{
}

// 0x4DE730 (body 0x4DE620)
CBattleArenaMgr::~CBattleArenaMgr()
{
    if ( m_pRankWnd )
    {
        g_NInterfaceResource.RemoveInterface(m_pRankWnd->GetControlId());
        m_pRankWnd = NULL;
    }
    if ( m_pScoreWnd )
    {
        g_NInterfaceResource.RemoveInterface(m_pScoreWnd->GetControlId());
        m_pScoreWnd = NULL;
    }
    if ( m_pResultWnd )
    {
        // Only while the result window is still registered (the interface may have removed it).
        if ( g_NInterfaceResource.GetInterface(NIF_ARENA_RESULT) )
            g_NInterfaceResource.RemoveInterface(m_pResultWnd->GetControlId());
        m_pResultWnd = NULL;
    }
    SetArenaWindowVisible(0);
}

// 0x4DE420
void CBattleArenaMgr::CreateRankWindow()
{
    if ( m_pRankWnd )
    {
        g_pCGInterface->ShowSystemMessageByType(SYSTEM_MESSAGE_ASSERT, L"ASSERT - m_pRankWnd != NULL");
        return;
    }
    m_pRankWnd = g_NInterfaceResource.LoadInterfaceFile("res_ui\\arena_game_rank.2dt", g_pCGInterface, false);
    g_NInterfaceResource.KeepInterface(m_pRankWnd->GetControlId());
}

// 0x4DE470
void CBattleArenaMgr::CreateScoreWindow()
{
    if ( m_pScoreWnd )
    {
        g_pCGInterface->ShowSystemMessageByType(SYSTEM_MESSAGE_ASSERT, L"ASSERT - m_pScoreWnd != NULL");
        return;
    }
    m_pScoreWnd = g_NInterfaceResource.LoadInterfaceFile("res_ui\\arena_game_score.2dt", g_pCGInterface, false);
    g_NInterfaceResource.KeepInterface(m_pScoreWnd->GetControlId());
}

// 0x4DE5C0
void CBattleArenaMgr::EnsureScoreWindow()
{
    if ( m_byArenaType != ARENA_TYPE_NO_RANK )
        CreateRankWindow();
    CreateScoreWindow();
}

// 0x4DE4F0
void CBattleArenaMgr::EnsureResultWindow()
{
    if ( m_pResultWnd )
        return;
    m_pResultWnd = g_NInterfaceResource.LoadInterfaceFile("res_ui\\arena_game_result.2dt", g_pCGInterface, false);
    g_NInterfaceResource.KeepInterface(m_pResultWnd->GetControlId());
}

// 0x4DE4C0
BOOL CBattleArenaMgr::GetArenaMode(BYTE* pMode, BYTE* pType) const
{
    if ( !pMode || !pType )
        return FALSE;
    *pMode = m_byArenaMode;
    *pType = m_byArenaType;
    return TRUE;
}

// 0x4DE5E0
void CBattleArenaMgr::SetWindowsVisible(BYTE bVisible)
{
    if ( m_pRankWnd )
        m_pRankWnd->SetVisible(bVisible);   // slot 23
    if ( m_pScoreWnd )
        m_pScoreWnd->SetVisible(bVisible);
    SetArenaWindowVisible(bVisible);
}

// 0x4DE6A0
void CBattleArenaMgr::PlayArenaEffect(DWORD dwScore)
{
    SSkillResult result;
    memset(&result, 0, sizeof(result));
    result.byFlags = SSkillResult::FLAG_UNKNOWN_1;
    result.nDamage = dwScore;
    SpawnHitNumberEffect(g_pLocalPlayer, &result, 0, 1);
    // the original releases result's health-update reference here (0xA56130); ~SSkillResult does it.
}

// 0x4DE550
void CBattleArenaMgr::SetArenaWindowVisible(BYTE bVisible)
{
    if ( !g_pCGInterface )
        return;
    if ( CGWnd* pWnd = g_pCGInterface->GetArenaWnd() )   // inlined 0x777A30
        pWnd->SetVisible(bVisible != 0);
}
