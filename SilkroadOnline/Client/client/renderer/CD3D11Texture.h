#pragma once

#include <windows.h>
#include <d3d9types.h>      // D3DFORMAT: the client and its DDJ files name texel formats this way
#include <d3d11.h>

// Identifies an immutable packed texture record so repeated 2D loads can share one GPU texture.
// pOwner is the IFileManager (or another owner pointer), pszPath the archive member and dwOffset
// the record offset inside it. The bytes at that key must not change while the process runs.
// Cache entries are bounded by the texture's GPU bytes; a Lock/Unlock write copies the texture
// first, and each wrapper owns its SRV so SetLOD stays per wrapper.
struct CD3D11TextureShareKey
{
    const void* pOwner;
    const char* pszPath;
    DWORD       dwOffset;
};

// The D3D11 counterpart of the texture operations in GfxTexture.h: a managed-pool style 2D texture.
// The client locks a texture at any time and expects the old texels to still be there; Unlock uploads
// them back. Empty textures keep a system-memory copy from creation and only create the D3D11
// texture on first use (Resource/View) with that copy, so a texture filled and never drawn costs no
// GPU resource; DDS textures copy their top level from the GPU on the first Lock. Only the top level
// can be locked, which is all the client ever does. Render targets, cube maps and volumes cannot be
// locked. Not used by the game yet (see GfxTexture.h).
class CD3D11Texture
{
public:
    // levels 0 = a full mip chain. NULL when the format has no D3D11 equivalent or creation fails.
    static CD3D11Texture* Create(ID3D11Device* device, UINT width, UINT height, UINT levels,
                                 D3DFORMAT format);
    // A texture to draw into (A8R8G8B8, X8R8G8B8 or A1R5G5B5 / X1R5G5B5).
    static CD3D11Texture* CreateRenderTarget(ID3D11Device* device, UINT width, UINT height, D3DFORMAT format);
    // A texture from a DDS file image (a DDJ record's abyImage), with the mip levels the file
    // holds. DXT1/3/5, V8U8, P8, R5G6B5 and the RGB(A) formats; other layouts than those of Create
    // are converted to A8R8G8B8 / X8R8G8B8. 2D textures, cube maps with all faces and volumes.
    // fullMipChain adds the missing levels of a 32-bit, DXT or P8 2D texture with a box filter, as
    // D3DX does by default (a DXT texture becomes A8R8G8B8 then; P8 becomes X8R8G8B8; a single-level
    // R5G6B5 chain becomes X8R8G8B8; not for other 16-bit formats). NULL for unknown formats and
    // truncated data.
    static CD3D11Texture* CreateFromDDS(ID3D11Device* device, const void* data, size_t size,
                                        bool fullMipChain = false, bool allowGpuMips = true,
                                        const CD3D11TextureShareKey* pShare = NULL);
    // Drops the shared textures (the live wrappers keep their references).
    static void ClearSharedCache();
    ULONG AddRef() { return InterlockedIncrement(&m_references); }
    void Release();

    // The IDirect3DTexture9 methods the game calls on a texture it holds.
    DWORD SetLOD(DWORD lod);                            // the most detailed level sampled
    DWORD GetLevelCount() const;
    HRESULT GetLevelDesc(UINT level, D3DSURFACE_DESC* desc) const;
    HRESULT GetSurfaceLevel(UINT level, class CD3D11Surface** surface);     // level 0 only
    HRESULT LockRect(UINT level, D3DLOCKED_RECT* locked, const RECT* rect, DWORD flags);
    HRESULT UnlockRect(UINT level);

    UINT Width() const { return m_width; }
    UINT Height() const { return m_height; }
    D3DFORMAT Format() const { return m_format; }

    // rect NULL locks the whole level. For DXT formats the rect must start on a 4 x 4 block.
    HRESULT Lock(D3DLOCKED_RECT* locked, const RECT* rect);
    HRESULT Unlock();

    bool Is2D() const { return m_is2D; }                    // not a cube map or volume
    ID3D11Texture2D* Resource() const;                      // 2D textures and cube maps
    ID3D11ShaderResourceView* View() const;
    ID3D11RenderTargetView* TargetView() const { return m_target; }

private:
    CD3D11Texture();
    ~CD3D11Texture();
    CD3D11Texture(const CD3D11Texture&);                // not defined
    CD3D11Texture& operator=(const CD3D11Texture&);     // not defined
    bool EnsureBits();                                  // top-level readback for a DDS texture
    bool DetachShared();                                // private copy before writing a shared texture
    bool Realize() const;                               // create a deferred Create texture on first use

    LONG m_references;
    DWORD m_lod;
    ID3D11DeviceContext* m_context;
    mutable ID3D11Texture2D* m_texture;
    mutable ID3D11ShaderResourceView* m_view;
    ID3D11RenderTargetView* m_target;
    ID3D11Texture3D* m_volume;
    bool m_is2D;
    bool m_lockOnDemand;        // DDS texture whose top level is copied from the GPU on first Lock
    bool m_sharedTexture;       // m_texture/m_view are shared with the cache: detach before a write
    bool m_deferred;            // Create texture whose D3D11 object is made on first use
    UINT m_levels;              // mip levels passed to Create (0 = full chain)
    BYTE* m_bits;               // top level, m_pitch bytes per row of texels (DXT: of blocks)
    UINT m_width;
    UINT m_height;
    UINT m_pitch;
    UINT m_blockSide;           // 1, or 4 for DXT
    UINT m_blockBytes;          // bytes per texel, or per DXT block
    D3DFORMAT m_format;
    DXGI_FORMAT m_dxgi;         // m_format's D3D11 format (deferred Create textures)
    bool m_locked;
};
