#pragma once

// Vertex declarations and occlusion queries. In the dx11 build they are these two small objects,
// released like the Direct3D 9 ones.
#include <d3d9.h>
#include "GfxTypes.h"
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include <string.h>
#include "GfxDevice.h"

struct GfxVertexDeclaration
{
    D3DVERTEXELEMENT9 elements[CD3D11StateMgr::kMaxElements + 1];  // ends with D3DDECL_END

    void Release() { delete this; }
};

struct GfxQuery
{
    ID3D11Query* query;
    ID3D11DeviceContext* context;

    HRESULT Issue(DWORD flags)
    {
        if (flags & D3DISSUE_BEGIN)
            context->Begin(query);
        if (flags & D3DISSUE_END)
            context->End(query);
        return S_OK;
    }
    // The number of samples drawn, as a DWORD; S_FALSE while it is not known yet.
    HRESULT GetData(void* data, DWORD size, DWORD)
    {
        UINT64 samples = 0;
        const HRESULT hr = context->GetData(query, &samples, sizeof(samples), 0);
        if (hr == S_OK && data && size >= sizeof(DWORD))
            *static_cast<DWORD*>(data) = static_cast<DWORD>(samples);
        return hr;
    }
    void Release()
    {
        query->Release();
        context->Release();
        delete this;
    }
};
#endif

namespace gfx
{
    inline HRESULT CreateVertexDeclaration(GfxDevice* pDevice, const D3DVERTEXELEMENT9* pElements,
                                           GfxVertexDeclaration** ppDeclaration)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        (void)pDevice;
        *ppDeclaration = NULL;
        UINT nCount = 0;
        while (pElements[nCount].Stream != 0xff)
        {
            if (nCount >= CD3D11StateMgr::kMaxElements)
                return D3DERR_INVALIDCALL;
            ++nCount;
        }
        GfxVertexDeclaration* pDeclaration = new GfxVertexDeclaration;
        memcpy(pDeclaration->elements, pElements, (nCount + 1) * sizeof(*pElements));
        *ppDeclaration = pDeclaration;
        return S_OK;
#else
        return pDevice->CreateVertexDeclaration(pElements, ppDeclaration);
#endif
    }

    inline HRESULT CreateOcclusionQuery(GfxDevice* pDevice, GfxQuery** ppQuery)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        *ppQuery = NULL;
        const D3D11_QUERY_DESC desc = { D3D11_QUERY_OCCLUSION, 0 };
        ID3D11Query* query = NULL;
        if (!pDevice || FAILED(pDevice->CreateQuery(&desc, &query)))
            return D3DERR_NOTAVAILABLE;
        GfxQuery* pQuery = new GfxQuery;
        pQuery->query = query;
        pDevice->GetImmediateContext(&pQuery->context);
        *ppQuery = pQuery;
        return S_OK;
#else
        return pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, ppQuery);
#endif
    }
}
