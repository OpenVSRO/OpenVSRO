#include "CD3D11Surface.h"
#include "CD3D11Texture.h"

CD3D11Surface::CD3D11Surface()
    : m_resource(NULL), m_color(NULL), m_depth(NULL), m_texture(NULL), m_width(0), m_height(0),
      m_references(1)
{
}

CD3D11Surface::~CD3D11Surface()
{
    if (m_color) m_color->Release();
    if (m_depth) m_depth->Release();
    if (m_resource) m_resource->Release();
    if (m_texture) m_texture->Release();
}

void CD3D11Surface::Release()
{
    if (!--m_references)
        delete this;
}

// The texture behind view, and its size.
void CD3D11Surface::TakeResource(ID3D11View* view)
{
    ID3D11Resource* resource = NULL;
    view->GetResource(&resource);
    m_resource = static_cast<ID3D11Texture2D*>(resource);
    D3D11_TEXTURE2D_DESC desc;
    m_resource->GetDesc(&desc);
    m_width = desc.Width;
    m_height = desc.Height;
}

CD3D11Surface* CD3D11Surface::Wrap(ID3D11RenderTargetView* color)
{
    if (!color)
        return NULL;
    CD3D11Surface* result = new CD3D11Surface;
    result->m_color = color;
    color->AddRef();
    result->TakeResource(color);
    return result;
}

CD3D11Surface* CD3D11Surface::Wrap(ID3D11DepthStencilView* depth)
{
    if (!depth)
        return NULL;
    CD3D11Surface* result = new CD3D11Surface;
    result->m_depth = depth;
    depth->AddRef();
    result->TakeResource(depth);
    return result;
}

CD3D11Surface* CD3D11Surface::CreateDepth(ID3D11Device* device, UINT width, UINT height, D3DFORMAT format)
{
    D3D11_TEXTURE2D_DESC desc = {};
    switch (format)
    {
    case D3DFMT_D16:   desc.Format = DXGI_FORMAT_D16_UNORM; break;
    case D3DFMT_D24S8:
    case D3DFMT_D24X8: desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; break;
    case D3DFMT_D32:   desc.Format = DXGI_FORMAT_D32_FLOAT; break;
    default: return NULL;
    }
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = desc.ArraySize = 1;
    desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    ID3D11Texture2D* texture = NULL;
    ID3D11DepthStencilView* view = NULL;
    if (!device || FAILED(device->CreateTexture2D(&desc, NULL, &texture)))
        return NULL;
    device->CreateDepthStencilView(texture, NULL, &view);
    texture->Release();
    CD3D11Surface* result = Wrap(view);
    if (view)
        view->Release();
    return result;
}

CD3D11Surface* CD3D11Surface::OfTexture(CD3D11Texture* texture)
{
    if (!texture || !texture->Resource())
        return NULL;
    CD3D11Surface* result = new CD3D11Surface;
    result->m_texture = texture;
    texture->AddRef();
    result->m_resource = texture->Resource();
    result->m_resource->AddRef();
    result->m_width = texture->Width();
    result->m_height = texture->Height();
    result->m_color = texture->TargetView();
    if (result->m_color)
        result->m_color->AddRef();
    return result;
}

HRESULT CD3D11Surface::GetDesc(D3DSURFACE_DESC* desc) const
{
    if (!desc)
        return E_INVALIDARG;
    memset(desc, 0, sizeof(*desc));
    if (m_texture)
        desc->Format = m_texture->Format();
    else
        desc->Format = m_depth ? D3DFMT_D16 : D3DFMT_X8R8G8B8;     // the back buffer's D3D9 name
    desc->Type = D3DRTYPE_SURFACE;
    desc->Usage = m_depth ? D3DUSAGE_DEPTHSTENCIL : (m_color ? D3DUSAGE_RENDERTARGET : 0);
    desc->Width = m_width;
    desc->Height = m_height;
    return S_OK;
}
