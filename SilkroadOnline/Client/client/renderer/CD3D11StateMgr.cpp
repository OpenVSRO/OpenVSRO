#include "CD3D11StateMgr.h"
#include "CD3D11FailureLog.h"
#include <d3dcompiler.h>
#include <stddef.h>
#include <string.h>

namespace
{
    template <class T> void SafeRelease(T*& object)
    {
        if (object)
        {
            object->Release();
            object = NULL;
        }
    }

    template <class Map> void ReleaseAll(Map& map)
    {
        for (typename Map::iterator it = map.begin(); it != map.end(); ++it)
            it->second->Release();
        map.clear();
    }

    float AsFloat(DWORD value)
    {
        float result;
        memcpy(&result, &value, sizeof(result));
        return result;
    }

    // The vertex format in use, for failure reports: the FVF, or every
    // declaration element (stream/usage/index/type/offset).
    std::string DescribeVertexFormat(DWORD fvf, const D3DVERTEXELEMENT9* declaration,
                                     UINT declarationCount, bool instanced)
    {
        char text[160];
        if (!declarationCount)
        {
            sprintf_s(text, "fvf=0x%08X instanced=%d", static_cast<unsigned>(fvf), instanced ? 1 : 0);
            return text;
        }
        std::string detail;
        sprintf_s(text, "declCount=%u instanced=%d", declarationCount, instanced ? 1 : 0);
        detail = text;
        for (UINT i = 0; i < declarationCount; ++i)
        {
            const D3DVERTEXELEMENT9& e = declaration[i];
            sprintf_s(text, " [%u] stream=%u offset=%u type=%u usage=%u usageIndex=%u", i,
                      static_cast<unsigned>(e.Stream), static_cast<unsigned>(e.Offset),
                      static_cast<unsigned>(e.Type), static_cast<unsigned>(e.Usage),
                      static_cast<unsigned>(e.UsageIndex));
            detail += text;
        }
        return detail;
    }

    // vertex flags of the shader
    enum { kPreTransformed = 1, kHasNormal = 2, kHasDiffuse = 4 };

    struct LightConstants
    {
        float diffuse[4], ambient[4], position[4], direction[4], attenuation[4], specular[4];
    };

    // Matches cbuffer Draw of kShader (and CD3D11VertexShader reads its viewport, at register 24).
    struct Constants
    {
        D3DMATRIX world, view, projection, textureMatrix[CD3D11StateMgr::kStages];
        float viewport[4];                  // x, y, width, height
        float clipPlane[4];                 // (0, 0, 0, 1) when off
        float point[4];                     // size in pixels, unused
        DWORD flags[4];                     // vertex flags, lighting, diffuse from vertex, light count
        float materialDiffuse[4], materialAmbient[4], materialEmissive[4], globalAmbient[4];
        float materialSpecular[4];
        float specular[4];                  // power, enabled, unused
        LightConstants light[CD3D11StateMgr::kShaderLights];
        DWORD stageColor[CD3D11StateMgr::kStages][4];       // op, arg1, arg2, has texture
        DWORD stageAlpha[CD3D11StateMgr::kStages][4];       // op, arg1, arg2, unused
        DWORD stageCoord[CD3D11StateMgr::kStages][4];       // coordinate set, generation, transform, projected
        float bumpMatrix[CD3D11StateMgr::kStages][4];       // 00, 01, 10, 11
        float bumpLuminance[CD3D11StateMgr::kStages][4];    // scale, offset, unused
        float textureFactor[4];
        float fogColor[4];
        float fog[4];                       // start, end, density, mode (0 = off)
        float alphaTest[4];                 // reference, D3DCMP (0 = off)
    };

    C_ASSERT(offsetof(Constants, viewport) == 24 * 16);

    const char kShader[] = R"HLSL(
struct Light { float4 diffuse, ambient, position, direction, attenuation, specular; };
cbuffer Draw : register(b0)
{
    row_major float4x4 world, view, projection, textureMatrix[3];
    float4 viewport;
    float4 clipPlane;
    float4 pointSize;
    uint4 flags;
    float4 materialDiffuse, materialAmbient, materialEmissive, globalAmbient;
    float4 materialSpecular, specularControl;
    Light lights[4];
    uint4 stageColor[3];
    uint4 stageAlpha[3];
    uint4 stageCoord[3];
    float4 bumpMatrix[3];
    float4 bumpLuminance[3];
    float4 textureFactor, fogColor, fog, alphaTest;
};
struct V
{
    float4 position : POSITION;
    float3 normal : NORMAL;
    float4 diffuse : COLOR;
    float2 uv0 : TEXCOORD0;
    float2 uv1 : TEXCOORD1;
    float2 uv2 : TEXCOORD2;
    // No INSTANCEOFFSET input: every layout bound for this shader lacks that element, and
    // CreateInputLayout then fails, silently dropping all fixed-function draws (terrain,
    // sky, HUD). Instancing stays dormant (no callers) until terrain VBs are merged.
};
// Texture coordinates carry their divisor in z (1 unless the stage is projected).
struct P
{
    float4 position : SV_POSITION;
    float4 diffuse : COLOR0;
    float3 specular : COLOR1;
    float3 uv0 : TEXCOORD0;
    float3 uv1 : TEXCOORD1;
    float3 uv2 : TEXCOORD2;
    float2 fog : TEXCOORD3;         // eye depth, vertex fog factor
};
// What the vertex shader writes: P and the user clip plane.
struct O
{
    float4 position : SV_POSITION;
    float4 diffuse : COLOR0;
    float3 specular : COLOR1;
    float3 uv0 : TEXCOORD0;
    float3 uv1 : TEXCOORD1;
    float3 uv2 : TEXCOORD2;
    float2 fog : TEXCOORD3;
#ifdef POINT_SPRITE
    // An Intel driver drops the first geometry-shader draw when its output carries SV_ClipDistance;
    // the point path carries the same plane in an ordinary interpolator and culls in the GS.
    float clip : TEXCOORD4;
#else
    float clip : SV_ClipDistance0;
#endif
};

O VS(V v)
{
    O o;
    o.specular = 0;
    o.clip = 1;
    float4 color = (flags.x & 4) ? v.diffuse : float4(1, 1, 1, 1);
    float3 eye = 0;
    float3 normal = 0;
    if (flags.x & 1)
    {
        // Screen coordinates and 1 / w.
        float w = v.position.w != 0 ? 1 / v.position.w : 1;
        float2 ndc = (v.position.xy - viewport.xy) / viewport.zw * float2(2, -2) + float2(-1, 1);
        o.position = float4(ndc, v.position.z, 1) * w;
        o.fog = float2(v.position.z, 1);
    }
    else
    {
        float4 inWorld = mul(float4(v.position.xyz, 1), world);
        o.clip = dot(inWorld, clipPlane);
        float4 p = mul(inWorld, view);
        eye = p.xyz;
        o.position = mul(p, projection);
        o.fog = float2(abs(p.z), 1);
        if (flags.x & 2)
            normal = normalize(mul(mul(float4(v.normal, 0), world), view).xyz);
        if (flags.y)
        {
            float4 diffuseMaterial = flags.z ? color : materialDiffuse;
            float3 sum = materialEmissive.rgb + globalAmbient.rgb * materialAmbient.rgb;
            float3 shine = 0;
            for (uint i = 0; i < flags.w; ++i)
            {
                float3 toLight;
                float attenuation = 1;
                if (lights[i].position.w == 3)      // directional
                    toLight = -normalize(mul(float4(lights[i].direction.xyz, 0), view).xyz);
                else
                {
                    float3 offset = mul(float4(lights[i].position.xyz, 1), view).xyz - p.xyz;
                    float d = length(offset);
                    toLight = offset / max(d, 1e-5);
                    float3 a = lights[i].attenuation.xyz;
                    attenuation = d > lights[i].attenuation.w ? 0 : 1 / max(a.x + a.y * d + a.z * d * d, 1e-5);
                }
                float incidence = (flags.x & 2) ? saturate(dot(normal, toLight)) : 0;
                sum += attenuation * (lights[i].ambient.rgb * materialAmbient.rgb +
                                      incidence * lights[i].diffuse.rgb * diffuseMaterial.rgb);
                if (specularControl.y && incidence > 0)
                {
                    // The local viewer (D3DRS_LOCALVIEWER is on by default).
                    float facing = dot(normal, normalize(toLight - normalize(p.xyz)));
                    if (facing > 0)
                        shine += attenuation * pow(facing, specularControl.x) * lights[i].specular.rgb;
                }
            }
            color = float4(saturate(sum), diffuseMaterial.a);
            o.specular = saturate(shine * materialSpecular.rgb);
        }
    }
    // Direct3D 9 has pixel centres at whole coordinates, Direct3D 11 half a pixel further.
    o.position.xy += float2(1, -1) / viewport.zw * o.position.w;
    o.diffuse = color;

    float3 coords[3];
    [unroll] for (uint s = 0; s < 3; ++s)
    {
        // No indexing of the inputs: the compiler rejects it.
        float2 set = stageCoord[s].x == 0 ? v.uv0 : stageCoord[s].x == 1 ? v.uv1 : v.uv2;
        // generation: camera-space normal, position or reflection vector
        uint generation = stageCoord[s].y;
        float4 source = generation == 1 ? float4(normal, 1)
                      : generation == 2 ? float4(eye, 1)
                      : generation == 3 ? float4(reflect(normalize(eye + float3(0, 0, 1e-9)), normal), 1)
                      : float4(set, 1, 0);
        coords[s] = float3(source.xy, 1);
        if (stageCoord[s].z)
        {
            float4 moved = mul(source, textureMatrix[s]);
            coords[s].xy = moved.xy;
            if (stageCoord[s].w)
                coords[s].z = stageCoord[s].z == 4 ? moved.w : stageCoord[s].z == 3 ? moved.z : moved.y;
        }
    }
    o.uv0 = coords[0];
    o.uv1 = coords[1];
    o.uv2 = coords[2];
    return o;
}

// Direct3D 11 has no point size: each point becomes a square of pointSize.x pixels.
[maxvertexcount(4)]
void GS(point O input[1], inout TriangleStream<O> stream)
{
#ifdef POINT_SPRITE
    if (input[0].clip < 0)
        return;
#endif
    float2 half = pointSize.x / viewport.zw * input[0].position.w;
    [unroll] for (uint i = 0; i < 4; ++i)
    {
        O o = input[0];
        o.position.xy += half * float2(i & 1 ? 1 : -1, i & 2 ? -1 : 1);
        stream.Append(o);
    }
}

Texture2D textures[3] : register(t0);
SamplerState samplers[3] : register(s0);

float4 Argument(uint argument, float4 diffuse, float4 current, float4 texel)
{
    uint source = argument & 0xf;
    float4 value = source == 0 ? diffuse : source == 1 ? current : source == 2 ? texel
                 : source == 3 ? textureFactor : 0;
    if (argument & 0x10)
        value = 1 - value;
    if (argument & 0x20)
        value = value.aaaa;
    return value;
}

float4 Combine(uint op, float4 a, float4 b, float textureAlpha, float currentAlpha, float diffuseAlpha)
{
    if (op == 2) return a;                                          // SELECTARG1
    if (op == 3) return b;                                          // SELECTARG2
    if (op == 4) return a * b;                                      // MODULATE
    if (op == 5) return saturate(a * b * 2);                        // MODULATE2X
    if (op == 6) return saturate(a * b * 4);                        // MODULATE4X
    if (op == 7) return saturate(a + b);                            // ADD
    if (op == 8) return saturate(a + b - 0.5);                      // ADDSIGNED
    if (op == 9) return saturate((a + b - 0.5) * 2);                // ADDSIGNED2X
    if (op == 10) return saturate(a - b);                           // SUBTRACT
    if (op == 11) return saturate(a + b - a * b);                   // ADDSMOOTH
    if (op == 12) return lerp(b, a, diffuseAlpha);                  // BLENDDIFFUSEALPHA
    if (op == 13) return lerp(b, a, textureAlpha);                  // BLENDTEXTUREALPHA
    if (op == 14) return lerp(b, a, textureFactor.a);               // BLENDFACTORALPHA
    if (op == 15) return saturate(a + b * (1 - textureAlpha));      // BLENDTEXTUREALPHAPM
    if (op == 16) return lerp(b, a, currentAlpha);                  // BLENDCURRENTALPHA
    if (op == 18) return saturate(a + a.a * b);                     // MODULATEALPHA_ADDCOLOR
    if (op == 19) return saturate(a * b + a.a);                     // MODULATECOLOR_ADDALPHA
    if (op == 20) return saturate(a + (1 - a.a) * b);               // MODULATEINVALPHA_ADDCOLOR
    if (op == 21) return saturate((1 - a) * b + a.a);               // MODULATEINVCOLOR_ADDALPHA
    if (op == 24) return saturate(dot(a.rgb - 0.5, b.rgb - 0.5) * 4);   // DOTPRODUCT3
    return a;
}

float4 PS(P i) : SV_TARGET
{
    float3 coords[3] = { i.uv0, i.uv1, i.uv2 };
    float4 texels[3];
    // A bump stage (22, 23) moves the coordinates of the next one, and 23 scales its colour.
    float2 offset = 0;
    float scale = 1;
    [unroll] for (uint t = 0; t < 3; ++t)
    {
        texels[t] = textures[t].Sample(samplers[t], coords[t].xy / coords[t].z + offset);
        texels[t].rgb *= scale;
        offset = 0;
        scale = 1;
        uint op = stageColor[t].x;
        if ((op == 22 || op == 23) && stageColor[t].w)
        {
            float2 bump = texels[t].rg;
            offset = float2(bump.x * bumpMatrix[t].x + bump.y * bumpMatrix[t].z,
                            bump.x * bumpMatrix[t].y + bump.y * bumpMatrix[t].w);
            // V8U8 has no luminance channel: it reads as 1.
            if (op == 23)
                scale = saturate(bumpLuminance[t].x + bumpLuminance[t].y);
        }
    }

    float4 current = i.diffuse;
    bool live = true;
    [unroll] for (uint s = 0; s < 3; ++s)
    {
        uint op = stageColor[s].x;
        bool bump = op == 22 || op == 23;
        // A disabled stage ends the chain, and so does one that reads a texture that is not bound.
        bool reads = bump || (op != 3 && (stageColor[s].y & 0xf) == 2) || (op != 2 && (stageColor[s].z & 0xf) == 2);
        live = live && op != 1 && !(reads && !stageColor[s].w);
        if (live)
        {
            float4 texel = texels[s];
            // Without a texture the alpha arguments that name it take the diffuse alpha, as in
            // Direct3D 9.
            if (!stageColor[s].w)
                texel.a = i.diffuse.a;
            float4 color = current;
            if (!bump)
                color = Combine(op, Argument(stageColor[s].y, i.diffuse, current, texel),
                                Argument(stageColor[s].z, i.diffuse, current, texel), texel.a, current.a,
                                i.diffuse.a);
            float alpha = current.a;
            if (stageAlpha[s].x != 1)
                alpha = Combine(stageAlpha[s].x, Argument(stageAlpha[s].y, i.diffuse, current, texel),
                                Argument(stageAlpha[s].z, i.diffuse, current, texel), texel.a, current.a,
                                i.diffuse.a).a;
            current = float4(color.rgb, alpha);
        }
    }
    current.rgb = saturate(current.rgb + i.specular);

    if (alphaTest.y)
    {
        float value = round(current.a * 255), reference = alphaTest.x;
        uint compare = (uint)alphaTest.y;
        bool keep = compare == 8 || (compare == 2 && value < reference) ||
                    (compare == 3 && value == reference) || (compare == 4 && value <= reference) ||
                    (compare == 5 && value > reference) || (compare == 6 && value != reference) ||
                    (compare == 7 && value >= reference);
        if (!keep)
            discard;
    }
    if (fog.w)
    {
        float depth = i.fog.x;
        float amount = fog.w == 4 ? i.fog.y                                 // from the vertex shader
                     : fog.w == 3 ? (fog.y - depth) / max(fog.y - fog.x, 1e-5)
                     : fog.w == 1 ? exp(-fog.z * depth)
                     : exp(-fog.z * fog.z * depth * depth);
        current.rgb = lerp(fogColor.rgb, current.rgb, saturate(amount));
    }
    return current;
}
)HLSL";

    void ColorToFloats(D3DCOLOR color, float* out)
    {
        out[0] = ((color >> 16) & 0xff) / 255.0f;
        out[1] = ((color >> 8) & 0xff) / 255.0f;
        out[2] = (color & 0xff) / 255.0f;
        out[3] = (color >> 24) / 255.0f;
    }

    D3DMATRIX Identity()
    {
        D3DMATRIX m;
        memset(&m, 0, sizeof(m));
        m._11 = m._22 = m._33 = m._44 = 1.0f;
        return m;
    }

    D3D11_BLEND Blend(DWORD blend, bool alpha)
    {
        switch (blend)
        {
        case D3DBLEND_ZERO:           return D3D11_BLEND_ZERO;
        case D3DBLEND_ONE:            return D3D11_BLEND_ONE;
        case D3DBLEND_SRCCOLOR:       return alpha ? D3D11_BLEND_SRC_ALPHA : D3D11_BLEND_SRC_COLOR;
        case D3DBLEND_INVSRCCOLOR:    return alpha ? D3D11_BLEND_INV_SRC_ALPHA : D3D11_BLEND_INV_SRC_COLOR;
        case D3DBLEND_SRCALPHA:       return D3D11_BLEND_SRC_ALPHA;
        case D3DBLEND_INVSRCALPHA:    return D3D11_BLEND_INV_SRC_ALPHA;
        case D3DBLEND_DESTALPHA:      return D3D11_BLEND_DEST_ALPHA;
        case D3DBLEND_INVDESTALPHA:   return D3D11_BLEND_INV_DEST_ALPHA;
        case D3DBLEND_DESTCOLOR:      return alpha ? D3D11_BLEND_DEST_ALPHA : D3D11_BLEND_DEST_COLOR;
        case D3DBLEND_INVDESTCOLOR:   return alpha ? D3D11_BLEND_INV_DEST_ALPHA : D3D11_BLEND_INV_DEST_COLOR;
        case D3DBLEND_BLENDFACTOR:    return D3D11_BLEND_BLEND_FACTOR;
        case D3DBLEND_INVBLENDFACTOR: return D3D11_BLEND_INV_BLEND_FACTOR;
        default:                      return D3D11_BLEND_ONE;
        }
    }

    D3D11_TEXTURE_ADDRESS_MODE Address(DWORD mode)
    {
        return mode >= D3DTADDRESS_WRAP && mode <= D3DTADDRESS_MIRRORONCE
                   ? static_cast<D3D11_TEXTURE_ADDRESS_MODE>(mode) : D3D11_TEXTURE_ADDRESS_WRAP;
    }

    UINT VertexCount(D3DPRIMITIVETYPE type, UINT primitives)
    {
        switch (type)
        {
        case D3DPT_POINTLIST:     return primitives;
        case D3DPT_LINELIST:      return primitives * 2;
        case D3DPT_LINESTRIP:     return primitives + 1;
        case D3DPT_TRIANGLELIST:  return primitives * 3;
        case D3DPT_TRIANGLESTRIP:
        case D3DPT_TRIANGLEFAN:   return primitives + 2;
        default:                  return 0;
        }
    }

    D3D11_PRIMITIVE_TOPOLOGY Topology(D3DPRIMITIVETYPE type)
    {
        switch (type)
        {
        case D3DPT_POINTLIST:     return D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;
        case D3DPT_LINELIST:      return D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
        case D3DPT_LINESTRIP:     return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
        case D3DPT_TRIANGLESTRIP: return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
        default:                  return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;    // fans too
        }
    }

    // What is bound is referenced, as the Direct3D 9 device does.
    template <class T> void Assign(T*& slot, T* value)
    {
        if (value)
            value->AddRef();
        if (slot)
            slot->Release();
        slot = value;
    }

    // Fans are drawn as lists through a fixed index buffer; this many triangles at most.
    const UINT kMaxFanTriangles = 0x4000;
}

CD3D11StateMgr::CD3D11StateMgr()
    : m_device(NULL), m_context(NULL), m_target(NULL), m_depth(NULL), m_blitter(NULL), m_shader(NULL), m_registerBuffer(NULL),
      m_pointShader(NULL),
      m_vertexShader(NULL), m_pointVertexShader(NULL),
      m_pixelShader(NULL), m_vertexCode(NULL), m_constants(NULL), m_defaults(NULL), m_fanIndices(NULL),
      m_instanceBuffer(NULL), m_instanceOffset(0), m_instanceStride(0)
{
    const Stream vertices = { NULL, 0, 0, D3D11_BIND_VERTEX_BUFFER };
    const Stream indices = { NULL, 0, 0, D3D11_BIND_INDEX_BUFFER };
    m_vertices = vertices;
    m_indices = indices;
    memset(m_texture, 0, sizeof(m_texture));
    memset(m_stream, 0, sizeof(m_stream));
    m_indexBuffer = NULL;
    ResetStates();
}

CD3D11StateMgr::~CD3D11StateMgr()
{
    Shutdown();
}

HRESULT CD3D11StateMgr::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    if (!device || !context)
        return E_INVALIDARG;
    if (m_device)
        return E_UNEXPECTED;
    m_device = device;
    m_device->AddRef();
    m_context = context;
    m_context->AddRef();

    ID3DBlob* pixelCode = NULL;
    ID3DBlob* pointCode = NULL;
    ID3DBlob* pointVertexCode = NULL;
    ID3DBlob* errors = NULL;
    const D3D_SHADER_MACRO pointMacro[] = { { "POINT_SPRITE", "1" }, { NULL, NULL } };
    HRESULT hr = D3DCompile(kShader, sizeof(kShader) - 1, "OpenVSRO.D3D11.FixedFunction", NULL, NULL,
                            "VS", "vs_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &m_vertexCode, &errors);
    if (FAILED(hr))
        CD3D11Failure::Report("FixedFunction VS compile", hr, CD3D11Failure::BlobText(errors));
    SafeRelease(errors);
    if (SUCCEEDED(hr))
    {
        hr = D3DCompile(kShader, sizeof(kShader) - 1, "OpenVSRO.D3D11.FixedFunction", NULL, NULL,
                        "PS", "ps_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &pixelCode, &errors);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction PS compile", hr, CD3D11Failure::BlobText(errors));
        SafeRelease(errors);
    }
    if (SUCCEEDED(hr))
    {
        hr = D3DCompile(kShader, sizeof(kShader) - 1, "OpenVSRO.D3D11.FixedFunction", pointMacro, NULL,
                        "VS", "vs_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &pointVertexCode, &errors);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction VS (points) compile", hr,
                                  CD3D11Failure::BlobText(errors));
        SafeRelease(errors);
    }
    if (SUCCEEDED(hr))
    {
        hr = D3DCompile(kShader, sizeof(kShader) - 1, "OpenVSRO.D3D11.FixedFunction", pointMacro, NULL,
                        "GS", "gs_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &pointCode, &errors);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction GS (points) compile", hr,
                                  CD3D11Failure::BlobText(errors));
        SafeRelease(errors);
    }
    if (SUCCEEDED(hr))
    {
        hr = m_device->CreateGeometryShader(pointCode->GetBufferPointer(), pointCode->GetBufferSize(),
                                            NULL, &m_pointShader);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction GS (points) create", hr, std::string());
    }
    if (SUCCEEDED(hr))
    {
        hr = m_device->CreateVertexShader(m_vertexCode->GetBufferPointer(), m_vertexCode->GetBufferSize(),
                                          NULL, &m_vertexShader);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction VS create", hr, std::string());
    }
    if (SUCCEEDED(hr))
    {
        hr = m_device->CreateVertexShader(pointVertexCode->GetBufferPointer(),
                                          pointVertexCode->GetBufferSize(), NULL, &m_pointVertexShader);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction VS (points) create", hr, std::string());
    }
    if (SUCCEEDED(hr))
    {
        hr = m_device->CreatePixelShader(pixelCode->GetBufferPointer(), pixelCode->GetBufferSize(),
                                         NULL, &m_pixelShader);
        if (FAILED(hr))
            CD3D11Failure::Report("FixedFunction PS create", hr, std::string());
    }
    SafeRelease(pixelCode);
    SafeRelease(pointCode);
    SafeRelease(pointVertexCode);

    D3D11_BUFFER_DESC desc = {};
    desc.ByteWidth = (sizeof(Constants) + 15) & ~15u;
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (SUCCEEDED(hr))
        hr = m_device->CreateBuffer(&desc, NULL, &m_constants);

    // position, normal, diffuse (opaque white), three coordinate sets
    const float defaults[16] = { 0, 0, 0, 1, 0, 0, 0, AsFloat(0xffffffff) };
    desc = D3D11_BUFFER_DESC();
    desc.ByteWidth = sizeof(defaults);
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data = {};
    data.pSysMem = defaults;
    if (SUCCEEDED(hr))
        hr = m_device->CreateBuffer(&desc, &data, &m_defaults);
    desc = D3D11_BUFFER_DESC();
    desc.ByteWidth = sizeof(m_registers);
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (SUCCEEDED(hr))
        hr = m_device->CreateBuffer(&desc, NULL, &m_registerBuffer);
    if (SUCCEEDED(hr))
        hr = CreateFanIndices();
    if (FAILED(hr))
        Shutdown();
    return hr;
}

HRESULT CD3D11StateMgr::CreateFanIndices()
{
    WORD* indices = new WORD[kMaxFanTriangles * 3];
    for (UINT i = 0; i < kMaxFanTriangles; ++i)
    {
        indices[3 * i + 0] = 0;
        indices[3 * i + 1] = static_cast<WORD>(i + 1);
        indices[3 * i + 2] = static_cast<WORD>(i + 2);
    }
    D3D11_BUFFER_DESC desc = {};
    desc.ByteWidth = kMaxFanTriangles * 3 * sizeof(WORD);
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data = {};
    data.pSysMem = indices;
    HRESULT hr = m_device->CreateBuffer(&desc, &data, &m_fanIndices);
    delete[] indices;
    return hr;
}

void CD3D11StateMgr::Shutdown()
{
    ResetStates();
    for (std::map<std::string, Layout>::iterator it = m_layouts.begin(); it != m_layouts.end(); ++it)
        it->second.layout->Release();
    m_layouts.clear();
    ReleaseAll(m_blendStates);
    ReleaseAll(m_depthStates);
    ReleaseAll(m_rasterStates);
    ReleaseAll(m_samplers);
    SafeRelease(m_vertices.buffer);
    SafeRelease(m_indices.buffer);
    m_vertices.size = m_vertices.used = m_indices.size = m_indices.used = 0;
    SafeRelease(m_registerBuffer);
    SafeRelease(m_pointShader);
    SafeRelease(m_fanIndices);
    SafeRelease(m_defaults);
    SafeRelease(m_constants);
    SafeRelease(m_pixelShader);
    SafeRelease(m_pointVertexShader);
    SafeRelease(m_vertexShader);
    SafeRelease(m_vertexCode);
    SafeRelease(m_context);
    SafeRelease(m_device);
    SetRenderTarget(0, NULL);
    SetDepthStencilSurface(NULL);
    delete m_blitter;
    m_blitter = NULL;
}

void CD3D11StateMgr::ResetStates()
{
    memset(m_renderState, 0, sizeof(m_renderState));
    m_renderState[D3DRS_ZENABLE] = D3DZB_TRUE;
    m_renderState[D3DRS_FILLMODE] = D3DFILL_SOLID;
    m_renderState[D3DRS_ZWRITEENABLE] = TRUE;
    m_renderState[D3DRS_SRCBLEND] = D3DBLEND_ONE;
    m_renderState[D3DRS_DESTBLEND] = D3DBLEND_ZERO;
    m_renderState[D3DRS_CULLMODE] = D3DCULL_CCW;
    m_renderState[D3DRS_ZFUNC] = D3DCMP_LESSEQUAL;
    m_renderState[D3DRS_ALPHAFUNC] = D3DCMP_ALWAYS;
    m_renderState[D3DRS_FOGDENSITY] = 0x3f800000;           // 1.0f
    m_renderState[D3DRS_FOGEND] = 0x3f800000;
    m_renderState[D3DRS_TEXTUREFACTOR] = 0xffffffff;
    m_renderState[D3DRS_LIGHTING] = TRUE;
    m_renderState[D3DRS_COLORVERTEX] = TRUE;
    m_renderState[D3DRS_DIFFUSEMATERIALSOURCE] = D3DMCS_COLOR1;
    m_renderState[D3DRS_COLORWRITEENABLE] = 0xf;
    m_renderState[D3DRS_BLENDOP] = D3DBLENDOP_ADD;
    m_renderState[D3DRS_BLENDFACTOR] = 0xffffffff;

    memset(m_stageState, 0, sizeof(m_stageState));
    memset(m_samplerState, 0, sizeof(m_samplerState));
    for (int s = 0; s < kStages; ++s)
    {
        DWORD* stage = m_stageState[s];
        stage[D3DTSS_COLOROP] = s ? D3DTOP_DISABLE : D3DTOP_MODULATE;
        stage[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
        stage[D3DTSS_COLORARG2] = D3DTA_CURRENT;
        stage[D3DTSS_ALPHAOP] = s ? D3DTOP_DISABLE : D3DTOP_SELECTARG1;
        stage[D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
        stage[D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
        stage[D3DTSS_TEXCOORDINDEX] = s;

        DWORD* sampler = m_samplerState[s];
        sampler[D3DSAMP_ADDRESSU] = sampler[D3DSAMP_ADDRESSV] = D3DTADDRESS_WRAP;
        sampler[D3DSAMP_MAGFILTER] = sampler[D3DSAMP_MINFILTER] = D3DTEXF_POINT;
        sampler[D3DSAMP_MIPFILTER] = D3DTEXF_NONE;

        Assign(m_texture[s], static_cast<ID3D11ShaderResourceView*>(NULL));
        m_textureMatrix[s] = Identity();
    }
    m_fvf = 0;
    m_declarationCount = 0;
    m_world = m_view = m_projection = Identity();
    memset(&m_material, 0, sizeof(m_material));
    memset(m_light, 0, sizeof(m_light));
    memset(m_lightEnabled, 0, sizeof(m_lightEnabled));
    memset(&m_viewport, 0, sizeof(m_viewport));
    m_shader = NULL;
    memset(m_clipPlane, 0, sizeof(m_clipPlane));
    memset(m_registers, 0, sizeof(m_registers));
    m_registerCount = 0;
    m_registersChanged = true;
    if (m_target)                           // the targets stay; the viewport covers all of it
    {
        m_viewport.Width = m_target->Width();
        m_viewport.Height = m_target->Height();
        m_viewport.MaxZ = 1.0f;
    }
    for (int i = 0; i < kStreams; ++i)
        BindStream(i, NULL, 0, 0);
    Assign(m_indexBuffer, static_cast<ID3D11Buffer*>(NULL));
    m_indexFormat = D3DFMT_INDEX16;
}

void CD3D11StateMgr::BindTargets()
{
    ID3D11RenderTargetView* color = m_target ? m_target->RenderTarget() : NULL;
    m_context->OMSetRenderTargets(1, &color, m_depth ? m_depth->DepthStencil() : NULL);
}

HRESULT CD3D11StateMgr::SetRenderTarget(DWORD index, CD3D11Surface* surface)
{
    if (index || (surface && !surface->RenderTarget()))
        return E_INVALIDARG;
    if (surface)
        surface->AddRef();
    if (m_target)
        m_target->Release();
    m_target = surface;
    if (surface)
    {
        const D3DVIEWPORT9 all = { 0, 0, surface->Width(), surface->Height(), 0.0f, 1.0f };
        m_viewport = all;
    }
    return S_OK;
}

HRESULT CD3D11StateMgr::GetRenderTarget(DWORD index, CD3D11Surface** surface)
{
    if (index || !surface || !m_target)
        return E_INVALIDARG;
    m_target->AddRef();
    *surface = m_target;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetDepthStencilSurface(CD3D11Surface* surface)
{
    if (surface && !surface->DepthStencil())
        return E_INVALIDARG;
    if (surface)
        surface->AddRef();
    if (m_depth)
        m_depth->Release();
    m_depth = surface;
    return S_OK;
}

HRESULT CD3D11StateMgr::GetDepthStencilSurface(CD3D11Surface** surface)
{
    if (!surface || !m_depth)
        return E_INVALIDARG;
    m_depth->AddRef();
    *surface = m_depth;
    return S_OK;
}

HRESULT CD3D11StateMgr::Blit(CD3D11Surface* dest, const RECT* destRect, ID3D11ShaderResourceView* source,
                             UINT sourceWidth, UINT sourceHeight, const RECT* sourceRect, bool linear)
{
    if (!m_blitter)
    {
        m_blitter = new CD3D11StateMgr;
        HRESULT hr = m_blitter->Initialize(m_device, m_context);
        if (FAILED(hr))
        {
            delete m_blitter;
            m_blitter = NULL;
            return hr;
        }
    }
    const RECT all = { 0, 0, static_cast<LONG>(dest->Width()), static_cast<LONG>(dest->Height()) };
    const RECT whole = { 0, 0, static_cast<LONG>(sourceWidth), static_cast<LONG>(sourceHeight) };
    const RECT& to = destRect ? *destRect : all;
    const RECT& from = sourceRect ? *sourceRect : whole;

    CD3D11StateMgr& b = *m_blitter;
    b.ResetStates();
    b.SetRenderTarget(0, dest);
    b.SetRenderState(D3DRS_ZENABLE, FALSE);
    b.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    b.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    b.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    b.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    b.SetSamplerState(0, D3DSAMP_MINFILTER, linear ? D3DTEXF_LINEAR : D3DTEXF_POINT);
    b.SetSamplerState(0, D3DSAMP_MAGFILTER, linear ? D3DTEXF_LINEAR : D3DTEXF_POINT);
    Assign(b.m_texture[0], source);
    b.SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    const float left = to.left - 0.5f, top = to.top - 0.5f;
    const float right = to.right - 0.5f, bottom = to.bottom - 0.5f;
    const float u0 = static_cast<float>(from.left) / sourceWidth;
    const float u1 = static_cast<float>(from.right) / sourceWidth;
    const float v0 = static_cast<float>(from.top) / sourceHeight;
    const float v1 = static_cast<float>(from.bottom) / sourceHeight;
    const float quad[4][6] = {
        { left, top, 0, 1, u0, v0 }, { right, top, 0, 1, u1, v0 },
        { right, bottom, 0, 1, u1, v1 }, { left, bottom, 0, 1, u0, v1 }
    };
    HRESULT hr = b.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(quad[0]));

    ID3D11ShaderResourceView* none = NULL;
    m_context->PSSetShaderResources(0, 1, &none);
    Assign(b.m_texture[0], none);
    b.SetRenderTarget(0, NULL);
    m_context->OMSetRenderTargets(0, NULL, NULL);
    return hr;
}

HRESULT CD3D11StateMgr::CopySurface(CD3D11Surface* dest, const RECT* destRect, CD3D11Surface* source,
                                    const RECT* sourceRect, bool linear)
{
    if (!m_device || !dest || !source || !source->Resource())
        return E_INVALIDARG;
    CD3D11Texture* texture = dest->Texture();
    if (!dest->RenderTarget() &&
        (!texture || (texture->Format() != D3DFMT_A8R8G8B8 && texture->Format() != D3DFMT_X8R8G8B8)))
        return E_INVALIDARG;

    // The source as a texture: the back buffer and other targets without one are copied first.
    ID3D11ShaderResourceView* view = NULL;
    D3D11_TEXTURE2D_DESC desc;
    source->Resource()->GetDesc(&desc);
    HRESULT hr = S_OK;
    if (desc.BindFlags & D3D11_BIND_SHADER_RESOURCE)
        hr = m_device->CreateShaderResourceView(source->Resource(), NULL, &view);
    else
    {
        D3D11_TEXTURE2D_DESC plain = desc;
        plain.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        plain.Usage = D3D11_USAGE_DEFAULT;
        plain.CPUAccessFlags = plain.MiscFlags = 0;
        ID3D11Texture2D* copy = NULL;
        hr = m_device->CreateTexture2D(&plain, NULL, &copy);
        if (SUCCEEDED(hr))
        {
            m_context->CopyResource(copy, source->Resource());
            hr = m_device->CreateShaderResourceView(copy, NULL, &view);
            copy->Release();
        }
    }
    if (FAILED(hr))
        return hr;

    if (dest->RenderTarget())
    {
        hr = Blit(dest, destRect, view, source->Width(), source->Height(), sourceRect, linear);
        view->Release();
        return hr;
    }

    // A lockable texture: draw into a temporary target of the rectangle's size and read it back.
    const RECT all = { 0, 0, static_cast<LONG>(dest->Width()), static_cast<LONG>(dest->Height()) };
    const RECT& to = destRect ? *destRect : all;
    hr = E_INVALIDARG;
    CD3D11Texture* drawn = NULL;
    if (to.left >= 0 && to.top >= 0 && to.right <= all.right && to.bottom <= all.bottom &&
        to.right > to.left && to.bottom > to.top)
        drawn = CD3D11Texture::CreateRenderTarget(m_device, to.right - to.left, to.bottom - to.top,
                                                  D3DFMT_A8R8G8B8);
    CD3D11Surface* target = CD3D11Surface::OfTexture(drawn);
    if (target)
        hr = Blit(target, NULL, view, source->Width(), source->Height(), sourceRect, linear);
    ID3D11Texture2D* staging = NULL;
    if (target && SUCCEEDED(hr))
    {
        drawn->Resource()->GetDesc(&desc);
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        hr = m_device->CreateTexture2D(&desc, NULL, &staging);
    }
    if (staging)
    {
        m_context->CopyResource(staging, drawn->Resource());
        D3D11_MAPPED_SUBRESOURCE mapped;
        hr = m_context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped);
        if (SUCCEEDED(hr))
        {
            D3DLOCKED_RECT locked;
            hr = texture->Lock(&locked, &to);
            if (SUCCEEDED(hr))
            {
                for (UINT row = 0; row < desc.Height; ++row)
                    memcpy(static_cast<BYTE*>(locked.pBits) + row * locked.Pitch,
                           static_cast<const BYTE*>(mapped.pData) + row * mapped.RowPitch, desc.Width * 4);
                hr = texture->Unlock();
            }
            m_context->Unmap(staging, 0);
        }
        staging->Release();
    }
    if (target)
        target->Release();
    if (drawn)
        drawn->Release();
    view->Release();
    return hr;
}

void CD3D11StateMgr::SetViewport(const D3DVIEWPORT9& viewport)
{
    m_viewport = viewport;
}

void CD3D11StateMgr::Clear(DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    // Not in the original (dx11): D3D9 clears only the viewport (or the given rects); D3D11
    // clears the whole target. Restrict to the viewport with a scissor so sub-viewport clears
    // (e.g. the shadow-map 94x94 with its 1,1 viewport) match.
    const bool fullTarget = !m_viewport.Width && !m_viewport.Height;
    D3D11_RECT scissor = {};
    if (!fullTarget)
    {
        scissor.left = static_cast<LONG>(m_viewport.X);
        scissor.top = static_cast<LONG>(m_viewport.Y);
        scissor.right = static_cast<LONG>(m_viewport.X + m_viewport.Width);
        scissor.bottom = static_cast<LONG>(m_viewport.Y + m_viewport.Height);
        m_context->RSSetScissorRects(1, &scissor);
    }
    if ((flags & D3DCLEAR_TARGET) && m_target)
    {
        float rgba[4];
        ColorToFloats(color, rgba);
        m_context->ClearRenderTargetView(m_target->RenderTarget(), rgba);
    }
    const UINT depthFlags = ((flags & D3DCLEAR_ZBUFFER) ? D3D11_CLEAR_DEPTH : 0) |
                            ((flags & D3DCLEAR_STENCIL) ? D3D11_CLEAR_STENCIL : 0);
    if (depthFlags && m_depth)
        m_context->ClearDepthStencilView(m_depth->DepthStencil(), depthFlags, z, static_cast<UINT8>(stencil));
    if (!fullTarget)
    {
        // The scissor is not part of the cached state; drop it so later draws are unaffected.
        const D3D11_RECT none = { LONG_MIN, LONG_MIN, LONG_MAX, LONG_MAX };
        m_context->RSSetScissorRects(1, &none);
    }
}

HRESULT CD3D11StateMgr::SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    if (static_cast<UINT>(state) >= kMaxRenderState)
        return E_INVALIDARG;
    m_renderState[state] = value;
    return S_OK;
}

HRESULT CD3D11StateMgr::GetRenderState(D3DRENDERSTATETYPE state, DWORD* value) const
{
    if (static_cast<UINT>(state) >= kMaxRenderState || !value)
        return E_INVALIDARG;
    *value = m_renderState[state];
    return S_OK;
}

HRESULT CD3D11StateMgr::SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    if (stage >= kStages)
        return stage < 8 ? S_OK : E_INVALIDARG;         // the client only disables the further stages
    if (static_cast<UINT>(type) >= kMaxStageState)
        return E_INVALIDARG;
    m_stageState[stage][type] = value;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD value)
{
    if (sampler >= kStages)
        return sampler < 8 ? S_OK : E_INVALIDARG;
    if (static_cast<UINT>(type) >= kMaxSamplerState)
        return E_INVALIDARG;
    m_samplerState[sampler][type] = value;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetTexture(DWORD stage, const CD3D11Texture* texture)
{
    if (stage >= kStages)
        return texture ? E_INVALIDARG : S_OK;
    if (texture && !texture->Is2D())
        return E_NOTIMPL;                   // cube maps and volumes need the shaders that sample them
    Assign(m_texture[stage], texture ? texture->View() : NULL);
    return S_OK;
}

HRESULT CD3D11StateMgr::SetFVF(DWORD fvf)
{
    m_fvf = fvf;
    if (fvf)
        m_declarationCount = 0;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetVertexDeclaration(const D3DVERTEXELEMENT9* elements)
{
    m_declarationCount = 0;
    if (!elements)
        return S_OK;
    UINT count = 0;
    while (elements[count].Stream != 0xff)
    {
        if (count >= kMaxElements)
            return E_INVALIDARG;
        ++count;
    }
    memcpy(m_declaration, elements, count * sizeof(*elements));
    m_declarationCount = count;
    m_fvf = 0;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetClipPlane(DWORD index, const float* plane)
{
    if (index || !plane)
        return E_INVALIDARG;
    memcpy(m_clipPlane, plane, sizeof(m_clipPlane));
    return S_OK;
}

HRESULT CD3D11StateMgr::SetVertexShader(CD3D11VertexShader* shader)
{
    m_shader = shader;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetVertexShaderConstantF(UINT start, const float* data, UINT count)
{
    const UINT limit = CD3D11VertexShader::kRegisters;
    if (!data || start >= limit || count > limit - start)
        return E_INVALIDARG;
    memcpy(m_registers[start], data, count * sizeof(m_registers[0]));
    if (start + count > m_registerCount)
        m_registerCount = start + count;
    m_registersChanged = true;
    return S_OK;
}

// The registers a vertex shader reads; only up to the highest one written is uploaded.
HRESULT CD3D11StateMgr::ApplyRegisters()
{
    if (m_registersChanged)
    {
        D3D11_MAPPED_SUBRESOURCE mapped;
        HRESULT hr = m_context->Map(m_registerBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
        if (FAILED(hr))
            return hr;
        memcpy(mapped.pData, m_registers, m_registerCount * sizeof(m_registers[0]));
        m_context->Unmap(m_registerBuffer, 0);
        m_registersChanged = false;
    }
    m_context->VSSetConstantBuffers(1, 1, &m_registerBuffer);
    return S_OK;
}

HRESULT CD3D11StateMgr::SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* matrix)
{
    if (!matrix)
        return E_INVALIDARG;
    if (state == D3DTS_VIEW)
        m_view = *matrix;
    else if (state == D3DTS_PROJECTION)
        m_projection = *matrix;
    else if (state == D3DTS_WORLD)
        m_world = *matrix;
    else if (state >= D3DTS_TEXTURE0 && state < D3DTS_TEXTURE0 + kStages)
        m_textureMatrix[state - D3DTS_TEXTURE0] = *matrix;
    else
        return E_INVALIDARG;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetMaterial(const D3DMATERIAL9* material)
{
    if (!material)
        return E_INVALIDARG;
    m_material = *material;
    return S_OK;
}

HRESULT CD3D11StateMgr::SetLight(DWORD index, const D3DLIGHT9* light)
{
    if (index >= kMaxLight || !light)
        return E_INVALIDARG;
    m_light[index] = *light;
    return S_OK;
}

HRESULT CD3D11StateMgr::LightEnable(DWORD index, BOOL enable)
{
    if (index >= kMaxLight)
        return E_INVALIDARG;
    m_lightEnabled[index] = enable;
    return S_OK;
}

void CD3D11StateMgr::BindStream(UINT stream, ID3D11Buffer* buffer, UINT offset, UINT stride)
{
    Assign(m_stream[stream], buffer);
    m_streamOffset[stream] = offset;
    m_streamStride[stream] = stride;
}

void CD3D11StateMgr::BindIndices(ID3D11Buffer* buffer, D3DFORMAT format)
{
    Assign(m_indexBuffer, buffer);
    m_indexFormat = format;
}

HRESULT CD3D11StateMgr::SetStreamSource(UINT stream, const CD3D11Buffer* buffer, UINT offset, UINT stride)
{
    if (stream >= kStreams)
        return buffer ? E_INVALIDARG : S_OK;
    BindStream(stream, buffer ? buffer->Resource() : NULL, offset, stride);
    return S_OK;
}

HRESULT CD3D11StateMgr::SetIndices(const CD3D11Buffer* buffer)
{
    BindIndices(buffer ? buffer->Resource() : NULL, buffer ? buffer->Format() : D3DFMT_INDEX16);
    return S_OK;
}

ID3D11InputLayout* CD3D11StateMgr::InputLayout(DWORD* flags)
{
    // Phase E: an instanced layout is a different key (extra INSTANCEOFFSET element).
    const std::string key = (m_instanceBuffer ? std::string("inst:") : std::string()) +
        (m_declarationCount
            ? std::string(reinterpret_cast<const char*>(m_declaration), m_declarationCount * sizeof(*m_declaration))
            : std::string(reinterpret_cast<const char*>(&m_fvf), sizeof(m_fvf)));
    std::map<std::string, Layout>::iterator it = m_layouts.find(key);
    if (it != m_layouts.end())
    {
        *flags = it->second.flags;
        return it->second.layout;
    }

    // Elements the format lacks come from m_defaults (the slot after the streams, stride 0).
    D3D11_INPUT_ELEMENT_DESC elements[6] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, kStreams, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, kStreams, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_B8G8R8A8_UNORM, kStreams, 28, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, kStreams, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, kStreams, 40, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32_FLOAT, kStreams, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };
    DWORD found = 0;
    if (m_declarationCount)
    {
        for (UINT i = 0; i < m_declarationCount; ++i)
        {
            const D3DVERTEXELEMENT9& from = m_declaration[i];
            int to = -1;
            DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
            if (from.Usage == D3DDECLUSAGE_POSITION && !from.UsageIndex && from.Type == D3DDECLTYPE_FLOAT3)
                to = 0, format = DXGI_FORMAT_R32G32B32_FLOAT;
            else if (from.Usage == D3DDECLUSAGE_NORMAL && !from.UsageIndex && from.Type == D3DDECLTYPE_FLOAT3)
                to = 1, format = DXGI_FORMAT_R32G32B32_FLOAT, found |= kHasNormal;
            else if (from.Usage == D3DDECLUSAGE_COLOR && !from.UsageIndex && from.Type == D3DDECLTYPE_D3DCOLOR)
                to = 2, format = DXGI_FORMAT_B8G8R8A8_UNORM, found |= kHasDiffuse;
            else if (from.Usage == D3DDECLUSAGE_TEXCOORD && from.UsageIndex < kStages &&
                     from.Type == D3DDECLTYPE_FLOAT2)
                to = 3 + from.UsageIndex, format = DXGI_FORMAT_R32G32_FLOAT;
            if (to < 0 || from.Stream >= kStreams)
                return NULL;
            elements[to].Format = format;
            elements[to].InputSlot = from.Stream;
            elements[to].AlignedByteOffset = from.Offset;
        }
    }
    else
    {
        const DWORD position = m_fvf & D3DFVF_POSITION_MASK;
        const UINT sets = (m_fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT;
        if ((position != D3DFVF_XYZ && position != D3DFVF_XYZRHW) || sets > kStages ||
            (m_fvf & ~(D3DFVF_POSITION_MASK | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_SPECULAR |
                       D3DFVF_TEXCOUNT_MASK)))
            return NULL;
        elements[0].InputSlot = 0;
        elements[0].Format = position == D3DFVF_XYZRHW ? DXGI_FORMAT_R32G32B32A32_FLOAT
                                                       : DXGI_FORMAT_R32G32B32_FLOAT;
        UINT offset = position == D3DFVF_XYZRHW ? 16 : 12;
        if (position == D3DFVF_XYZRHW)
            found |= kPreTransformed;
        if (m_fvf & D3DFVF_NORMAL)
        {
            elements[1].InputSlot = 0;
            elements[1].AlignedByteOffset = offset;
            offset += 12;
            found |= kHasNormal;
        }
        if (m_fvf & D3DFVF_DIFFUSE)
        {
            elements[2].InputSlot = 0;
            elements[2].AlignedByteOffset = offset;
            offset += 4;
            found |= kHasDiffuse;
        }
        if (m_fvf & D3DFVF_SPECULAR)
            offset += 4;
        for (UINT i = 0; i < sets; ++i)
        {
            // Only 2-float sets (D3DFVF_TEXCOORDSIZEn bits 0).
            if ((m_fvf >> (16 + 2 * i)) & 3)
                return NULL;
            elements[3 + i].InputSlot = 0;
            elements[3 + i].AlignedByteOffset = offset;
            offset += 8;
        }
    }

    // Phase E: append the instance offset element (slot 2, step rate 1) when instancing.
    D3D11_INPUT_ELEMENT_DESC all[7];
    memcpy(all, elements, sizeof(elements));
    UINT elementCount = ARRAYSIZE(elements);
    if (m_instanceBuffer)
    {
        all[elementCount++] = { "INSTANCEOFFSET", 0, DXGI_FORMAT_R32G32B32_FLOAT, 2, 0,
                                D3D11_INPUT_PER_INSTANCE_DATA, 1 };
    }
    Layout layout = { NULL, found };
    const HRESULT layoutHr = m_device->CreateInputLayout(all, elementCount, m_vertexCode->GetBufferPointer(),
                                                         m_vertexCode->GetBufferSize(), &layout.layout);
    if (FAILED(layoutHr))
    {
        CD3D11Failure::Report("FixedFunction VS CreateInputLayout", layoutHr,
                              DescribeVertexFormat(m_fvf, m_declaration, m_declarationCount,
                                                   m_instanceBuffer != NULL));
        return NULL;
    }
    m_layouts[key] = layout;
    *flags = found;
    return layout.layout;
}

HRESULT CD3D11StateMgr::ApplyOutputStates()
{
    // blend
    const BOOL blending = m_renderState[D3DRS_ALPHABLENDENABLE] != 0;
    const DWORD source = blending ? m_renderState[D3DRS_SRCBLEND] : D3DBLEND_ONE;
    const DWORD destination = blending ? m_renderState[D3DRS_DESTBLEND] : D3DBLEND_ZERO;
    const DWORD operation = blending ? m_renderState[D3DRS_BLENDOP] : D3DBLENDOP_ADD;
    const DWORD mask = m_renderState[D3DRS_COLORWRITEENABLE] & 0xf;
    const unsigned __int64 blendKey = source | (destination << 8) | (operation << 16) | (mask << 24) |
                                      (static_cast<unsigned __int64>(blending) << 32);
    ID3D11BlendState*& blendState = m_blendStates[blendKey];
    if (!blendState)
    {
        D3D11_BLEND_DESC desc = {};
        D3D11_RENDER_TARGET_BLEND_DESC& target = desc.RenderTarget[0];
        target.BlendEnable = blending;
        target.SrcBlend = Blend(source, false);
        target.DestBlend = Blend(destination, false);
        target.BlendOp = static_cast<D3D11_BLEND_OP>(operation);
        target.SrcBlendAlpha = Blend(source, true);
        target.DestBlendAlpha = Blend(destination, true);
        target.BlendOpAlpha = target.BlendOp;
        target.RenderTargetWriteMask = static_cast<UINT8>(mask);
        HRESULT hr = m_device->CreateBlendState(&desc, &blendState);
        if (FAILED(hr))
            return hr;
    }
    float factor[4];
    ColorToFloats(m_renderState[D3DRS_BLENDFACTOR], factor);
    m_context->OMSetBlendState(blendState, factor, 0xffffffff);

    // depth
    const DWORD test = m_renderState[D3DRS_ZENABLE] != 0;
    const DWORD write = m_renderState[D3DRS_ZWRITEENABLE] != 0;
    const DWORD compare = m_renderState[D3DRS_ZFUNC];
    ID3D11DepthStencilState*& depthState = m_depthStates[test | (write << 1) | (compare << 8)];
    if (!depthState)
    {
        D3D11_DEPTH_STENCIL_DESC desc = {};
        desc.DepthEnable = test;
        desc.DepthWriteMask = write ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
        desc.DepthFunc = static_cast<D3D11_COMPARISON_FUNC>(compare);   // same numbering as D3DCMP
        HRESULT hr = m_device->CreateDepthStencilState(&desc, &depthState);
        if (FAILED(hr))
            return hr;
    }
    m_context->OMSetDepthStencilState(depthState, 0);

    // rasterizer: front faces are clockwise, as in Direct3D 9
    const DWORD cull = m_renderState[D3DRS_CULLMODE];
    const DWORD fill = m_renderState[D3DRS_FILLMODE] == D3DFILL_WIREFRAME;
    ID3D11RasterizerState*& rasterState = m_rasterStates[cull | (fill << 8)];
    if (!rasterState)
    {
        D3D11_RASTERIZER_DESC desc = {};
        desc.FillMode = fill ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;
        desc.CullMode = cull == D3DCULL_NONE ? D3D11_CULL_NONE
                        : cull == D3DCULL_CW ? D3D11_CULL_FRONT : D3D11_CULL_BACK;
        desc.DepthClipEnable = TRUE;
        HRESULT hr = m_device->CreateRasterizerState(&desc, &rasterState);
        if (FAILED(hr))
            return hr;
    }
    m_context->RSSetState(rasterState);
    return S_OK;
}

HRESULT CD3D11StateMgr::ApplySamplers()
{
    ID3D11SamplerState* samplers[kStages];
    ID3D11ShaderResourceView* views[kStages];
    for (int s = 0; s < kStages; ++s)
    {
        const DWORD* state = m_samplerState[s];
        const bool minLinear = state[D3DSAMP_MINFILTER] >= D3DTEXF_LINEAR;
        const bool magLinear = state[D3DSAMP_MAGFILTER] >= D3DTEXF_LINEAR;
        const DWORD mip = state[D3DSAMP_MIPFILTER];
        const unsigned __int64 key =
            (state[D3DSAMP_ADDRESSU] & 7) | ((state[D3DSAMP_ADDRESSV] & 7) << 3) | (minLinear << 6) |
            (magLinear << 7) | ((mip & 7) << 8) |
            (static_cast<unsigned __int64>(state[D3DSAMP_MIPMAPLODBIAS]) << 16);
        ID3D11SamplerState*& sampler = m_samplers[key];
        if (!sampler)
        {
            D3D11_SAMPLER_DESC desc = {};
            desc.Filter = static_cast<D3D11_FILTER>(
                (minLinear ? 0x10 : 0) | (magLinear ? 0x04 : 0) | (mip >= D3DTEXF_LINEAR ? 0x01 : 0));
            desc.AddressU = Address(state[D3DSAMP_ADDRESSU]);
            desc.AddressV = Address(state[D3DSAMP_ADDRESSV]);
            desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
            desc.MipLODBias = AsFloat(state[D3DSAMP_MIPMAPLODBIAS]);
            desc.MaxLOD = mip == D3DTEXF_NONE ? 0.0f : D3D11_FLOAT32_MAX;
            HRESULT hr = m_device->CreateSamplerState(&desc, &sampler);
            if (FAILED(hr))
                return hr;
        }
        samplers[s] = sampler;
        views[s] = m_texture[s];
    }
    m_context->PSSetSamplers(0, kStages, samplers);
    m_context->PSSetShaderResources(0, kStages, views);
    return S_OK;
}

HRESULT CD3D11StateMgr::ApplyConstants(DWORD vertexFlags)
{
    Constants c;
    memset(&c, 0, sizeof(c));
    c.world = m_world;
    c.view = m_view;
    c.projection = m_projection;
    c.viewport[0] = static_cast<float>(m_viewport.X);
    c.viewport[1] = static_cast<float>(m_viewport.Y);
    c.viewport[2] = static_cast<float>(m_viewport.Width);
    c.viewport[3] = static_cast<float>(m_viewport.Height);

    const bool preTransformed = (vertexFlags & kPreTransformed) != 0;
    c.flags[0] = vertexFlags;
    c.flags[1] = !preTransformed && m_renderState[D3DRS_LIGHTING];
    c.flags[2] = (vertexFlags & kHasDiffuse) && m_renderState[D3DRS_COLORVERTEX] &&
                 m_renderState[D3DRS_DIFFUSEMATERIALSOURCE] == D3DMCS_COLOR1;
    memcpy(c.materialDiffuse, &m_material.Diffuse, sizeof(c.materialDiffuse));
    memcpy(c.materialAmbient, &m_material.Ambient, sizeof(c.materialAmbient));
    memcpy(c.materialEmissive, &m_material.Emissive, sizeof(c.materialEmissive));
    ColorToFloats(m_renderState[D3DRS_AMBIENT], c.globalAmbient);
    memcpy(c.materialSpecular, &m_material.Specular, sizeof(c.materialSpecular));
    c.specular[0] = m_material.Power;
    c.specular[1] = m_renderState[D3DRS_SPECULARENABLE] ? 1.0f : 0.0f;
    if (m_renderState[D3DRS_CLIPPLANEENABLE] & D3DCLIPPLANE0)
        memcpy(c.clipPlane, m_clipPlane, sizeof(c.clipPlane));
    else
        c.clipPlane[3] = 1.0f;
    c.point[0] = AsFloat(m_renderState[D3DRS_POINTSIZE]);

    UINT lights = 0;
    for (int i = 0; i < kMaxLight && lights < kShaderLights; ++i)
    {
        if (!m_lightEnabled[i])
            continue;
        const D3DLIGHT9& from = m_light[i];
        LightConstants& to = c.light[lights++];
        memcpy(to.diffuse, &from.Diffuse, sizeof(to.diffuse));
        memcpy(to.ambient, &from.Ambient, sizeof(to.ambient));
        memcpy(to.position, &from.Position, sizeof(from.Position));
        to.position[3] = static_cast<float>(from.Type);
        memcpy(to.direction, &from.Direction, sizeof(from.Direction));
        to.attenuation[0] = from.Attenuation0;
        to.attenuation[1] = from.Attenuation1;
        to.attenuation[2] = from.Attenuation2;
        to.attenuation[3] = from.Range;
        memcpy(to.specular, &from.Specular, sizeof(to.specular));
    }
    c.flags[3] = lights;

    for (int s = 0; s < kStages; ++s)
    {
        const DWORD* state = m_stageState[s];
        c.textureMatrix[s] = m_textureMatrix[s];
        c.stageColor[s][0] = state[D3DTSS_COLOROP];
        c.stageColor[s][1] = state[D3DTSS_COLORARG1];
        c.stageColor[s][2] = state[D3DTSS_COLORARG2];
        c.stageColor[s][3] = m_texture[s] != NULL;
        c.stageAlpha[s][0] = state[D3DTSS_ALPHAOP];
        c.stageAlpha[s][1] = state[D3DTSS_ALPHAARG1];
        c.stageAlpha[s][2] = state[D3DTSS_ALPHAARG2];
        c.stageCoord[s][0] = state[D3DTSS_TEXCOORDINDEX] & 0xffff;
        c.stageCoord[s][1] = state[D3DTSS_TEXCOORDINDEX] >> 16;
        const DWORD transform = state[D3DTSS_TEXTURETRANSFORMFLAGS];
        c.stageCoord[s][2] = preTransformed ? 0 : transform & 0xff;        // the number of coordinates
        c.stageCoord[s][3] = (transform & D3DTTFF_PROJECTED) != 0;
        c.bumpMatrix[s][0] = AsFloat(state[D3DTSS_BUMPENVMAT00]);
        c.bumpMatrix[s][1] = AsFloat(state[D3DTSS_BUMPENVMAT01]);
        c.bumpMatrix[s][2] = AsFloat(state[D3DTSS_BUMPENVMAT10]);
        c.bumpMatrix[s][3] = AsFloat(state[D3DTSS_BUMPENVMAT11]);
        c.bumpLuminance[s][0] = AsFloat(state[D3DTSS_BUMPENVLSCALE]);
        c.bumpLuminance[s][1] = AsFloat(state[D3DTSS_BUMPENVLOFFSET]);
    }

    ColorToFloats(m_renderState[D3DRS_TEXTUREFACTOR], c.textureFactor);
    ColorToFloats(m_renderState[D3DRS_FOGCOLOR], c.fogColor);
    if (m_renderState[D3DRS_FOGENABLE])
    {
        // Table (pixel) fog wins over vertex fog; both are computed per pixel here.
        DWORD mode = m_renderState[D3DRS_FOGTABLEMODE];
        // A vertex shader writes the factor itself; without table fog that is what applies.
        if (mode == D3DFOG_NONE)
            mode = m_shader ? 4 : m_renderState[D3DRS_FOGVERTEXMODE];
        c.fog[0] = AsFloat(m_renderState[D3DRS_FOGSTART]);
        c.fog[1] = AsFloat(m_renderState[D3DRS_FOGEND]);
        c.fog[2] = AsFloat(m_renderState[D3DRS_FOGDENSITY]);
        c.fog[3] = preTransformed ? 0.0f : static_cast<float>(mode);
    }
    if (m_renderState[D3DRS_ALPHATESTENABLE])
    {
        c.alphaTest[0] = static_cast<float>(m_renderState[D3DRS_ALPHAREF] & 0xff);
        c.alphaTest[1] = static_cast<float>(m_renderState[D3DRS_ALPHAFUNC]);
    }

    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_context->Map(m_constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(hr))
        return hr;
    memcpy(mapped.pData, &c, sizeof(c));
    m_context->Unmap(m_constants, 0);
    m_context->VSSetConstantBuffers(0, 1, &m_constants);
    m_context->PSSetConstantBuffers(0, 1, &m_constants);
    m_context->GSSetConstantBuffers(0, 1, &m_constants);
    return S_OK;
}

HRESULT CD3D11StateMgr::Apply()
{
    if (!m_device || !m_viewport.Width || !m_viewport.Height)
        return E_UNEXPECTED;
    DWORD vertexFlags = 0;
    ID3D11InputLayout* layout = m_shader ? m_shader->InputLayout(m_declaration, m_declarationCount)
                                         : InputLayout(&vertexFlags);
    if (!layout)
        return E_NOTIMPL;

    HRESULT hr = ApplyOutputStates();
    if (SUCCEEDED(hr))
        hr = ApplySamplers();
    if (SUCCEEDED(hr))
        hr = ApplyConstants(vertexFlags);
    if (SUCCEEDED(hr) && m_shader)
        hr = ApplyRegisters();
    if (FAILED(hr))
        return hr;

    // The targets first: binding one unbinds it as a texture, so bind the textures again after.
    BindTargets();
    m_context->PSSetShaderResources(0, kStages, m_texture);

    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = static_cast<float>(m_viewport.X);
    viewport.TopLeftY = static_cast<float>(m_viewport.Y);
    viewport.Width = static_cast<float>(m_viewport.Width);
    viewport.Height = static_cast<float>(m_viewport.Height);
    viewport.MinDepth = m_viewport.MinZ;
    viewport.MaxDepth = m_viewport.MaxZ;
    m_context->RSSetViewports(1, &viewport);

    m_context->IASetInputLayout(layout);
    const UINT stride = 0, offset = 0;
    m_context->IASetVertexBuffers(kStreams, 1, &m_defaults, &stride, &offset);
    m_context->VSSetShader(m_shader ? m_shader->Shader() : m_vertexShader, NULL, 0);
    m_context->PSSetShader(m_pixelShader, NULL, 0);
    m_context->GSSetShader(NULL, NULL, 0);
    return S_OK;
}

void CD3D11StateMgr::BindStreams()
{
    m_context->IASetVertexBuffers(0, kStreams, m_stream, m_streamStride, m_streamOffset);
    if (m_instanceBuffer)
    {
        ID3D11Buffer* buffer = m_instanceBuffer;
        UINT stride = m_instanceStride, offset = m_instanceOffset;
        m_context->IASetVertexBuffers(2, 1, &buffer, &stride, &offset);
    }
}

void CD3D11StateMgr::SetInstanceStream(const CD3D11Buffer* buffer, UINT offset, UINT stride)
{
    if (m_instanceBuffer)
        m_instanceBuffer->Release();
    m_instanceBuffer = buffer ? const_cast<ID3D11Buffer*>(buffer->Resource()) : NULL;
    if (m_instanceBuffer)
        m_instanceBuffer->AddRef();
    m_instanceOffset = offset;
    m_instanceStride = stride;
}

HRESULT CD3D11StateMgr::DrawIndexedInstanced(D3DPRIMITIVETYPE type, UINT startIndex,
                                             UINT primitiveCount, UINT instanceCount)
{
    if (type == D3DPT_TRIANGLEFAN || !m_instanceBuffer || !instanceCount)
        return E_INVALIDARG;
    const UINT count = VertexCount(type, primitiveCount);
    if (!m_stream[0] || !m_indexBuffer || !count)
        return E_INVALIDARG;
    HRESULT hr = Apply();
    if (FAILED(hr))
        return hr;
    m_context->IASetPrimitiveTopology(Topology(type));
    BindStreams();
    m_context->IASetIndexBuffer(m_indexBuffer,
                                m_indexFormat == D3DFMT_INDEX32 ? DXGI_FORMAT_R32_UINT
                                                                : DXGI_FORMAT_R16_UINT, 0);
    m_context->DrawIndexedInstanced(count, instanceCount, startIndex, 0, 0);
    return S_OK;
}

HRESULT CD3D11StateMgr::Append(Stream& stream, const void* data, UINT bytes, UINT* offset)
{
    if (bytes > stream.size)
    {
        SafeRelease(stream.buffer);
        stream.size = 0;
        D3D11_BUFFER_DESC desc = {};
        desc.ByteWidth = bytes > 0x40000 ? bytes * 2 : 0x80000;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = stream.bind;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        HRESULT hr = m_device->CreateBuffer(&desc, NULL, &stream.buffer);
        if (FAILED(hr))
            return hr;
        stream.size = desc.ByteWidth;
        stream.used = 0;
    }
    // Start over in a fresh allocation when the data does not fit behind what the GPU may still read.
    D3D11_MAP map = D3D11_MAP_WRITE_NO_OVERWRITE;
    UINT at = (stream.used + 3) & ~3u;
    if (!stream.used || at > stream.size - bytes)
    {
        map = D3D11_MAP_WRITE_DISCARD;
        at = 0;
    }
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_context->Map(stream.buffer, 0, map, 0, &mapped);
    if (FAILED(hr))
        return hr;
    memcpy(static_cast<BYTE*>(mapped.pData) + at, data, bytes);
    m_context->Unmap(stream.buffer, 0);
    stream.used = at + bytes;
    *offset = at;
    return S_OK;
}

HRESULT CD3D11StateMgr::DrawPrimitive(D3DPRIMITIVETYPE type, UINT startVertex, UINT primitiveCount)
{
    const UINT count = VertexCount(type, primitiveCount);
    if (!m_stream[0] || !count || !primitiveCount ||
        (type == D3DPT_TRIANGLEFAN && primitiveCount > kMaxFanTriangles))
        return E_INVALIDARG;
    HRESULT hr = Apply();
    if (FAILED(hr))
        return hr;
    m_context->IASetPrimitiveTopology(Topology(type));
    if (type == D3DPT_POINTLIST && AsFloat(m_renderState[D3DRS_POINTSIZE]) > 1.0f)
    {
        m_context->VSSetShader(m_pointVertexShader, NULL, 0);
        m_context->GSSetShader(m_pointShader, NULL, 0);
    }
    BindStreams();
    if (type == D3DPT_TRIANGLEFAN)
    {
        m_context->IASetIndexBuffer(m_fanIndices, DXGI_FORMAT_R16_UINT, 0);
        m_context->DrawIndexed(primitiveCount * 3, 0, startVertex);
    }
    else
        m_context->Draw(count, startVertex);
    return S_OK;
}

HRESULT CD3D11StateMgr::DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT baseVertex, UINT, UINT,
                                             UINT startIndex, UINT primitiveCount)
{
    if (type == D3DPT_TRIANGLEFAN)
        return E_NOTIMPL;
    const UINT count = VertexCount(type, primitiveCount);
    if (!m_stream[0] || !m_indexBuffer || !count || !primitiveCount)
        return E_INVALIDARG;
    HRESULT hr = Apply();
    if (FAILED(hr))
        return hr;
    m_context->IASetPrimitiveTopology(Topology(type));
    if (type == D3DPT_POINTLIST && AsFloat(m_renderState[D3DRS_POINTSIZE]) > 1.0f)
    {
        m_context->VSSetShader(m_pointVertexShader, NULL, 0);
        m_context->GSSetShader(m_pointShader, NULL, 0);
    }
    BindStreams();
    m_context->IASetIndexBuffer(m_indexBuffer,
                                m_indexFormat == D3DFMT_INDEX32 ? DXGI_FORMAT_R32_UINT
                                                                : DXGI_FORMAT_R16_UINT, 0);
    m_context->DrawIndexed(count, startIndex, baseVertex);
    return S_OK;
}

HRESULT CD3D11StateMgr::DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT primitiveCount, const void* vertices,
                                        UINT stride)
{
    const UINT count = VertexCount(type, primitiveCount);
    if (!vertices || !stride || !count || !primitiveCount || !m_device)
        return E_INVALIDARG;
    UINT offset;
    HRESULT hr = Append(m_vertices, vertices, count * stride, &offset);
    if (FAILED(hr))
        return hr;
    // As in Direct3D 9, stream 0 is unset afterwards.
    BindStream(0, m_vertices.buffer, offset, stride);
    hr = DrawPrimitive(type, 0, primitiveCount);
    BindStream(0, NULL, 0, 0);
    return hr;
}

HRESULT CD3D11StateMgr::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE type, UINT minIndex, UINT vertexCount,
                                               UINT primitiveCount, const void* indices,
                                               D3DFORMAT indexFormat, const void* vertices, UINT stride)
{
    const UINT count = VertexCount(type, primitiveCount);
    if (!vertices || !indices || !stride || !count || !primitiveCount || !m_device)
        return E_INVALIDARG;
    const UINT indexBytes = indexFormat == D3DFMT_INDEX32 ? 4 : 2;
    UINT vertexOffset, indexOffset;
    HRESULT hr = Append(m_vertices, vertices, (minIndex + vertexCount) * stride, &vertexOffset);
    if (SUCCEEDED(hr))
        hr = Append(m_indices, indices, count * indexBytes, &indexOffset);
    if (FAILED(hr))
        return hr;
    BindStream(0, m_vertices.buffer, vertexOffset, stride);
    BindIndices(m_indices.buffer, indexFormat);
    hr = DrawIndexedPrimitive(type, 0, minIndex, vertexCount, indexOffset / indexBytes, primitiveCount);
    BindStream(0, NULL, 0, 0);
    BindIndices(NULL, D3DFMT_INDEX16);
    return hr;
}

// ---- the Direct3D 9 shaped calls CRStateMgr makes --------------------------------------------------
HRESULT CD3D11StateMgr::SetViewport(const D3DVIEWPORT9* viewport)
{
    if (!viewport)
        return E_INVALIDARG;
    m_viewport = *viewport;
    return S_OK;
}

HRESULT CD3D11StateMgr::GetViewport(D3DVIEWPORT9* viewport) const
{
    if (!viewport)
        return E_INVALIDARG;
    *viewport = m_viewport;
    return S_OK;
}

HRESULT CD3D11StateMgr::Clear(DWORD count, const D3DRECT* rects, DWORD flags, D3DCOLOR color, float z,
                              DWORD stencil)
{
    if (count || rects)
        return E_NOTIMPL;                   // the client clears the whole target only
    Clear(flags, color, z, stencil);
    return S_OK;
}

HRESULT CD3D11StateMgr::GetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD* value) const
{
    if (stage >= kStages || static_cast<UINT>(type) >= kMaxStageState || !value)
        return E_INVALIDARG;
    *value = m_stageState[stage][type];
    return S_OK;
}
