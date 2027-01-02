// Draws the client's smaller fixed-function effects on Direct3D 9 and with CD3D11StateMgr, and compares
// the pixels: specular, bump environment mapping (the water and the object modifier setups), projected
// and camera-space texture coordinates, the texture operations, the clip plane and point size.
//
//   cl /EHsc /I ..\..\..\..\..\ThirdParty\DirectX\DX90\Include D3D11EffectsTest.cpp ..\CD3D11StateMgr.cpp
//      ..\CD3D11Texture.cpp ..\CD3D11Buffer.cpp ..\CD3D11Surface.cpp ..\CD3D11VertexShader.cpp
//      d3d11.lib d3dcompiler.lib <DXSDK>\d3d9.lib <DXSDK>\d3dx9.lib user32.lib

#include <d3d9.h>
#include <d3dx9.h>
#include <stdio.h>
#include <stdlib.h>
#include "../CD3D11StateMgr.h"

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static const UINT kSize = 128;
static const DWORD kBackground = D3DCOLOR_XRGB(0, 255, 0);

// A texture on both devices.
struct Pair
{
    IDirect3DTexture9* a;
    CD3D11Texture* b;
};

// The same calls on both devices.
struct Both
{
    IDirect3DDevice9* a;
    CD3D11StateMgr* b;

    void Render(D3DRENDERSTATETYPE state, DWORD value) { a->SetRenderState(state, value); b->SetRenderState(state, value); }
    void RenderF(D3DRENDERSTATETYPE state, float value) { Render(state, *reinterpret_cast<const DWORD*>(&value)); }
    void Stage(DWORD s, D3DTEXTURESTAGESTATETYPE type, DWORD value)
    {
        a->SetTextureStageState(s, type, value);
        CHECK(SUCCEEDED(b->SetTextureStageState(s, type, value)));
    }
    void StageF(DWORD s, D3DTEXTURESTAGESTATETYPE type, float value) { Stage(s, type, *reinterpret_cast<const DWORD*>(&value)); }
    void Color(DWORD s, DWORD op, DWORD first, DWORD second)
    {
        Stage(s, D3DTSS_COLOROP, op);
        Stage(s, D3DTSS_COLORARG1, first);
        Stage(s, D3DTSS_COLORARG2, second);
    }
    void Texture(DWORD s, const Pair& texture) { a->SetTexture(s, texture.a); CHECK(SUCCEEDED(b->SetTexture(s, texture.b))); }
    void Transform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX& m) { a->SetTransform(state, &m); b->SetTransform(state, &m); }
    void Material(const D3DMATERIAL9& m) { a->SetMaterial(&m); b->SetMaterial(&m); }
    void Light(const D3DLIGHT9& light) { a->SetLight(0, &light); a->LightEnable(0, TRUE); b->SetLight(0, &light); b->LightEnable(0, TRUE); }
    void Fvf(DWORD fvf) { a->SetFVF(fvf); b->SetFVF(fvf); }
    void Draw(D3DPRIMITIVETYPE type, UINT count, const void* vertices, UINT stride)
    {
        CHECK(SUCCEEDED(a->DrawPrimitiveUP(type, count, vertices, stride)));
        CHECK(SUCCEEDED(b->DrawPrimitiveUP(type, count, vertices, stride)));
    }
};

struct Vertex { float x, y, z, nx, ny, nz; DWORD diffuse; float u0, v0, u1, v1, u2, v2; };
static const DWORD kVertexFvf = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX3;

// A finely divided bent sheet, so that per-vertex lighting has something to show.
static const int kGrid = 12;
static Vertex g_mesh[kGrid * kGrid * 6];
static const UINT kTriangles = kGrid * kGrid * 2;

static Vertex At(int i, int j)
{
    const float u = static_cast<float>(i) / kGrid, v = static_cast<float>(j) / kGrid;
    const float x = u * 5.0f - 2.5f, y = 2.5f - v * 5.0f;
    D3DXVECTOR3 n(0.25f * x, 0.2f * y, -1.0f);
    D3DXVec3Normalize(&n, &n);
    const Vertex vertex = { x, y, 0.12f * (x * x + y * y) - 0.4f, n.x, n.y, n.z,
                            D3DCOLOR_ARGB(64 + i * 15, 200, 180, 160 + j * 7),
                            u, v, 1.0f - v, u, u * 0.5f + 0.25f, v * 0.5f + 0.25f };
    return vertex;
}

static void BuildMesh()
{
    Vertex* out = g_mesh;
    for (int j = 0; j < kGrid; ++j)
        for (int i = 0; i < kGrid; ++i)
        {
            *out++ = At(i, j); *out++ = At(i + 1, j); *out++ = At(i + 1, j + 1);
            *out++ = At(i, j); *out++ = At(i + 1, j + 1); *out++ = At(i, j + 1);
        }
}

static Pair g_first, g_second, g_bump;

static Pair MakeTexture(IDirect3DDevice9* a, ID3D11Device* b, D3DFORMAT format, int kind)
{
    Pair pair;
    CHECK(SUCCEEDED(a->CreateTexture(32, 32, 1, 0, format, D3DPOOL_MANAGED, &pair.a, NULL)));
    pair.b = CD3D11Texture::Create(b, 32, 32, 1, format);
    D3DLOCKED_RECT first, second;
    CHECK(SUCCEEDED(pair.a->LockRect(0, &first, NULL, 0)) && SUCCEEDED(pair.b->Lock(&second, NULL)));
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
        {
            BYTE* p = static_cast<BYTE*>(first.pBits) + y * first.Pitch;
            BYTE* q = static_cast<BYTE*>(second.pBits) + y * second.Pitch;
            if (kind == 2)      // du, dv: smooth waves
            {
                const signed char du = static_cast<signed char>(100.0f * sinf(x * 0.39f));
                const signed char dv = static_cast<signed char>(100.0f * cosf(y * 0.39f));
                p[2 * x] = q[2 * x] = du;
                p[2 * x + 1] = q[2 * x + 1] = dv;
                continue;
            }
            const DWORD texel = kind ? D3DCOLOR_ARGB(255 - x * 5, 40 + x * 6, 220 - y * 6, 128)
                                     : D3DCOLOR_ARGB(y * 8, x * 8, y * 8, 250 - x * 4 - y * 4);
            reinterpret_cast<DWORD*>(p)[x] = texel;
            reinterpret_cast<DWORD*>(q)[x] = texel;
        }
    pair.a->UnlockRect(0);
    pair.b->Unlock();
    return pair;
}

// ---- the cases -----------------------------------------------------------------------------------

static void Lit(Both& d, D3DLIGHTTYPE type, float power)
{
    D3DMATERIAL9 material = {};
    material.Diffuse.r = material.Diffuse.g = material.Diffuse.b = material.Diffuse.a = 0.5f;
    material.Ambient = material.Diffuse;
    material.Specular.r = 0.9f;
    material.Specular.g = 0.7f;
    material.Specular.b = 0.5f;
    material.Power = power;
    D3DLIGHT9 light = {};
    light.Type = type;
    light.Diffuse.r = light.Diffuse.g = light.Diffuse.b = 0.7f;
    light.Specular.r = light.Specular.g = light.Specular.b = 1.0f;
    light.Ambient.r = light.Ambient.g = light.Ambient.b = 0.15f;
    light.Direction.x = -0.3f;
    light.Direction.y = -0.4f;
    light.Direction.z = 0.85f;
    light.Position.x = 1.0f;
    light.Position.y = 0.8f;
    light.Position.z = -2.0f;
    light.Range = 100.0f;
    light.Attenuation1 = 0.3f;
    d.Material(material);
    d.Light(light);
    d.Render(D3DRS_LIGHTING, TRUE);
    d.Render(D3DRS_COLORVERTEX, FALSE);
    d.Render(D3DRS_SPECULARENABLE, TRUE);
    d.Color(0, D3DTOP_SELECTARG1, D3DTA_DIFFUSE, D3DTA_CURRENT);
}

static void SpecularDirectional(Both& d) { Lit(d, D3DLIGHT_DIRECTIONAL, 12.0f); }
static void SpecularPoint(Both& d) { Lit(d, D3DLIGHT_POINT, 6.0f); }
static void SpecularTextured(Both& d)
{
    Lit(d, D3DLIGHT_DIRECTIONAL, 20.0f);
    d.Texture(0, g_first);
    d.Color(0, D3DTOP_MODULATE2X, D3DTA_TEXTURE, D3DTA_DIFFUSE);
}

// SWorld's water: stage 0 moves the reflection, projected from the camera-space position.
static void Water(Both& d)
{
    d.Texture(0, g_bump);
    d.Texture(1, g_second);
    d.Texture(2, g_first);
    d.StageF(0, D3DTSS_BUMPENVMAT00, 0.1f);
    d.StageF(0, D3DTSS_BUMPENVMAT01, 0.04f);
    d.StageF(0, D3DTSS_BUMPENVMAT10, -0.04f);
    d.StageF(0, D3DTSS_BUMPENVMAT11, 0.1f);
    d.StageF(0, D3DTSS_BUMPENVLSCALE, 1.0f);
    d.StageF(0, D3DTSS_BUMPENVLOFFSET, 0.0f);
    d.Color(0, D3DTOP_BUMPENVMAPLUMINANCE, D3DTA_TEXTURE, D3DTA_CURRENT);
    d.Color(1, D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_TFACTOR);
    d.Color(2, D3DTOP_SELECTARG1, D3DTA_CURRENT, D3DTA_CURRENT);
    d.Stage(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 | D3DTTFF_PROJECTED);
    d.Stage(1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION | 1);
    D3DXMATRIX projection;
    memset(&projection, 0, sizeof(projection));
    projection._11 = 0.65f;
    projection._22 = 0.8f;
    projection._31 = 0.5f;
    projection._32 = -0.52f;
    projection._33 = 1.0f;
    d.Transform(D3DTS_TEXTURE1, projection);
    d.Render(D3DRS_TEXTUREFACTOR, 0xffc0d0ff);
}

// CRTModBumpEnv: stages 1 and 2 over the model's texture.
static void ObjectBump(Both& d, DWORD op)
{
    d.Texture(0, g_first);
    d.Texture(1, g_bump);
    d.Texture(2, g_second);
    d.Color(0, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    d.StageF(1, D3DTSS_BUMPENVMAT00, 0.08f);
    d.StageF(1, D3DTSS_BUMPENVMAT11, 0.08f);
    d.Color(1, D3DTOP_BUMPENVMAP, D3DTA_TEXTURE, D3DTA_CURRENT);
    d.Color(2, op, D3DTA_TEXTURE, D3DTA_CURRENT);
    d.Stage(2, D3DTSS_TEXCOORDINDEX, 2);
    d.Render(D3DRS_TEXTUREFACTOR, 0x80ffffff);
}
static void ObjectBumpBlend(Both& d) { ObjectBump(d, D3DTOP_BLENDFACTORALPHA); }
static void ObjectBumpAdd(Both& d) { ObjectBump(d, D3DTOP_ADD); }

static void Generated(Both& d, DWORD generation)
{
    d.Texture(0, g_second);
    d.Color(0, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    d.Stage(0, D3DTSS_TEXCOORDINDEX, generation);
    d.Stage(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    D3DXMATRIX matrix;
    D3DXMatrixScaling(&matrix, 0.4f, -0.4f, 1.0f);
    matrix._41 = 0.5f;          // moves a 4-component source
    matrix._42 = 0.5f;
    d.Transform(D3DTS_TEXTURE0, matrix);
}
static void CameraNormal(Both& d) { Generated(d, D3DTSS_TCI_CAMERASPACENORMAL); }
static void CameraPosition(Both& d) { Generated(d, D3DTSS_TCI_CAMERASPACEPOSITION); }
static void Reflection(Both& d) { Generated(d, D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR); }

static DWORD g_operation;
static void Operation(Both& d)
{
    d.Texture(0, g_first);
    d.Texture(1, g_second);
    d.Color(0, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    d.Color(1, g_operation, D3DTA_TEXTURE, D3DTA_CURRENT);
    d.Stage(1, D3DTSS_TEXCOORDINDEX, 1);
    d.Render(D3DRS_TEXTUREFACTOR, 0x60ffffff);
}

static void Clipped(Both& d)
{
    const float plane[4] = { 0.7f, 0.5f, 0.1f, 0.6f };     // in world space
    d.a->SetClipPlane(0, plane);
    d.b->SetClipPlane(0, plane);
    d.Render(D3DRS_CLIPPLANEENABLE, 1);
    d.Color(0, D3DTOP_SELECTARG1, D3DTA_DIFFUSE, D3DTA_CURRENT);
}

// SAtmosphere's stars.
static void Points(Both& d, float size)
{
    struct Star { float x, y, z; DWORD color; };
    Star stars[60];
    for (int i = 0; i < 60; ++i)
    {
        const Star star = { (i % 10) * 0.47f - 2.13f, (i / 10) * 0.71f - 1.77f, 0.0f, D3DCOLOR_XRGB(255, i * 4, 40) };
        stars[i] = star;
    }
    d.RenderF(D3DRS_POINTSIZE, size);
    d.Color(0, D3DTOP_SELECTARG1, D3DTA_DIFFUSE, D3DTA_CURRENT);
    d.Fvf(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    d.Draw(D3DPT_POINTLIST, 60, stars, sizeof(Star));
}

int main()
{
    BuildMesh();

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

    g_first = MakeTexture(device9, device, D3DFMT_A8R8G8B8, 0);
    g_second = MakeTexture(device9, device, D3DFMT_A8R8G8B8, 1);
    g_bump = MakeTexture(device9, device, D3DFMT_V8U8, 2);

    struct Case { const char* name; void (*set)(Both&); DWORD operation; float points; bool clip; };
    const Case cases[] = {
        { "specular, directional", SpecularDirectional }, { "specular, point", SpecularPoint },
        { "specular, textured", SpecularTextured }, { "water bump", Water },
        { "object bump, blend", ObjectBumpBlend }, { "object bump, add", ObjectBumpAdd },
        { "camera-space normal", CameraNormal }, { "camera-space position", CameraPosition },
        { "reflection vector", Reflection },
        { "addsigned", Operation, D3DTOP_ADDSIGNED }, { "addsigned2x", Operation, D3DTOP_ADDSIGNED2X },
        { "addsmooth", Operation, D3DTOP_ADDSMOOTH }, { "blenddiffusealpha", Operation, D3DTOP_BLENDDIFFUSEALPHA },
        { "blendfactoralpha", Operation, D3DTOP_BLENDFACTORALPHA },
        { "blendtexturealphapm", Operation, D3DTOP_BLENDTEXTUREALPHAPM },
        { "modulatealpha_addcolor", Operation, D3DTOP_MODULATEALPHA_ADDCOLOR },
        { "modulatecolor_addalpha", Operation, D3DTOP_MODULATECOLOR_ADDALPHA },
        { "modulateinvalpha_addcolor", Operation, D3DTOP_MODULATEINVALPHA_ADDCOLOR },
        { "modulateinvcolor_addalpha", Operation, D3DTOP_MODULATEINVCOLOR_ADDALPHA },
        { "dotproduct3", Operation, D3DTOP_DOTPRODUCT3 },
        { "clip plane", Clipped },
        { "points 2", NULL, 0, 2.0f }, { "points 7", NULL, 0, 7.0f }, { "points 1", NULL, 0, 1.0f },
        { "points 2, clipped", NULL, 0, 2.0f, true }, { "points 7, clipped", NULL, 0, 7.0f, true },
    };

    D3DXMATRIX world, view, projection;
    D3DXMatrixRotationY(&world, 0.25f);
    const D3DXVECTOR3 eye(0.4f, 0.3f, -5), at(0, 0, 0), up(0, 1, 0);
    D3DXMatrixLookAtLH(&view, &eye, &at, &up);
    D3DXMatrixPerspectiveFovLH(&projection, 1.0f, 1.0f, 1.0f, 100.0f);

    int failures = 0;
    for (int n = 0; n < ARRAYSIZE(cases); ++n)
    {
        IDirect3DStateBlock9* initial = NULL;
        CHECK(SUCCEEDED(device9->CreateStateBlock(D3DSBT_ALL, &initial)));
        states.ResetStates();
        states.SetRenderTarget(0, surface);
        states.Clear(D3DCLEAR_TARGET, kBackground, 1.0f, 0);
        device9->Clear(0, NULL, D3DCLEAR_TARGET, kBackground, 1.0f, 0);
        device9->BeginScene();

        Both d = { device9, &states };
        d.Render(D3DRS_CULLMODE, D3DCULL_NONE);
        d.Render(D3DRS_ZENABLE, FALSE);
        d.Render(D3DRS_LIGHTING, FALSE);
        for (int s = 0; s < 3; ++s)
        {
            device9->SetSamplerState(s, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            device9->SetSamplerState(s, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            device9->SetSamplerState(s, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
            device9->SetSamplerState(s, D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR);
            states.SetSamplerState(s, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            states.SetSamplerState(s, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            states.SetSamplerState(s, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
            states.SetSamplerState(s, D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR);
            d.Stage(s, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        }
        d.Transform(D3DTS_WORLD, world);
        d.Transform(D3DTS_VIEW, view);
        d.Transform(D3DTS_PROJECTION, projection);
        d.Fvf(kVertexFvf);
        if (cases[n].clip)
        {
            const float plane[4] = { 0.7f, 0.5f, 0.1f, 0.6f };
            device9->SetClipPlane(0, plane);
            CHECK(SUCCEEDED(states.SetClipPlane(0, plane)));
            d.Render(D3DRS_CLIPPLANEENABLE, 1);
        }
        g_operation = cases[n].operation;
        if (cases[n].set)
        {
            cases[n].set(d);
            d.Draw(D3DPT_TRIANGLELIST, kTriangles, g_mesh, sizeof(Vertex));
        }
        else
            Points(d, cases[n].points);
        device9->EndScene();
        CHECK(SUCCEEDED(device9->GetRenderTargetData(target9, read9)));
        context->CopyResource(read, target->Resource());

        D3DLOCKED_RECT a;
        D3D11_MAPPED_SUBRESOURCE b;
        CHECK(SUCCEEDED(read9->LockRect(&a, NULL, D3DLOCK_READONLY)));
        CHECK(SUCCEEDED(context->Map(read, 0, D3D11_MAP_READ, 0, &b)));
        int drawn = 0, different = 0, worst = 0;
        for (UINT y = 0; y < kSize; ++y)
            for (UINT x = 0; x < kSize; ++x)
            {
                const DWORD p = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(a.pBits) + y * a.Pitch)[x];
                const DWORD q = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(b.pData) + y * b.RowPitch)[x];
                if ((p & 0xffffff) != (kBackground & 0xffffff))
                    ++drawn;
                int difference = 0;
                for (int shift = 0; shift < 24; shift += 8)
                {
                    const int c = abs(static_cast<int>((p >> shift) & 0xff) - static_cast<int>((q >> shift) & 0xff));
                    if (c > difference)
                        difference = c;
                }
                if (difference > worst)
                    worst = difference;
                if (difference > 4)
                    ++different;
            }
        read9->UnlockRect();
        context->Unmap(read, 0);
        const bool failed = !drawn || different > drawn / 100;
        failures += failed;
        printf("%s %-28s %5d drawn, %5d differ, largest %d\n", failed ? "FAIL" : "  ok", cases[n].name, drawn,
               different, worst);

        initial->Apply();
        initial->Release();
    }
    printf("%d case(s), %d failure(s)\n", static_cast<int>(ARRAYSIZE(cases)), failures);
    states.Shutdown();
    return failures != 0;
}
