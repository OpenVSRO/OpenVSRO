#include "client/renderer/GfxTypes.h"
#include "Landscape/MapEngine/SRegionCache.h"
#include <stdio.h>                              // sprintf_s
#include <string.h>                             // memcmp
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "Landscape/MapEngine/SWorld.h"         // g_World: the map file manager
#include "Landscape/MapEngine/SIsBig.h"
#include "client/CD3DApplication.h"             // g_pd3dDevice
#include "client/DDJTexture.h"                  // CreateDirect3DTexture

namespace
{
    // The region texture file "<z>\<x>.t": a 12-byte header (its last four characters the version),
    // the 96x96 light map, then the texture.
    struct SRegionTextureHeader
    {
        char    szMagic[8];     // +0x00
        char    szVersion[4];   // +0x08 "1001"
    };
    static_assert(sizeof(SRegionTextureHeader) == 12, "the file format");

    // The texture of a region without a (current) texture file: an empty 512x512 DXT1 texture.
    GfxTexture* CreateEmptyRegionTexture()
    {
        return CreateDirect3DTexture(g_pd3dDevice, 512, 512, 1, D3DFMT_DXT1, D3DPOOL_MANAGED);
    }
}

// 0xA35470 (the constructor 0xA35F80 is the members' own: the texture, the hash map, the 36 cells)
void SRegionCache::ResetForPool(int bAcquire)
{
    if ( !bAcquire )
        return;
    byState = 0;
    for ( int nCell = 0; nCell < kCellCount; ++nCell )
    {
        aCell[nCell].vecDungeons.clear();
        aCell[nCell].vecObjects.clear();
        aCell[nCell].vecNearObjects.clear();
    }
}

// 0xA31D20 (bLoadNow: the callers pass SWorld::m_dwObjectContext)
void SRegionCache::LoadTerrainTexture(BOOL bLoadNow)
{
    if ( texture.IsLoaded() || texture.IsLoading() )
        return;
    char szPath[0x200];
    sprintf_s(szPath, sizeof(szPath), "%d\\%d.t", HIBYTE(wRegionId), LOBYTE(wRegionId));
    IFileManager* pMapFM = g_World.m_pMapFM;
    HANDLE hFile = pMapFM->Open(szPath, GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
    {
        texture.ReplaceTexture(CreateEmptyRegionTexture(), 0);
        return;
    }

    SRegionTextureHeader header = { { 'J', 'M', 'X', 'V' } };
    DWORD dwRead;
    pMapFM->Read(hFile, &header, sizeof(header), &dwRead);
    if ( memcmp(header.szVersion, "1001", sizeof(header.szVersion)) == 0 )
    {
        pMapFM->Read(hFile, abLightMap, sizeof(abLightMap), &dwRead);
        if ( bLoadNow )
            texture.LoadFromStreamSync(pMapFM, hFile, FALSE);
        else
            texture.RequestLoad(1, szPath, sizeof(header) + sizeof(abLightMap), FALSE);
    }
    else
    {
        texture.ReplaceTexture(CreateEmptyRegionTexture(), 0);
    }
    pMapFM->Close(hFile);
}

// 0xA34A90
void SRegionCache::PrepareRegionObjects()
{
    if ( bObjectsPrepared )
        return;
    bObjectsPrepared = 1;
    for ( LHashMap<DWORD, SIsBig*>::Type::iterator it = mapLargeObjects.begin(); it != mapLargeObjects.end(); ++it )
    {
        SIsBig* pObject = it->second;
        if ( !pObject->EnsureMapObjectResource() )
            continue;
        pObject->record.wState = 0xFFFF;
        pObject->PlayAnimation(SIsBig::s_strDefaultAnimation, 0);
        pObject->UpdateWorldBounds();
    }
}
