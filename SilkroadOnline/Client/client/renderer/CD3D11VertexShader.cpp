#include "CD3D11VertexShader.h"
#include "CD3D11FailureLog.h"
#include <d3dcompiler.h>
#include <stdio.h>
#include <vector>

namespace
{
    // c0..3 world*view*projection, c4..7 world*view (both transposed), c9 light direction,
    // c10 / c11 directional ambient / diffuse, c12..15 point light position, ambient, diffuse and
    // attenuation, c16 fog, c17..20 environment / texture matrix, c21 world translation,
    // c22 height fog, c23..25 texture animation, c26.. bones (3 registers each).
    const char kShader[] = R"HLSL(
cbuffer Draw : register(b0)
{
    float4 unused[24];
    float4 viewport;
    float4 clipPlane;               // in clip space, as Direct3D 9 takes it with a vertex shader
};
cbuffer Registers : register(b1)
{
    float4 c[800];
};

struct V
{
    float3 position : POSITION;
#if TECHNIQUE == 1
    float weight : BLENDWEIGHT;
    float4 indices : BLENDINDICES;
#endif
    float3 normal : NORMAL;
    float4 uv : TEXCOORD0;          // a 2-float set reads as (u, v, 0, 1)
};
struct P
{
    float4 position : SV_POSITION;
    float4 diffuse : COLOR0;
    float3 specular : COLOR1;       // no specular from these shaders
    float3 uv0 : TEXCOORD0;
    float3 uv1 : TEXCOORD1;
    float3 uv2 : TEXCOORD2;
    float2 fog : TEXCOORD3;         // eye depth, vertex fog factor
    float clip : SV_ClipDistance0;
};

#if TECHNIQUE == 1
float3 Bone(uint first, float4 v)
{
    return float3(dot(v, c[first]), dot(v, c[first + 1]), dot(v, c[first + 2]));
}
#endif

P VS(V v)
{
    float4 position = float4(v.position, 1);
    float3 normal = v.normal;
#if TECHNIQUE == 1
    // Two bones: bytes 0 and 1 of the index colour, as register offsets (3 per bone).
    uint2 bone = (uint2)(v.indices.zy * 765.01);
    float second = 1 - v.weight;
    float3 blended = Bone(26 + bone.x, position) * v.weight + Bone(26 + bone.y, position) * second;
    float4 direction = float4(v.normal, 0);
    normal = Bone(26 + bone.x, direction) * v.weight + Bone(26 + bone.y, direction) * second;
    normal *= rsqrt(max(dot(normal, normal), 1e-20));
    position = float4(blended, 1);
#endif

    P o;
    o.position = float4(dot(position, c[0]), dot(position, c[1]), dot(position, c[2]), dot(position, c[3]));

#if LIGHT == 2
    float4 diffuse = 1;
#else
    float4 diffuse = c[10] + max(dot(normal, c[9].xyz), 0) * c[11];
#if LIGHT == 1
    float3 toLight = c[12].xyz - position.xyz;
    float squared = dot(toLight, toLight);
    float inverse = rsqrt(max(squared, 1e-12));
    float attenuation = 1 / max(dot(float3(1, squared * inverse, squared), c[15].xyz), 1e-30);
    float incidence = max(dot(normal, toLight * inverse), 0) * attenuation;
    diffuse += c[13] + incidence * c[14];
#endif
#endif
    o.diffuse = saturate(diffuse);

    float2 uv0 = 0, uv1 = 0;
#if TEXCOORD == 3 || TEXCOORD == 4 || TEXCOORD == 5
    float3 base = float3(v.uv.xy, 1);
    float2 animated = float2(dot(base, c[23].xyz), dot(base, c[24].xyz));
#endif
#if TEXCOORD == 0
    uv0 = v.uv.xy;
#elif TEXCOORD == 1
    uv0 = float2(dot(normal, c[17].xyz), dot(normal, c[18].xyz)) + 0.5;
    uv1 = v.uv.xy;
#elif TEXCOORD == 2
    uv0 = float2(dot(v.uv, c[17]), dot(v.uv, c[18]));
    uv1 = v.uv.xy;
#elif TEXCOORD == 3
    uv0 = animated;
#elif TEXCOORD == 4
    uv0 = v.uv.xy;
    uv1 = animated;
#elif TEXCOORD == 5
    uv0 = animated;
    uv1 = v.uv.xy;
#elif TEXCOORD == 6
    uv0 = v.uv.xy;
    uv1 = v.uv.zw;
#endif
    o.specular = 0;
    o.uv0 = float3(uv0, 1);
    o.uv1 = float3(uv1, 1);
    o.uv2 = float3(0, 0, 1);
    o.clip = dot(o.position, clipPlane);

    float amount = 1;
#if FOG != 4
    float eye = dot(position, c[6]);
#if FOG == 0 || FOG == 1
    amount = (c[16].y - eye) * c[16].z;
#else
    float dense = eye * c[16].w;
    amount = exp2(-dense * dense);
#endif
#if FOG == 1 || FOG == 3
    // As in the original, the linear variant takes the height from the vertex before skinning.
#if FOG == 1
    float height = v.position.y + c[21].y;
#else
    float height = position.y + c[21].y;
#endif
    float away = abs(height - c[22].x) - c[22].y;
    amount = min(amount, 1 - c[22].z * (away * c[22].w));
#endif
    amount = saturate(amount);
#endif
    o.fog = float2(o.position.w, amount);

    // Direct3D 9 has pixel centres at whole coordinates, Direct3D 11 half a pixel further.
    o.position.xy += float2(1, -1) / viewport.zw * o.position.w;
    return o;
}
)HLSL";

    struct Semantic
    {
        BYTE usage;
        const char* name;
    };
    const Semantic kSemantics[] = {
        { D3DDECLUSAGE_POSITION, "POSITION" }, { D3DDECLUSAGE_BLENDWEIGHT, "BLENDWEIGHT" },
        { D3DDECLUSAGE_BLENDINDICES, "BLENDINDICES" }, { D3DDECLUSAGE_NORMAL, "NORMAL" },
        { D3DDECLUSAGE_TEXCOORD, "TEXCOORD" }, { D3DDECLUSAGE_COLOR, "COLOR" }
    };

    // The declaration being bound, for failure reports.
    std::string DescribeElements(const D3DVERTEXELEMENT9* elements, UINT count)
    {
        std::string detail;
        char text[128];
        sprintf_s(text, "declCount=%u", count);
        detail = text;
        for (UINT i = 0; i < count; ++i)
        {
            const D3DVERTEXELEMENT9& e = elements[i];
            sprintf_s(text, " [%u] stream=%u offset=%u type=%u usage=%u usageIndex=%u", i,
                      static_cast<unsigned>(e.Stream), static_cast<unsigned>(e.Offset),
                      static_cast<unsigned>(e.Type), static_cast<unsigned>(e.Usage),
                      static_cast<unsigned>(e.UsageIndex));
            detail += text;
        }
        return detail;
    }
}

CD3D11VertexShader::CD3D11VertexShader()
    : m_device(NULL), m_shader(NULL), m_code(NULL), m_technique(0), m_light(0), m_texCoord(0), m_fog(0)
{
}

CD3D11VertexShader::~CD3D11VertexShader()
{
    for (std::map<std::string, ID3D11InputLayout*>::iterator it = m_layouts.begin(); it != m_layouts.end(); ++it)
        it->second->Release();
    if (m_shader) m_shader->Release();
    if (m_code) m_code->Release();
    if (m_device) m_device->Release();
}

void CD3D11VertexShader::Release()
{
    delete this;
}

CD3D11VertexShader* CD3D11VertexShader::Create(ID3D11Device* device, int technique, int light, int texCoord,
                                               int fog)
{
    if (!device || technique < 0 || technique >= kTechniques || light < 0 || light >= kLights ||
        texCoord < 0 || texCoord >= kTexCoords || fog < 0 || fog >= kFogs)
        return NULL;
    CD3D11VertexShader* result = new CD3D11VertexShader;
    result->m_device = device;
    device->AddRef();
    result->m_technique = technique;
    result->m_light = light;
    result->m_texCoord = technique == kLightmap ? kTexCoords : texCoord;    // 6 = two sets of one input
    result->m_fog = fog;
    return result;
}

ID3D11VertexShader* CD3D11VertexShader::Shader()
{
    if (m_shader || m_code)
        return m_shader;
    const int values[4] = { m_technique, m_light, m_texCoord, m_fog };
    char text[4][4];
    for (int i = 0; i < 4; ++i)
        sprintf_s(text[i], "%d", values[i]);
    const D3D_SHADER_MACRO macros[] = {
        { "TECHNIQUE", text[0] }, { "LIGHT", text[1] }, { "TEXCOORD", text[2] }, { "FOG", text[3] },
        { NULL, NULL }
    };
    char params[96];
    sprintf_s(params, "technique=%d light=%d texCoord=%d fog=%d", m_technique, m_light, m_texCoord, m_fog);
    ID3DBlob* errors = NULL;
    const HRESULT compileHr = D3DCompile(kShader, sizeof(kShader) - 1, "OpenVSRO.D3D11.Mesh", macros, NULL,
                                         "VS", "vs_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &m_code, &errors);
    if (FAILED(compileHr))
    {
        CD3D11Failure::Report("Mesh VS compile", compileHr,
                              std::string(params) + " " + CD3D11Failure::BlobText(errors));
        if (errors)
            errors->Release();
        return NULL;
    }
    if (errors)
        errors->Release();
    const HRESULT createHr = m_device->CreateVertexShader(m_code->GetBufferPointer(),
                                                          m_code->GetBufferSize(), NULL, &m_shader);
    if (FAILED(createHr))
    {
        CD3D11Failure::Report("Mesh VS create", createHr, params);
        return NULL;
    }
    return m_shader;
}

ID3D11InputLayout* CD3D11VertexShader::InputLayout(const D3DVERTEXELEMENT9* elements, UINT count)
{
    if (!count || !Shader())
        return NULL;
    const std::string key(reinterpret_cast<const char*>(elements), count * sizeof(*elements));
    std::map<std::string, ID3D11InputLayout*>::iterator it = m_layouts.find(key);
    if (it != m_layouts.end())
        return it->second;

    std::vector<D3D11_INPUT_ELEMENT_DESC> to;
    for (UINT i = 0; i < count; ++i)
    {
        const D3DVERTEXELEMENT9& from = elements[i];
        D3D11_INPUT_ELEMENT_DESC element = { NULL, from.UsageIndex, DXGI_FORMAT_UNKNOWN, from.Stream,
                                             from.Offset, D3D11_INPUT_PER_VERTEX_DATA, 0 };
        for (UINT s = 0; s < ARRAYSIZE(kSemantics); ++s)
            if (kSemantics[s].usage == from.Usage)
                element.SemanticName = kSemantics[s].name;
        switch (from.Type)
        {
        case D3DDECLTYPE_FLOAT1:   element.Format = DXGI_FORMAT_R32_FLOAT; break;
        case D3DDECLTYPE_FLOAT2:   element.Format = DXGI_FORMAT_R32G32_FLOAT; break;
        case D3DDECLTYPE_FLOAT3:   element.Format = DXGI_FORMAT_R32G32B32_FLOAT; break;
        case D3DDECLTYPE_FLOAT4:   element.Format = DXGI_FORMAT_R32G32B32A32_FLOAT; break;
        case D3DDECLTYPE_D3DCOLOR: element.Format = DXGI_FORMAT_B8G8R8A8_UNORM; break;
        }
        if (!element.SemanticName || element.Format == DXGI_FORMAT_UNKNOWN)
        {
            char params[96];
            sprintf_s(params, "technique=%d light=%d texCoord=%d fog=%d unsupported element %u",
                      m_technique, m_light, m_texCoord, m_fog, i);
            CD3D11Failure::Report("Mesh VS CreateInputLayout", E_INVALIDARG,
                                  std::string(params) + " " + DescribeElements(elements, count));
            return NULL;
        }
        to.push_back(element);
    }
    ID3D11InputLayout* layout = NULL;
    const HRESULT layoutHr = m_device->CreateInputLayout(&to[0], static_cast<UINT>(to.size()),
                                                         m_code->GetBufferPointer(),
                                                         m_code->GetBufferSize(), &layout);
    if (FAILED(layoutHr))
    {
        char params[96];
        sprintf_s(params, "technique=%d light=%d texCoord=%d fog=%d", m_technique, m_light, m_texCoord,
                  m_fog);
        CD3D11Failure::Report("Mesh VS CreateInputLayout", layoutHr,
                              std::string(params) + " " + DescribeElements(elements, count));
        return NULL;
    }
    m_layouts[key] = layout;
    return layout;
}
