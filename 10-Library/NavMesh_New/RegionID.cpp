#include "NavMesh_New/RegionID.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"

// RegionID.cpp: the region ID arithmetic. In the binary these functions (0x430900 .. 0x430E10)
// are linked in SR_GameServer (GObjRelationMgr.cpp range); RegionID is a shared type, so its
// bodies are here (the client build compiles this file too).

namespace
{

inline BOOL Region_IsDungeon(WORD wRegion)
{
    return (wRegion >> 15) != 0;
}

inline int Region_X(WORD wRegion)
{
    return (BYTE)wRegion;
}

inline int Region_Z(WORD wRegion)
{
    return (BYTE)(wRegion >> 8);
}

}  // namespace

int RegionID::GetNeighborIndex(int nDX, int nDZ)
{
    if (abs(nDX) > 1 || abs(nDZ) > 1)
        BSAssertFail();
    if (nDX < 0 && nDZ < 0)
        return 0;
    if (nDX == 0 && nDZ < 0)
        return 1;
    if (nDX > 0 && nDZ < 0)
        return 2;
    if (nDX < 0 && nDZ == 0)
        return 3;
    if (nDX > 0 && nDZ == 0)
        return 4;
    if (nDX < 0 && nDZ > 0)
        return 5;
    if (nDX == 0 && nDZ > 0)
        return 6;
    if (nDX > 0 && nDZ > 0)
        return 7;
    return 8;
}

void RegionID::GetOffsetXZ(Vector3* pOut, const Vector3* pFrom, const Vector3* pTo,
                          const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        pOut->x = REGION_FAR_DISTANCE;
        pOut->y = REGION_FAR_DISTANCE;
        pOut->z = REGION_FAR_DISTANCE;
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut->x = pTo->x - pFrom->x;
        pOut->y = 0.0f;
        pOut->z = pTo->z - pFrom->z;
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut->x = (float)((double)nDX * REGION_SIZE + pTo->x - pFrom->x);
    pOut->y = 0.0f;
    pOut->z = (float)(REGION_SIZE * nDZ + pTo->z - pFrom->z);
}

void RegionID::GetOffset(Vector3* pOut, const Vector3* pTo, const Vector3* pFrom,
                        const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        pOut->x = REGION_FAR_DISTANCE;
        pOut->y = REGION_FAR_DISTANCE;
        pOut->z = REGION_FAR_DISTANCE;
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut->x = pTo->x - pFrom->x;
        pOut->y = pTo->y - pFrom->y;
        pOut->z = pTo->z - pFrom->z;
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut->x = (float)((double)nDX * REGION_SIZE + pTo->x - pFrom->x);
    pOut->y = pTo->y - pFrom->y;
    pOut->z = (float)(REGION_SIZE * nDZ + pTo->z - pFrom->z);
}

void RegionID::GetOffsetChecked(Vector3* pOut, const Vector3* pTo, const Vector3* pFrom,
                               const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        BSAssertFail();
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut->x = pTo->x - pFrom->x;
        pOut->y = pTo->y - pFrom->y;
        pOut->z = pTo->z - pFrom->z;
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut->x = (float)((double)nDX * REGION_SIZE + pTo->x - pFrom->x);
    pOut->y = pTo->y - pFrom->y;
    pOut->z = (float)(REGION_SIZE * nDZ + pTo->z - pFrom->z);
}

void RegionID::GetIndexOffset(const WORD* pFromRegion, const WORD* pToRegion, float* pOut)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) == (wTo >> 15) && !Region_IsDungeon(wFrom))
    {
        pOut[0] = (float)(Region_X(wTo) - Region_X(wFrom));
        pOut[1] = (float)(Region_Z(wTo) - Region_Z(wFrom));
        return;
    }
    pOut[1] = REGION_FAR_DISTANCE;
    pOut[0] = REGION_FAR_DISTANCE;
}

BOOL RegionID::IsNear(const WORD* pRegion1, const WORD* pRegion2)
{
    WORD w1 = *pRegion1;
    WORD w2 = *pRegion2;
    if ((w1 >> 15) != (w2 >> 15))
        return FALSE;
    if (Region_IsDungeon(w1))
        return TRUE;
    if (abs(Region_X(w2) - Region_X(w1)) > 1)
        return FALSE;
    if (abs(Region_Z(w2) - Region_Z(w1)) > 1)
        return FALSE;
    return TRUE;
}

void RegionID::Normalize(Vector3* pPos, WORD* pRegion)
{
    if (*pRegion & 0x8000)
        return;
    BYTE* pIndex = (BYTE*)pRegion;
    while (pPos->x < 0.0f)
    {
        --pIndex[0];
        pPos->x = (float)(pPos->x + REGION_SIZE);
    }
    while (pPos->z < 0.0f)
    {
        --pIndex[1];
        pPos->z = (float)(pPos->z + REGION_SIZE);
    }
    while (pPos->x >= REGION_SIZE)
    {
        ++pIndex[0];
        pPos->x = (float)(pPos->x - REGION_SIZE);
    }
    while (pPos->z >= REGION_SIZE)
    {
        ++pIndex[1];
        pPos->z = (float)(pPos->z - REGION_SIZE);
    }
}
