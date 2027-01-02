// Draws the same triangles with the data pack's vs.1.1 mesh shaders on Direct3D 9 and with
// CD3D11VertexShader on Direct3D 11, for every permutation CObjRendererVS builds, and compares the
// pixels. The two source files are not in the repository; extract them from Data.pk2 (folder shader).
//
//   cl /EHsc /I ..\..\..\..\..\ThirdParty\DirectX\DX90\Include D3D11VertexShaderTest.cpp
//      ..\CD3D11StateMgr.cpp ..\CD3D11Texture.cpp ..\CD3D11Buffer.cpp ..\CD3D11Surface.cpp
//      ..\CD3D11VertexShader.cpp d3d11.lib d3dcompiler.lib <DXSDK>\d3d9.lib <DXSDK>\d3dx9.lib user32.lib
//   D3D11VertexShaderTest.exe vss0.c vss2.c

#include <d3d9.h>
#include <d3dx9.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../CD3D11StateMgr.h"

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static const UINT kSize = 128;

typedef CD3D11VertexShader Shader;

// ---- the original sources ------------------------------------------------------------------------

static std::string ReadFileText(const char* path)
{
    FILE* file = NULL;
    fopen_s(&file, path, "rb");
    CHECK(file);
    std::string text;
    char buffer[4096];
    for (size_t got; (got = fread(buffer, 1, sizeof(buffer), file)) != 0;)
        text.append(buffer, got);
    fclose(file);
    return text;
}

// CShaderBlock: the text between "#ifdef <name>" and the next "#endif".
static std::string Block(const std::string& source, const std::string& name)
{
    const std::string start = "#ifdef " + name + "\r\n";
    const size_t at = source.find(start);
    if (at == std::string::npos)
    {
        printf("FAIL: no block %s\n", name.c_str());
        exit(1);
    }
    const size_t text = at + start.size();
    return source.substr(text, source.find("#endif", text) - text) + "\r\n";
}

// CObjRendererVS::CreateVertexShaders for one permutation.
static std::string Assembly(const std::string& source, int technique, int light, int texCoord, int fog)
{
    static const char* const techniques[] = { "SKIN0", "SKIN2", "SKIN0" };
    static const char* const lights[] = { "DIRECT", "PLIGHT", "NOLIGHT" };
    static const char* const texCoords[] = { "TEXTURE0", "SPEC", "MULTITEX", "TEXANI0", "TEXANI1", "TEXANI1R" };
    static const char* const fogs[] = { "LINEAR", "LINEAR+HEIGHT", "EXP", "EXP+HEIGHT", "NO" };
    const std::string name = techniques[technique];
    return Block(source, "VS_VER_1_1") + Block(source, "VS_CONSTANT") + Block(source, "VS_DCL_" + name) +
           Block(source, "VS_POS_NORMAL_" + name) + Block(source, "VS_LIGHT_" + name + "_" + lights[light]) +
           Block(source, "VS_UV_" + name + "_" + (technique == Shader::kLightmap ? "LIGHTMAP" : texCoords[texCoord])) +
           Block(source, "VS_FOG_" + name + "_" + fogs[fog]);
}

// ---- the scene -----------------------------------------------------------------------------------

struct StaticVertex { float x, y, z, nx, ny, nz, u, v; };
struct SkinnedVertex { float x, y, z, weight; DWORD bones; float nx, ny, nz, u, v; };
struct LightmapVertex { float x, y, z, nx, ny, nz, u, v, s, t; };

static const D3DVERTEXELEMENT9 kStaticDecl[] = {
    { 0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0 },
    { 0, 12, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_NORMAL, 0 },
    { 0, 24, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0 },
    D3DDECL_END()
};
static const D3DVERTEXELEMENT9 kSkinnedDecl[] = {
    { 0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0 },
    { 0, 12, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_BLENDWEIGHT, 0 },
    { 0, 16, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_BLENDINDICES, 0 },
    { 0, 20, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_NORMAL, 0 },
    { 0, 32, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0 },
    D3DDECL_END()
};
static const D3DVERTEXELEMENT9 kLightmapDecl[] = {
    { 0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0 },
    { 0, 12, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_NORMAL, 0 },
    { 0, 24, D3DDECLTYPE_FLOAT4, 0, D3DDECLUSAGE_TEXCOORD, 0 },
    D3DDECL_END()
};

// Two triangles of a bent quad: corners with different depths, heights, normals, coordinates, bones.
static const int kCorners[6] = { 0, 1, 2, 0, 2, 3 };
static const float kPosition[4][3] = { { -2.6f, 2.4f, 0.5f }, { 2.5f, 2.6f, 3.0f }, { 2.7f, -2.5f, 1.0f }, { -2.4f, -2.7f, -1.0f } };
static const float kNormal[4][3] = { { -0.4f, 0.5f, -0.77f }, { 0.6f, 0.3f, -0.74f }, { 0.3f, -0.6f, -0.74f }, { -0.5f, -0.2f, -0.84f } };
static const float kUv[4][2] = { { 0.1f, 0.15f }, { 0.9f, 0.2f }, { 0.85f, 0.95f }, { 0.05f, 0.8f } };
static const float kUv2[4][2] = { { 0.7f, 0.6f }, { 0.2f, 0.75f }, { 0.3f, 0.1f }, { 0.8f, 0.25f } };
static const float kWeight[4] = { 1.0f, 0.75f, 0.3f, 0.5f };
static const DWORD kBones[4] = { 0x00000201, 0x00000102, 0x00000201, 0x00000102 };   // bone bytes 0 and 1

static StaticVertex g_static[6];
static SkinnedVertex g_skinned[6];
static LightmapVertex g_lightmap[6];
static float g_registers[64][4];

static void Matrix(UINT first, const D3DXMATRIX& matrix, UINT rows)
{
    D3DXMATRIX transposed;
    D3DXMatrixTranspose(&transposed, &matrix);
    memcpy(g_registers[first], &transposed, rows * 16);
}

static void Vector(UINT at, float x, float y, float z, float w)
{
    g_registers[at][0] = x; g_registers[at][1] = y; g_registers[at][2] = z; g_registers[at][3] = w;
}

static void BuildScene()
{
    for (int i = 0; i < 6; ++i)
    {
        const int c = kCorners[i];
        const float* p = kPosition[c];
        const float* n = kNormal[c];
        const StaticVertex s = { p[0], p[1], p[2], n[0], n[1], n[2], kUv[c][0], kUv[c][1] };
        const SkinnedVertex k = { p[0], p[1], p[2], kWeight[c], kBones[c], n[0], n[1], n[2], kUv[c][0], kUv[c][1] };
        const LightmapVertex l = { p[0], p[1], p[2], n[0], n[1], n[2], kUv[c][0], kUv[c][1], kUv2[c][0], kUv2[c][1] };
        g_static[i] = s;
        g_skinned[i] = k;
        g_lightmap[i] = l;
    }

    D3DXMATRIX world, view, projection, rotation, product;
    D3DXMatrixRotationY(&rotation, 0.2f);
    D3DXMatrixTranslation(&world, 0.1f, 0.4f, 0.0f);
    world = rotation * world;
    const D3DXVECTOR3 eye(0, 0, -6), at(0, 0, 0), up(0, 1, 0);
    D3DXMatrixLookAtLH(&view, &eye, &at, &up);
    D3DXMatrixPerspectiveFovLH(&projection, 1.0f, 1.0f, 1.0f, 100.0f);
    Matrix(0, world * view * projection, 4);
    Matrix(4, world * view, 4);
    Vector(9, -0.3f, 0.5f, -0.8f, 0);
    Vector(10, 0.15f, 0.2f, 0.1f, 1);
    Vector(11, 0.6f, 0.5f, 0.7f, 1);
    Vector(12, 1.0f, -0.5f, -2.0f, 0);
    Vector(13, 0.05f, 0.1f, 0.15f, 0);
    Vector(14, 0.9f, 0.8f, 0.5f, 0);
    Vector(15, 0.2f, 0.25f, 0.05f, 0);
    Vector(16, 0.0f, 9.0f, 1.0f / 9.0f, 0.13f);          // fog: start, end, 1 / range, density
    D3DXMatrixRotationZ(&rotation, 0.5f);
    Matrix(17, rotation * 0.8f, 4);
    g_registers[17][3] = 0.1f;                              // an offset for the multitexture variant
    g_registers[18][3] = 0.2f;
    Vector(21, 0.1f, 0.4f, 0.0f, 1);
    Vector(22, 0.0f, 0.5f, 0.6f, 1.0f);                     // height fog: bottom, top, 1 / scale, strength
    Vector(23, 0.8f, 0.3f, 0.15f, 0);
    Vector(24, -0.2f, 0.9f, 0.05f, 0);
    Vector(25, 0, 0, 1, 0);
    // bones: register 26 is the scratch identity (byte 0), then byte 1 and byte 2
    D3DXMATRIX bone;
    D3DXMatrixIdentity(&bone);
    Matrix(26, bone, 3);
    D3DXMatrixRotationZ(&rotation, 0.25f);
    D3DXMatrixTranslation(&product, 0.3f, -0.2f, 0.4f);
    Matrix(29, rotation * product, 3);
    D3DXMatrixRotationX(&rotation, -0.35f);
    D3DXMatrixTranslation(&product, -0.25f, 0.15f, -0.3f);
    Matrix(32, rotation * product, 3);
}

// Smooth gradients, so that a wrong texture coordinate shows as a wrong colour.
static DWORD Texel(int stage, int x, int y)
{
    return stage ? D3DCOLOR_XRGB(40 + x * 6, 220 - y * 6, 128) : D3DCOLOR_XRGB(x * 8, y * 8, 250 - x * 4 - y * 4);
}

// What the pixel shows: the vertex colour, or the texture of stage 0 or 1; fogged in every case.
enum View { kShowDiffuse, kShowStage0, kShowStage1, kViews };

int main(int argc, char** argv)
{
    CHECK(argc == 3);
    const std::string sources[2] = { ReadFileText(argv[1]), ReadFileText(argv[2]) };
    BuildScene();

    // Direct3D 9
    HWND window = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 16, 16, NULL, NULL, NULL, NULL);
    IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
    CHECK(window && d3d);
    D3DPRESENT_PARAMETERS present = {};
    present.Windowed = TRUE;
    present.SwapEffect = D3DSWAPEFFECT_DISCARD;
    present.BackBufferFormat = D3DFMT_UNKNOWN;
    IDirect3DDevice9* device9 = NULL;
    CHECK(SUCCEEDED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
                                      D3DCREATE_SOFTWARE_VERTEXPROCESSING, &present, &device9)));
    IDirect3DSurface9 *target9 = NULL, *read9 = NULL;
    CHECK(SUCCEEDED(device9->CreateRenderTarget(kSize, kSize, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &target9, NULL)));
    CHECK(SUCCEEDED(device9->CreateOffscreenPlainSurface(kSize, kSize, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &read9, NULL)));
    device9->SetRenderTarget(0, target9);
    device9->SetDepthStencilSurface(NULL);
    const D3DVERTEXELEMENT9* const declarations[3] = { kStaticDecl, kSkinnedDecl, kLightmapDecl };
    IDirect3DVertexDeclaration9* declarations9[3];
    for (int i = 0; i < 3; ++i)
        CHECK(SUCCEEDED(device9->CreateVertexDeclaration(declarations[i], &declarations9[i])));

    // Direct3D 11
    ID3D11Device* device = NULL;
    ID3D11DeviceContext* context = NULL;
    CHECK(SUCCEEDED(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION,
                                      &device, NULL, &context)));
    CD3D11StateMgr states;
    CHECK(SUCCEEDED(states.Initialize(device, context)));
    CD3D11Texture* target = CD3D11Texture::CreateRenderTarget(device, kSize, kSize, D3DFMT_A8R8G8B8);
    CD3D11Surface* surface = CD3D11Surface::OfTexture(target);
    CHECK(surface);
    D3D11_TEXTURE2D_DESC desc;
    target->Resource()->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* read = NULL;
    CHECK(SUCCEEDED(device->CreateTexture2D(&desc, NULL, &read)));

    IDirect3DTexture9* textures9[2];
    CD3D11Texture* textures[2];
    for (int t = 0; t < 2; ++t)
    {
        CHECK(SUCCEEDED(device9->CreateTexture(32, 32, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &textures9[t], NULL)));
        textures[t] = CD3D11Texture::Create(device, 32, 32, 1, D3DFMT_A8R8G8B8);
        D3DLOCKED_RECT a, b;
        CHECK(SUCCEEDED(textures9[t]->LockRect(0, &a, NULL, 0)) && SUCCEEDED(textures[t]->Lock(&b, NULL)));
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x)
            {
                reinterpret_cast<DWORD*>(static_cast<BYTE*>(a.pBits) + y * a.Pitch)[x] = Texel(t, x, y);
                reinterpret_cast<DWORD*>(static_cast<BYTE*>(b.pBits) + y * b.Pitch)[x] = Texel(t, x, y);
            }
        textures9[t]->UnlockRect(0);
        textures[t]->Unlock();
    }

    const float zero = 0.0f;
    const DWORD fogColor = D3DCOLOR_XRGB(200, 30, 60), background = D3DCOLOR_XRGB(0, 255, 0);
    int permutations = 0, failures = 0, worst = 0;
    for (int technique = 0; technique < Shader::kTechniques; ++technique)
        for (int light = 0; light < Shader::kLights; ++light)
            for (int texCoord = 0; texCoord < (technique == Shader::kLightmap ? 1 : Shader::kTexCoords); ++texCoord)
                for (int fog = 0; fog < Shader::kFogs; ++fog)
    {
        ++permutations;
        const std::string assembly = Assembly(sources[technique == Shader::kSkinned], technique, light, texCoord, fog);
        ID3DXBuffer *code = NULL, *errors = NULL;
        if (FAILED(D3DXAssembleShader(assembly.c_str(), static_cast<UINT>(assembly.size()), NULL, NULL, 0, &code, &errors)))
        {
            printf("FAIL assemble %d %d %d %d: %s\n", technique, light, texCoord, fog,
                   errors ? static_cast<const char*>(errors->GetBufferPointer()) : "");
            return 1;
        }
        IDirect3DVertexShader9* shader9 = NULL;
        CHECK(SUCCEEDED(device9->CreateVertexShader(static_cast<const DWORD*>(code->GetBufferPointer()), &shader9)));
        Shader* shader = Shader::Create(device, technique, light, texCoord, fog);
        CHECK(shader && shader->Shader());

        const void* vertices = technique == Shader::kStatic ? static_cast<const void*>(g_static)
                             : technique == Shader::kSkinned ? static_cast<const void*>(g_skinned)
                             : static_cast<const void*>(g_lightmap);
        const UINT stride = technique == Shader::kStatic ? sizeof(StaticVertex)
                          : technique == Shader::kSkinned ? sizeof(SkinnedVertex) : sizeof(LightmapVertex);

        for (int view = 0; view < kViews; ++view)
        {
            const DWORD source = view == kShowDiffuse ? D3DTA_DIFFUSE : D3DTA_TEXTURE;
            const int stage = view == kShowStage1 ? 1 : 0;

            device9->Clear(0, NULL, D3DCLEAR_TARGET, background, 1.0f, 0);
            device9->BeginScene();
            device9->SetVertexDeclaration(declarations9[technique]);
            device9->SetVertexShader(shader9);
            // (the shader's own def of c8 applies over this)
            device9->SetVertexShaderConstantF(0, g_registers[0], 8);
            device9->SetVertexShaderConstantF(9, g_registers[9], 55);
            device9->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            device9->SetRenderState(D3DRS_ZENABLE, FALSE);
            device9->SetRenderState(D3DRS_LIGHTING, FALSE);
            device9->SetRenderState(D3DRS_FOGENABLE, TRUE);
            device9->SetRenderState(D3DRS_FOGCOLOR, fogColor);
            // A clip-space plane cuts off a corner in the last view.
            const float plane[4] = { 0.6f, 0.4f, 0.0f, 0.45f };
            device9->SetClipPlane(0, plane);
            device9->SetRenderState(D3DRS_CLIPPLANEENABLE, view == kShowStage1 ? 1 : 0);
            device9->SetRenderState(D3DRS_FOGSTART, *reinterpret_cast<const DWORD*>(&zero));
            for (int s = 0; s < 2; ++s)
            {
                device9->SetSamplerState(s, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                device9->SetSamplerState(s, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                device9->SetSamplerState(s, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
                device9->SetSamplerState(s, D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR);
                device9->SetTexture(s, textures9[s]);
            }
            device9->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            device9->SetTextureStageState(0, D3DTSS_COLORARG1, source);
            device9->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            device9->SetTextureStageState(1, D3DTSS_COLOROP, stage ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE);
            device9->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            device9->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            CHECK(SUCCEEDED(device9->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 2, vertices, stride)));
            device9->EndScene();
            CHECK(SUCCEEDED(device9->GetRenderTargetData(target9, read9)));

            states.ResetStates();
            states.SetRenderTarget(0, surface);
            states.Clear(D3DCLEAR_TARGET, background, 1.0f, 0);
            CHECK(SUCCEEDED(states.SetVertexDeclaration(declarations[technique])));
            states.SetVertexShader(shader);
            CHECK(SUCCEEDED(states.SetVertexShaderConstantF(0, g_registers[0], 64)));
            states.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            states.SetRenderState(D3DRS_ZENABLE, FALSE);
            states.SetRenderState(D3DRS_FOGENABLE, TRUE);
            states.SetRenderState(D3DRS_FOGCOLOR, fogColor);
            states.SetClipPlane(0, plane);
            states.SetRenderState(D3DRS_CLIPPLANEENABLE, view == kShowStage1 ? 1 : 0);
            for (int s = 0; s < 2; ++s)
            {
                states.SetSamplerState(s, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                states.SetSamplerState(s, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                states.SetSamplerState(s, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
                states.SetSamplerState(s, D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR);
                states.SetTexture(s, textures[s]);
            }
            states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            states.SetTextureStageState(0, D3DTSS_COLORARG1, source);
            states.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            states.SetTextureStageState(1, D3DTSS_COLOROP, stage ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE);
            states.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            states.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            CHECK(SUCCEEDED(states.DrawPrimitiveUP(D3DPT_TRIANGLELIST, 2, vertices, stride)));
            context->CopyResource(read, target->Resource());

            D3DLOCKED_RECT a;
            D3D11_MAPPED_SUBRESOURCE b;
            CHECK(SUCCEEDED(read9->LockRect(&a, NULL, D3DLOCK_READONLY)));
            CHECK(SUCCEEDED(context->Map(read, 0, D3D11_MAP_READ, 0, &b)));
            int drawn = 0, different = 0, largest = 0;
            for (UINT y = 0; y < kSize; ++y)
                for (UINT x = 0; x < kSize; ++x)
                {
                    const DWORD p = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(a.pBits) + y * a.Pitch)[x];
                    const DWORD q = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(b.pData) + y * b.RowPitch)[x];
                    if ((p & 0xffffff) != (background & 0xffffff))
                        ++drawn;
                    int difference = 0;
                    for (int shift = 0; shift < 24; shift += 8)
                    {
                        const int d = abs(static_cast<int>((p >> shift) & 0xff) - static_cast<int>((q >> shift) & 0xff));
                        if (d > difference)
                            difference = d;
                    }
                    if (difference > 4)
                        ++different;
                    else if (difference > largest)
                        largest = difference;
                }
            read9->UnlockRect();
            context->Unmap(read, 0);
            if (largest > worst)
                worst = largest;
            // Most of the target is covered; a few pixels along the triangle edges may differ.
            if (drawn < static_cast<int>(kSize * kSize / 4) || different > drawn / 200)
            {
                if (++failures <= 20)
                    printf("FAIL technique %d light %d texcoord %d fog %d view %d: %d of %d pixels differ\n",
                           technique, light, texCoord, fog, view, different, drawn);
            }
        }
        shader->Release();
        shader9->Release();
        code->Release();
        if (errors)
            errors->Release();
    }

    printf("%d permutations, %d views each: %d failure(s), largest difference within tolerance %d\n",
           permutations, kViews, failures, worst);
    states.Shutdown();
    return failures != 0;
}
