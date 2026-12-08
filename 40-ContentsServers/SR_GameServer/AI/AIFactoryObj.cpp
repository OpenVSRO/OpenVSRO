#include "AITactics.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/RefClassFactory.h"

#include "GameAI.h"
#include <math.h>
#include <list>
#include <stdlib.h>
#include "ServerCommon/RefData/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/RefData/ReferenceData.h"         // RefTacticsRow, RefHiveRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "AINavDataManager.h"
#include "AIStateManager.h"
#include "SR_GameServer/GameExtern.h"              // g_pGameAI
#include "EngineCommon/EngineMath.h"                // RegionID::GetOffset, Vector3::Normalize
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld/GameWorld.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/Game.h"
#include "SR_GameServer/Event/GameEventArg.h"
#include "AIFactoryObj.h"

// AIMsg.cpp: AI::CFactoryObj and AI::CAIMsg, the reference counted messages the monsters send
// each other (CGameAI's factory +9C hands them out, AI::CTactics::SetMsg / ProcessMsg read them).

// ---------------------------------------------------------------------------------------------
// AI::CSquad

int AI::CFactoryObj::Init()
{
    m_dw04 = 0;
    m_nRefCount = 0;
    m_pFactory = NULL;
    return 0;
}

LONG AI::CFactoryObj::Release()
{
    LONG nRefCount = m_nRefCount;
    if (!nRefCount)
    {
        BSAssertFail();
        return m_nRefCount;
    }
    m_nRefCount = nRefCount - 1;
    if (nRefCount == 1)
    {
        if (!m_pFactory)
        {
            BSAssertFail();
            return m_nRefCount;
        }
        // sub_54CB30: the factory of the messages (the only kind of factory object).
        static_cast<CRefClassFactory<CAIMsg>*>(m_pFactory)->Free(static_cast<CAIMsg*>(this));
        m_pFactory = NULL;
    }
    return m_nRefCount;
}
