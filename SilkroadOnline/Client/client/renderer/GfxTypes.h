#pragma once

#include <d3d9.h>

// The graphics objects the client holds, per CLIENT_RENDERER. The state, format and primitive names
// stay Direct3D 9's in both builds (D3DRS_*, D3DFMT_*, D3DVERTEXELEMENT9); these are only the object
// types. Release them with Release().
#ifdef OPENVSRO_CLIENT_RENDERER_DX11

struct ID3D11Device;
class CD3D11Texture;
class CD3D11Surface;
class CD3D11Buffer;
class CD3D11VertexShader;
struct GfxVertexDeclaration;                    // GfxShader.h

typedef ID3D11Device GfxDevice;
typedef CD3D11Texture GfxTexture;
typedef CD3D11Texture GfxBaseTexture;           // cube maps and volumes are the same class
typedef CD3D11Texture GfxCubeTexture;
typedef CD3D11Texture GfxVolumeTexture;
typedef CD3D11Surface GfxSurface;
typedef CD3D11Buffer GfxVertexBuffer;
typedef CD3D11Buffer GfxIndexBuffer;
typedef CD3D11VertexShader GfxVertexShader;
struct GfxQuery;                                // GfxShader.h

#else

typedef IDirect3DDevice9 GfxDevice;
typedef IDirect3DTexture9 GfxTexture;
typedef IDirect3DBaseTexture9 GfxBaseTexture;
typedef IDirect3DCubeTexture9 GfxCubeTexture;
typedef IDirect3DVolumeTexture9 GfxVolumeTexture;
typedef IDirect3DSurface9 GfxSurface;
typedef IDirect3DVertexBuffer9 GfxVertexBuffer;
typedef IDirect3DIndexBuffer9 GfxIndexBuffer;
typedef IDirect3DVertexShader9 GfxVertexShader;
typedef IDirect3DVertexDeclaration9 GfxVertexDeclaration;
typedef IDirect3DQuery9 GfxQuery;

#endif
