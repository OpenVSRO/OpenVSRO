#pragma once

#include <d3d9.h>
#include <d3dx9tex.h>                           // D3DXLoadSurfaceFromSurface, D3DX_FILTER_*
#include "GfxTypes.h"
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include "GfxDevice.h"
#endif

// The client's texture operations, behind names that do not tie the caller to a graphics API.
// Game code creates, measures and locks textures through these instead of calling the device or the
// texture.
typedef D3DSURFACE_DESC GfxTextureDesc;     // Width, Height, Format
typedef D3DLOCKED_RECT GfxLockedRect;       // pBits, Pitch

namespace gfx
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    // An empty texture with no special usage (not a render target).
    inline HRESULT CreateTexture(GfxDevice* pDevice, UINT nWidth, UINT nHeight, UINT nLevels,
                                 D3DFORMAT format, D3DPOOL, GfxTexture** ppTexture)
    {
        *ppTexture = CD3D11Texture::Create(pDevice, nWidth, nHeight, nLevels, format);
        return *ppTexture ? S_OK : E_FAIL;
    }

    // A texture that can be drawn into (one level).
    inline HRESULT CreateRenderTarget(GfxDevice* pDevice, UINT nWidth, UINT nHeight, D3DFORMAT format,
                                      GfxTexture** ppTexture)
    {
        *ppTexture = CD3D11Texture::CreateRenderTarget(pDevice, nWidth, nHeight, format);
        return *ppTexture ? S_OK : E_FAIL;
    }

    inline HRESULT CreateDepthSurface(GfxDevice* pDevice, UINT nWidth, UINT nHeight, D3DFORMAT format,
                                      D3DMULTISAMPLE_TYPE, DWORD, BOOL, GfxSurface** ppSurface)
    {
        *ppSurface = CD3D11Surface::CreateDepth(pDevice, nWidth, nHeight, format);
        return *ppSurface ? S_OK : E_FAIL;
    }

    // The surface of the top level, to draw into or copy. The caller releases it.
    inline HRESULT GetSurface(GfxTexture* pTexture, GfxSurface** ppSurface)
    {
        return pTexture->GetSurfaceLevel(0, ppSurface);
    }

    // Copies pSourceRect (NULL = all) of one surface over pDestRect of another, converting and
    // scaling with dwFilter (D3DX_FILTER_*).
    inline HRESULT CopySurface(GfxSurface* pDest, const RECT* pDestRect, GfxSurface* pSource,
                               const RECT* pSourceRect, DWORD dwFilter)
    {
        return g_gfxStates.CopySurface(pDest, pDestRect, pSource, pSourceRect,
                                       (dwFilter & 0xff) != D3DX_FILTER_POINT);
    }
#else
    // An empty texture with no special usage (not a render target).
    inline HRESULT CreateTexture(GfxDevice* pDevice, UINT nWidth, UINT nHeight, UINT nLevels,
                                 D3DFORMAT format, D3DPOOL pool, GfxTexture** ppTexture)
    {
        return pDevice->CreateTexture(nWidth, nHeight, nLevels, 0, format, pool, ppTexture, NULL);
    }

    // A texture that can be drawn into (D3DPOOL_DEFAULT, one level).
    inline HRESULT CreateRenderTarget(GfxDevice* pDevice, UINT nWidth, UINT nHeight, D3DFORMAT format,
                                      GfxTexture** ppTexture)
    {
        return pDevice->CreateTexture(nWidth, nHeight, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT,
                                      ppTexture, NULL);
    }

    inline HRESULT CreateDepthSurface(GfxDevice* pDevice, UINT nWidth, UINT nHeight, D3DFORMAT format,
                                      D3DMULTISAMPLE_TYPE multiSample, DWORD dwQuality, BOOL bDiscard,
                                      GfxSurface** ppSurface)
    {
        return pDevice->CreateDepthStencilSurface(nWidth, nHeight, format, multiSample, dwQuality, bDiscard,
                                                  ppSurface, NULL);
    }

    // The surface of the top level, to draw into or copy. The caller releases it.
    inline HRESULT GetSurface(GfxTexture* pTexture, GfxSurface** ppSurface)
    {
        return pTexture->GetSurfaceLevel(0, ppSurface);
    }

    // Copies pSourceRect (NULL = all) of one surface over pDestRect of another, converting and
    // scaling with dwFilter (D3DX_FILTER_*).
    inline HRESULT CopySurface(GfxSurface* pDest, const RECT* pDestRect, GfxSurface* pSource,
                               const RECT* pSourceRect, DWORD dwFilter)
    {
        return D3DXLoadSurfaceFromSurface(pDest, NULL, pDestRect, pSource, NULL, pSourceRect, dwFilter, 0);
    }
#endif

    // A texture from an image file that is not a DDJ (the downloaded guild marks: indexed BMPs).
    inline HRESULT CreateTextureFromBitmapFile(GfxDevice* pDevice, const char* pszPath, GfxTexture** ppTexture)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        *ppTexture = NULL;
        HBITMAP hBitmap = static_cast<HBITMAP>(LoadImageA(NULL, pszPath, IMAGE_BITMAP, 0, 0,
                                                          LR_LOADFROMFILE | LR_CREATEDIBSECTION));
        BITMAP bm = { 0 };
        if (!hBitmap)
            return E_FAIL;
        GetObjectA(hBitmap, sizeof(bm), &bm);
        CD3D11Texture* pTexture = CD3D11Texture::Create(pDevice, bm.bmWidth, bm.bmHeight, 1, D3DFMT_X8R8G8B8);
        D3DLOCKED_RECT locked;
        HRESULT hr = E_FAIL;
        if (pTexture && SUCCEEDED(pTexture->Lock(&locked, NULL)))
        {
            BITMAPINFO info = { 0 };
            info.bmiHeader.biSize = sizeof(info.bmiHeader);
            info.bmiHeader.biWidth = bm.bmWidth;
            info.bmiHeader.biHeight = -bm.bmHeight;         // top row first
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            HDC hdc = GetDC(NULL);
            for (LONG y = 0; y < bm.bmHeight; ++y)
            {
                // One row at a time: the texture's pitch is its own.
                info.bmiHeader.biHeight = -bm.bmHeight;
                if (GetDIBits(hdc, hBitmap, bm.bmHeight - 1 - y, 1,
                              static_cast<BYTE*>(locked.pBits) + y * locked.Pitch, &info, DIB_RGB_COLORS))
                    hr = S_OK;
            }
            ReleaseDC(NULL, hdc);
            pTexture->Unlock();
        }
        DeleteObject(hBitmap);
        if (FAILED(hr))
        {
            if (pTexture)
                pTexture->Release();
            return hr;
        }
        *ppTexture = pTexture;
        return S_OK;
#else
        return D3DXCreateTextureFromFileA(pDevice, pszPath, ppTexture);
#endif
    }

    // The size and format of the top level.
    inline HRESULT GetTextureDesc(GfxTexture* pTexture, GfxTextureDesc* pDesc)
    {
        return pTexture->GetLevelDesc(0, pDesc);
    }

    // CPU access to the top level; pRect NULL locks all of it.
    inline HRESULT LockTexture(GfxTexture* pTexture, GfxLockedRect* pLocked, const RECT* pRect, DWORD dwFlags)
    {
        return pTexture->LockRect(0, pLocked, pRect, dwFlags);
    }

    inline HRESULT UnlockTexture(GfxTexture* pTexture)
    {
        return pTexture->UnlockRect(0);
    }
}
