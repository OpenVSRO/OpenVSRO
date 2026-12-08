#include "CDDJFile.h"
#include "CDDJMem.h"
#include "DDJTexture.h"      // GetScratchBuffer / GetScratchBufferSize
#include <string.h>

namespace
{
    // The file extension of a name is its last three characters, compared without case.
    bool HasExtension(const char* pszName, size_t nLength, char chFirst, char chSecond, char chThird)
    {
        return (pszName[nLength - 3] | 0x20) == chFirst
            && (pszName[nLength - 2] | 0x20) == chSecond
            && (pszName[nLength - 1] | 0x20) == chThird;
    }

    // The first 20 bytes of a .ddj file: "JMXV" at the start (read big-endian).
    const DWORD kJmxvMagic = 0x4A4D5856;
    const DWORD kDdjHeaderSize = 20;
    // Value of CDDJFile::m_dwCubeFlag after a cube texture was loaded.
    const DWORD kCubeLoadedFlag = 0xFE00;
}

// 0x00B8C8E0
CDDJFile::CDDJFile()
{
    m_ImageInfo.Width = 0;
    m_ImageInfo.Height = 0;
    m_ImageInfo.Depth = 0;
    m_ImageInfo.MipLevels = 1;
    m_ImageInfo.Format = D3DFMT_DXT1;
    m_ImageInfo.ResourceType = D3DRTYPE_TEXTURE;
    m_ImageInfo.ImageFileFormat = D3DXIFF_DDS;
    m_pDevice = NULL;
    m_hWnd = NULL;
    InitializeResourceState();
}

// 0x00B8C990
CDDJFile::CDDJFile(IDirect3DDevice9* pDevice, HWND hWnd)
{
    m_ImageInfo.Width = 0;
    m_ImageInfo.Height = 0;
    m_ImageInfo.Depth = 0;
    m_ImageInfo.MipLevels = 1;
    m_ImageInfo.Format = D3DFMT_DXT1;
    m_ImageInfo.ResourceType = D3DRTYPE_TEXTURE;
    m_ImageInfo.ImageFileFormat = D3DXIFF_DDS;
    m_pDevice = pDevice;
    m_hWnd = hWnd;
    InitializeResourceState();
}

// 0x00B8D600
int CDDJFile::InitializeResourceState()
{
    m_pTexture = NULL;
    m_pTexture2 = NULL;
    m_dwCubeFlag = 0;
    return 0;
}

// 0x00B8EAD0 (scalar deleting destructor 0x00B8C970)
CDDJFile::~CDDJFile()
{
    // The name string is reset to empty (heap freed when large) by its implicit destructor.
    if (m_pTexture)
    {
        m_pTexture->Release();
        m_pTexture = NULL;
    }
    if (m_pTexture2)
    {
        m_pTexture2->Release();
        m_pTexture2 = NULL;
    }
}

// 0x00B8DCE0
D3DFORMAT CDDJFile::GetTextureFormat(IDirect3DBaseTexture9* pTexture)
{
    if (m_ImageInfo.Depth)
    {
        D3DVOLUME_DESC volumeDesc;
        static_cast<IDirect3DVolumeTexture9*>(pTexture)->GetLevelDesc(0, &volumeDesc);
        return volumeDesc.Format;
    }

    D3DSURFACE_DESC surfaceDesc;
    if (m_dwCubeFlag)
        static_cast<IDirect3DCubeTexture9*>(pTexture)->GetLevelDesc(0, &surfaceDesc);
    else
        static_cast<IDirect3DTexture9*>(pTexture)->GetLevelDesc(0, &surfaceDesc);
    return surfaceDesc.Format;
}

// 0x00B8DDC0
int CDDJFile::CopyTextureLevels(D3DCUBEMAP_FACES face, IDirect3DBaseTexture9* pSrc, IDirect3DBaseTexture9* pDst)
{
    for (UINT nLevel = 0; nLevel < m_ImageInfo.MipLevels; ++nLevel)
    {
        if (m_ImageInfo.Depth == 0)
        {
            IDirect3DSurface9* pSrcSurface = NULL;
            IDirect3DSurface9* pDstSurface = NULL;
            if (m_dwCubeFlag)
            {
                static_cast<IDirect3DCubeTexture9*>(pSrc)->GetCubeMapSurface(face, nLevel, &pSrcSurface);
                static_cast<IDirect3DCubeTexture9*>(pDst)->GetCubeMapSurface(face, nLevel, &pDstSurface);
                D3DXLoadSurfaceFromSurface(pDstSurface, NULL, NULL, pSrcSurface, NULL, NULL,
                                           D3DX_FILTER_TRIANGLE, 0);
            }
            else
            {
                static_cast<IDirect3DTexture9*>(pSrc)->GetSurfaceLevel(nLevel, &pSrcSurface);
                static_cast<IDirect3DTexture9*>(pDst)->GetSurfaceLevel(nLevel, &pDstSurface);
                D3DXLoadSurfaceFromSurface(pDstSurface, NULL, NULL, pSrcSurface, NULL, NULL,
                                           D3DX_FILTER_POINT, 0);
            }
            if (pSrcSurface)
            {
                pSrcSurface->Release();
                pSrcSurface = NULL;
            }
            if (pDstSurface)
                pDstSurface->Release();
        }
        else
        {
            IDirect3DVolume9* pSrcVolume = NULL;
            IDirect3DVolume9* pDstVolume = NULL;
            static_cast<IDirect3DVolumeTexture9*>(pSrc)->GetVolumeLevel(nLevel, &pSrcVolume);
            static_cast<IDirect3DVolumeTexture9*>(pDst)->GetVolumeLevel(nLevel, &pDstVolume);
            D3DXLoadVolumeFromVolume(pDstVolume, NULL, NULL, pSrcVolume, NULL, NULL, D3DX_FILTER_TRIANGLE, 0);
            if (pSrcVolume)
            {
                pSrcVolume->Release();
                pSrcVolume = NULL;
            }
            if (pDstVolume)
                pDstVolume->Release();
        }
    }
    return 0;
}

// 0x00B8EB60
BOOL CDDJFile::LoadFromFile(const char* pszFileName)
{
    size_t nNameLength = strlen(pszFileName);
    m_name.assign(pszFileName, nNameLength);

    BOOL bIsDdj = HasExtension(pszFileName, nNameLength, 'd', 'd', 'j');
    BOOL bIsDds = HasExtension(pszFileName, nNameLength, 'd', 'd', 's');

    HANDLE hFile = CreateFileA(pszFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;

    int nFileSize = (int)GetFileSize(hFile, NULL);
    int nScratchSize = GetScratchBufferSize();
    BYTE* pData = GetScratchBuffer();
    CDDJMem fileMem(pData, nScratchSize, nFileSize);   // borrows the scratch buffer

    DWORD nBytesRead;
    ReadFile(hFile, pData, nFileSize, &nBytesRead, NULL);
    CloseHandle(hFile);

    if (bIsDdj)
    {
        DWORD dwMagic = ((DWORD)pData[0] << 24) | ((DWORD)pData[1] << 16) | ((DWORD)pData[2] << 8) | pData[3];
        if (dwMagic != kJmxvMagic)
        {
            MessageBoxA(NULL, "DDJ File ", "Error", 0);
            return FALSE;
        }
        pData += kDdjHeaderSize;
    }
    if (bIsDds)
    {
        pData[0] = 'D';
        pData[1] = 'D';
        pData[2] = 'S';
        pData[3] = ' ';
    }

    if (FAILED(D3DXGetImageInfoFromFileInMemory(pData, nFileSize, &m_ImageInfo)))
    {
        MessageBoxA(m_hWnd, "D3DXGetImageInfoFromFileInMemory", NULL, 0);
        return FALSE;
    }

    switch (m_ImageInfo.ResourceType)
    {
    case D3DRTYPE_TEXTURE:
        if (FAILED(D3DXCreateTextureFromFileInMemoryEx(m_pDevice, pData, nFileSize, m_ImageInfo.Width,
                                                       m_ImageInfo.Height, m_ImageInfo.MipLevels, 0,
                                                       m_ImageInfo.Format, D3DPOOL_MANAGED, D3DX_DEFAULT,
                                                       D3DX_DEFAULT, 0, &m_ImageInfo, NULL,
                                                       reinterpret_cast<IDirect3DTexture9**>(&m_pTexture))))
        {
            MessageBoxA(m_hWnd, "D3DXCreateTextureFromFileInMemory", NULL, 0);
            return FALSE;
        }
        m_ImageInfo.Depth = 0;
        return TRUE;
    case D3DRTYPE_VOLUMETEXTURE:
        if (FAILED(D3DXCreateVolumeTextureFromFileInMemory(
                m_pDevice, pData, nFileSize, reinterpret_cast<IDirect3DVolumeTexture9**>(&m_pTexture))))
        {
            MessageBoxA(m_hWnd, "D3DXCreateVolumeTextureFromFileInMemory", NULL, 0);
            return FALSE;
        }
        return TRUE;
    case D3DRTYPE_CUBETEXTURE:
        if (FAILED(D3DXCreateCubeTextureFromFileInMemory(
                m_pDevice, pData, nFileSize, reinterpret_cast<IDirect3DCubeTexture9**>(&m_pTexture))))
        {
            MessageBoxA(m_hWnd, "D3DXCreateCubeTextureFromFileInMemory", NULL, 0);
            return FALSE;
        }
        m_dwCubeFlag = kCubeLoadedFlag;
        m_ImageInfo.Depth = 0;
        return TRUE;
    }
    MessageBoxA(m_hWnd, "default", NULL, 0);
    return FALSE;
}
