#include "Positioner.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/AI/AITactics.h"
#include "SR_GameServer/AI/GameAI.h"                  // AI_GetDirectionSlot
#include "EngineCommon/EngineMath.h"                // RegionID::IsNear, RegionID::GetOffsetXZ
#include "GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/Object/GObjChar.h"
#include "NavMesh_New/RegionID.h"

CPositioner::~CPositioner()
{
}

CPositioner* CPositioner::Leave(DWORD dwSlot, AI::CTactics* pTactics)
{
    if (dwSlot <= 7 && m_apSlot[dwSlot] == pTactics)
    {
        m_apSlot[dwSlot] = NULL;
        --m_nCount;
    }
    return this;
}

int CPositioner::Take(DWORD dwSlot, AI::CTactics* pTactics, const GOBJ_PLACE* pPlace)
{
    Leave(dwSlot, pTactics)->TakeAround(pPlace, pTactics);
    return 0;
}

int CPositioner::TakeAround(const GOBJ_PLACE* pPlace, AI::CTactics* pTactics)
{
    GOBJ_PLACE ownerPlace = pTactics->m_pOwner->GetPlace();
    GOBJ_PLACE place = *pPlace;
    if (!RegionID::IsNear(&ownerPlace.wRegionID, &place.wRegionID))
        return -1;
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &place.pos, &ownerPlace.pos, &place.wRegionID,
                       &ownerPlace.wRegionID);
    int nSlot = AI_GetDirectionSlot(&vOffset);
    // A full positioner leaves the tactics' slot index as it is.
    if (m_nCount >= SLOT_COUNT)
        return nSlot;
    if (!m_apSlot[nSlot])
    {
        int nResult = SetSlot(nSlot, pTactics);
        pTactics->m_dwE4 = (DWORD)nSlot;
        return nResult;
    }
    int nStep = 0;
    int nFree;
    do
    {
        nFree = FindFreeSlot(&nStep, nSlot);
    } while (nFree == -1);
    if (nFree < 0 || nFree >= SLOT_COUNT)
        BSAssertFail();
    int nResult = SetSlot(nFree, pTactics);
    pTactics->m_dwE4 = (DWORD)nFree;
    return nResult;
}

int CPositioner::SetSlot(int nSlot, AI::CTactics* pTactics)
{
    if (!m_apSlot[nSlot])
        ++m_nCount;
    m_apSlot[nSlot] = pTactics;
    return nSlot;
}

int CPositioner::FindFreeSlot(int* pnStep, int nSlot)
{
    // The caller retries while -1 comes back: a slot of -1 asserts on every try.
    if (nSlot == -1)
    {
        BSAssertFail();
        return -1;
    }
    int nStep = ++*pnStep;
    int nTry = (nStep + nSlot) % SLOT_COUNT;
    if (nTry < 0 || nTry >= SLOT_COUNT)
    {
        BSAssertFail();
        return nSlot;
    }
    if (!m_apSlot[nTry])
        return nTry;
    nTry = (nSlot - nStep + SLOT_COUNT) % SLOT_COUNT;
    if (nTry < 0 || nTry >= SLOT_COUNT)
    {
        BSAssertFail();
        return nSlot;
    }
    if (!m_apSlot[nTry])
        return nTry;
    return -1;
}
