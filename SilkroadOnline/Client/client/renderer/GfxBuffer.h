#pragma once

#include "GfxTypes.h"
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include "CD3D11Buffer.h"
#endif
#include <d3d9.h>

// The client's vertex and index buffer operations; see GfxTexture.h for the scheme. Both builds still
// resolve them to Direct3D 9; CD3D11Buffer is the Direct3D 11 side. Release a buffer with Release().

namespace gfx
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    inline HRESULT CreateVertexBuffer(GfxDevice* pDevice, UINT nLength, DWORD dwUsage, DWORD,
                                      D3DPOOL, GfxVertexBuffer** ppBuffer)
    {
        *ppBuffer = CD3D11Buffer::CreateVertexBuffer(pDevice, nLength, dwUsage);
        return *ppBuffer ? S_OK : E_FAIL;
    }

    inline HRESULT CreateIndexBuffer(GfxDevice* pDevice, UINT nLength, DWORD dwUsage,
                                     D3DFORMAT format, D3DPOOL, GfxIndexBuffer** ppBuffer)
    {
        *ppBuffer = CD3D11Buffer::CreateIndexBuffer(pDevice, nLength, dwUsage, format);
        return *ppBuffer ? S_OK : E_FAIL;
    }
#else
    inline HRESULT CreateVertexBuffer(GfxDevice* pDevice, UINT nLength, DWORD dwUsage, DWORD dwFVF,
                                      D3DPOOL pool, GfxVertexBuffer** ppBuffer)
    {
        return pDevice->CreateVertexBuffer(nLength, dwUsage, dwFVF, pool, ppBuffer, NULL);
    }

    inline HRESULT CreateIndexBuffer(GfxDevice* pDevice, UINT nLength, DWORD dwUsage,
                                     D3DFORMAT format, D3DPOOL pool, GfxIndexBuffer** ppBuffer)
    {
        return pDevice->CreateIndexBuffer(nLength, dwUsage, format, pool, ppBuffer, NULL);
    }
#endif

    // nSize 0 with nOffset 0 locks the whole buffer; dwFlags are D3DLOCK_*.
    inline HRESULT LockBuffer(GfxVertexBuffer* pBuffer, UINT nOffset, UINT nSize, void** ppData, DWORD dwFlags)
    {
        return pBuffer->Lock(nOffset, nSize, ppData, dwFlags);
    }

#ifndef OPENVSRO_CLIENT_RENDERER_DX11
    inline HRESULT LockBuffer(GfxIndexBuffer* pBuffer, UINT nOffset, UINT nSize, void** ppData, DWORD dwFlags)
    {
        return pBuffer->Lock(nOffset, nSize, ppData, dwFlags);
    }
#endif

    inline HRESULT UnlockBuffer(GfxVertexBuffer* pBuffer)
    {
        return pBuffer->Unlock();
    }

#ifndef OPENVSRO_CLIENT_RENDERER_DX11
    inline HRESULT UnlockBuffer(GfxIndexBuffer* pBuffer)
    {
        return pBuffer->Unlock();
    }
#endif
}
