#include "DDJTexture.h"
#include "GFXFileManager/FileManager.h"   // IFileManager
#include <string.h>                        // memcmp
#include <d3dx9.h>                         // D3DXIMAGE_INFO + the texture-from-memory creators
#include "CDDJMem.h"
#include "SDDJRecord.h"

BYTE* g_pDDJScratchBuffer    = NULL;   // 0x0110F5F4
int   g_nDDJScratchBufferSize = 0;     // 0x0110F5F8

// 0xB8BCB0
BYTE* SetScratchBuffer(BYTE* pBuffer, int nSize)
{
    g_pDDJScratchBuffer = pBuffer;
    g_nDDJScratchBufferSize = nSize;
    return pBuffer;
}

// 0xB8BCF0
IDirect3DTexture9* CreateDirect3DTexture(IDirect3DDevice9* pDevice, UINT nWidth, UINT nHeight, UINT nLevels,
                                         D3DFORMAT format, D3DPOOL pool)
{
    IDirect3DTexture9* pTexture;
    if ( FAILED(pDevice->CreateTexture(nWidth, nHeight, nLevels, 0, format, pool, &pTexture, NULL)) )
        return NULL;
    return pTexture;
}

// 0xB8C310
IDirect3DTexture9* CreateTextureFromDDJStream(IDirect3DDevice9* pDevice, IFileManager* pFM, HANDLE hFile,
                                              BOOL bFlag)
{
    if ( hFile == INVALID_HANDLE_VALUE )
        return NULL;

    LONG nSize = 0;
    DWORD dwRead;
    pFM->Read(hFile, &nSize, sizeof(nSize), &dwRead);
    // The record borrows the scratch buffer (the descriptor asserts it fits).
    CDDJMem block(g_pDDJScratchBuffer, g_nDDJScratchBufferSize, nSize);
    SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(block.GetBuffer());
    pFM->Read(hFile, &pRecord->dwResourceType, nSize - sizeof(pRecord->nSize), &dwRead);

    D3DXIMAGE_INFO info = { 0, 0, 0, 1, D3DFMT_DXT1, D3DRTYPE_TEXTURE, D3DXIFF_DDS };
    if ( FAILED(D3DXGetImageInfoFromFileInMemory(pRecord->abyImage, pRecord->GetImageSize(), &info)) )
    {
        MessageBoxA(NULL, "D3DXGetImageInfoFromFileInMemory", NULL, MB_OK);
        return NULL;
    }

    IDirect3DTexture9* pTexture;
    HRESULT hr;
    switch ( pRecord->dwResourceType )
    {
    case D3DRTYPE_TEXTURE:
        if ( bFlag )
            hr = D3DXCreateTextureFromFileInMemory(pDevice, pRecord->abyImage, pRecord->GetImageSize(), &pTexture);
        else
            hr = D3DXCreateTextureFromFileInMemoryEx(pDevice, pRecord->abyImage, pRecord->GetImageSize(),
                                                     info.Width, info.Height, info.MipLevels, 0, info.Format,
                                                     D3DPOOL_MANAGED, D3DX_DEFAULT, D3DX_DEFAULT, 0, &info, NULL,
                                                     &pTexture);
        break;
    case D3DRTYPE_VOLUMETEXTURE:
        hr = D3DXCreateVolumeTextureFromFileInMemory(pDevice, pRecord->abyImage, pRecord->GetImageSize(),
                                                     reinterpret_cast<IDirect3DVolumeTexture9**>(&pTexture));
        break;
    case D3DRTYPE_CUBETEXTURE:
        hr = D3DXCreateCubeTextureFromFileInMemory(pDevice, pRecord->abyImage, pRecord->GetImageSize(),
                                                   reinterpret_cast<IDirect3DCubeTexture9**>(&pTexture));
        break;
    default:
        return NULL;
    }
    if ( FAILED(hr) )
        return NULL;
    return pTexture;
}

// 0xB8C740
// BUG(CL-1500): the header buffer starts as "JMXV" and the result of the header read is not checked,
// so a file shorter than its magic (or a failed read) still passes the magic test.
IDirect3DTexture9* LoadJmxDdjTextureFromFileSystem(IDirect3DDevice9* pDevice, IFileManager* pFM,
                                                   const LString& strPath, BOOL bFlag)
{
    HANDLE hFile = pFM->Open(strPath.c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        return NULL;

    static const char kMagic[4] = { 'J', 'M', 'X', 'V' };
    BYTE abyHeader[12] = { 'J', 'M', 'X', 'V' };   // "JMXVDDJ 1000"
    DWORD dwRead;
    pFM->Read(hFile, abyHeader, sizeof(abyHeader), &dwRead);
    if ( memcmp(abyHeader, kMagic, sizeof(kMagic)) != 0 )
    {
        pFM->Close(hFile);
        return NULL;
    }
    IDirect3DTexture9* pTexture = CreateTextureFromDDJStream(pDevice, pFM, hFile, bFlag);
    pFM->Close(hFile);
    return pTexture;
}
