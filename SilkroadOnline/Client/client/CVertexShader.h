#pragma once

// CVertexShader.h: CVertexShader (RTTI .?AVCVertexShader@@, complete-object vftable 0xE0DEA4). Concrete
// shader wrapper over an IDirect3DVertexShader9 plus its IDirect3DVertexDeclaration9. Derives the ported
// abstract CShader (vptr-only, sizeof 4); adds the two D3D pointers for a total extent of 0x0C. Source
// file (from asserts): objengine\VertexShader.cpp. One class per file.

#include "client/renderer/GfxTypes.h"
#include <windows.h>
#include <stddef.h>              // offsetof
#include <d3d9.h>               // IDirect3DVertexShader9, IDirect3DVertexDeclaration9, D3DVERTEXELEMENT9

#include "CShader.h"

#include "BSLib/PoolStl.h"      // LString (narrow SSO string); Create takes the source text by ref

class CVertexShader : public CShader
{
public:
    // 0xC5A710: install the vftable; both D3D pointers null.
    CVertexShader();
    // 0xC5A7B0 (scalar deleting dtor 0xC5A910, vslot 0): release the D3D objects, then CShader::~.
    virtual ~CVertexShader();

    // slot 1 (0xC5A8D0): activate this shader -- set it on the device-state wrapper (which caches it),
    // invalidate the cached FVF, then bind the vertex declaration on the device.
    virtual void Bind();
    // slot 2 (0xC5A730): release the vertex shader and the declaration if present, nulling both.
    virtual void Release();

    // 0xC5A930 (index-missed, the live creator): rebuild the shader from in-memory HLSL/asm source.
    // Releases any current objects, creates the vertex declaration from decl, assembles the source into
    // a shader blob (D3DXAssembleShader), and creates the vertex shader from that blob.
    void Create(const LString& shaderSource, const D3DVERTEXELEMENT9* pDecl);
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    // The dx11 build has its own HLSL permutations of the two source files (CD3D11VertexShader).
    void Create(int nTechnique, int nLight, int nTexCoord, int nFog, const D3DVERTEXELEMENT9* pDecl);
#endif

public:
    GfxVertexShader*      m_pVertexShader;       // +0x04
    GfxVertexDeclaration* m_pVertexDeclaration;  // +0x08
};
