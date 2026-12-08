#include "AIState.h"
#include "AISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN.h"

#include <math.h>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/RefData/ReferenceData.h"         // RefTacticsRow
#include "AITactics.h"
#include "GameAI.h"                  // AI_GetDistance
#include "EngineCommon/EngineMath.h"                // RegionID::GetOffsetChecked, Vector3::Normalize
#include "SR_GameServer/GameServerExtern.h"        // CGame::FindObjectByID
#include "SR_GameServer/GameWorld/GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/Item/GItem.h"
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/Object/GObjCOS.h"

// The AI states (0x53DB90 .. 0x53E980 constructors, 0x559C00 .. 0x55B090 slots).

CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN::CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN()
{
    m_wStateID = AI_STATE_CUSTOM_SPAWN_SUMMON_SHYTAN;
}

int CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN::OnCSNM15(DWORD dwParam1, DWORD dwParam2)
{
    m_pTactics->ChangeState(AI_STATE_IDLE, 0, 0);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// HOLDON / FOLLOW / WATCHOUT / PATROL

int CAIState_HOLDON::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// AUTOCOMMAND / PENDING / DEAD

int CAIState_AUTOCOMMAND::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_dwDuration = 0;
    return 0;
}

int CAIState_AUTOCOMMAND::Update()
{
    if (CAIState::Update() < 0)
        OnAIEvent(37, 0, 0);
    return 0;
}

int CAIState_PENDING::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_pTactics->LeaveSquad();
    return 0;
}

int CAIState_PENDING::Update()
{
    AI::CTactics* pTactics = m_pTactics;
    if (g_dwAITick - pTactics->m_dwPosCheckTime > (DWORD)pTactics->m_wPosCheckInterval)
    {
        pTactics->m_dwPosCheckTime = g_dwAITick;
        if (pTactics->CheckPosition())
        {
            int nNext = (int)m_dwNextState;
            if (nNext < 1 || nNext >= AI_STATE_COUNT)
                BSAssertFail();
            m_pTactics->ChangeState((int)m_dwNextState, 0, 0);
        }
    }
    return 0;
}

int CAIState_DEAD::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_pTactics->SetTarget(0, 0);
    m_bDeadSkillUsed = 0;
    return 0;
}

int CAIState_DEAD::Update()
{
    if (!m_bDeadSkillUsed)
    {
        m_pTactics->UseDeadSkill();
        m_bDeadSkillUsed = 1;
    }
    return 0;
}
