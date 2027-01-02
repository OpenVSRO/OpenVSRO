#include "client/renderer/GfxTypes.h"
#include "Landscape/MapEngine/SBlockCache.h"
#include "client/renderer/GfxBuffer.h"
#include "client/renderer/GfxTexture.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World: the SLOD pool
#include "Landscape/MapEngine/SRegionCell.h"
#include "Landscape/MapEngine/SMapDungeon.h"
#include "Landscape/MapEngine/SIsBig.h"
#include "client/CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the resource manager
#include "client/CCompoundObj.h"
#include "client/CDungeonObj.h"                 // CRTDunBlock
#include <float.h>                              // FLT_MAX
#include <math.h>                               // sin, cos
#include <stdlib.h>                             // rand
#include <string.h>                             // memset
#include "BSLib/BSDebug.h"                      // BSAssertDialog, BSDebugOutput
#include "client/CRStateMgr.h"                  // g_RStateMgr (0x01112428): the device
#include "client/CD3DApplication.h"             // g_pd3dDevice, g_d3dCaps
#include "client/ResourceMgr.h"                 // CResourceMgr: the vertex / index buffers
#include "client/IVBStatic.h"
#include "client/IIBStaticW.h"
#include "client/DDJTexture.h"                  // GetScratchBuffer, LoadJmxDdjTextureFromFileSystem
#include "Landscape/MapEngine/SLOD.h"
#include "Landscape/MapEngine/SRegionCache.h"
#include "Landscape/MapEngine/STile2DInfo.h"
#include "Landscape/MapEngine/SBlockGridVertex.h"

namespace
{
    // The empty-box sentinels of the constructors (9.9999997e37).
    const float kBoundsHuge = 1e38f;

    const char* const s_szMapFile = "D:\\vss-od\\Silkroad\\Client\\Landscape\\MapEngine\\Map.cpp";

    const int   kGridSide        = SBlockMapData::kVerticesPerSide; // 17 vertices
    const int   kTileSide        = SBlockMapData::kTilesPerSide;    // 16 tile cells
    const float kTileSize        = 20.0f;                           // units per tile cell
    const int   kGridVertexCount = kGridSide * kGridSide;           // 289
    const int   kRegionLightMapSide = SRegionCache::kLightMapSide;  // 96

    // 0x011015A0: the water height at the four corners of the block BuildAlphaTexture works on (all
    // four the block's water height).
    float s_afWaterCornerHeight[4];

    // 0x9F6EF0 (index InterpolateTerrainAlphaTriangle): the water height at vertex (nRow, nColumn) from
    // the four corners, over the triangle of the cell diagonal the vertex is on.
    float InterpolateWaterCornerHeight(int nRow, int nColumn)
    {
        double dColumn = (double)nColumn * 0.0625;
        double dRow = 0.0625 * (double)nRow;
        if ( nColumn < nRow )
        {
            double dHeight = s_afWaterCornerHeight[2]
                           + (1.0 - dColumn) * (s_afWaterCornerHeight[1] - s_afWaterCornerHeight[2]);
            return (float)(dHeight + (1.0 - dRow) * (s_afWaterCornerHeight[0] - s_afWaterCornerHeight[1]));
        }
        double dHeight = (s_afWaterCornerHeight[3] - s_afWaterCornerHeight[0]) * dColumn
                       + s_afWaterCornerHeight[0];
        return (float)((s_afWaterCornerHeight[2] - s_afWaterCornerHeight[3]) * dRow + dHeight);
    }

    // The least-squares sums of FitTerrainHeightPlanes over the 289 vertices (x, height y, z); fCount
    // starts at the vertex count.
    struct SHeightPlaneSums
    {
        float fSumX;
        float fSumY;
        float fSumZ;
        float fSumXX;
        float fSumXY;
        float fSumXZ;
        float fSumZZ;
        float fSumZY;
        float fCount;
    };

    // 0x9F6370 (index SolveTerrainHeightCoefficients): the plane's x / z coefficients from the normal
    // equations (Cramer's rule) and the means of x, y and z.
    void SolveTerrainHeightCoefficients(const SHeightPlaneSums& sums, float* pfSlopeX, float* pfSlopeZ,
                                        float* pfMeanX, float* pfMeanY, float* pfMeanZ)
    {
        float fXXZ = sums.fSumXX * sums.fSumZ;
        float fXSquared = sums.fSumX * sums.fSumX;
        float fDeterminant = (sums.fSumXZ * sums.fSumXZ - sums.fSumZZ * sums.fSumXX) * sums.fCount
                           + sums.fSumZ * fXXZ
                           - (sums.fSumX + sums.fSumX) * sums.fSumXZ * sums.fSumZ
                           + sums.fSumZZ * fXSquared;
        float fInverse = 1.0f / fDeterminant;
        float fNumeratorZ = (sums.fSumZY * sums.fSumXX - sums.fSumXZ * sums.fSumXY) * sums.fCount
                          - fXSquared * sums.fSumZY
                          - fXXZ * sums.fSumY
                          + (sums.fSumXZ * sums.fSumY + sums.fSumXY * sums.fSumZ) * sums.fSumX;
        float fNumeratorX = (sums.fSumZZ * sums.fCount - sums.fSumZ * sums.fSumZ) * sums.fSumXY
                          - sums.fSumXZ * sums.fCount * sums.fSumZY
                          + sums.fSumX * sums.fSumZ * sums.fSumZY
                          + (sums.fSumXZ * sums.fSumZ - sums.fSumX * sums.fSumZZ) * sums.fSumY;
        *pfSlopeX = fNumeratorX * fInverse;
        *pfSlopeZ = fInverse * fNumeratorZ;
        float fInverseCount = 1.0f / sums.fCount;
        *pfMeanX = sums.fSumX * fInverseCount;
        *pfMeanY = sums.fSumY * fInverseCount;
        *pfMeanZ = fInverseCount * sums.fSumZ;
    }

    // The sort key of a tile word in SWorld::s_setTerrainLayerKeys (the tile in the high bits, the
    // texture scale in the low ones) and back. Bits 10..12 of the tile word do not survive the round
    // trip (the map files leave them 0).
    WORD TileSortKey(WORD wTexture)
    {
        return (WORD)((wTexture << 6) | (wTexture >> 13));
    }
    WORD TileWordFromSortKey(WORD wKey)
    {
        return (WORD)((wKey >> 6) | (wKey << 13));
    }
}

// 0xA344C0 (CInstPool's first construction of the item)
SBlockCache::SBlockCache()
{
    for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
        apLayer[nLayer] = NULL;
    vLocalMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vLocalMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    vWorldMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vWorldMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
}

// 0xA033D0
void SBlockCache::ResetForPool(int bAcquire)
{
    if ( bAcquire )
    {
        pVertexBuffer = NULL;
        byLayer = 0;
        byPrevLayer = 0;
        for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
            apLayer[nLayer] = NULL;
        for ( int i = 0; i < 4; ++i )
            abEdgeLayer[i] = 0;
        return;
    }

    for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
    {
        SLOD* pLayer = apLayer[nLayer];
        if ( !pLayer )
            continue;
        // The layer's index buffer is read before the pool takes the layer back (the original reads
        // it after, freed memory once the pool's last layer goes).
        IIBStaticW* pIndexBuffer = pLayer->pIndexBuffer;
        g_World.m_lodObjectPool.Delete(pLayer);
        if ( pIndexBuffer )
            g_GlobalObj.GetResourceManager()->DestroyStaticIndexBuffer(pIndexBuffer);
        apLayer[nLayer] = NULL;
    }
}

// 0xA232A0
void SBlockCache::ReleaseTerrainLayer(int nLayer)
{
    SLOD* pLayer = apLayer[nLayer];
    if ( !pLayer )
        return;

    LHashMap<DWORD, DWORD>::Type& mapRefs = g_World.m_mapTileTextureRefs;
    for ( int nTile = 0; nTile < pLayer->nTiles; ++nTile )
    {
        DWORD dwTile = pLayer->aTile[nTile].wTexture & STerrainTileBatch::TILE_MASK;
        LHashMap<DWORD, DWORD>::Type::iterator itRef = mapRefs.find(dwTile);
        if ( itRef == mapRefs.end() )
        {
            if ( !BSAssertDialog(6258, s_szMapFile, "0") )
                __debugbreak();
            continue;
        }
        if ( --itRef->second == 0 )
        {
            GfxTexture*& pTexture = g_World.m_apTerrainTexture[dwTile];
            if ( pTexture )
            {
                pTexture->Release();
                pTexture = NULL;
            }
            mapRefs.erase(itRef);
        }
    }
    if ( pLayer->pAlphaAtlas )
    {
        pLayer->pAlphaAtlas->Release();
        pLayer->pAlphaAtlas = NULL;
    }
    g_GlobalObj.GetResourceManager()->DestroyStaticIndexBuffer(pLayer->pIndexBuffer);
    g_World.m_lodObjectPool.Delete(pLayer);
    apLayer[nLayer] = NULL;
}

// 0x9FB500
void SBlockCache::FitTerrainHeightPlanes()
{
    if ( !g_World.m_bTerrainEnabled )
        return;

    if ( pVertexBuffer )
        g_GlobalObj.GetResourceManager()->DestroyStaticVertexBuffer(pVertexBuffer);
    SHeightPlaneSums sums = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, (float)kGridVertexCount };
    pVertexBuffer = static_cast<IVBStatic*>(g_GlobalObj.GetResourceManager()->CreateStaticVertexBuffer(
                        SBlockGridVertex::FVF, sizeof(SBlockGridVertex), kGridVertexCount));
    GfxVertexBuffer* pBuffer = pVertexBuffer->GetVertexBuffer();
    SBlockGridVertex* pVertices;
    gfx::LockBuffer(pBuffer, 0, 0, reinterpret_cast<void**>(&pVertices), D3DLOCK_NOSYSLOCK);

    // The vertices (in the drawing order) and the sums of the plane fit.
    for ( int nRow = 0; nRow < kGridSide; ++nRow )
    {
        float fZ = g_afBlockGridCoord[nRow];
        for ( int nColumn = 0; nColumn < kGridSide; ++nColumn )
        {
            int nVertex = nRow * kGridSide + nColumn;
            const SMapVertex& mapVertex = mapData.aVertex[nVertex];
            SBlockGridVertex& vertex = pVertices[SWorld::s_awGridVertexRemap[nVertex]];
            float fX = g_afBlockGridCoord[nColumn];
            float fY = mapVertex.fHeight;
            vertex.vNormal = g_avTerrainNormal[mapVertex.byNormal];
            vertex.vPosition = D3DXVECTOR3(fX, fY, fZ);
            sums.fSumX += fX;
            sums.fSumY += fY;
            sums.fSumZ += fZ;
            sums.fSumXX += fX * fX;
            sums.fSumXY += fY * fX;
            sums.fSumXZ += fX * fZ;
            sums.fSumZZ += fZ * fZ;
            sums.fSumZY += fZ * fY;
        }
    }
    gfx::UnlockBuffer(pBuffer);

    float fSlopeX, fSlopeZ, fMeanX, fMeanY, fMeanZ;
    SolveTerrainHeightCoefficients(sums, &fSlopeX, &fSlopeZ, &fMeanX, &fMeanY, &fMeanZ);

    // The vertices' heights with the slope taken out: their spread around the plane's base.
    float fMin = FLT_MAX;
    float fMax = -FLT_MAX;
    for ( int nRow = 0; nRow < kGridSide; ++nRow )
    {
        float fRowTerm = g_afBlockGridCoord[nRow] * fSlopeZ;
        for ( int nColumn = 0; nColumn < kGridSide; ++nColumn )
        {
            float fLevel = g_afBlockGridCoord[nColumn] * fSlopeX + mapData.aVertex[nRow * kGridSide + nColumn].fHeight
                         + fRowTerm;
            if ( fMin > fLevel )
                fMin = fLevel;
            if ( fMax < fLevel )
                fMax = fLevel;
        }
    }
    float fBase = fMeanX * fSlopeX + fMeanY + fMeanZ * fSlopeZ;
    float fBelow = -(fMin - fBase);
    float fAbove = fMax - fBase;
    heightPlane.fMaxDeviation = (fBelow >= fAbove) ? fBelow : fAbove;
    heightPlane.fHeightBase = fBase;
    heightPlane.fSlopeX = fSlopeX;
    heightPlane.fSlopeZ = fSlopeZ;
}

// 0xA27880
void SBlockCache::BuildTerrainLayer(int nLayer)
{
    if ( !g_World.m_bTerrainEnabled )
        return;

    ReleaseTerrainLayer(nLayer);
    int nStep = 1 << nLayer;
    if ( !apLayer[nLayer] )
    {
        apLayer[nLayer] = g_World.m_lodObjectPool.New();
        apLayer[nLayer]->pIndexBuffer = NULL;
    }
    SLOD* pLayer = apLayer[nLayer];

    // Layer 0: the detail objects of the tiles, scattered again.
    if ( nLayer == 0 )
    {
        vecDetail.clear();
        DWORD dwCellX = (dwCellKey >> 8) & 0xFFF;
        DWORD dwCellZ = dwCellKey >> 20;
        for ( int nRow = 0; nRow < kTileSide; ++nRow )
        {
            for ( int nColumn = 0; nColumn < kTileSide; ++nColumn )
            {
                int nVertex = nRow * kGridSide + nColumn;
                DWORD dwTile = mapData.aVertex[nVertex].wTexture & STerrainTileBatch::TILE_MASK;
                const LVector<STile2DObject>::Type& vecObjects = g_World.m_vecTile2DInfo[dwTile]->vecObjects;
                if ( vecObjects.empty() )
                    continue;
                float fHeight00 = mapData.aVertex[nVertex].fHeight;
                float fHeight01 = mapData.aVertex[nVertex + 1].fHeight;
                float fHeight10 = mapData.aVertex[nVertex + kGridSide].fHeight;
                float fHeight11 = mapData.aVertex[nVertex + kGridSide + 1].fHeight;
                for ( LVector<STile2DObject>::Type::const_iterator itObject = vecObjects.begin();
                      itObject != vecObjects.end(); ++itObject )
                {
                    if ( itObject->wValue <= rand() % 100 || !itObject->pModel )
                        continue;

                    // The record is zeroed first (the original leaves the rest of the fade, and +0x51,
                    // uninitialised).
                    SBlockDetailEntry entry;
                    memset(&entry, 0, sizeof(entry));
                    entry.pModel = itObject->pModel;
                    entry.dwAlpha = 0xFFFFFFFF;
                    entry.fade.byState = SMapObjectFade::STATE_HIDDEN;

                    float fAngle = (float)((double)rand() / 5215.02978515625);
                    float fSin = (float)sin(fAngle);
                    float fCos = (float)cos(fAngle);
                    entry.vAxisX = D3DXVECTOR3(fCos, 0.0f, fSin);
                    entry.vAxisY = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
                    entry.vAxisZ = D3DXVECTOR3(-fSin, 0.0f, fCos);
                    entry.fW = 1.0f;

                    // A random point of the cell on the terrain triangle it falls in.
                    float fU = (float)((double)rand() / 32767.0);
                    float fV = (float)((double)rand() / 32767.0);
                    float fY;
                    if ( fV < fU )
                        fY = (fHeight00 - fHeight01) * (1.0f - fU) + (fHeight01 + (fHeight11 - fHeight01) * fV);
                    else
                        fY = (fHeight10 - fHeight00) * fV + fHeight00 + (fHeight11 - fHeight10) * fU;
                    entry.vPosition.x = vPosition.x + (fU * kTileSize + (float)nColumn * kTileSize);
                    entry.vPosition.y = vPosition.y + fY;
                    entry.vPosition.z = vPosition.z + (kTileSize * fV + (float)nRow * kTileSize);

                    int nLight = ((kTileSide * dwCellZ + nRow) * SRegionCache::kCellsPerSide + dwCellX) * kTileSide
                               + nColumn;
                    entry.fBrightness = (float)((double)pRegion->abLightMap[nLight] / 382.5);
                    vecDetail.push_back(entry);
                }
            }
        }
    }

    // The tiles of the layer's vertices, by sort key.
    fast_set<WORD>& setKeys = SWorld::s_setTerrainLayerKeys;
    setKeys.Clear();
    for ( int nRow = 0; nRow < kGridSide; nRow += nStep )
        for ( int nColumn = 0; nColumn < kGridSide; nColumn += nStep )
            setKeys.InsertKey(TileSortKey(mapData.aVertex[nRow * kGridSide + nColumn].wTexture));

    WORD* pwIndexBase = reinterpret_cast<WORD*>(GetScratchBuffer());
    WORD* pwIndex = pwIndexBase;
    BYTE abCellTaken[kTileSide * kTileSide];
    memset(abCellTaken, 0, sizeof(abCellTaken));
    int nTiles = (int)setKeys.GetCount();
    if ( nTiles > SLOD::kMaxTiles )
    {
        BSDebugOutput("Tile Association cnt overflow %d", setKeys.GetCount());
        nTiles = SLOD::kMaxTiles;
    }
    int nLayout = SWorld::s_anTileAtlasLayoutByCount[nTiles];
    if ( nLayout < 0 )
    {
        // The layouts are not filled yet (before SWorld::OnDeviceCreated): the layer stays without
        // tiles (the original reads the record before the table).
        pLayer->nTiles = 0;
        return;
    }
    pLayer->byAtlasLayout = (BYTE)nLayout;
    pLayer->nTiles = (BYTE)nTiles;
    const STileAtlasLayout& layout = SWorld::s_aTileAtlasLayout[nLayout];

    // Each tile texture referenced; the first reference loads it ("tile2d\<name>" of the map pack).
    LHashMap<DWORD, DWORD>::Type& mapRefs = g_World.m_mapTileTextureRefs;
    fast_set<WORD>::SNode* pNode = setKeys.First();
    for ( int nTile = 0; nTile < nTiles; ++nTile, pNode = fast_set<WORD>::Next(pNode) )
    {
        DWORD dwTile = TileWordFromSortKey(pNode->key) & STerrainTileBatch::TILE_MASK;
        LHashMap<DWORD, DWORD>::Type::iterator itRef = mapRefs.find(dwTile);
        if ( itRef != mapRefs.end() )
        {
            ++itRef->second;
            continue;
        }
        mapRefs[dwTile] = 1;
        LString strPath("tile2d\\");
        strPath += g_World.m_vecTile2DInfo[dwTile]->strName;
        GfxTexture* pTexture = LoadJmxDdjTextureFromFileSystem(g_pd3dDevice, g_World.m_pMapFM, strPath,
                                                                      FALSE);
        g_World.m_apTerrainTexture[dwTile] = pTexture;
        if ( pTexture )
            pTexture->SetLOD(SWorld::s_nTerrainTextureLod);
    }

    // The alpha atlas: per tile a cell of (cells + 1)^2 texels, opaque where the tile covers the layer.
    pLayer->pAlphaAtlas = CreateDirect3DTexture(g_pd3dDevice, layout.aLayer[nLayer].nWidth,
                                                layout.aLayer[nLayer].nHeight, 1, D3DFMT_A1R5G5B5,
                                                D3DPOOL_MANAGED);
    D3DLOCKED_RECT lockedRect;
    // A texture that could not be created ends the layer like a failed lock (the original locks
    // through NULL).
    if ( !pLayer->pAlphaAtlas || gfx::LockTexture(pLayer->pAlphaAtlas, &lockedRect, NULL, 0) != D3D_OK )
        return;

    const int nCells = kTileSide / nStep;       // tile cells along a side of the layer
    const int nMaskSide = nCells + 2;           // the cell mask has a one-cell border
    BYTE abMask[(kTileSide + 2) * (kTileSide + 2)];
    pNode = setKeys.First();
    for ( int nTile = 0; nTile < nTiles; ++nTile, pNode = fast_set<WORD>::Next(pNode) )
    {
        int nAtlasRow = nTile / layout.nColumns;
        int nAtlasColumn = nTile % layout.nColumns;
        WORD wTexture = TileWordFromSortKey(pNode->key);
        WORD* pwBatch = pwIndex;
        WORD wStartIndex = (WORD)(pwIndex - pwIndexBase);
        memset(abMask, 0, nMaskSide * nMaskSide);
        BYTE* pbyCell = static_cast<BYTE*>(lockedRect.pBits)
                      + (nCells + 1) * (2 * nAtlasColumn + nAtlasRow * lockedRect.Pitch);

        // The tile's vertices: opaque texels; the four cells around each marked (2).
        for ( int nRow = 0; nRow <= nCells; ++nRow )
        {
            WORD* pwTexel = reinterpret_cast<WORD*>(pbyCell + nRow * lockedRect.Pitch);
            for ( int nColumn = 0; nColumn <= nCells; ++nColumn )
            {
                if ( mapData.aVertex[(nRow * kGridSide + nColumn) * nStep].wTexture == wTexture )
                {
                    BYTE* pbyMask = abMask + nRow * nMaskSide + nColumn;
                    pbyMask[nMaskSide + 1] = 2;
                    pbyMask[1] = 2;
                    pbyMask[nMaskSide] = 2;
                    pwTexel[nColumn] = 0xFFFF;
                    pbyMask[0] = 2;
                }
                else
                {
                    pwTexel[nColumn] = 0;
                }
            }
        }

        // A cell the tile touches that no earlier tile took: its four texels opaque, the cell taken,
        // its eight neighbours marked (1) so that their triangles are drawn too.
        for ( int nRow = 0; nRow < nCells; ++nRow )
        {
            WORD* pwTexelRow0 = reinterpret_cast<WORD*>(pbyCell + nRow * lockedRect.Pitch);
            WORD* pwTexelRow1 = reinterpret_cast<WORD*>(pbyCell + (nRow + 1) * lockedRect.Pitch);
            for ( int nColumn = 0; nColumn < nCells; ++nColumn )
            {
                BYTE* pbyMask = abMask + nRow * nMaskSide + nColumn;
                BYTE& byTaken = abCellTaken[nRow * nCells + nColumn];
                if ( (pbyMask[nMaskSide + 1] & 0xFE) && !byTaken )
                {
                    pbyMask[2 * nMaskSide + 1] |= 1;
                    pbyMask[2 * nMaskSide + 2] |= 1;
                    pbyMask[nMaskSide + 2] |= 1;
                    pbyMask[2] |= 1;
                    pbyMask[1] |= 1;
                    pbyMask[0] |= 1;
                    pbyMask[nMaskSide] |= 1;
                    pbyMask[2 * nMaskSide] |= 1;
                    pwTexelRow0[nColumn] = 0xFFFF;
                    pwTexelRow0[nColumn + 1] = 0xFFFF;
                    byTaken = 1;
                    pwTexelRow1[nColumn] = 0xFFFF;
                    pwTexelRow1[nColumn + 1] = 0xFFFF;
                }
            }
        }

        // The two triangles of every marked cell (the diagonal alternating like a checkerboard), as
        // indices of the vertex buffer's drawing order.
        for ( int nRow = 1; nRow <= nCells; ++nRow )
        {
            for ( int nColumn = 1; nColumn <= nCells; ++nColumn )
            {
                if ( !abMask[nRow * nMaskSide + nColumn] )
                    continue;
                int nVertex = (nRow - 1) * kGridSide * nStep + (nColumn - 1) * nStep;
                WORD w00 = SWorld::s_awGridVertexRemap[nVertex];
                WORD w01 = SWorld::s_awGridVertexRemap[nVertex + nStep];
                WORD w10 = SWorld::s_awGridVertexRemap[nVertex + kGridSide * nStep];
                WORD w11 = SWorld::s_awGridVertexRemap[nVertex + (kGridSide + 1) * nStep];
                if ( nColumn % 2 == nRow % 2 )
                {
                    pwIndex[0] = w00;
                    pwIndex[1] = w10;
                    pwIndex[2] = w11;
                    pwIndex[3] = w00;
                    pwIndex[4] = w11;
                    pwIndex[5] = w01;
                }
                else
                {
                    pwIndex[0] = w00;
                    pwIndex[1] = w10;
                    pwIndex[2] = w01;
                    pwIndex[3] = w10;
                    pwIndex[4] = w11;
                    pwIndex[5] = w01;
                }
                pwIndex += 6;
            }
        }

        STerrainTileBatch& batch = pLayer->aTile[nTile];
        batch.wTexture = wTexture;
        batch.wStartIndex = wStartIndex;
        batch.wTriangleCount = (WORD)((pwIndex - pwBatch) / 3);
    }
    gfx::UnlockTexture(pLayer->pAlphaAtlas);

    // The index buffer of every batch.
    CResourceMgr* pResourceMgr = g_GlobalObj.GetResourceManager();
    if ( pLayer->pIndexBuffer )
        pResourceMgr->DestroyStaticIndexBuffer(pLayer->pIndexBuffer);
    UINT nIndexCount = (UINT)(pwIndex - pwIndexBase);
    pLayer->pIndexBuffer = static_cast<IIBStaticW*>(pResourceMgr->CreateStaticIndexBuffer(&nIndexCount));
    pLayer->pIndexBuffer->Lock(0);
    pLayer->pIndexBuffer->AppendLockedIndices(pwIndexBase, nIndexCount * sizeof(WORD));
    pLayer->pIndexBuffer->Unlock();
}

// 0x9FB280
void SBlockCache::BuildAlphaTexture()
{
    bAlphaBuilt = 1;
    if ( pAlphaTexture )
    {
        pAlphaTexture->Release();
        pAlphaTexture = NULL;
    }
    if ( mapData.byWaterType != 0 )
        return;

    for ( int nCorner = 0; nCorner < 4; ++nCorner )
        s_afWaterCornerHeight[nCorner] = mapData.fWaterHeight;
    bool bDry = false;
    bool bShallow = false;
    bool bDeep = false;
    for ( int nRow = 0; nRow < kGridSide; ++nRow )
    {
        for ( int nColumn = 0; nColumn < kGridSide; ++nColumn )
        {
            int nVertex = nRow * kGridSide + nColumn;
            float fDepth = (float)((InterpolateWaterCornerHeight(nRow, nColumn) - mapData.aVertex[nVertex].fHeight)
                                   * 0.5);
            if ( fDepth > 0.0f && fDepth <= 15.0f )
            {
                abWaterDepth[nVertex] = (BYTE)(int)fDepth;
                bShallow = true;
            }
            else if ( fDepth > 0.0f )
            {
                abWaterDepth[nVertex] = 15;
                bDeep = true;
            }
            else
            {
                abWaterDepth[nVertex] = 0;
                bDry = true;
            }
        }
    }
    if ( !bDry )
        mapData.byWaterFlag = 1;
    else if ( bShallow && !bDeep )
        mapData.byWaterFlag = 2;
    else if ( !bShallow && !bDeep )
        mapData.byWaterFlag = 0;
    else
        mapData.byWaterFlag = 3;
    if ( !mapData.byWaterFlag )
        return;

    // The depths as alpha, the rows upside down (texture row 0 = vertex row 16): 8-bit alpha with at
    // most two simultaneous textures, else 4-bit.
    GfxDevice* pDevice = g_RStateMgr.m_pDevice;
    bool bA8R8G8B8 = g_d3dCaps.MaxSimultaneousTextures <= 2;
    gfx::CreateTexture(pDevice, kGridSide, kGridSide, 1, bA8R8G8B8 ? D3DFMT_A8R8G8B8 : D3DFMT_A4R4G4B4,
                           D3DPOOL_MANAGED, &pAlphaTexture);
    if ( pAlphaTexture )
    {
        D3DLOCKED_RECT lockedRect;
        if ( gfx::LockTexture(pAlphaTexture, &lockedRect, NULL, 0) != D3D_OK )
            return;
        for ( int nRow = 0; nRow < kGridSide; ++nRow )
        {
            const BYTE* pbyDepth = &abWaterDepth[(kGridSide - 1 - nRow) * kGridSide];
            BYTE* pbyTexels = static_cast<BYTE*>(lockedRect.pBits) + nRow * lockedRect.Pitch;
            for ( int nColumn = 0; nColumn < kGridSide; ++nColumn )
            {
                if ( bA8R8G8B8 )
                    reinterpret_cast<DWORD*>(pbyTexels)[nColumn] = (DWORD)pbyDepth[nColumn] << 28;
                else
                    reinterpret_cast<WORD*>(pbyTexels)[nColumn] = (WORD)(pbyDepth[nColumn] << 12);
            }
        }
        gfx::UnlockTexture(pAlphaTexture);
    }
    BuildWaterEdgeCodes();
}

// 0x9F6550
void SBlockCache::BuildWaterEdgeCodes()
{
    memset(abWaterEdge, 0, sizeof(abWaterEdge));
    for ( int nRow = 0; nRow < kTileSide; ++nRow )
    {
        for ( int nColumn = 0; nColumn < kTileSide; ++nColumn )
        {
            // The low four bits of the depths around vertex (nRow, nColumn): zero is dry.
            const BYTE* pbyDepth = &abWaterDepth[nRow * kGridSide + nColumn];
            BYTE& byCode = abWaterEdge[nRow * kGridSide + nColumn];
            byCode = 0;
            if ( !(pbyDepth[0] & 0xF) )
                continue;
            bool bAboveDry = nRow > 0 && !(pbyDepth[-kGridSide] & 0xF);
            bool bBelowDry = !(pbyDepth[kGridSide] & 0xF);
            if ( !(pbyDepth[1] & 0xF) )
            {
                byCode = bAboveDry ? 2 : 1;
                if ( bBelowDry )
                    byCode = (byCode != 2) ? 8 : 1;
            }
            else if ( nColumn > 0 && !(pbyDepth[-1] & 0xF) )
            {
                byCode = bAboveDry ? 4 : 5;
                if ( bBelowDry )
                    byCode = (byCode != 4) ? 6 : 5;
            }
            else if ( bBelowDry )
            {
                byCode = 7;
            }
            else if ( bAboveDry )
            {
                byCode = 3;
            }
        }
    }
}

// 0xA34200
void SBlockCache::PrepareDungeons()
{
    if ( pCell->byPrepared & SRegionCell::PREPARED_DUNGEONS )
        return;
    pCell->byPrepared |= SRegionCell::PREPARED_DUNGEONS;
    int nCount = (WORD)pCell->vecDungeons.size();   // the count is cut to 16 bits (as in the original)
    for ( int i = 0; i < nCount; ++i )
    {
        if ( pCell->vecDungeons[i]->EnsureResource(wRegionId) )
            pCell->vecDungeons[i]->record.wState = 0xFFFF;
    }
    UpdateObjectBounds(SRegionCell::PREPARED_DUNGEONS);
}

// 0xA34140
void SBlockCache::PrepareObjects()
{
    if ( pCell->byPrepared & SRegionCell::PREPARED_OBJECTS )
        return;
    pCell->byPrepared |= SRegionCell::PREPARED_OBJECTS;
    int nCount = (WORD)pCell->vecObjects.size();
    for ( int i = 0; i < nCount; ++i )
    {
        SIsBig* pObject = pCell->vecObjects[i];
        if ( !pObject->EnsureMapObjectResource() )
            continue;
        DWORD dwKey = pObject->dwPlacementKey;
        if ( dwKey && dwKey != (DWORD)-1 && g_World.m_pfnBindControl )
            g_World.m_pfnBindControl(0, dwKey, &pObject->pResource);
        pObject->record.wState = 0xFFFF;
        pObject->PlayAnimation(SIsBig::s_strDefaultAnimation, 0);
    }
    UpdateObjectBounds(SRegionCell::PREPARED_OBJECTS);
}

// 0xA342B0
void SBlockCache::PrepareNearObjects()
{
    if ( pCell->byPrepared & SRegionCell::PREPARED_NEAR_OBJECTS )
        return;
    pCell->byPrepared |= SRegionCell::PREPARED_NEAR_OBJECTS;
    int nCount = (WORD)pCell->vecNearObjects.size();
    for ( int i = 0; i < nCount; ++i )
    {
        SIsBig* pObject = pCell->vecNearObjects[i];
        if ( pObject->EnsureMapObjectResource() )
        {
            pObject->record.wState = 0xFFFF;
            pObject->PlayAnimation(SIsBig::s_strDefaultAnimation, 0);
        }
    }
    UpdateObjectBounds(SRegionCell::PREPARED_NEAR_OBJECTS);
}

// 0xA33670
void SBlockCache::UpdateObjectBounds(BYTE byMask)
{
    if ( byMask & SRegionCell::PREPARED_DUNGEONS )
    {
        int nCount = (WORD)pCell->vecDungeons.size();
        for ( int i = 0; i < nCount; ++i )
        {
            SMapDungeon* pDungeon = pCell->vecDungeons[i];
            pDungeon->record.ComputeRelativePosition(&pDungeon->vWorldPosition, pDungeon->record.wRegionId);
            pDungeon->worldBox.vMin = pDungeon->vWorldPosition + pDungeon->vMin;
            pDungeon->worldBox.vMax = pDungeon->vMax + pDungeon->vWorldPosition;
            pDungeon->worldBox.ComputeCorners();
            if ( pDungeon->pBlock )
            {
                // Vector3 (the nav mesh's xyz) has the layout of D3DXVECTOR3.
                pDungeon->pBlock->SetPosition(reinterpret_cast<const Vector3*>(&pDungeon->vWorldPosition));
            }
        }
    }
    if ( byMask & SRegionCell::PREPARED_OBJECTS )
    {
        int nCount = (WORD)pCell->vecObjects.size();
        for ( int i = 0; i < nCount; ++i )
            pCell->vecObjects[i]->UpdateWorldBounds();
    }
    if ( byMask & SRegionCell::PREPARED_NEAR_OBJECTS )
    {
        int nCount = (WORD)pCell->vecNearObjects.size();
        for ( int i = 0; i < nCount; ++i )
            pCell->vecNearObjects[i]->UpdateWorldBounds();
    }
}
