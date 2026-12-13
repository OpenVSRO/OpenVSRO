#include "SR_GameServer/GameAI.h"

#include <math.h>

#include <list>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefHiveRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AISquad.h"                // AI::CSquad (the squad pool deletes its blocks)
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/AIStateManager.h"
#include "SR_GameServer/GameExtern.h"              // g_pGameAI
#include "EngineCommon/EngineMath.h"                // RegionID::GetOffset, Vector3::Normalize
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"

// ---------------------------------------------------------------------------------------------
// AI::CSquad

namespace
{

// ---------------------------------------------------------------------------------------------
// The direction tables


// Inlined by sub_54A990 / sub_54AB10: +X turned by nDegree around Y ((cos, 0, -sin) as the
// rotation of (1, 0, 0) about the origin), normalised. The factor is the float of pi / 180.
void MakeYawDirection(int nDegree, Vector3* pvOut)
{
    float fOne = 1.0f - 0.0f;
    float fZero = 0.0f - 0.0f;
    float fRadian = (float)((double)nDegree * EngineAngle::RadiansPerDegree);
    float fSin = (float)sin((double)fRadian);
    float fCos = (float)cos((double)fRadian);
    Vector3 v;
    v.x = fOne * fCos + fZero * fSin + 0.0f;
    v.z = fCos * fZero - fSin * fOne + 0.0f;
    v.x = v.x - 0.0f;
    v.z = v.z - 0.0f;
    v.y = 0.0f;
    v.Normalize();
    pvOut->x = v.x;
    pvOut->y = v.y;
    pvOut->z = v.z;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager: construction

// The pool's constructor is sub_54D2A0 (CChunkAllocatorST<CSquad> with every argument folded in:
// no init function, 5000 squads per block, the name).
AI::CSquadManager::CSquadManager()
    : m_SquadAlloc(NULL, 0, 5000, "AI::CSquad")
{
}

AI::CSquadManager::~CSquadManager()
{
    m_mapSquad.clear();
}

DWORD AI::CSquadManager::InitPlaceDirections()
{
    DWORD dwResult = 0;
    for (int nDegree = 22; nDegree < 382; nDegree += 45)
    {
        Vector3* pvDir = &m_avPlaceDir[(nDegree - 22) / 45];
        MakeYawDirection(nDegree, pvDir);
        dwResult = *(DWORD*)&pvDir->x;
    }
    return dwResult;
}
