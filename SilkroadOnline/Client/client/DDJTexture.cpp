#include "client/renderer/GfxTypes.h"
#include "DDJTexture.h"
#include "client/renderer/GfxTexture.h"
#include "GFXFileManager/FileManager.h"   // IFileManager
#include <string.h>                        // memcmp
#ifndef OPENVSRO_CLIENT_RENDERER_DX11
#include <d3dx9.h>                         // D3DXIMAGE_INFO + the texture-from-memory creators
#endif
#include "CDDJMem.h"
#include "SDDJRecord.h"
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include "DDJPayloadCache.h"
#endif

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
GfxTexture* CreateDirect3DTexture(GfxDevice* pDevice, UINT nWidth, UINT nHeight, UINT nLevels,
                                         D3DFORMAT format, D3DPOOL pool)
{
    GfxTexture* pTexture;
    if ( FAILED(gfx::CreateTexture(pDevice, nWidth, nHeight, nLevels, format, pool, &pTexture)) )
        return NULL;
    return pTexture;
}

namespace
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    typedef CD3D11TextureShareKey DDJTextureShareKey;
#else
    struct DDJTextureShareKey {};
#endif

    GfxTexture* CreateTextureFromDDJStreamCore(GfxDevice* pDevice, IFileManager* pFM, HANDLE hFile,
                                               BOOL bFlag, const DDJTextureShareKey* pShare)
    {
        if ( hFile == INVALID_HANDLE_VALUE )
            return NULL;

        LONG nSize = 0;
        DWORD dwRead = 0;
        if ( !pFM->Read(hFile, &nSize, sizeof(nSize), &dwRead) || dwRead != sizeof(nSize)
             || !g_pDDJScratchBuffer || nSize <= (LONG)SDDJRecord::HEADER_SIZE
             || nSize > g_nDDJScratchBufferSize )
            return NULL;
        // The record borrows the scratch buffer (the descriptor asserts it fits).
        CDDJMem block(g_pDDJScratchBuffer, g_nDDJScratchBufferSize, nSize);
        SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(block.GetBuffer());
        const DWORD dwBody = (DWORD)(nSize - (LONG)sizeof(pRecord->nSize));
        if ( !pFM->Read(hFile, &pRecord->dwResourceType, dwBody, &dwRead)
             || dwRead < (DWORD)sizeof(pRecord->dwResourceType) )
            return NULL;
        // Some shipped packs overstate nSize; record the bytes actually read so GetImageSize bounds the DDS.
        pRecord->nSize = (LONG)(dwRead + (DWORD)sizeof(pRecord->nSize));
        if ( pRecord->GetImageSize() == 0 )
            return NULL;

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        // CreateFromDDS validates the DDS header itself; D3DX image info is unused here.
        // bFlag asks for what D3DX does by default: a full mip chain.
        return CD3D11Texture::CreateFromDDS(pDevice, pRecord->abyImage, pRecord->GetImageSize(),
                                            bFlag != FALSE, true, pShare);
#else
        (void)pShare;
        D3DXIMAGE_INFO info = { 0, 0, 0, 1, D3DFMT_DXT1, D3DRTYPE_TEXTURE, D3DXIFF_DDS };
        if ( FAILED(D3DXGetImageInfoFromFileInMemory(pRecord->abyImage, pRecord->GetImageSize(), &info)) )
        {
            MessageBoxA(NULL, "D3DXGetImageInfoFromFileInMemory", NULL, MB_OK);
            return NULL;
        }

        GfxTexture* pTexture;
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
                                                         reinterpret_cast<GfxVolumeTexture**>(&pTexture));
            break;
        case D3DRTYPE_CUBETEXTURE:
            hr = D3DXCreateCubeTextureFromFileInMemory(pDevice, pRecord->abyImage, pRecord->GetImageSize(),
                                                       reinterpret_cast<GfxCubeTexture**>(&pTexture));
            break;
        default:
            return NULL;
        }
        if ( FAILED(hr) )
            return NULL;
        return pTexture;
#endif
    }
}

// 0xB8C310
GfxTexture* CreateTextureFromDDJStream(GfxDevice* pDevice, IFileManager* pFM, HANDLE hFile,
                                              BOOL bFlag)
{
    return CreateTextureFromDDJStreamCore(pDevice, pFM, hFile, bFlag, NULL);
}

// 0xB8C740
// The whole header must be read (the original pre-fills it with "JMXV" and does not check the read).
GfxTexture* LoadJmxDdjTextureFromFileSystem(GfxDevice* pDevice, IFileManager* pFM,
                                                   const LString& strPath, BOOL bFlag)
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    {
        size_t nRecordSize = 0;
        const size_t nCapacity = g_nDDJScratchBufferSize > 0 ? (size_t)g_nDDJScratchBufferSize : 0;
        if ( GetDDJPayloadCache().Copy(pFM, strPath.c_str(), 0, g_pDDJScratchBuffer, nCapacity,
                                       &nRecordSize) )
        {
            SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(g_pDDJScratchBuffer);
            const CD3D11TextureShareKey shareKey = { pFM, strPath.c_str(), 0 };
            return CD3D11Texture::CreateFromDDS(pDevice, pRecord->abyImage,
                                                pRecord->GetImageSize(), bFlag != FALSE, true,
                                                &shareKey);
        }
    }
#endif
    HANDLE hFile = pFM->Open(strPath.c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        return NULL;

    static const char kMagic[4] = { 'J', 'M', 'X', 'V' };
    BYTE abyHeader[12] = { 0 };   // "JMXVDDJ 1000"
    DWORD dwRead = 0;
    if ( !pFM->Read(hFile, abyHeader, sizeof(abyHeader), &dwRead) || dwRead != sizeof(abyHeader)
         || memcmp(abyHeader, kMagic, sizeof(kMagic)) != 0 )
    {
        pFM->Close(hFile);
        return NULL;
    }
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    const CD3D11TextureShareKey shareKey = { pFM, strPath.c_str(), 0 };
    GfxTexture* pTexture = CreateTextureFromDDJStreamCore(pDevice, pFM, hFile, bFlag, &shareKey);
#else
    GfxTexture* pTexture = CreateTextureFromDDJStreamCore(pDevice, pFM, hFile, bFlag, NULL);
#endif
    pFM->Close(hFile);
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    if ( pTexture && g_pDDJScratchBuffer )
    {
        SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(g_pDDJScratchBuffer);
        const LONG nRecordSize = pRecord->nSize;
        if ( nRecordSize > (LONG)SDDJRecord::HEADER_SIZE
             && nRecordSize <= g_nDDJScratchBufferSize )
            GetDDJPayloadCache().Insert(pFM, strPath.c_str(), 0, pRecord, (size_t)nRecordSize);
    }
#endif
    return pTexture;
}
