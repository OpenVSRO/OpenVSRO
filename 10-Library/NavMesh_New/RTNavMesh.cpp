#include "NavMesh_New/RTNavMesh.h"

#include <math.h>

#include "EngineCommon/EngineMath.h"

// The distance of two points (the sums in the order of the binary; _CIsqrt).
static float RTNavMesh_DistanceXYZ(const Vector3* pA, const Vector3* pB)
{
    float fX = pA->x - pB->x;
    float fY = pA->y - pB->y;
    float fZ = pA->z - pB->z;
    float fSq = fX * fX + fY * fY + fZ * fZ;
    return (float)sqrt(fSq);
}

static float RTNavMesh_DistanceYXZ(const Vector3* pA, const Vector3* pB)
{
    float fX = pA->x - pB->x;
    float fY = pA->y - pB->y;
    float fZ = pA->z - pB->z;
    float fSq = fY * fY + fX * fX + fZ * fZ;
    return (float)sqrt(fSq);
}

// sub_9C09D0
CRTNavMesh::CRTNavMesh()
{
    m_pLinkedMesh = NULL;
    m_w08 = 0xFFFF;
    m_nType = 0;
}

BOOL CRTNavMesh::IsSameEdge(const Vector3* pEdgeA, const Vector3* pEdgeB)
{
    if (RTNavMesh_DistanceXYZ(&pEdgeA[0], &pEdgeB[0]) >= 5.0)
    {
        // Reversed: A0 - B1 and A1 - B0.
        if (RTNavMesh_DistanceYXZ(&pEdgeA[0], &pEdgeB[1]) >= 5.0)
            return FALSE;
        return RTNavMesh_DistanceYXZ(&pEdgeA[1], &pEdgeB[0]) < 5.0;
    }
    return RTNavMesh_DistanceYXZ(&pEdgeA[1], &pEdgeB[1]) < 5.0;
}
