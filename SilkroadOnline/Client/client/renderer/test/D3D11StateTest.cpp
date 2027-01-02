// Standalone check of CD3D11StateMgr: draws with Direct3D 9 state settings into an off-screen target and
// reads pixels back. Not part of the client. From a shell with the VS build tools (toolchain\env.cmd):
//   cl /nologo /EHsc D3D11StateTest.cpp ..\CD3D11StateMgr.cpp ..\CD3D11Texture.cpp ..\CD3D11Buffer.cpp ..\CD3D11Surface.cpp ..\CD3D11VertexShader.cpp d3d11.lib d3dcompiler.lib
#include "../CD3D11StateMgr.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
static const UINT kSize = 64;

#define CHECK(condition) \
    do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); ++g_failures; } } while (0)
#define CHECK_PIXEL(x, y, expected) CheckPixel(__LINE__, x, y, expected)

struct Screen { float x, y, z, rhw; DWORD color; float u, v; };
struct Model { float x, y, z, nx, ny, nz, u, v; };

static ID3D11Device* g_device;
static ID3D11DeviceContext* g_context;
static ID3D11Texture2D* g_target;
static ID3D11Texture2D* g_staging;

// The pixel as 0x00RRGGBB.
static DWORD ReadPixel(UINT x, UINT y)
{
    g_context->CopyResource(g_staging, g_target);
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(g_context->Map(g_staging, 0, D3D11_MAP_READ, 0, &mapped)))
        return 0xffffffff;
    const BYTE* p = static_cast<const BYTE*>(mapped.pData) + y * mapped.RowPitch + x * 4;
    const DWORD result = (p[0] << 16) | (p[1] << 8) | p[2];     // R8G8B8A8
    g_context->Unmap(g_staging, 0);
    return result;
}

// Within 2 of each channel.
static void CheckPixel(int line, UINT x, UINT y, DWORD expected)
{
    const DWORD got = ReadPixel(x, y);
    for (int shift = 0; shift < 24; shift += 8)
    {
        const int difference = static_cast<int>((got >> shift) & 0xff) - static_cast<int>((expected >> shift) & 0xff);
        if (difference < -2 || difference > 2)
        {
            printf("FAIL line %d: pixel %06lx, expected %06lx\n", line, got, expected);
            ++g_failures;
            return;
        }
    }
}

static void Quad(Screen (&q)[4], float left, float top, float right, float bottom, DWORD color, float z = 0.5f)
{
    // Direct3D 9 screen coordinates: pixel centres are whole numbers, so edges sit at -0.5.
    const Screen v[4] = {
        { left - 0.5f, top - 0.5f, z, 1, color, 0, 0 }, { right - 0.5f, top - 0.5f, z, 1, color, 1, 0 },
        { right - 0.5f, bottom - 0.5f, z, 1, color, 1, 1 }, { left - 0.5f, bottom - 0.5f, z, 1, color, 0, 1 }
    };
    memcpy(q, v, sizeof(v));
}

static CD3D11Texture* Solid(DWORD texel)
{
    CD3D11Texture* texture = CD3D11Texture::Create(g_device, 4, 4, 1, D3DFMT_A8R8G8B8);
    D3DLOCKED_RECT locked;
    CHECK(SUCCEEDED(texture->Lock(&locked, NULL)));
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
            reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + y * locked.Pitch)[x] = texel;
    CHECK(SUCCEEDED(texture->Unlock()));
    return texture;
}

static void CheckTwoStreams(CD3D11StateMgr& states)
{
    const float positions[4][3] = { { -1, 1, 0 }, { 1, 1, 0 }, { 1, -1, 0 }, { -1, -1, 0 } };
    const D3DCOLOR colors[4] = { 0xff336699, 0xff336699, 0xff336699, 0xff336699 };
    const D3DVERTEXELEMENT9 declaration[] = {
        { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 1, 0, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        D3DDECL_END()
    };
    CD3D11Buffer* first = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(positions), 0);
    CD3D11Buffer* second = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(colors), 0);
    void* bytes = NULL;
    CHECK(SUCCEEDED(first->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, positions, sizeof(positions));
    first->Unlock();
    CHECK(SUCCEEDED(second->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, colors, sizeof(colors));
    second->Unlock();

    states.ResetStates();
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetRenderState(D3DRS_LIGHTING, FALSE);
    states.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    CHECK(SUCCEEDED(states.SetVertexDeclaration(declaration)));
    states.SetStreamSource(0, first, 0, 12);
    states.SetStreamSource(1, second, 0, 4);
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 32, 0x336699);
    states.SetStreamSource(0, NULL, 0, 0);
    states.SetStreamSource(1, NULL, 0, 0);
    first->Release();
    second->Release();
}

static void CheckDynamic(CD3D11StateMgr& states)
{
    CD3D11Buffer* ring = CD3D11Buffer::CreateVertexBuffer(g_device, 8 * sizeof(Screen), D3DUSAGE_DYNAMIC);
    states.ResetStates();
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    states.SetStreamSource(0, ring, 0, sizeof(Screen));
    const DWORD colors[3] = { 0xffff0000, 0xff00ff00, 0xff0000ff };
    for (int i = 0; i < 3; ++i)
    {
        // quads 0 and 1 fill the ring; the third starts over
        const UINT quad = i % 2;
        const DWORD flags = quad ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD;
        Screen q[4];
        Quad(q, 0, 0, 64, 64, colors[i]);
        void* bytes = NULL;
        CHECK(SUCCEEDED(ring->Lock(quad * sizeof(q), sizeof(q), &bytes, flags)));
        memcpy(bytes, q, sizeof(q));
        CHECK(SUCCEEDED(ring->Unlock()));
        CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, quad * 4, 2)));
        CHECK_PIXEL(32, 32, colors[i] & 0xffffff);
    }
    void* bytes = NULL;
    CHECK(ring->Lock(8 * sizeof(Screen), 4, &bytes, 0) == E_INVALIDARG);
    states.SetStreamSource(0, NULL, 0, 0);
    ring->Release();
}

// A static buffer is created on the GPU on its first bind, with all earlier writes; edits after that
// are uploaded by Unlock even while the same buffer stays bound.
static void CheckStaticUpdates(CD3D11StateMgr& states)
{
    CD3D11Buffer* buffer = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(Screen) * 4, 0);
    void* bytes = NULL;
    Screen q[4];
    Quad(q, 0, 0, 64, 64, 0xffff0000);
    CHECK(SUCCEEDED(buffer->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, q, sizeof(q));
    CHECK(SUCCEEDED(buffer->Unlock()));
    // A second write while still only in system memory.
    CHECK(SUCCEEDED(buffer->Lock(0, 0, &bytes, 0)));
    memset(bytes, 0, sizeof(Screen) * 4);
    memcpy(bytes, q, sizeof(q));
    CHECK(SUCCEEDED(buffer->Unlock()));

    states.ResetStates();
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    states.SetStreamSource(0, buffer, 0, sizeof(Screen));
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 32, 0xff0000);

    Quad(q, 0, 0, 64, 64, 0xff00ff00);
    CHECK(SUCCEEDED(buffer->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, q, sizeof(q));
    CHECK(SUCCEEDED(buffer->Unlock()));
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 32, 0x00ff00);

    states.SetStreamSource(0, NULL, 0, 0);
    buffer->Release();
}

// A recycled system-memory copy must not expose the previous buffer's bytes: a partial first write
// still zeroes the rest, and a buffer of another size in the same pool class can reuse it.
static void CheckStaticPoolReuse()
{
    void* bytes = NULL;
    CD3D11Buffer* dirty = CD3D11Buffer::CreateVertexBuffer(g_device, 64, 0);
    CHECK(dirty != NULL);
    CHECK(SUCCEEDED(dirty->Lock(0, 0, &bytes, 0)));
    memset(bytes, 0xa5, 64);
    CHECK(SUCCEEDED(dirty->Unlock()));
    dirty->Release();

    CD3D11Buffer* reused = CD3D11Buffer::CreateVertexBuffer(g_device, 32, 0);
    CHECK(reused != NULL);
    CHECK(SUCCEEDED(reused->Lock(0, 4, &bytes, 0)));
    const BYTE* b = static_cast<const BYTE*>(bytes);
    CHECK(b[4] == 0 && b[31] == 0);
    memset(bytes, 0x3c, 4);
    CHECK(SUCCEEDED(reused->Unlock()));
    reused->Release();
}

// A partial write after the buffer is realized uploads the full updated copy while preserving the
// bytes outside the locked range.
static void CheckStaticPartialUpload(CD3D11StateMgr& states)
{
    Screen vertices[8];
    Screen top[4], bottom[4];
    Quad(top, 0, 0, 64, 32, 0xffff0000);
    Quad(bottom, 0, 32, 64, 64, 0xffff0000);
    memcpy(vertices, top, sizeof(top));
    memcpy(vertices + 4, bottom, sizeof(bottom));

    CD3D11Buffer* buffer = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(vertices), 0);
    CHECK(buffer != NULL);
    if (!buffer)
        return;
    void* bytes = NULL;
    CHECK(SUCCEEDED(buffer->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, vertices, sizeof(vertices));
    CHECK(SUCCEEDED(buffer->Unlock()));

    states.ResetStates();
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    states.SetStreamSource(0, buffer, 0, sizeof(Screen));
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 16, 0xff0000);

    Screen green[4];
    Quad(green, 0, 32, 64, 64, 0xff00ff00);
    CHECK(SUCCEEDED(buffer->Lock(4 * sizeof(Screen), sizeof(green), &bytes, 0)));
    memcpy(bytes, green, sizeof(green));
    CHECK(SUCCEEDED(buffer->Unlock()));
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 4, 2)));
    CHECK_PIXEL(32, 48, 0x00ff00);
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 16, 0xff0000);

    states.SetStreamSource(0, NULL, 0, 0);
    buffer->Release();
}

// A released realized static buffer supplies the GPU resource for the next buffer of the same kind
// and length; reuse replaces the old contents, live buffers never share, and clearing the pool keeps
// live wrappers working.
static void CheckGpuBufferReuse(CD3D11StateMgr& states)
{
    states.ResetStates();
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);

    void* bytes = NULL;
    Screen q[4];
    CD3D11Buffer* first = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
    CHECK(first != NULL);
    if (!first)
        return;
    Quad(q, 0, 0, 64, 64, 0xffff0000);
    CHECK(SUCCEEDED(first->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, q, sizeof(q));
    CHECK(SUCCEEDED(first->Unlock()));
    states.SetStreamSource(0, first, 0, sizeof(Screen));
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 32, 0xff0000);
    ID3D11Buffer* firstResource = first->Resource();
    states.SetStreamSource(0, NULL, 0, 0);
    first->Release();

    CD3D11Buffer* reused = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
    CHECK(reused != NULL);
    if (reused)
    {
        Quad(q, 0, 0, 64, 64, 0xff00ff00);
        CHECK(SUCCEEDED(reused->Lock(0, 0, &bytes, 0)));
        memcpy(bytes, q, sizeof(q));
        CHECK(SUCCEEDED(reused->Unlock()));
        states.SetStreamSource(0, reused, 0, sizeof(Screen));
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
        CHECK_PIXEL(32, 32, 0x00ff00);
        CHECK(reused->Resource() == firstResource);

        CD3D11Buffer* live = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
        CHECK(live != NULL && live->Resource() != firstResource);
        if (live)
            live->Release();
        states.SetStreamSource(0, NULL, 0, 0);
        reused->Release();
    }

    const WORD indices[6] = { 0, 1, 2, 0, 2, 3 };
    CD3D11Buffer* index = CD3D11Buffer::CreateIndexBuffer(g_device, sizeof(q), 0, D3DFMT_INDEX16);
    CD3D11Buffer* vertex = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
    CHECK(index != NULL && vertex != NULL);
    if (index && vertex)
    {
        Quad(q, 0, 0, 64, 64, 0xff0000ff);
        CHECK(SUCCEEDED(vertex->Lock(0, 0, &bytes, 0)));
        memcpy(bytes, q, sizeof(q));
        CHECK(SUCCEEDED(vertex->Unlock()));
        CHECK(SUCCEEDED(index->Lock(0, sizeof(indices), &bytes, 0)));
        memcpy(bytes, indices, sizeof(indices));
        CHECK(SUCCEEDED(index->Unlock()));
        states.SetStreamSource(0, vertex, 0, sizeof(Screen));
        states.SetIndices(index);
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        CHECK(SUCCEEDED(states.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2)));
        CHECK_PIXEL(32, 32, 0x0000ff);
        ID3D11Buffer* indexResource = index->Resource();
        states.SetStreamSource(0, NULL, 0, 0);
        states.SetIndices(NULL);
        vertex->Release();
        index->Release();

        CD3D11Buffer* indexAgain = CD3D11Buffer::CreateIndexBuffer(g_device, sizeof(q), 0, D3DFMT_INDEX16);
        CHECK(indexAgain != NULL && indexAgain->Resource() == indexResource);
        if (indexAgain)
            indexAgain->Release();
        CD3D11Buffer* vertexAgain = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
        CHECK(vertexAgain != NULL && vertexAgain->Resource() != indexResource);
        if (vertexAgain)
            vertexAgain->Release();
    }

    // Clearing the pool drops pooled references only: a live buffer keeps rendering.
    CD3D11Buffer* kept = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
    CD3D11Buffer* pooled = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(q), 0);
    CHECK(kept != NULL && pooled != NULL);
    if (kept && pooled)
    {
        Quad(q, 0, 0, 64, 64, 0xffff0000);
        CHECK(SUCCEEDED(kept->Lock(0, 0, &bytes, 0)));
        memcpy(bytes, q, sizeof(q));
        CHECK(SUCCEEDED(kept->Unlock()));
        states.SetStreamSource(0, kept, 0, sizeof(Screen));
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
        CHECK_PIXEL(32, 32, 0xff0000);
        pooled->Resource();
        states.SetStreamSource(0, NULL, 0, 0);
        pooled->Release();
        pooled = NULL;
        CD3D11Buffer::ClearGpuPool();
        states.SetStreamSource(0, kept, 0, sizeof(Screen));
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
        CHECK_PIXEL(32, 32, 0xff0000);
        states.SetStreamSource(0, NULL, 0, 0);
    }
    if (kept)
        kept->Release();
    if (pooled)
        pooled->Release();
}

// A full-target quad of one colour, or of texture 0.
static void Fill(CD3D11StateMgr& states, DWORD color, bool textured)
{
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, textured ? D3DTOP_SELECTARG1 : D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    Screen q[4];
    Quad(q, 0, 0, 64, 64, color);
    CHECK(SUCCEEDED(states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen))));
}

// An empty texture is only created on the GPU on first use; a Lock/fill/Unlock before that
// uploads the last copy once instead, and an edit after the first view still reaches the GPU.
static void CheckEmptyTexture(CD3D11StateMgr& states)
{
    CD3D11Texture* texture = CD3D11Texture::Create(g_device, 4, 4, 1, D3DFMT_A8R8G8B8);
    CHECK(texture != NULL);
    states.ResetStates();
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    states.Clear(D3DCLEAR_TARGET, 0xffffffff, 1.0f, 0);
    states.SetTexture(0, texture);
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(32, 32, 0x000000);

    D3DLOCKED_RECT locked;
    CHECK(SUCCEEDED(texture->Lock(&locked, NULL)));
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
            reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + y * locked.Pitch)[x] = 0xff00ff00;
    CHECK(SUCCEEDED(texture->Unlock()));
    states.Clear(D3DCLEAR_TARGET, 0xffffffff, 1.0f, 0);
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(32, 32, 0x00ff00);
    states.SetTexture(0, NULL);
    texture->Release();

    // Two edits while still only in system memory: the first use uploads the last copy.
    CD3D11Texture* filled = CD3D11Texture::Create(g_device, 4, 4, 1, D3DFMT_A8R8G8B8);
    CHECK(filled != NULL);
    for (int pass = 0; pass < 2; ++pass)
    {
        CHECK(SUCCEEDED(filled->Lock(&locked, NULL)));
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + y * locked.Pitch)[x] =
                    pass ? 0xff0000ff : 0xff00ff00;
        CHECK(SUCCEEDED(filled->Unlock()));
    }
    states.Clear(D3DCLEAR_TARGET, 0xffffffff, 1.0f, 0);
    states.SetTexture(0, filled);
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(32, 32, 0x0000ff);
    states.SetTexture(0, NULL);
    filled->Release();
}

static void CheckTargets(CD3D11StateMgr& states)
{
    states.ResetStates();
    CD3D11Texture* offscreen = CD3D11Texture::CreateRenderTarget(g_device, 32, 32, D3DFMT_A8R8G8B8);
    CD3D11Surface* surface = CD3D11Surface::OfTexture(offscreen);
    CD3D11Surface* depth = CD3D11Surface::CreateDepth(g_device, 32, 32, D3DFMT_D16);
    CHECK(offscreen && surface && depth);

    // Save the targets, draw into the texture, restore, draw the texture.
    CD3D11Surface* saved = NULL;
    CD3D11Surface* savedDepth = NULL;
    CHECK(SUCCEEDED(states.GetRenderTarget(0, &saved)));
    CHECK(SUCCEEDED(states.GetDepthStencilSurface(&savedDepth)));
    CHECK(SUCCEEDED(states.SetRenderTarget(0, surface)));
    CHECK(SUCCEEDED(states.SetDepthStencilSurface(depth)));
    states.Clear(D3DCLEAR_TARGET, 0xff203040, 1.0f, 0);
    CHECK(SUCCEEDED(states.SetRenderTarget(0, saved)));
    CHECK(SUCCEEDED(states.SetDepthStencilSurface(savedDepth)));
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    states.SetTexture(0, offscreen);
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(48, 48, 0x203040);

    // Copy the screen into a lockable texture, scaled down, as screenshots and shadows do.
    states.SetTexture(0, NULL);
    Fill(states, 0xff804020, false);
    CD3D11Texture* copy = CD3D11Texture::Create(g_device, 16, 16, 1, D3DFMT_A8R8G8B8);
    CD3D11Surface* copySurface = CD3D11Surface::OfTexture(copy);
    const RECT part = { 4, 4, 12, 12 };
    CHECK(SUCCEEDED(states.CopySurface(copySurface, &part, saved, NULL, true)));
    D3DLOCKED_RECT locked;
    CHECK(SUCCEEDED(copy->Lock(&locked, NULL)));
    const DWORD* inside = reinterpret_cast<const DWORD*>(static_cast<BYTE*>(locked.pBits) + 8 * locked.Pitch);
    CHECK(inside[8] == 0xff804020);
    CHECK(inside[0] == 0);
    copy->Unlock();

    // Target to target, after which the caller's states still apply.
    CHECK(SUCCEEDED(states.CopySurface(surface, NULL, saved, NULL, false)));
    states.SetTexture(0, offscreen);
    states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(32, 32, 0x804020);

    states.SetTexture(0, NULL);
    saved->Release();
    savedDepth->Release();
    copySurface->Release();
    copy->Release();
    surface->Release();
    depth->Release();
    offscreen->Release();
}

static void CheckTextures(CD3D11StateMgr& states)
{
    // magic and header of a 2 x 2 A8R8G8B8 image, then room for six faces
    DWORD file[32 + 24] = { 0x20534444, 124, 0, 2, 2 };
    file[1 + 19] = 0x41;
    file[1 + 21] = 32;
    file[1 + 22] = 0xff0000;
    file[1 + 23] = 0x00ff00;
    file[1 + 24] = 0x0000ff;
    file[1 + 25] = 0xff000000;
    const DWORD texels[4] = { 0xff000000, 0xff404040, 0xff808080, 0xffc0c0c0 };
    for (int i = 0; i < 24; ++i)
        file[32 + i] = texels[i % 4];

    // The second mip level is the average of the four texels.
    CD3D11Texture* mipped = CD3D11Texture::CreateFromDDS(g_device, file, 128 + 16, true);
    CHECK(mipped != NULL);
    D3D11_TEXTURE2D_DESC desc;
    mipped->Resource()->GetDesc(&desc);
    CHECK(desc.MipLevels == 2);
    states.ResetStates();
    states.SetTexture(0, mipped);
    states.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
    const float bias = 8.0f;
    states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&bias));
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(32, 32, 0x606060);
    states.SetTexture(0, NULL);
    mipped->Release();

    // Two supplied mip levels without generation go through CreateTexture2D's initial data.
    DWORD suppliedFile[32 + 20] = { 0x20534444, 124, 0, 4, 4 };
    suppliedFile[7] = 2;
    suppliedFile[1 + 19] = 0x41;
    suppliedFile[1 + 21] = 32;
    suppliedFile[1 + 22] = 0xff0000;
    suppliedFile[1 + 23] = 0x00ff00;
    suppliedFile[1 + 24] = 0x0000ff;
    suppliedFile[1 + 25] = 0xff000000;
    for (int i = 0; i < 16; ++i)
        suppliedFile[32 + i] = 0xff202020;
    for (int i = 0; i < 4; ++i)
        suppliedFile[32 + 16 + i] = 0xffa0a0a0;
    CD3D11Texture* supplied = CD3D11Texture::CreateFromDDS(g_device, suppliedFile, 128 + 80);
    CHECK(supplied != NULL);
    if (supplied)
    {
        supplied->Resource()->GetDesc(&desc);
        CHECK(desc.MipLevels == 2);
        states.ResetStates();
        states.SetTexture(0, supplied);
        states.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&bias));
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xa0a0a0);
        const DWORD noBias = 0;
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, noBias);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x202020);
        states.SetTexture(0, NULL);
        supplied->Release();
    }
    CHECK(CD3D11Texture::CreateFromDDS(g_device, suppliedFile, 128 + 64) == NULL);

    // A single-level DXT1 image with a full chain becomes A8R8G8B8: the right half black, the
    // left red, so level 1 (4 x 4) keeps the halves and level 3 is their average. DXT2 loads.
    DWORD dxt[32 + 8] = { 0x20534444, 124, 0, 8, 8 };
    dxt[1 + 19] = 4;
    dxt[1 + 20] = D3DFMT_DXT1;
    for (int block = 0; block < 4; ++block)
    {
        dxt[32 + 2 * block] = block & 1 ? 0x00000000 : 0xf800f800;
        dxt[32 + 2 * block + 1] = 0;
    }
    CD3D11Texture* chain = CD3D11Texture::CreateFromDDS(g_device, dxt, 128 + 32, true);
    CHECK(chain != NULL && chain->Format() == D3DFMT_A8R8G8B8);
    states.ResetStates();
    states.SetTexture(0, chain);
    states.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
    states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&bias));
    Fill(states, 0xffffffff, true);
    CHECK_PIXEL(32, 32, 0x800000);
    states.SetTexture(0, NULL);
    chain->Release();
    // A raw DXT texture keeps its blocks: the first Lock reads the top level back, and Unlock
    // uploads an edited block.
    CD3D11Texture* compressed = CD3D11Texture::CreateFromDDS(g_device, dxt, 128 + 32);
    CHECK(compressed != NULL && compressed->Format() == D3DFMT_DXT1);
    if (compressed)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(compressed->Lock(&locked, NULL)));
        const BYTE* blocks = reinterpret_cast<const BYTE*>(&dxt[32]);
        CHECK(memcmp(locked.pBits, blocks, 16) == 0);
        CHECK(memcmp(static_cast<const BYTE*>(locked.pBits) + locked.Pitch, blocks + 16, 16) == 0);
        for (int row = 0; row < 2; ++row)
        {
            DWORD* rowBlocks = reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + row * locked.Pitch);
            for (int block = 0; block < 2; ++block)
            {
                rowBlocks[2 * block] = 0x07e007e0;      // c0 = c1 = green
                rowBlocks[2 * block + 1] = 0;           // all four texels use c0
            }
        }
        CHECK(SUCCEEDED(compressed->Unlock()));
        states.ResetStates();
        states.SetTexture(0, compressed);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x00ff00);
        states.SetTexture(0, NULL);
        compressed->Release();
    }

    dxt[1 + 20] = D3DFMT_DXT2;
    CD3D11Texture* premultiplied = CD3D11Texture::CreateFromDDS(g_device, dxt, 128 + 32);
    CHECK(premultiplied == NULL);                       // four 16-byte blocks need 64 bytes
    DWORD dx2[32 + 16] = {};
    memcpy(dx2, dxt, 128);
    premultiplied = CD3D11Texture::CreateFromDDS(g_device, dx2, sizeof(dx2));
    CHECK(premultiplied != NULL && premultiplied->Format() == D3DFMT_DXT2);
    if (premultiplied)
        premultiplied->Release();

    // DXT1 three-colour mode: index 3 is transparent black, the others opaque.
    DWORD dxt1Three[32 + 8] = { 0x20534444, 124, 0, 8, 8 };
    dxt1Three[1 + 19] = 4;
    dxt1Three[1 + 20] = D3DFMT_DXT1;
    for (int block = 0; block < 4; ++block)
    {
        dxt1Three[32 + 2 * block] = 0xf8000000;         // c0 black, c1 red
        dxt1Three[32 + 2 * block + 1] = 0xe4e4e4e4;     // indices 0, 1, 2, 3 per row
    }
    CD3D11Texture* three = CD3D11Texture::CreateFromDDS(g_device, dxt1Three, sizeof(dxt1Three), true);
    CHECK(three != NULL && three->Format() == D3DFMT_A8R8G8B8);
    if (three)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(three->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0xff000000);
        CHECK(row[1] == 0xffff0000);
        CHECK(row[2] == 0xff7f0000);
        CHECK(row[3] == 0x00000000);
        CHECK(row[4] == 0xff000000);
        three->Unlock();
        three->Release();
    }

    // DXT3: alpha nibbles scale by 17; the four colour indices cycle the 2/3 palette.
    DWORD dxt3[32 + 16] = { 0x20534444, 124, 0, 8, 8 };
    dxt3[1 + 19] = 4;
    dxt3[1 + 20] = D3DFMT_DXT3;
    for (int block = 0; block < 4; ++block)
    {
        BYTE* b = reinterpret_cast<BYTE*>(&dxt3[32]) + block * 16;
        for (int i = 0; i < 8; ++i)
            b[i] = static_cast<BYTE>((2 * i) | ((2 * i + 1) << 4));
        b[8] = 0x00; b[9] = 0xf8;                       // c0 red
        b[10] = 0x1f; b[11] = 0x00;                     // c1 blue
        b[12] = b[13] = b[14] = b[15] = 0xe4;
    }
    CD3D11Texture* dxt3Tex = CD3D11Texture::CreateFromDDS(g_device, dxt3, sizeof(dxt3), true);
    CHECK(dxt3Tex != NULL && dxt3Tex->Format() == D3DFMT_A8R8G8B8);
    if (dxt3Tex)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(dxt3Tex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0x00ff0000);
        CHECK(row[1] == 0x110000ff);
        CHECK(row[2] == 0x22aa0055);
        CHECK(row[3] == 0x335500aa);
        row += locked.Pitch / sizeof(DWORD);
        CHECK(row[0] == 0x44ff0000);
        CHECK(row[3] == 0x775500aa);
        dxt3Tex->Unlock();
        dxt3Tex->Release();
    }

    // DXT2 decodes like DXT3 on the full-chain path.
    dxt3[1 + 20] = D3DFMT_DXT2;
    CD3D11Texture* dxt2Tex = CD3D11Texture::CreateFromDDS(g_device, dxt3, sizeof(dxt3), true);
    CHECK(dxt2Tex != NULL && dxt2Tex->Format() == D3DFMT_A8R8G8B8);
    if (dxt2Tex)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(dxt2Tex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0x00ff0000);
        CHECK(row[1] == 0x110000ff);
        dxt2Tex->Unlock();
        dxt2Tex->Release();
    }

    // 5 x 5 DXT1 rounds up to 8 x 8: the four blocks are red, green, blue and white. Stretch samples
    // the partial edge blocks at the far corners, checking their decoded texels.
    DWORD dxt1Edge[32 + 8] = { 0x20534444, 124, 0, 5, 5 };
    dxt1Edge[1 + 19] = 4;
    dxt1Edge[1 + 20] = D3DFMT_DXT1;
    const DWORD edgeColors[4] = { 0x0000f800, 0x000007e0, 0x0000001f, 0x0000ffff };
    for (int block = 0; block < 4; ++block)
    {
        dxt1Edge[32 + 2 * block] = edgeColors[block];
        dxt1Edge[32 + 2 * block + 1] = 0;
    }
    CD3D11Texture* dxt1EdgeTex = CD3D11Texture::CreateFromDDS(g_device, dxt1Edge, sizeof(dxt1Edge), true);
    CHECK(dxt1EdgeTex != NULL && dxt1EdgeTex->Format() == D3DFMT_A8R8G8B8);
    if (dxt1EdgeTex)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(dxt1EdgeTex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0xffff0000);
        CHECK(row[7] == 0xff00ff00);
        row = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(locked.pBits) + 7 * locked.Pitch);
        CHECK(row[0] == 0xff0000ff);
        CHECK(row[7] == 0xffffffff);
        dxt1EdgeTex->Unlock();
        dxt1EdgeTex->Release();
    }

    // A 5 x 5 DXT1 with two stored mip levels still rounds up to 8 x 8 and rebuilds a full chain
    // from the stretched top level (Niya Remains has 248 x 256 DXT1 ruin textures with 9 levels).
    DWORD dxt1NpotMipped[32 + 12] = { 0x20534444, 124, 0, 5, 5 };
    dxt1NpotMipped[7] = 2;
    dxt1NpotMipped[1 + 19] = 4;
    dxt1NpotMipped[1 + 20] = D3DFMT_DXT1;
    for (int block = 0; block < 4; ++block)
    {
        dxt1NpotMipped[32 + 2 * block] = edgeColors[block];
        dxt1NpotMipped[32 + 2 * block + 1] = 0;
    }
    dxt1NpotMipped[32 + 8] = 0x0000f800;      // stored level 1 is discarded
    dxt1NpotMipped[32 + 9] = 0;
    CD3D11Texture* dxt1NpotMippedTex = CD3D11Texture::CreateFromDDS(g_device, dxt1NpotMipped,
                                                                   sizeof(dxt1NpotMipped), true);
    CHECK(dxt1NpotMippedTex != NULL && dxt1NpotMippedTex->Format() == D3DFMT_A8R8G8B8);
    CHECK(dxt1NpotMippedTex && dxt1NpotMippedTex->Width() == 8 && dxt1NpotMippedTex->Height() == 8);
    CHECK(dxt1NpotMippedTex && dxt1NpotMippedTex->GetLevelCount() == 4);
    if (dxt1NpotMippedTex)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(dxt1NpotMippedTex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0xffff0000);
        CHECK(row[7] == 0xff00ff00);
        row = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(locked.pBits) + 7 * locked.Pitch);
        CHECK(row[0] == 0xff0000ff);
        CHECK(row[7] == 0xffffffff);
        dxt1NpotMippedTex->Unlock();
        dxt1NpotMippedTex->Release();
    }

    // 5 x 5 DXT3 with the same colours and alpha nibbles 1, 2, 3, 4 in the four blocks checks the
    // partial alpha edge blocks too.
    DWORD dxt3Edge[32 + 16] = { 0x20534444, 124, 0, 5, 5 };
    dxt3Edge[1 + 19] = 4;
    dxt3Edge[1 + 20] = D3DFMT_DXT3;
    for (int block = 0; block < 4; ++block)
    {
        BYTE* b = reinterpret_cast<BYTE*>(&dxt3Edge[32]) + block * 16;
        const BYTE alpha = static_cast<BYTE>((block + 1) * 17);
        memset(b, alpha, 8);
        WORD color0 = static_cast<WORD>(edgeColors[block]);
        memcpy(b + 8, &color0, 2);
        memset(b + 10, 0, 6);
    }
    CD3D11Texture* dxt3EdgeTex = CD3D11Texture::CreateFromDDS(g_device, dxt3Edge, sizeof(dxt3Edge), true);
    CHECK(dxt3EdgeTex != NULL && dxt3EdgeTex->Format() == D3DFMT_A8R8G8B8);
    if (dxt3EdgeTex)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(dxt3EdgeTex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0x11ff0000);
        CHECK(row[7] == 0x2200ff00);
        row = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(locked.pBits) + 7 * locked.Pitch);
        CHECK(row[0] == 0x330000ff);
        CHECK(row[7] == 0x44ffffff);
        dxt3EdgeTex->Unlock();
        dxt3EdgeTex->Release();
    }

    // DXT5: the 3-bit alpha indices select the 8-entry ramp (255 -> 0 here).
    DWORD dxt5[32 + 16] = { 0x20534444, 124, 0, 8, 8 };
    dxt5[1 + 19] = 4;
    dxt5[1 + 20] = D3DFMT_DXT5;
    for (int block = 0; block < 4; ++block)
    {
        BYTE* b = reinterpret_cast<BYTE*>(&dxt5[32]) + block * 16;
        b[0] = 255; b[1] = 0;
        unsigned __int64 indices = 0;
        for (int i = 0; i < 16; ++i)
            indices |= static_cast<unsigned __int64>(i % 8) << (3 * i);
        memcpy(b + 2, &indices, 6);
        b[8] = 0xe0; b[9] = 0x07;                       // c0 green
        b[10] = 0x00; b[11] = 0x00;                     // c1 black
        b[12] = b[13] = b[14] = b[15] = 0xe4;
    }
    CD3D11Texture* dxt5Tex = CD3D11Texture::CreateFromDDS(g_device, dxt5, sizeof(dxt5), true);
    CHECK(dxt5Tex != NULL && dxt5Tex->Format() == D3DFMT_A8R8G8B8);
    if (dxt5Tex)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(dxt5Tex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0xff00ff00);
        CHECK(row[1] == 0x00000000);
        CHECK(row[2] == 0xda00aa00);
        CHECK(row[3] == 0xb6005500);
        row += locked.Pitch / sizeof(DWORD);
        CHECK(row[0] == 0x9100ff00);
        CHECK(row[1] == 0x6d000000);
        CHECK(row[2] == 0x4800aa00);
        CHECK(row[3] == 0x24005500);
        dxt5Tex->Unlock();
        dxt5Tex->Release();
    }

    // A 16 x 16 DXT1 chain after the 8 x 8 ones grows the shared decode buffer; every block is
    // opaque red with index 0 selected for all texels.
    DWORD dxtGrow[32 + 32] = { 0x20534444, 124, 0, 16, 16 };
    dxtGrow[1 + 19] = 4;
    dxtGrow[1 + 20] = D3DFMT_DXT1;
    for (int block = 0; block < 16; ++block)
    {
        dxtGrow[32 + 2 * block] = 0x0000f800;           // c0 red, c1 black (4-colour mode)
        dxtGrow[32 + 2 * block + 1] = 0;
    }
    CD3D11Texture* grown = CD3D11Texture::CreateFromDDS(g_device, dxtGrow, sizeof(dxtGrow), true);
    CHECK(grown != NULL && grown->Format() == D3DFMT_A8R8G8B8);
    if (grown)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(grown->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0xffff0000);
        CHECK(row[15] == 0xffff0000);
        row = reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(locked.pBits) + 15 * locked.Pitch);
        CHECK(row[0] == 0xffff0000);
        CHECK(row[15] == 0xffff0000);
        grown->Unlock();
        grown->Release();
    }

    // A 2 x 2 R5G6B5 image keeps its 16-bit format and raw texels; D3D11 samples the 5/6-bit
    // channels directly (5-bit 3 -> 25, 6-bit 15 -> 61, matching Channel()'s rounding).
    DWORD rgb16[32 + 2] = { 0x20534444, 124, 0, 2, 2 };
    rgb16[1 + 19] = 0x40;
    rgb16[1 + 21] = 16;
    rgb16[1 + 22] = 0xf800;
    rgb16[1 + 23] = 0x07e0;
    rgb16[1 + 24] = 0x001f;
    rgb16[32] = 0x1800 | (0x01e0 << 16);
    rgb16[33] = 0x0003 | (0xffff << 16);
    CD3D11Texture* rgb = CD3D11Texture::CreateFromDDS(g_device, rgb16, 128 + 8);
    CHECK(rgb != NULL && rgb->Format() == D3DFMT_R5G6B5);
    if (rgb)
    {
        D3DSURFACE_DESC surface;
        CHECK(SUCCEEDED(rgb->GetLevelDesc(0, &surface)));
        CHECK(surface.Format == D3DFMT_R5G6B5 && surface.Width == 2 && surface.Height == 2);
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(rgb->Lock(&locked, NULL)));
        CHECK(locked.Pitch == 4);
        WORD* row0 = reinterpret_cast<WORD*>(locked.pBits);
        const WORD* row1 = reinterpret_cast<const WORD*>(
            static_cast<const BYTE*>(locked.pBits) + locked.Pitch);
        CHECK(row0[0] == 0x1800);
        CHECK(row0[1] == 0x01e0);
        CHECK(row1[0] == 0x0003);
        CHECK(row1[1] == 0xffff);
        CHECK(SUCCEEDED(rgb->Unlock()));
        states.ResetStates();
        states.SetTexture(0, rgb);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(16, 16, 0x190000);
        // A loaded texture's first Lock reads the top level back; its Unlock uploads edits.
        CHECK(SUCCEEDED(rgb->Lock(&locked, NULL)));
        row0 = reinterpret_cast<WORD*>(locked.pBits);
        row0[0] = 0xf800;
        CHECK(SUCCEEDED(rgb->Unlock()));
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(16, 16, 0xff0000);
        states.SetTexture(0, NULL);
        rgb->Release();
    }

    // A single-level R5G6B5 image whose full chain has to be generated still expands to
    // X8R8G8B8, preserving the old D3DX-compatible chain.
    CD3D11Texture* rgbChain = CD3D11Texture::CreateFromDDS(g_device, rgb16, 128 + 8, true);
    CHECK(rgbChain != NULL && rgbChain->Format() == D3DFMT_X8R8G8B8);
    CHECK(rgbChain && rgbChain->GetLevelCount() == 2);
    if (rgbChain)
    {
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(rgbChain->Lock(&locked, NULL)));
        const DWORD* row0 = reinterpret_cast<const DWORD*>(locked.pBits);
        const DWORD* row1 = reinterpret_cast<const DWORD*>(
            static_cast<const BYTE*>(locked.pBits) + locked.Pitch);
        CHECK(row0[0] == 0xff190000);
        CHECK(row0[1] == 0xff003d00);
        CHECK(row1[0] == 0xff000019);
        CHECK(row1[1] == 0xffffffff);
        rgbChain->Unlock();
        rgbChain->Release();
    }

    // An 8-bit palettized (P8) DDS expands through its RGBA palette to X8R8G8B8; stored mips
    // decode with the same palette and the palette alpha byte is ignored, as D3DX does.
    DWORD p8[32 + 256 + 16 + 4] = {};
    p8[0] = 0x20534444; p8[1] = 124; p8[3] = 4; p8[4] = 4;
    p8[7] = 2;
    p8[1 + 19] = 0x20;                       // DDPF_PALETTEINDEXED8
    p8[1 + 21] = 8;
    BYTE* p8Palette = reinterpret_cast<BYTE*>(p8 + 32);
    const BYTE p8Entries[3][4] = {
        { 0x10, 0x20, 0x30, 0x40 }, { 0x50, 0x60, 0x70, 0x80 }, { 0x90, 0xa0, 0xb0, 0xc0 }
    };
    for (int i = 0; i < 3; ++i)
        memcpy(p8Palette + i * 4, p8Entries[i], 4);
    BYTE* p8Top = p8Palette + 256 * 4;
    for (int i = 0; i < 16; ++i)
        p8Top[i] = static_cast<BYTE>(i == 0 ? 2 : 0);
    BYTE* p8Mip = p8Top + 16;
    for (int i = 0; i < 4; ++i)
        p8Mip[i] = 1;
    CD3D11Texture* p8Tex = CD3D11Texture::CreateFromDDS(g_device, p8, sizeof(p8));
    CHECK(p8Tex != NULL && p8Tex->Format() == D3DFMT_X8R8G8B8);
    if (p8Tex)
    {
        p8Tex->Resource()->GetDesc(&desc);
        CHECK(desc.MipLevels == 2);
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(p8Tex->Lock(&locked, NULL)));
        const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
        CHECK(row[0] == 0xff90a0b0);
        CHECK(row[1] == 0xff102030);
        CHECK(SUCCEEDED(p8Tex->Unlock()));
        states.ResetStates();
        states.SetTexture(0, p8Tex);
        states.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
        const float noBias = 0.0f;
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&noBias));
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x102030);
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&bias));
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x506070);
        states.SetTexture(0, NULL);
        p8Tex->Release();
    }
    CHECK(CD3D11Texture::CreateFromDDS(g_device, p8, 128 + 1024 - 1) == NULL);
    CHECK(CD3D11Texture::CreateFromDDS(g_device, p8, 128 + 1024 + 16 + 3) == NULL);

    // A single-level P8 image with fullMipChain becomes X8R8G8B8 and generates the chain without
    // the immediate context (the worker loader path).
    p8[7] = 1;
    CD3D11Texture* p8Chain = CD3D11Texture::CreateFromDDS(g_device, p8, 128 + 1024 + 16, true, false);
    CHECK(p8Chain != NULL && p8Chain->Format() == D3DFMT_X8R8G8B8);
    CHECK(p8Chain && p8Chain->GetLevelCount() == 3);
    if (p8Chain)
    {
        states.ResetStates();
        states.SetTexture(0, p8Chain);
        states.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&bias));
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x182838);
        states.SetTexture(0, NULL);
        p8Chain->Release();
    }

    file[1 + 27] = 0x200 | 0xfc00;          // cube map
    CD3D11Texture* cube = CD3D11Texture::CreateFromDDS(g_device, file, 128 + 6 * 16);
    CHECK(cube != NULL && !cube->Is2D());
    CHECK(states.SetTexture(0, cube) == E_NOTIMPL);
    D3DLOCKED_RECT rejected;
    CHECK(cube && cube->Lock(&rejected, NULL) == E_UNEXPECTED);
    CHECK(CD3D11Texture::CreateFromDDS(g_device, file, 128 + 6 * 16 - 1) == NULL);
    if (cube)
        cube->Release();

    file[1 + 27] = 0x200000;                // volume, two slices
    file[1 + 5] = 2;
    CD3D11Texture* volume = CD3D11Texture::CreateFromDDS(g_device, file, 128 + 2 * 16);
    CHECK(volume != NULL && !volume->Is2D() && volume->View() != NULL);
    CHECK(volume && volume->Lock(&rejected, NULL) == E_UNEXPECTED);
    if (volume)
        volume->Release();
}

// Two loads of the same packed record share one immutable GPU texture. Each wrapper keeps its own
// LOD view; a Lock/Unlock copy detaches the edited texture so other holders and the cache keep the
// original contents.
static void CheckSharedTextures(CD3D11StateMgr& states)
{
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    const float noBias = 0.0f, bias = 8.0f;

    DWORD file[32 + 16] = { 0x20534444, 124, 0, 4, 4 };
    file[1 + 19] = 0x41;
    file[1 + 21] = 32;
    file[1 + 22] = 0x00ff0000;
    file[1 + 23] = 0x0000ff00;
    file[1 + 24] = 0x000000ff;
    file[1 + 25] = 0xff000000;
    for (int i = 0; i < 16; ++i)
        file[32 + i] = 0xffff0000;
    const CD3D11TextureShareKey key = { &file, "shared/red", 0 };
    CD3D11Texture* first = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), false, true, &key);
    CD3D11Texture* second = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), false, true, &key);
    CHECK(first != NULL && second != NULL);
    if (first && second)
    {
        CHECK(first->Resource() == second->Resource());
        states.ResetStates();
        states.SetViewport(viewport);
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        states.SetTexture(0, first);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xff0000);
        states.SetTexture(0, second);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xff0000);

        // A different record, offset or creation flag is a different texture.
        const CD3D11TextureShareKey otherPath = { &file, "shared/red2", 0 };
        const CD3D11TextureShareKey otherOffset = { &file, "shared/red", 4 };
        CD3D11Texture* unique = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), false, true,
                                                              &otherPath);
        CD3D11Texture* offset = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), false, true,
                                                              &otherOffset);
        CD3D11Texture* chained = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), true, true, &key);
        CHECK(unique != NULL && unique->Resource() != first->Resource());
        CHECK(offset != NULL && offset->Resource() != first->Resource());
        CHECK(chained != NULL && chained->Resource() != first->Resource());
        CHECK(chained && chained->GetLevelCount() == 3);

        // Editing the first wrapper detaches it; the other wrapper and the cache keep red.
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(first->Lock(&locked, NULL)));
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + y * locked.Pitch)[x] = 0xff00ff00;
        CHECK(SUCCEEDED(first->Unlock()));
        CHECK(first->Resource() != second->Resource());
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        states.SetTexture(0, first);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x00ff00);
        states.SetTexture(0, second);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xff0000);
        // A later load of the record still returns the unedited cached texture.
        CD3D11Texture* third = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), false, true, &key);
        CHECK(third != NULL && third->Resource() == second->Resource());
        // The reader sees its own original top level; its Unlock detaches without corrupting the cache.
        if (third)
        {
            CHECK(SUCCEEDED(third->Lock(&locked, NULL)));
            const DWORD* row = reinterpret_cast<const DWORD*>(locked.pBits);
            CHECK(row[0] == 0xffff0000);
            CHECK(SUCCEEDED(third->Unlock()));
            CHECK(third->Resource() != second->Resource());
            states.SetTexture(0, third);
            Fill(states, 0xffffffff, true);
            CHECK_PIXEL(32, 32, 0xff0000);
            third->Release();
        }
        states.SetTexture(0, NULL);
        first->Release();
        unique->Release();
        offset->Release();
        chained->Release();

        // Clearing the cache drops only its reference: a live wrapper still works, while a new
        // load creates a fresh texture.
        CD3D11Texture::ClearSharedCache();
        CD3D11Texture* fresh = CD3D11Texture::CreateFromDDS(g_device, file, sizeof(file), false, true, &key);
        CHECK(fresh != NULL && fresh->Resource() != second->Resource());
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        states.SetTexture(0, second);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xff0000);
        states.SetTexture(0, NULL);
        if (fresh)
            fresh->Release();
        second->Release();
    }

    // A texture over the per-entry byte cap is never shared.
    static DWORD big[32 + 512 * 512];
    memset(big, 0, sizeof(big));
    big[0] = 0x20534444;
    big[1] = 124;
    big[3] = 512;
    big[4] = 512;
    big[1 + 19] = 0x41;
    big[1 + 21] = 32;
    big[1 + 22] = 0x00ff0000;
    big[1 + 23] = 0x0000ff00;
    big[1 + 24] = 0x000000ff;
    big[1 + 25] = 0xff000000;
    const CD3D11TextureShareKey bigKey = { &big, "shared/over-cap", 0 };
    CD3D11Texture* bigFirst = CD3D11Texture::CreateFromDDS(g_device, big, sizeof(big), false, true, &bigKey);
    CD3D11Texture* bigSecond = CD3D11Texture::CreateFromDDS(g_device, big, sizeof(big), false, true, &bigKey);
    CHECK(bigFirst != NULL && bigSecond != NULL);
    if (bigFirst && bigSecond)
        CHECK(bigFirst->Resource() != bigSecond->Resource());
    if (bigFirst)
        bigFirst->Release();
    if (bigSecond)
        bigSecond->Release();

    // LOD is per wrapper: lowering one view does not change the other wrapper sharing the texture.
    DWORD mips[32 + 20] = { 0x20534444, 124, 0, 4, 4 };
    mips[7] = 2;
    mips[1 + 19] = 0x41;
    mips[1 + 21] = 32;
    mips[1 + 22] = 0x00ff0000;
    mips[1 + 23] = 0x0000ff00;
    mips[1 + 24] = 0x000000ff;
    mips[1 + 25] = 0xff000000;
    for (int i = 0; i < 16; ++i)
        mips[32 + i] = 0xff202020;
    for (int i = 0; i < 4; ++i)
        mips[32 + 16 + i] = 0xffa0a0a0;
    const CD3D11TextureShareKey mipKey = { &mips, "shared/mips", 0 };
    CD3D11Texture* top = CD3D11Texture::CreateFromDDS(g_device, mips, sizeof(mips), false, true, &mipKey);
    CD3D11Texture* low = CD3D11Texture::CreateFromDDS(g_device, mips, sizeof(mips), false, true, &mipKey);
    CHECK(top != NULL && low != NULL);
    if (top && low)
    {
        CHECK(top->Resource() == low->Resource());
        states.ResetStates();
        states.SetViewport(viewport);
        states.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&noBias));
        states.SetTexture(0, top);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x202020);
        CHECK(low->SetLOD(1) == 0);
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        states.SetTexture(0, low);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xa0a0a0);
        states.SetTexture(0, top);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x202020);
        CHECK(top->Resource() == low->Resource());
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&bias));
        states.SetTexture(0, top);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0xa0a0a0);
        CHECK(low->SetLOD(0) == 1);
        states.SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *reinterpret_cast<const DWORD*>(&noBias));
        states.Clear(D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        states.SetTexture(0, low);
        Fill(states, 0xffffffff, true);
        CHECK_PIXEL(32, 32, 0x202020);
        states.SetTexture(0, NULL);
        top->Release();
        low->Release();
    }
}

int main()
{
    D3D_FEATURE_LEVEL level;
    if (FAILED(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION,
                                 &g_device, &level, &g_context)))
    {
        printf("no D3D11 device\n");
        return 1;
    }
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = desc.Height = kSize;
    desc.MipLevels = desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11RenderTargetView* view = NULL;
    CHECK(SUCCEEDED(g_device->CreateTexture2D(&desc, NULL, &g_target)));
    CHECK(SUCCEEDED(g_device->CreateRenderTargetView(g_target, NULL, &view)));
    desc.BindFlags = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    CHECK(SUCCEEDED(g_device->CreateTexture2D(&desc, NULL, &g_staging)));
    ID3D11Texture2D* depthTexture = NULL;
    ID3D11DepthStencilView* depth = NULL;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.CPUAccessFlags = 0;
    desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    CHECK(SUCCEEDED(g_device->CreateTexture2D(&desc, NULL, &depthTexture)));
    CHECK(SUCCEEDED(g_device->CreateDepthStencilView(depthTexture, NULL, &depth)));

    CD3D11StateMgr states;
    const HRESULT hr = states.Initialize(g_device, g_context);
    if (FAILED(hr))
    {
        printf("Initialize failed 0x%08lx\n", hr);
        return 1;
    }
    CD3D11Surface* targetSurface = CD3D11Surface::Wrap(view);
    CD3D11Surface* depthSurface = CD3D11Surface::Wrap(depth);
    CHECK(SUCCEEDED(states.SetRenderTarget(0, targetSurface)));
    CHECK(SUCCEEDED(states.SetDepthStencilSurface(depthSurface)));
    const D3DVIEWPORT9 viewport = { 0, 0, kSize, kSize, 0.0f, 1.0f };
    states.SetViewport(viewport);
    const DWORD clear = D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER;
    Screen q[4];

    CD3D11Texture* green = Solid(0xff00ff00);
    CD3D11Texture* gray = Solid(0x80808080);

    // Triangle fan of pre-transformed vertices, diffuse only; its edges land on the pixel grid.
    states.Clear(clear, 0xff000000, 1.0f, 0);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    states.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    states.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    Quad(q, 16, 16, 48, 48, 0xffff0000);
    CHECK(SUCCEEDED(states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen))));
    CHECK_PIXEL(16, 16, 0xff0000);
    CHECK_PIXEL(47, 47, 0xff0000);
    CHECK_PIXEL(47, 16, 0xff0000);
    CHECK_PIXEL(15, 16, 0x000000);
    CHECK_PIXEL(48, 47, 0x000000);

    // Texture stages: texture, texture x diffuse, x 2, add, and the texture factor.
    states.SetTexture(0, gray);
    states.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    Quad(q, 0, 0, 64, 64, 0xff808000);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x808080);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x404000);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x808000);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_ADD);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    states.SetRenderState(D3DRS_TEXTUREFACTOR, 0xff200000);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0xa08080);

    // A second stage works on the first one's result.
    states.SetTexture(1, green);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    states.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
    states.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    states.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    states.SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 0);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x008000);
    states.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

    // Alpha blending and alpha test (the gray texture's alpha is 0x80).
    states.Clear(clear, 0xff0000ff, 1.0f, 0);
    states.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    states.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    states.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    states.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x4040c0);
    states.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    states.Clear(clear, 0xff0000ff, 1.0f, 0);
    states.SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    states.SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    states.SetRenderState(D3DRS_ALPHAREF, 0x80);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x0000ff);
    states.SetRenderState(D3DRS_ALPHAREF, 0x7f);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x808080);
    states.SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);

    // Depth test, and clockwise front faces.
    states.Clear(clear, 0xff000000, 1.0f, 0);
    states.SetTexture(0, NULL);
    states.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    states.SetRenderState(D3DRS_ZENABLE, TRUE);
    Quad(q, 0, 0, 64, 64, 0xff00ff00, 0.3f);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    Quad(q, 0, 0, 64, 64, 0xffff0000, 0.6f);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x00ff00);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0x00ff00);
    states.SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
    states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    CHECK_PIXEL(32, 32, 0xff0000);

    // Transformed, lit vertices from buffers: a quad facing a directional light.
    const Model model[4] = {
        { -1, 1, 0, 0, 0, -1, 0, 0 }, { 1, 1, 0, 0, 0, -1, 1, 0 },
        { 1, -1, 0, 0, 0, -1, 1, 1 }, { -1, -1, 0, 0, 0, -1, 0, 1 }
    };
    const WORD indices[6] = { 0, 1, 2, 0, 2, 3 };
    CD3D11Buffer* vertexBuffer = CD3D11Buffer::CreateVertexBuffer(g_device, sizeof(model), 0);
    CD3D11Buffer* indexBuffer = CD3D11Buffer::CreateIndexBuffer(g_device, sizeof(indices), 0, D3DFMT_INDEX16);
    CHECK(vertexBuffer && indexBuffer);
    void* bytes = NULL;
    CHECK(SUCCEEDED(vertexBuffer->Lock(0, 0, &bytes, 0)));
    memcpy(bytes, model, sizeof(model));
    CHECK(SUCCEEDED(vertexBuffer->Unlock()));
    CHECK(SUCCEEDED(indexBuffer->Lock(0, sizeof(indices), &bytes, 0)));
    memcpy(bytes, indices, sizeof(indices));
    CHECK(SUCCEEDED(indexBuffer->Unlock()));

    // The quad covers the middle half: world scale 0.5, camera-space z 0.5.
    D3DMATRIX world = {};
    world._11 = world._22 = 0.5f;
    world._33 = world._44 = 1.0f;
    world._43 = 0.5f;
    states.SetTransform(D3DTS_WORLD, &world);
    D3DMATERIAL9 material = {};
    material.Diffuse.r = material.Diffuse.g = material.Diffuse.b = material.Diffuse.a = 1.0f;
    states.SetMaterial(&material);
    D3DLIGHT9 light = {};
    light.Type = D3DLIGHT_DIRECTIONAL;
    light.Diffuse.r = 0.5f;
    light.Diffuse.g = 0.25f;
    light.Direction.z = 1.0f;
    states.SetLight(0, &light);
    states.LightEnable(0, TRUE);
    states.SetFVF(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1);
    states.SetStreamSource(0, vertexBuffer, 0, sizeof(Model));
    states.SetIndices(indexBuffer);
    states.Clear(clear, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2)));
    CHECK_PIXEL(32, 32, 0x804000);
    CHECK_PIXEL(8, 8, 0x000000);
    states.Clear(clear, 0xff000000, 1.0f, 0);
    CHECK(SUCCEEDED(states.DrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2)));
    CHECK_PIXEL(32, 32, 0x804000);

    // Linear fog halfway between the lit colour and white.
    states.SetRenderState(D3DRS_FOGENABLE, TRUE);
    states.SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    states.SetRenderState(D3DRS_FOGCOLOR, 0xffffffff);
    const float start = 0.0f, end = 1.0f;
    states.SetRenderState(D3DRS_FOGSTART, *reinterpret_cast<const DWORD*>(&start));
    states.SetRenderState(D3DRS_FOGEND, *reinterpret_cast<const DWORD*>(&end));
    states.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2);
    CHECK_PIXEL(32, 32, 0xc0a080);
    states.SetRenderState(D3DRS_FOGENABLE, FALSE);

    // Texture transform: camera-space position as the coordinates.
    D3DMATRIX zero = {};
    zero._41 = zero._42 = 0.5f;
    states.SetRenderState(D3DRS_LIGHTING, FALSE);
    states.SetTexture(0, green);
    states.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    states.SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
    states.SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    states.SetTransform(D3DTS_TEXTURE0, &zero);
    states.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2);
    CHECK_PIXEL(32, 32, 0x00ff00);

    // Indexed vertices from memory, and many appends through the dynamic buffer.
    states.ResetStates();
    states.SetViewport(viewport);
    states.SetRenderState(D3DRS_ZENABLE, FALSE);
    states.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    states.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    states.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    Quad(q, 0, 0, 64, 64, 0xff0000ff);
    CHECK(SUCCEEDED(states.DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, 4, 2, indices, D3DFMT_INDEX16, q,
                                                  sizeof(Screen))));
    CHECK_PIXEL(32, 32, 0x0000ff);
    for (int i = 0; i < 6000; ++i)
    {
        Quad(q, 0, 0, 64, 64, i == 5999 ? 0xffff00ff : 0xff000000);
        states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen));
    }
    CHECK_PIXEL(32, 32, 0xff00ff);

    // A vertex declaration over two streams: positions, and colours from a second buffer.
    CheckTwoStreams(states);

    // A dynamic ring: append without overwriting, then start over.
    CheckDynamic(states);

    // A static buffer: created on first bind, uploaded range on a later Unlock, recycled storage.
    CheckStaticUpdates(states);
    CheckStaticPoolReuse();
    CheckStaticPartialUpload(states);
    CheckGpuBufferReuse(states);

    // An empty texture: zero upload deferred to first use, single upload when filled first.
    CheckEmptyTexture(states);

    // Render to a texture and back, surface copies, cube maps, volumes and mip generation.
    CheckTargets(states);
    CheckTextures(states);
    CheckSharedTextures(states);
    CD3D11Texture::ClearSharedCache();

    // Unsupported vertex formats are refused.
    states.SetFVF(D3DFVF_XYZB2 | D3DFVF_NORMAL | D3DFVF_TEX1 | D3DFVF_LASTBETA_UBYTE4);
    CHECK(states.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, q, sizeof(Screen)) == E_NOTIMPL);

    states.Shutdown();
    targetSurface->Release();
    depthSurface->Release();
    green->Release();
    gray->Release();
    vertexBuffer->Release();
    indexBuffer->Release();
    depth->Release();
    depthTexture->Release();
    view->Release();
    g_staging->Release();
    g_target->Release();
    g_context->Release();
    g_device->Release();
    printf(g_failures ? "%d failure(s)\n" : "all checks passed\n", g_failures);
    return g_failures ? 1 : 0;
}
