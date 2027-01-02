#pragma once

#include <windows.h>
#include <d3d9types.h>      // D3DFORMAT
#include <d3d11.h>

class CD3D11Texture;

// The D3D11 counterpart of IDirect3DSurface9 (GfxSurface): something to draw into, a depth buffer, or
// the top level of a texture as the source or destination of a copy. Reference counted like the
// surfaces it stands for.
class CD3D11Surface
{
public:
    // Around views the caller has (the back buffer); they are referenced.
    static CD3D11Surface* Wrap(ID3D11RenderTargetView* color);
    static CD3D11Surface* Wrap(ID3D11DepthStencilView* depth);
    // D3DFMT_D16, D24S8, D24X8 and D32; no multisampling.
    static CD3D11Surface* CreateDepth(ID3D11Device* device, UINT width, UINT height, D3DFORMAT format);
    // The top level of texture, which the surface references.
    static CD3D11Surface* OfTexture(CD3D11Texture* texture);

    void AddRef() { ++m_references; }
    void Release();

    HRESULT GetDesc(D3DSURFACE_DESC* desc) const;
    UINT Width() const { return m_width; }
    UINT Height() const { return m_height; }
    ID3D11RenderTargetView* RenderTarget() const { return m_color; }    // NULL if not one
    ID3D11DepthStencilView* DepthStencil() const { return m_depth; }    // NULL if not one
    ID3D11Texture2D* Resource() const { return m_resource; }
    CD3D11Texture* Texture() const { return m_texture; }                // NULL unless OfTexture

private:
    CD3D11Surface();
    ~CD3D11Surface();
    CD3D11Surface(const CD3D11Surface&);                // not defined
    CD3D11Surface& operator=(const CD3D11Surface&);     // not defined
    void TakeResource(ID3D11View* view);

    ID3D11Texture2D* m_resource;
    ID3D11RenderTargetView* m_color;
    ID3D11DepthStencilView* m_depth;
    CD3D11Texture* m_texture;
    UINT m_width;
    UINT m_height;
    LONG m_references;
};
