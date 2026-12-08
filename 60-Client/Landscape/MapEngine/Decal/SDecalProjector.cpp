#include "SDecalProjector.h"
#include <math.h>                               // sqrt
#include "SDecalObj2.h"

namespace
{
    // 0x9F54C0 (free): *pA x *pB into *pOut.
    D3DXVECTOR3* CrossProduct(D3DXVECTOR3* pOut, const D3DXVECTOR3* pA, const D3DXVECTOR3* pB)
    {
        pOut->x = pA->y * pB->z - pA->z * pB->y;
        pOut->y = pA->z * pB->x - pA->x * pB->z;
        pOut->z = pB->y * pA->x - pB->x * pA->y;
        return pOut;
    }

    // The signed distance of *pPoint from the plane (inline in ClipPolygonAgainstPlane).
    float PlaneDistance(const D3DXPLANE* pPlane, const D3DXVECTOR3* pPoint)
    {
        return pPoint->x * pPlane->a + pPoint->y * pPlane->b + pPoint->z * pPlane->c + pPlane->d;
    }

    // ClipPolygonAgainstPlane: the point fT of the way from vB to vA (vA * fT + vB * (1 - fT)).
    D3DXVECTOR3 Mix(const D3DXVECTOR3& vA, const D3DXVECTOR3& vB, float fT)
    {
        return vB * (1.0f - fT) + vA * fT;
    }

    // 0x9F56F0 (free; Sutherland-Hodgman): the polygon (nCount positions / attributes) cut to the inside
    // of the plane into pvOutPosition / pvOutAttribute; the vertices written (0 when all are outside).
    int ClipPolygonAgainstPlane(const D3DXPLANE* pPlane, int nCount, const D3DXVECTOR3* pvPosition,
                                const D3DXVECTOR3* pvAttribute, D3DXVECTOR3* pvOutPosition,
                                D3DXVECTOR3* pvOutAttribute)
    {
        bool abOutside[12];
        int nOutside = 0;
        for ( int i = 0; i < nCount; ++i )
        {
            abOutside[i] = PlaneDistance(pPlane, &pvPosition[i]) < 0.0f;
            nOutside += abOutside[i];
        }
        if ( nOutside == nCount )
            return 0;

        int nOut = 0;
        for ( int i = 0; i < nCount; ++i )
        {
            const int nPrev = i ? i - 1 : nCount - 1;
            const D3DXVECTOR3& vCur = pvPosition[i];
            const D3DXVECTOR3& vPrev = pvPosition[nPrev];
            if ( !abOutside[i] )
            {
                if ( abOutside[nPrev] )
                {
                    // Entering: the crossing first.
                    float fT = PlaneDistance(pPlane, &vCur)
                             / ((vCur.x - vPrev.x) * pPlane->a + (vCur.y - vPrev.y) * pPlane->b
                                + (vCur.z - vPrev.z) * pPlane->c);
                    pvOutPosition[nOut] = Mix(vPrev, vCur, fT);
                    pvOutAttribute[nOut] = Mix(pvAttribute[nPrev], pvAttribute[i], fT);
                    ++nOut;
                }
                pvOutPosition[nOut] = vCur;
                pvOutAttribute[nOut] = pvAttribute[i];
                ++nOut;
            }
            else if ( !abOutside[nPrev] )
            {
                // Leaving: the crossing only.
                float fT = PlaneDistance(pPlane, &vPrev)
                         / ((vPrev.x - vCur.x) * pPlane->a + (vPrev.y - vCur.y) * pPlane->b
                            + (vPrev.z - vCur.z) * pPlane->c);
                pvOutPosition[nOut] = Mix(vCur, vPrev, fT);
                pvOutAttribute[nOut] = Mix(pvAttribute[i], pvAttribute[nPrev], fT);
                ++nOut;
            }
        }
        return nOut;
    }
}

// 0x9F6040
void SDecalProjector::Build(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pAxis, const D3DXVECTOR3* pAxisU,
                            float fWidth, float fHeight, float fDepth, SDecalObj2* pTargetDecal,
                            const SDecalObj2* pMesh)
{
    pTargetDecal->nTriangleCount = 0;
    pTargetDecal->nVertexCount = 0;
    pDecal = pTargetDecal;
    pVertices = pTargetDecal->aVertex;
    vOrigin = *pOrigin;
    vAxis = *pAxis;

    D3DXVECTOR3 vAxisV;
    CrossProduct(&vAxisV, pAxis, pAxisU);

    const float fHalfWidth = fWidth * 0.5f;
    const float fOriginU = D3DXVec3Dot(pOrigin, pAxisU);
    aPlane[0] = D3DXPLANE( pAxisU->x,  pAxisU->y,  pAxisU->z, fHalfWidth - fOriginU);
    aPlane[1] = D3DXPLANE(-pAxisU->x, -pAxisU->y, -pAxisU->z, fHalfWidth + fOriginU);
    const float fHalfHeight = fHeight * 0.5f;
    const float fOriginV = D3DXVec3Dot(pOrigin, &vAxisV);
    aPlane[2] = D3DXPLANE( vAxisV.x,  vAxisV.y,  vAxisV.z, fHalfHeight - fOriginV);
    aPlane[3] = D3DXPLANE(-vAxisV.x, -vAxisV.y, -vAxisV.z, fOriginV + fHalfHeight);
    const float fOriginAxis = D3DXVec3Dot(pOrigin, pAxis);
    aPlane[4] = D3DXPLANE(-pAxis->x, -pAxis->y, -pAxis->z, fOriginAxis + fDepth);
    aPlane[5] = D3DXPLANE( pAxis->x,  pAxis->y,  pAxis->z, fDepth - fOriginAxis);

    ClipMesh(pMesh);

    const float fInvWidth = 1.0f / fWidth;
    const float fInvHeight = 1.0f / fHeight;
    for ( UINT i = 0; i < pTargetDecal->nVertexCount; ++i )
    {
        SDecalVertex& vertex = pVertices[i];
        D3DXVECTOR3 vRelative = vertex.vPosition - *pOrigin;
        vertex.fU = D3DXVec3Dot(&vRelative, pAxisU) * fInvWidth + 0.5f;
        vertex.fV = D3DXVec3Dot(&vRelative, &vAxisV) * fInvHeight + 0.5f;
    }
}

// 0x9F5DC0
void SDecalProjector::ClipMesh(const SDecalObj2* pMesh)
{
    for ( UINT nTriangle = 0; nTriangle < pMesh->nTriangleCount; ++nTriangle )
    {
        const WORD* pwIndex = &pMesh->awIndex[3 * nTriangle];
        const D3DXVECTOR3& vA = pMesh->aVertex[pwIndex[0]].vPosition;
        const D3DXVECTOR3& vB = pMesh->aVertex[pwIndex[1]].vPosition;
        const D3DXVECTOR3& vC = pMesh->aVertex[pwIndex[2]].vPosition;
        D3DXVECTOR3 vEdgeAC = vC - vA;
        D3DXVECTOR3 vEdgeAB = vB - vA;
        D3DXVECTOR3 vNormal;
        CrossProduct(&vNormal, &vEdgeAB, &vEdgeAC);
        float fFacing = D3DXVec3Dot(&vAxis, &vNormal);
        float fLength = (float)sqrt(vNormal.x * vNormal.x + vNormal.y * vNormal.y + vNormal.z * vNormal.z);
        if ( fFacing <= fLength * 0.25f )
            continue;

        D3DXVECTOR3 avPosition[kMaxPolygonVertices] = { vA, vB, vC };
        D3DXVECTOR3 avAttribute[kMaxPolygonVertices] =
        {
            D3DXVECTOR3(0.0f, 1.0f, 0.0f), D3DXVECTOR3(0.0f, 1.0f, 0.0f), D3DXVECTOR3(0.0f, 1.0f, 0.0f)
        };
        int nCount = ClipPolygon(3, avPosition, avAttribute, avPosition, avAttribute);
        if ( nCount && !AppendTriangleFan(nCount, avPosition, avAttribute) )
            return;     // the decal is full
    }
}

// 0x9F5CD0: the six planes in the order 0, 1, 2, 3, 5, 4, through a scratch polygon and back.
int SDecalProjector::ClipPolygon(int nCount, const D3DXVECTOR3* pvPosition, const D3DXVECTOR3* pvAttribute,
                                 D3DXVECTOR3* pvOutPosition, D3DXVECTOR3* pvOutAttribute)
{
    D3DXVECTOR3 avPosition[kMaxPolygonVertices];
    D3DXVECTOR3 avAttribute[kMaxPolygonVertices];
    nCount = ClipPolygonAgainstPlane(&aPlane[0], nCount, pvPosition, pvAttribute, avPosition, avAttribute);
    if ( nCount )
        nCount = ClipPolygonAgainstPlane(&aPlane[1], nCount, avPosition, avAttribute, pvOutPosition, pvOutAttribute);
    if ( nCount )
        nCount = ClipPolygonAgainstPlane(&aPlane[2], nCount, pvOutPosition, pvOutAttribute, avPosition, avAttribute);
    if ( nCount )
        nCount = ClipPolygonAgainstPlane(&aPlane[3], nCount, avPosition, avAttribute, pvOutPosition, pvOutAttribute);
    if ( nCount )
        nCount = ClipPolygonAgainstPlane(&aPlane[5], nCount, pvOutPosition, pvOutAttribute, avPosition, avAttribute);
    if ( nCount )
        nCount = ClipPolygonAgainstPlane(&aPlane[4], nCount, avPosition, avAttribute, pvOutPosition, pvOutAttribute);
    return nCount;
}

// 0x9F5630: the attributes are not stored (the decal's colour and texture coordinates are set later).
bool SDecalProjector::AppendTriangleFan(int nCount, const D3DXVECTOR3* pvPosition, const D3DXVECTOR3* /*pvAttribute*/)
{
    const UINT nFirst = pDecal->nVertexCount;
    if ( nFirst + nCount >= SDecalObj2::kMaxVertices )
        return false;
    WORD* pwIndex = &pDecal->awIndex[3 * pDecal->nTriangleCount];
    pDecal->nTriangleCount += nCount - 2;
    for ( int i = 2; i < nCount; ++i )
    {
        *pwIndex++ = (WORD)nFirst;
        *pwIndex++ = (WORD)(nFirst + i - 1);
        *pwIndex++ = (WORD)(nFirst + i);
    }
    for ( int i = 0; i < nCount; ++i )
        pVertices[nFirst + i].vPosition = pvPosition[i];
    pDecal->nVertexCount = nFirst + nCount;
    return true;
}
