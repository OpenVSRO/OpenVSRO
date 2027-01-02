#pragma once

#include <windows.h>
#include <d3d9types.h>      // the state, format and primitive names the game's draws are written in
#include <d3d11.h>
#include <map>
#include <string>
#include "CD3D11Texture.h"
#include "CD3D11Buffer.h"
#include "CD3D11Surface.h"
#include "CD3D11VertexShader.h"

// The D3D11 counterpart of CRStateMgr: the same Set* / Draw* calls, taking Direct3D 9 state names, with
// the Direct3D 9 fixed-function pipeline rebuilt in one vertex and one pixel shader. It also takes the
// calls the game makes on the device itself (transforms, lights, material, viewport, streams). Not used
// by the game yet: that needs its vertex buffers, textures and render targets to be D3D11 ones.
//
// Covered: what the client uses. XYZ / XYZRHW with NORMAL, DIFFUSE and up to 3 sets of 2D texture
// coordinates, as an FVF or as a vertex declaration over two streams; the client's vertex shaders
// (CD3D11VertexShader) over a declaration; 3 texture stages with DISABLE, SELECTARG1/2, MODULATE(2X/4X), ADD, SUBTRACT and the two
// alpha blends; 4 enabled lights (spot lights light like point lights); alpha test, fog, texture
// transforms (also projected) and camera-space coordinates; specular; bump environment mapping; one
// user clip plane; point size; triangle fans from vertices.
// Not covered (the draw returns an error, or the state has no effect): fixed-function skinning (XYZBn),
// pixel shaders, stencil (the client only switches it off),
// indexed triangle fans.
class CD3D11StateMgr
{
public:
    enum
    {
        kMaxRenderState = 256,
        kStages = 3,
        kMaxStageState = 33,
        kMaxSamplerState = 14,
        kMaxLight = 8,
        kShaderLights = 4,
        kStreams = 2,
        kMaxElements = 8
    };

    CD3D11StateMgr();
    ~CD3D11StateMgr();

    HRESULT Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Shutdown();
    // Every state back to the Direct3D 9 default, nothing bound.
    void ResetStates();

    // Only index 0. Setting a target sets the viewport to all of it, as in Direct3D 9. The surfaces
    // are referenced; the Get* results are to be released. A depth buffer must have the target's size
    // (Direct3D 9 also takes a larger one).
    HRESULT SetRenderTarget(DWORD index, CD3D11Surface* surface);
    HRESULT GetRenderTarget(DWORD index, CD3D11Surface** surface);
    HRESULT SetDepthStencilSurface(CD3D11Surface* surface);
    HRESULT GetDepthStencilSurface(CD3D11Surface** surface);
    // Copies sourceRect (NULL = all) over destRect, converting and scaling (linear or point). The
    // destination is a render target, or an (A|X)8R8G8B8 texture's surface.
    HRESULT CopySurface(CD3D11Surface* dest, const RECT* destRect, CD3D11Surface* source,
                        const RECT* sourceRect, bool linear);
    void SetViewport(const D3DVIEWPORT9& viewport);
    void Clear(DWORD flags, D3DCOLOR color, float z, DWORD stencil);

    // The same as the device calls of CRStateMgr, in their Direct3D 9 shape.
    HRESULT SetViewport(const D3DVIEWPORT9* viewport);
    HRESULT GetViewport(D3DVIEWPORT9* viewport) const;
    HRESULT Clear(DWORD count, const D3DRECT* rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil);
    HRESULT BeginScene() { return S_OK; }               // D3D11 has no scenes
    HRESULT EndScene() { return S_OK; }
    HRESULT SetSoftwareVertexProcessing(BOOL) { return S_OK; }
    HRESULT GetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD* value) const;

    HRESULT SetRenderState(D3DRENDERSTATETYPE state, DWORD value);
    HRESULT GetRenderState(D3DRENDERSTATETYPE state, DWORD* value) const;
    HRESULT SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value);
    HRESULT SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD value);
    // The texture is not referenced; it must outlive the draws that use it.
    HRESULT SetTexture(DWORD stage, const CD3D11Texture* texture);
    // An FVF and a declaration replace each other. elements ends with D3DDECL_END and is copied;
    // NULL goes back to the FVF.
    HRESULT SetFVF(DWORD fvf);
    HRESULT SetVertexDeclaration(const D3DVERTEXELEMENT9* elements);
    // The shader is not referenced; NULL goes back to the fixed function. It needs a declaration.
    HRESULT SetVertexShader(CD3D11VertexShader* shader);
    // Only plane 0: in world space, or in clip space while a vertex shader is set.
    HRESULT SetClipPlane(DWORD index, const float* plane);
    HRESULT SetVertexShaderConstantF(UINT start, const float* data, UINT count);
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* matrix);
    HRESULT SetMaterial(const D3DMATERIAL9* material);
    HRESULT SetLight(DWORD index, const D3DLIGHT9* light);
    HRESULT LightEnable(DWORD index, BOOL enable);
    // The buffers are not referenced; they must outlive the draws that use them.
    HRESULT SetStreamSource(UINT stream, const CD3D11Buffer* buffer, UINT offset, UINT stride);
    HRESULT SetIndices(const CD3D11Buffer* buffer);

    // Phase E (not in the original): instanced draw. stream 1 must be bound per-vertex with
    // step rate 1 (the instance offsets); the caller owns both buffers.
    HRESULT DrawIndexedInstanced(D3DPRIMITIVETYPE type, UINT startIndex, UINT primitiveCount,
                                 UINT instanceCount);
    void SetInstanceStream(const CD3D11Buffer* buffer, UINT offset, UINT stride);

    HRESULT DrawPrimitive(D3DPRIMITIVETYPE type, UINT startVertex, UINT primitiveCount);
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT baseVertex, UINT minIndex, UINT vertexCount,
                                 UINT startIndex, UINT primitiveCount);
    HRESULT DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT primitiveCount, const void* vertices, UINT stride);
    HRESULT DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE type, UINT minIndex, UINT vertexCount,
                                   UINT primitiveCount, const void* indices, D3DFORMAT indexFormat,
                                   const void* vertices, UINT stride);

private:
    CD3D11StateMgr(const CD3D11StateMgr&);              // not defined
    CD3D11StateMgr& operator=(const CD3D11StateMgr&);   // not defined

    // A dynamic buffer that the UP draws append to.
    struct Stream
    {
        ID3D11Buffer* buffer;
        UINT size;
        UINT used;
        UINT bind;
    };
    void BindStream(UINT stream, ID3D11Buffer* buffer, UINT offset, UINT stride);
    void BindIndices(ID3D11Buffer* buffer, D3DFORMAT format);
    void BindStreams();
    void BindTargets();
    HRESULT Blit(CD3D11Surface* dest, const RECT* destRect, ID3D11ShaderResourceView* source,
                 UINT sourceWidth, UINT sourceHeight, const RECT* sourceRect, bool linear);
    HRESULT Append(Stream& stream, const void* data, UINT bytes, UINT* offset);
    HRESULT Apply();
    HRESULT ApplyOutputStates();
    HRESULT ApplySamplers();
    HRESULT ApplyConstants(DWORD vertexFlags);
    HRESULT ApplyRegisters();
    // NULL when the current format is not supported; flags receives the shader's vertex flags.
    ID3D11InputLayout* InputLayout(DWORD* flags);
    HRESULT CreateFanIndices();

    ID3D11Device* m_device;
    ID3D11DeviceContext* m_context;
    CD3D11Surface* m_target;
    CD3D11Surface* m_depth;
    CD3D11StateMgr* m_blitter;              // draws the copies, with states of its own
    ID3D11VertexShader* m_vertexShader;
    ID3D11VertexShader* m_pointVertexShader; // point size above 1: no SV_ClipDistance, clip in TEXCOORD4
    ID3D11PixelShader* m_pixelShader;
    ID3DBlob* m_vertexCode;
    ID3D11Buffer* m_constants;
    ID3D11Buffer* m_defaults;               // the vertex elements an FVF leaves out
    ID3D11Buffer* m_fanIndices;
    Stream m_vertices;
    Stream m_indices;

    DWORD m_renderState[kMaxRenderState];
    DWORD m_stageState[kStages][kMaxStageState];
    DWORD m_samplerState[kStages][kMaxSamplerState];
    ID3D11ShaderResourceView* m_texture[kStages];
    DWORD m_fvf;
    D3DMATRIX m_world, m_view, m_projection, m_textureMatrix[kStages];
    D3DMATERIAL9 m_material;
    D3DLIGHT9 m_light[kMaxLight];
    BOOL m_lightEnabled[kMaxLight];
    D3DVIEWPORT9 m_viewport;
    CD3D11VertexShader* m_shader;           // NULL = fixed function
    float m_registers[CD3D11VertexShader::kRegisters][4];
    UINT m_registerCount;                   // the highest one written
    bool m_registersChanged;
    ID3D11Buffer* m_registerBuffer;
    ID3D11GeometryShader* m_pointShader;    // point lists with a size above 1
    float m_clipPlane[4];
    D3DVERTEXELEMENT9 m_declaration[kMaxElements];
    UINT m_declarationCount;                // 0 = the FVF is in use
    ID3D11Buffer* m_stream[kStreams];
    UINT m_streamOffset[kStreams], m_streamStride[kStreams];
    ID3D11Buffer* m_indexBuffer;
    D3DFORMAT m_indexFormat;
    // Phase E instancing: stream 1 carries per-instance block offsets (step rate 1).
    ID3D11Buffer* m_instanceBuffer;
    UINT m_instanceOffset, m_instanceStride;

    struct Layout
    {
        ID3D11InputLayout* layout;
        DWORD flags;
    };
    std::map<std::string, Layout> m_layouts;
    std::map<unsigned __int64, ID3D11BlendState*> m_blendStates;
    std::map<DWORD, ID3D11DepthStencilState*> m_depthStates;
    std::map<DWORD, ID3D11RasterizerState*> m_rasterStates;
    std::map<unsigned __int64, ID3D11SamplerState*> m_samplers;
};
