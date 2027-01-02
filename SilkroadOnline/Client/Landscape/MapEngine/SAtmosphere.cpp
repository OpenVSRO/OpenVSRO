#include "client/renderer/GfxTypes.h"
#include "Landscape/MapEngine/SAtmosphere.h"
#include "client/renderer/GfxBuffer.h"
#include <math.h>                               // sqrt, fabs, floor
#include <stdio.h>                              // sprintf_s
#include <stdlib.h>                             // rand
#include <string.h>                             // memset, strlen
#include "Landscape/MapEngine/SWorld.h"         // g_World: the sky vertex declaration
#include "client/CRStateMgr.h"                  // g_RStateMgr: the render-state cache and the device
#include "client/CGlobalObj.h"                  // g_GlobalObj: the resource manager
#include "client/ResourceMgr.h"                 // CResourceMgr: the static buffers
#include "client/IVBStatic.h"
#include "client/IIBStaticW.h"

// SAtmosphere (Landscape\MapEngine, with SWorld's Map.cpp code; the functions are anonymous).

// 0x0110A2A0: RenderClouds' texture scroll (the fraction of GetTickCount / 500000).
static float s_fCloudScroll;

namespace
{
    // The sphere's radius and the height limits of the parts (BuildSkyDomeGeometry).
    const float kSkyRadius          = 20000.0f;
    const float kHorizonBandTop     = 2207.0f;
    const float kStarMinHeight      = 5000.0f;
    const float kStarDepthOffset    = 6666.6665f;
    const float kSkyGradientHeight  = 5000.0f;
    const float kSunGlowReach       = 80000.0f;
    // UpdateSkyColors' change thresholds (squared distances, absolute values).
    const float kColorThreshold     = 0.01f;
    const float kSunMoveThreshold   = 10000.0f;
    const BYTE  kFogByteThreshold   = 2;

    // TRUE when the byte at nShift of the two colours differs by more than kFogByteThreshold.
    BOOL FogByteChanged(D3DCOLOR dwOld, D3DCOLOR dwNew, int nShift)
    {
        int nDelta = (int)((dwOld >> nShift) & 0xFF) - (int)((dwNew >> nShift) & 0xFF);
        return nDelta > kFogByteThreshold || nDelta < -kFogByteThreshold;
    }

    // 0x00EC5958 (8 colours; IDA files them as off_): the star colours (0xFF000000 added).
    const D3DCOLOR s_adwStarColor[8] =
    {
        0x005C4487, 0x00595715, 0x00A7AD01, 0x00874467, 0x00676295, 0x00A8A550, 0x00D9A1DA, 0x00BAB3FF,
    };

    // A vertex of the cloud plane (D3DFVF_XYZ | D3DFVF_TEX1).
    struct SCloudVertex
    {
        float x, y, z;
        float u, v;
    };
    static_assert(sizeof(SCloudVertex) == 20, "the vertex format");

    // The cloud plane: 5 x 5 vertices 2000000 apart at height 20000, texture coordinates -32 .. 32.
    const float kCloudSpacing   = 2000000.0f;
    const float kCloudHeight    = 20000.0f;
    const float kCloudTexStep   = 16.0f;
    const int   kCloudIndexCount = 96;     // 4 x 4 quads

    // A render state that takes a float (D3DRS_FOGSTART / FOGEND / POINTSIZE): its bits.
    DWORD FloatBits(float fValue)
    {
        DWORD dwBits;
        memcpy(&dwBits, &fValue, sizeof(dwBits));
        return dwBits;
    }

    float DistanceSq(const D3DXVECTOR3& vA, const D3DXVECTOR3& vB)
    {
        D3DXVECTOR3 vDelta = vA - vB;
        return vDelta.y * vDelta.y + vDelta.x * vDelta.x + vDelta.z * vDelta.z;
    }

    // A colour channel 0 .. 1 as the byte the original's float-to-int64 conversion keeps.
    BYTE ColorByte(float fChannel)
    {
        return (BYTE)(__int64)(fChannel * 255.0);
    }

    // 0xA39A70 (index InterpolateRandomPoint; free, registers ebx / edi / esi): a random point of the
    // segment from vBase to vTip (rand() / 32767 of the way).
    void InterpolateRandomPoint(const D3DXVECTOR3& vTip, D3DXVECTOR3* pOut, const D3DXVECTOR3& vBase)
    {
        float fFraction = (float)((double)rand() / 32767.0);
        D3DXVECTOR3 vDelta = vTip - vBase;
        pOut->x = vBase.x + vDelta.x * fFraction;
        pOut->y = vDelta.y * fFraction + vBase.y;
        pOut->z = vBase.z + fFraction * vDelta.z;
    }

    // 0xA3DDA0 (index RemoveTrianglesUsingVertex; free, __stdcall): vertex nVertex is dropped from a
    // part: its triangles go, the later vertices' indices move down by one.
    void RemoveTrianglesUsingVertex(int nVertex, LList<SSkyTriangle>::Type* pTriangles)
    {
        LList<SSkyTriangle>::Type::iterator it = pTriangles->begin();
        while ( it != pTriangles->end() )
        {
            WORD* awVertex = it->awVertex;
            if ( awVertex[0] == nVertex || awVertex[1] == nVertex || awVertex[2] == nVertex )
            {
                it = pTriangles->erase(it);
                continue;
            }
            for ( int i = 0; i < 3; ++i )
            {
                if ( awVertex[i] > nVertex )
                    --awVertex[i];
            }
            ++it;
        }
    }

    SSkyTriangle MakeTriangle(WORD wA, WORD wB, WORD wC)
    {
        SSkyTriangle triangle;
        triangle.awVertex[0] = wA;
        triangle.awVertex[1] = wB;
        triangle.awVertex[2] = wC;
        return triangle;
    }

    // The index of the sphere vertex vPoint: the one with the same "%f %f %f" text, else a new one.
    WORD FindOrAddSphereVertex(LVector<D3DXVECTOR3>::Type* pVertices, LHashMap<LString, int>::Type* pByText,
                               const D3DXVECTOR3& vPoint)
    {
        char szText[260];
        sprintf_s(szText, 0x100, "%f %f %f", vPoint.x, vPoint.y, vPoint.z);
        LString strText(szText, strlen(szText));
        LHashMap<LString, int>::Type::iterator it = pByText->find(strText);
        if ( it != pByText->end() )
            return (WORD)it->second;
        int nIndex = (int)pVertices->size();
        pVertices->push_back(vPoint);
        (*pByText)[strText] = nIndex;
        return (WORD)nIndex;
    }

    // A part's triangles into its index vector (in the list's order).
    void CopyTriangles(const LList<SSkyTriangle>::Type& listTriangles, LVector<SSkyTriangle>::Type* pTriangles)
    {
        pTriangles->resize(listTriangles.size());
        int nIndex = 0;
        for ( LList<SSkyTriangle>::Type::const_iterator it = listTriangles.begin(); it != listTriangles.end(); ++it )
            (*pTriangles)[nIndex++] = *it;
    }

    // A static vertex buffer of the resource manager filled with nBytes of pData.
    IVBStatic* CreateFilledVertexBuffer(DWORD dwFVF, int nStride, int nCount)
    {
        return static_cast<IVBStatic*>(g_GlobalObj.GetResourceManager()->CreateStaticVertexBuffer(dwFVF, nStride, nCount));
    }

    void WriteVertexBuffer(IVBStatic* pBuffer, const void* pData, size_t nBytes)
    {
        pBuffer->BeginWrite(0);
        pBuffer->Write(pData, nBytes);
        pBuffer->EndWrite();
    }

    // A static index buffer of the resource manager for the triangles, filled.
    IIBStaticW* CreateTriangleIndexBuffer(const LVector<SSkyTriangle>::Type& vecTriangles)
    {
        UINT nIndexCount = 3 * (UINT)vecTriangles.size();
        IIBStaticW* pBuffer = static_cast<IIBStaticW*>(
            g_GlobalObj.GetResourceManager()->CreateStaticIndexBuffer(&nIndexCount));
        pBuffer->Lock(0);
        pBuffer->AppendLockedIndices(&vecTriangles[0], sizeof(SSkyTriangle) * vecTriangles.size());
        pBuffer->Unlock();
        return pBuffer;
    }
}

// 0xA40EF0
SAtmosphere::SAtmosphere()
{
    m_fStarIntensity = 0.0f;
    m_dw000 = 128;
    m_dw004 = 64;
    m_starTimer.SetFrameRate(10);
    memset(&m_matCloudScroll, 0, sizeof(m_matCloudScroll));
    BuildSkyDomeGeometry();
}

// 0xA3B130
SAtmosphere::~SAtmosphere()
{
}

// 0xA3FC10
void SAtmosphere::BuildSkyDomeGeometry()
{
    LList<SSkyTriangle>::Type listTriangles;
    LVector<SSkyTriangle>::Type vecTriangles;
    m_vCenter = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_vecSphereVertices.clear();
    vecTriangles.clear();
    listTriangles.clear();
    m_vecSphereVertices.reserve(1100);
    vecTriangles.reserve(3000);

    // The octahedron.
    m_vecSphereVertices.push_back(D3DXVECTOR3(0.0f, 1.0f, 0.0f));
    m_vecSphereVertices.push_back(D3DXVECTOR3(0.0f, 0.0f, 1.0f));
    m_vecSphereVertices.push_back(D3DXVECTOR3(1.0f, 0.0f, 0.0f));
    m_vecSphereVertices.push_back(D3DXVECTOR3(0.0f, 0.0f, -1.0f));
    m_vecSphereVertices.push_back(D3DXVECTOR3(-1.0f, 0.0f, 0.0f));
    m_vecSphereVertices.push_back(D3DXVECTOR3(0.0f, -1.0f, 0.0f));
    vecTriangles.push_back(MakeTriangle(0, 2, 1));
    vecTriangles.push_back(MakeTriangle(0, 3, 2));
    vecTriangles.push_back(MakeTriangle(0, 4, 3));
    vecTriangles.push_back(MakeTriangle(0, 1, 4));
    vecTriangles.push_back(MakeTriangle(5, 1, 2));
    vecTriangles.push_back(MakeTriangle(5, 2, 3));
    vecTriangles.push_back(MakeTriangle(5, 3, 4));
    vecTriangles.push_back(MakeTriangle(5, 4, 1));

    // Each pass splits the triangles of the last one into four (the edge midpoints on the sphere).
    LHashMap<LString, int>::Type mapVertexByText;
    m_nSubdividedTriangles = 0;
    for ( int nPass = 0; nPass < kSubdivisionCount; ++nPass )
    {
        int nCount = (int)vecTriangles.size();
        int nFirst = m_nSubdividedTriangles;
        m_nSubdividedTriangles = nCount;
        for ( int nTriangle = nFirst; nTriangle < nCount; ++nTriangle )
        {
            SSkyTriangle triangle = vecTriangles[nTriangle];
            WORD wA = triangle.awVertex[0];
            WORD wB = triangle.awVertex[1];
            WORD wC = triangle.awVertex[2];
            const D3DXVECTOR3& vA = m_vecSphereVertices[wA];
            const D3DXVECTOR3& vB = m_vecSphereVertices[wB];
            const D3DXVECTOR3& vC = m_vecSphereVertices[wC];
            D3DXVECTOR3 avMid[3] =
            {
                (vB + vA) * 0.5f,       // a-b
                (vC + vB) * 0.5f,       // b-c
                (vC + vA) * 0.5f,       // a-c
            };
            float fLength = (float)sqrt(avMid[0].z * avMid[0].z + avMid[0].x * avMid[0].x + avMid[0].y * avMid[0].y);
            float fInverse = 0.0f;
            if ( fLength > 0.0f )
                fInverse = 1.0f / fLength;
            avMid[0] *= fInverse;
            D3DXVec3Normalize(&avMid[1], &avMid[1]);     // 0x410CD0
            D3DXVec3Normalize(&avMid[2], &avMid[2]);

            WORD awMid[3];
            for ( int i = 0; i < 3; ++i )
                awMid[i] = FindOrAddSphereVertex(&m_vecSphereVertices, &mapVertexByText, avMid[i]);
            vecTriangles.push_back(MakeTriangle(wA, awMid[0], awMid[2]));
            vecTriangles.push_back(MakeTriangle(awMid[0], awMid[1], awMid[2]));
            vecTriangles.push_back(MakeTriangle(wB, awMid[1], awMid[0]));
            vecTriangles.push_back(MakeTriangle(awMid[2], awMid[1], wC));
        }
    }
    for ( int nTriangle = m_nSubdividedTriangles; nTriangle < (int)vecTriangles.size(); ++nTriangle )
        listTriangles.push_back(vecTriangles[nTriangle]);

    // The sphere scaled; the dome keeps y >= 0, the horizon band y <= 2207 (each renumbering its
    // triangles' vertices).
    LList<SSkyTriangle>::Type listDomeTriangles(listTriangles);
    LList<SSkyTriangle>::Type listHorizonTriangles(listTriangles);
    m_vecDomeVertices.reserve(m_vecSphereVertices.size());
    m_vecHorizonVertices.reserve(m_vecSphereVertices.size());
    int nDomeVertex = 0;
    int nHorizonVertex = 0;
    for ( LVector<D3DXVECTOR3>::Type::iterator it = m_vecSphereVertices.begin(); it != m_vecSphereVertices.end(); ++it )
    {
        D3DXVECTOR3& vVertex = *it;
        vVertex.x = vVertex.x * kSkyRadius;
        vVertex.y = vVertex.y * kSkyRadius;
        vVertex.z = kSkyRadius * vVertex.z;
        if ( vVertex.y < 0.0f )
        {
            RemoveTrianglesUsingVertex(nDomeVertex, &listDomeTriangles);
        }
        else
        {
            m_vecDomeVertices.push_back(vVertex);
            ++nDomeVertex;
        }
        if ( vVertex.y > kHorizonBandTop )
        {
            RemoveTrianglesUsingVertex(nHorizonVertex, &listHorizonTriangles);
        }
        else
        {
            // The colour is CreateGfxBuffers' (the original pushes stack leftovers here).
            SSkyVertex vertex;
            vertex.vPosition = vVertex;
            vertex.color = 0;
            m_vecHorizonVertices.push_back(vertex);
            ++nHorizonVertex;
        }
    }
    CopyTriangles(listDomeTriangles, &m_vecDomeTriangles);
    CopyTriangles(listHorizonTriangles, &m_vecHorizonTriangles);

    // The stars: random points of random dome triangles, the ones above 5000 kept (a quarter of them
    // with a tenth of their z), pushed out by 6666.67 on z.
    int nDomeTriangles = (int)m_vecDomeTriangles.size();
    m_vecStars.resize(kStarCount);
    int nStar = 0;
    while ( nStar < (int)m_vecStars.size() )
    {
        const SSkyTriangle& triangle = m_vecDomeTriangles[rand() % nDomeTriangles];
        const D3DXVECTOR3& vA = m_vecDomeVertices[triangle.awVertex[0]];
        const D3DXVECTOR3& vB = m_vecDomeVertices[triangle.awVertex[1]];
        const D3DXVECTOR3& vC = m_vecDomeVertices[triangle.awVertex[2]];
        D3DXVECTOR3 vOnAB, vOnAC, vOnBC;
        InterpolateRandomPoint(vB, &vOnAB, vA);
        InterpolateRandomPoint(vC, &vOnAC, vA);
        InterpolateRandomPoint(vC, &vOnBC, vB);
        D3DXVECTOR3 vMiddle = vOnAB + (vOnAC - vOnAB) * 0.5f;
        D3DXVECTOR3 vPoint = vOnBC + (vMiddle - vOnBC) * 0.6666667f;
        if ( vPoint.y < kStarMinHeight )
            continue;
        D3DCOLOR color = s_adwStarColor[rand() % 8] | 0xFF000000;
        float fZ = vPoint.z;
        if ( rand() % 4 == 0 )
            fZ = (float)(fZ / 10.0);
        SSkyVertex& star = m_vecStars[nStar++];
        star.vPosition = D3DXVECTOR3(vPoint.x, vPoint.y, fZ + kStarDepthOffset);
        star.color = color;
    }
}

// 0xA3DE90
void SAtmosphere::CreateGfxBuffers()
{
    int nDomeVertices = (int)m_vecDomeVertices.size();
    if ( !nDomeVertices )
        return;

    m_pDomeVB = CreateFilledVertexBuffer(D3DFVF_XYZ, sizeof(D3DXVECTOR3), nDomeVertices);
    m_pDomeColorVB = CreateFilledVertexBuffer(D3DFVF_DIFFUSE, sizeof(D3DCOLOR), nDomeVertices);
    WriteVertexBuffer(m_pDomeVB, &m_vecDomeVertices[0], sizeof(D3DXVECTOR3) * nDomeVertices);
    m_pDomeIB = CreateTriangleIndexBuffer(m_vecDomeTriangles);

    // The horizon band: black under the horizon, clear above it.
    int nHorizonVertices = (int)m_vecHorizonVertices.size();
    for ( int i = 0; i < nHorizonVertices; ++i )
    {
        SSkyVertex& vertex = m_vecHorizonVertices[i];
        vertex.color = (vertex.vPosition.y <= 0.0f) ? 0xFF000000 : 0;
    }
    m_pHorizonVB = CreateFilledVertexBuffer(D3DFVF_XYZ | D3DFVF_DIFFUSE, sizeof(SSkyVertex), nHorizonVertices);
    WriteVertexBuffer(m_pHorizonVB, &m_vecHorizonVertices[0], sizeof(SSkyVertex) * nHorizonVertices);
    m_pHorizonIB = CreateTriangleIndexBuffer(m_vecHorizonTriangles);

    // The cloud plane: rows along z, columns along x.
    m_pCloudVB = CreateFilledVertexBuffer(D3DFVF_XYZ | D3DFVF_TEX1, sizeof(SCloudVertex), kCloudGridSide * kCloudGridSide);
    GfxVertexBuffer* pCloudVertices = m_pCloudVB->GetVertexBuffer();
    SCloudVertex* pVertex;
    gfx::LockBuffer(pCloudVertices, 0, 0, reinterpret_cast<void**>(&pVertex), D3DLOCK_NOSYSLOCK);
    for ( int nRow = 0; nRow < kCloudGridSide; ++nRow )
    {
        float fZ = (float)(nRow - kCloudGridSide / 2) * kCloudSpacing;
        float fV = (float)(nRow - kCloudGridSide / 2) * kCloudTexStep;
        for ( int nColumn = 0; nColumn < kCloudGridSide; ++nColumn, ++pVertex )
        {
            pVertex->x = (float)(nColumn - kCloudGridSide / 2) * kCloudSpacing;
            pVertex->y = kCloudHeight;
            pVertex->z = fZ;
            pVertex->u = (float)(nColumn - kCloudGridSide / 2) * kCloudTexStep;
            pVertex->v = fV;
        }
    }
    gfx::UnlockBuffer(pCloudVertices);

    UINT nCloudIndexCount = kCloudIndexCount;
    m_pCloudIB = static_cast<IIBStaticW*>(
        g_GlobalObj.GetResourceManager()->CreateStaticIndexBuffer(&nCloudIndexCount));
    GfxIndexBuffer* pCloudIndices = m_pCloudIB->GetIndexBuffer();
    WORD* pwIndex;
    gfx::LockBuffer(pCloudIndices, 0, 0, reinterpret_cast<void**>(&pwIndex), D3DLOCK_NOSYSLOCK);
    for ( int nRow = 0; nRow < kCloudGridSide - 1; ++nRow )
    {
        int nRowStart = kCloudGridSide * nRow;
        for ( int nColumn = 0; nColumn < kCloudGridSide - 1; ++nColumn )
        {
            WORD wCorner = (WORD)(nRowStart + nColumn);
            *pwIndex++ = wCorner;
            *pwIndex++ = (WORD)(wCorner + 1);
            *pwIndex++ = (WORD)(wCorner + kCloudGridSide + 1);
            *pwIndex++ = wCorner;
            *pwIndex++ = (WORD)(wCorner + kCloudGridSide + 1);
            *pwIndex++ = (WORD)(wCorner + kCloudGridSide);
        }
    }
    gfx::UnlockBuffer(pCloudIndices);

    m_pStarVB = CreateFilledVertexBuffer(D3DFVF_XYZ, sizeof(SSkyVertex), (int)m_vecStars.size());
    WriteVertexBuffer(m_pStarVB, &m_vecStars[0], sizeof(SSkyVertex) * m_vecStars.size());
}

// 0xA39340
void SAtmosphere::ReleaseGfxBuffers()
{
    CResourceMgr* pResourceMgr = g_GlobalObj.GetResourceManager();
    pResourceMgr->DestroyStaticVertexBuffer(m_pDomeVB);
    pResourceMgr->DestroyStaticVertexBuffer(m_pDomeColorVB);
    pResourceMgr->DestroyStaticIndexBuffer(m_pDomeIB);
    pResourceMgr->DestroyStaticVertexBuffer(m_pHorizonVB);
    pResourceMgr->DestroyStaticIndexBuffer(m_pHorizonIB);
    pResourceMgr->DestroyStaticVertexBuffer(m_pCloudVB);
    pResourceMgr->DestroyStaticIndexBuffer(m_pCloudIB);
    pResourceMgr->DestroyStaticVertexBuffer(m_pStarVB);
}

// 0xA3EB40
BOOL SAtmosphere::UpdateSkyColors(const D3DXVECTOR3* pHorizonColor, const D3DXVECTOR3* pTopColor,
                                  const D3DXVECTOR3* pSunPosition, const D3DXVECTOR3* pSunColor,
                                  const D3DXVECTOR3* pSunGlowColor, float fGradient, float fSunGlowSize,
                                  D3DCOLOR dwFogColor)
{
    float fGradientScale = fGradient * 0.5f;
    BOOL bChanged = DistanceSq(m_vLastHorizonColor, *pHorizonColor) > kColorThreshold;
    if ( DistanceSq(m_vLastTopColor, *pTopColor) > kColorThreshold )
        bChanged = TRUE;
    if ( DistanceSq(m_vLastSunPosition, *pSunPosition) > kSunMoveThreshold )
        bChanged = TRUE;
    if ( DistanceSq(m_vLastSunColor, *pSunColor) > kColorThreshold )
        bChanged = TRUE;
    if ( DistanceSq(m_vLastSunGlowColor, *pSunGlowColor) > kColorThreshold )
        bChanged = TRUE;
    if ( fabs(m_fLastSunGlowSize - fSunGlowSize) > kColorThreshold )
        bChanged = TRUE;
    // The original stores the new scale first and tests its size, and compares the fog bytes 3, 2
    // and 0 as unsigned differences: the colours were rebuilt on every call.
    if ( fabs(m_fGradientScale - fGradientScale) > kColorThreshold )
        bChanged = TRUE;
    if ( FogByteChanged(m_dwLastFogColor, dwFogColor, 24) || FogByteChanged(m_dwLastFogColor, dwFogColor, 16)
         || FogByteChanged(m_dwLastFogColor, dwFogColor, 8) || FogByteChanged(m_dwLastFogColor, dwFogColor, 0) )
        bChanged = TRUE;
    if ( !bChanged )
        return FALSE;

    m_vLastHorizonColor = *pHorizonColor;
    m_vLastTopColor = *pTopColor;
    m_vLastSunPosition = *pSunPosition;
    m_vLastSunColor = *pSunColor;
    m_vLastSunGlowColor = *pSunGlowColor;
    m_fLastSunGlowSize = fSunGlowSize;
    m_fGradientScale = fGradientScale;
    m_dwLastFogColor = dwFogColor;

    // Per dome vertex: the gradient colour by height, towards the sun glow colour near the sun.
    float fGlowRed = m_vLastSunGlowColor.x * 255.0f;
    float fGlowGreen = m_vLastSunGlowColor.y * 255.0f;
    float fGlowBlue = 255.0f * m_vLastSunGlowColor.z;
    float fGlowReach = fSunGlowSize * kSunGlowReach;
    if ( fGlowReach <= 1.0f )
        fGlowReach = 1.0f;
    m_vecDomeColors.resize(m_vecDomeVertices.size(), 0);
    for ( UINT nVertex = 0; nVertex < m_vecDomeVertices.size(); ++nVertex )
    {
        const D3DXVECTOR3& vVertex = m_vecDomeVertices[nVertex];
        float fHeight = vVertex.y / kSkyGradientHeight * fGradientScale;
        if ( fHeight < 0.0f )
            fHeight = 0.0f;
        else if ( fHeight > 1.0f )
            fHeight = 1.0f;
        float fRed = ((pTopColor->x - pHorizonColor->x) * fHeight + pHorizonColor->x) * 255.0f;
        float fGreen = ((pTopColor->y - pHorizonColor->y) * fHeight + pHorizonColor->y) * 255.0f;
        float fBlue = (fHeight * (pTopColor->z - pHorizonColor->z) + pHorizonColor->z) * 255.0f;
        float fSunDistance = (float)sqrt(DistanceSq(vVertex, *pSunPosition)) / fGlowReach;
        if ( fSunDistance > 1.0f )
            fSunDistance = 1.0f;
        int nRed = (int)((fRed - fGlowRed) * fSunDistance + fGlowRed);
        int nGreen = (int)((fGreen - fGlowGreen) * fSunDistance + fGlowGreen);
        int nBlue = (int)(fSunDistance * (fBlue - fGlowBlue) + fGlowBlue);
        m_vecDomeColors[nVertex] = 0xFF000000 | ((BYTE)nRed << 16) | ((BYTE)nGreen << 8) | (BYTE)nBlue;
    }
    m_pDomeColorVB->BeginWrite(0);
    m_pDomeColorVB->Write(&m_vecDomeColors[0], sizeof(D3DCOLOR) * m_vecDomeColors.size());
    m_pDomeColorVB->EndWrite();
    return TRUE;
}

// 0xA39400
void SAtmosphere::SetStarIntensity(float fIntensity)
{
    if ( fIntensity < -1.0f )
        m_fStarIntensity = -1.0f;
    else if ( fIntensity <= 1.0f )
        m_fStarIntensity = fIntensity;
    else
        m_fStarIntensity = 1.0f;
}

// 0xA3F170
void SAtmosphere::RenderSky()
{
    GfxDevice* pDevice = g_RStateMgr.m_pDevice;
    // The dome: positions and colours from two streams through the sky vertex declaration (the FVF
    // cache cleared and forgotten).
    g_RStateMgr.SetFVF(0);
    g_RStateMgr.m_dwFVF = CRStateMgr::kInvalidState;
    g_RStateMgr.SetVertexDeclaration(g_World.m_pSkyVertexDeclaration);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetStreamSource(0, m_pDomeVB->GetVertexBuffer(), 0, sizeof(D3DXVECTOR3));
    g_RStateMgr.SetStreamSource(1, m_pDomeColorVB->GetVertexBuffer(), 0, sizeof(D3DCOLOR));
    g_RStateMgr.SetIndices(m_pDomeIB->GetIndexBuffer());
    g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, (UINT)m_vecDomeVertices.size(), 0,
                                     (UINT)m_vecDomeTriangles.size());

    // The stars as points, their alpha from the texture factor.
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    g_RStateMgr.SetStreamSource(1, NULL, 0, 0);
    g_RStateMgr.SetStreamSource(0, m_pStarVB->GetVertexBuffer(), 0, sizeof(SSkyVertex));
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    if ( m_fStarIntensity > 0.0f )
    {
        g_RStateMgr.SetRenderState(D3DRS_POINTSIZE, FloatBits(2.0f));
        BOOL bTick = m_starTimer.Update();
        UINT nFirst = 0;
        for ( int nGroup = 0; nGroup < kStarGroupCount; ++nGroup )
        {
            if ( bTick && !(rand() % 10) )
                m_adwStarAlpha[nGroup] = rand() % 128 + 128;
            g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR,
                                       (DWORD)(__int64)((double)m_adwStarAlpha[nGroup] * m_fStarIntensity) << 24);
            g_RStateMgr.DrawPrimitive(D3DPT_POINTLIST, nFirst, kStarGroupSize);
            nFirst += kStarGroupSize;
        }
        g_RStateMgr.SetRenderState(D3DRS_POINTSIZE, FloatBits(1.0f));
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)(__int64)(m_fStarIntensity * 255.0) << 24);
        g_RStateMgr.DrawPrimitive(D3DPT_POINTLIST, nFirst, (UINT)m_vecStars.size() - nFirst);
    }
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
}

// 0xA3F570
void SAtmosphere::RenderClouds(BYTE byAlpha)
{
    GfxDevice* pDevice = g_RStateMgr.m_pDevice;
    // The cloud plane in fog (90000 .. 200000), the texture tinted by the sun glow colour at byAlpha.
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_FOGSTART, FloatBits(90000.0f));
    g_RStateMgr.SetRenderState(D3DRS_FOGEND, FloatBits(200000.0f));
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_TEX1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    D3DCOLOR tint = ((DWORD)byAlpha << 24) | ((DWORD)ColorByte(m_vLastSunGlowColor.x) << 16)
                  | ((DWORD)ColorByte(m_vLastSunGlowColor.y) << 8) | ColorByte(m_vLastSunGlowColor.z);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, tint);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetStreamSource(0, m_pCloudVB->GetVertexBuffer(), 0, sizeof(SCloudVertex));
    g_RStateMgr.SetIndices(m_pCloudIB->GetIndexBuffer());

    // The texture scrolls along u once every 500000 ms.
    s_fCloudScroll = (float)((double)GetTickCount() / 500000.0);
    s_fCloudScroll = (float)(s_fCloudScroll - floor(s_fCloudScroll));
    m_matCloudScroll._11 = 1.0f;
    m_matCloudScroll._22 = 1.0f;
    m_matCloudScroll._31 = s_fCloudScroll;
    g_RStateMgr.SetTransform(D3DTS_TEXTURE0, &m_matCloudScroll);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    UINT nTriangles = m_pCloudIB->GetCapacity() / 3;
    UINT nVertices = (UINT)m_pCloudVB->GetVertexCapacity();
    g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, nVertices, 0, nTriangles);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetTexture(0, NULL);

    // The horizon band in the fog colour, alpha from its vertices.
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwLastFogColor);
    g_RStateMgr.SetStreamSource(0, m_pHorizonVB->GetVertexBuffer(), 0, sizeof(SSkyVertex));
    g_RStateMgr.SetIndices(m_pHorizonIB->GetIndexBuffer());
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, (UINT)m_vecHorizonVertices.size(), 0,
                                     (UINT)m_vecHorizonTriangles.size());
}
