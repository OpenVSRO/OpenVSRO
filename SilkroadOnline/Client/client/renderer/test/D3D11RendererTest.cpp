// Standalone check of the D3D11 backend and texture: writes texels through Lock, draws them to a
// hidden window's back buffer and reads the pixels back. Not part of the client. From a shell with the
// VS build tools (toolchain\env.cmd), in this folder:
//   cl /nologo /EHsc D3D11RendererTest.cpp ..\CD3D11Backend.cpp ..\CD3D11Texture.cpp ..\CD3D11Surface.cpp d3d11.lib dxgi.lib d3dcompiler.lib user32.lib
#include "../CD3D11Backend.h"
#include "../CD3D11Texture.h"
#include <stdio.h>

static int g_failures = 0;

#define CHECK(condition) \
    do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); ++g_failures; } } while (0)

// The back-buffer pixel at (x, y) as 0x00RRGGBB.
static DWORD ReadPixel(CD3D11Backend& backend, UINT x, UINT y)
{
    ID3D11Resource* resource = NULL;
    backend.BackBuffer()->GetResource(&resource);
    ID3D11Texture2D* target = static_cast<ID3D11Texture2D*>(resource);
    D3D11_TEXTURE2D_DESC desc;
    target->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* staging = NULL;
    DWORD result = 0xffffffff;
    if (SUCCEEDED(backend.Device()->CreateTexture2D(&desc, NULL, &staging)))
    {
        backend.Context()->CopyResource(staging, target);
        D3D11_MAPPED_SUBRESOURCE mapped;
        if (SUCCEEDED(backend.Context()->Map(staging, 0, D3D11_MAP_READ, 0, &mapped)))
        {
            const BYTE* p = static_cast<const BYTE*>(mapped.pData) + y * mapped.RowPitch + x * 4;
            result = (p[0] << 16) | (p[1] << 8) | p[2];     // the back buffer is R8G8B8A8
            backend.Context()->Unmap(staging, 0);
        }
        staging->Release();
    }
    resource->Release();
    return result;
}

static DWORD DrawAndRead(CD3D11Backend& backend, DWORD color, CD3D11Texture* texture)
{
    CHECK(SUCCEEDED(backend.Begin2D()));
    CHECK(SUCCEEDED(backend.DrawQuad(0, 0, 64, 64, color, texture ? texture->View() : NULL)));
    backend.End2D();
    return ReadPixel(backend, 32, 32);
}

// Loads a DDJ file (12-byte signature, record size and type, DDS image) and compares every level of
// the GPU texture with the file's texels. For the formats uploaded unconverted.
static bool CheckDdj(CD3D11Backend& backend, const char* path)
{
    FILE* file = NULL;
    if (fopen_s(&file, path, "rb"))
        return false;
    static BYTE data[16 * 1024 * 1024];
    const size_t size = fread(data, 1, sizeof(data), file);
    fclose(file);
    if (size < 20 + 128)
        return false;

    CD3D11Texture* texture = CD3D11Texture::CreateFromDDS(backend.Device(), data + 20, size - 20);
    if (!texture)
        return false;
    D3D11_TEXTURE2D_DESC desc;
    texture->Resource()->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* staging = NULL;
    bool same = SUCCEEDED(backend.Device()->CreateTexture2D(&desc, NULL, &staging));
    if (same)
        backend.Context()->CopyResource(staging, texture->Resource());

    const bool blocks = desc.Format == DXGI_FORMAT_BC1_UNORM || desc.Format == DXGI_FORMAT_BC2_UNORM ||
                        desc.Format == DXGI_FORMAT_BC3_UNORM;
    const bool packed16 = desc.Format == DXGI_FORMAT_B5G6R5_UNORM ||
                          desc.Format == DXGI_FORMAT_B5G5R5A1_UNORM ||
                          desc.Format == DXGI_FORMAT_B4G4R4A4_UNORM ||
                          desc.Format == DXGI_FORMAT_R8G8_SNORM;
    const UINT bytes = blocks ? (desc.Format == DXGI_FORMAT_BC1_UNORM ? 8 : 16) : packed16 ? 2 : 4;
    const BYTE* source = data + 20 + 128;
    for (UINT level = 0; same && level < desc.MipLevels; ++level)
    {
        UINT w = desc.Width >> level ? desc.Width >> level : 1;
        UINT h = desc.Height >> level ? desc.Height >> level : 1;
        if (blocks)
        {
            w = (w + 3) / 4;
            h = (h + 3) / 4;
        }
        D3D11_MAPPED_SUBRESOURCE mapped;
        same = SUCCEEDED(backend.Context()->Map(staging, level, D3D11_MAP_READ, 0, &mapped));
        if (!same)
            break;
        for (UINT row = 0; row < h; ++row, source += w * bytes)
            same = same && !memcmp(static_cast<const BYTE*>(mapped.pData) + row * mapped.RowPitch,
                                   source, w * bytes);
        backend.Context()->Unmap(staging, level);
    }
    if (staging)
        staging->Release();
    texture->Release();
    return same;
}

// A 24-bit and a truncated DDS, built here.
static void CheckConversion(CD3D11Backend& backend)
{
    DWORD file[1 + 31 + 12] = { 0x20534444, 124, 0, 4, 4 };
    file[1 + 19] = 0x40;                // DDPF_RGB
    file[1 + 21] = 24;
    file[1 + 22] = 0xff0000;
    file[1 + 23] = 0x00ff00;
    file[1 + 24] = 0x0000ff;
    BYTE* texels = reinterpret_cast<BYTE*>(file + 32);
    for (int i = 0; i < 16; ++i)
    {
        texels[3 * i + 0] = 0x30;       // blue
        texels[3 * i + 1] = 0x20;
        texels[3 * i + 2] = 0x10;       // red
    }
    CD3D11Texture* texture = CD3D11Texture::CreateFromDDS(backend.Device(), file, 128 + 48);
    CHECK(texture != NULL);
    if (texture)
    {
        CHECK(DrawAndRead(backend, 0xffffffff, texture) == 0x102030);
        texture->Release();
    }
    CHECK(CD3D11Texture::CreateFromDDS(backend.Device(), file, 128 + 47) == NULL);
    CHECK(CD3D11Texture::CreateFromDDS(backend.Device(), file, 100) == NULL);
}

// Arguments: DDJ files to load.
int main(int argc, char** argv)
{
    HWND window = CreateWindowA("STATIC", "test", WS_POPUP, 0, 0, 64, 64, NULL, NULL, NULL, NULL);
    CD3D11Backend backend;
    HRESULT hr = backend.Initialize(window, 64, 64, true);
    if (FAILED(hr))
    {
        printf("Initialize failed 0x%08lx\n", hr);
        return 1;
    }

    // A D3DCOLOR (0xAARRGGBB) keeps its channel order.
    CHECK(DrawAndRead(backend, 0xffff0000, NULL) == 0xff0000);
    CHECK(DrawAndRead(backend, 0xff0000ff, NULL) == 0x0000ff);

    struct Case { D3DFORMAT format; UINT bytes; DWORD texel; DWORD expected; };
    const Case cases[] = {
        { D3DFMT_A8R8G8B8, 4, 0xffff8000, 0xff8000 },
        { D3DFMT_X8R8G8B8, 4, 0x0000ff00, 0x00ff00 },
        { D3DFMT_A1R5G5B5, 2, 0x8000 | (31 << 10), 0xff0000 },
        { D3DFMT_A4R4G4B4, 2, 0xf00f, 0x0000ff },
        { D3DFMT_R5G6B5, 2, 0xffe0, 0xffff00 },
    };
    for (int i = 0; i < ARRAYSIZE(cases); ++i)
    {
        CD3D11Texture* texture = CD3D11Texture::Create(backend.Device(), 8, 8, 1, cases[i].format);
        CHECK(texture != NULL);
        if (!texture)
            continue;
        D3DLOCKED_RECT locked;
        CHECK(SUCCEEDED(texture->Lock(&locked, NULL)));
        for (UINT y = 0; y < 8; ++y)
            for (UINT x = 0; x < 8; ++x)
                memcpy(static_cast<BYTE*>(locked.pBits) + y * locked.Pitch + x * cases[i].bytes,
                       &cases[i].texel, cases[i].bytes);
        CHECK(SUCCEEDED(texture->Unlock()));
        CHECK(DrawAndRead(backend, 0xffffffff, texture) == cases[i].expected);
        texture->Release();
    }

    // A second lock of part of the texture keeps the texels of the first.
    CD3D11Texture* atlas = CD3D11Texture::Create(backend.Device(), 8, 8, 1, D3DFMT_A8R8G8B8);
    D3DLOCKED_RECT locked;
    CHECK(SUCCEEDED(atlas->Lock(&locked, NULL)));
    for (UINT y = 0; y < 8; ++y)
        for (UINT x = 0; x < 8; ++x)
            reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + y * locked.Pitch)[x] = 0xff123456;
    CHECK(SUCCEEDED(atlas->Unlock()));
    const RECT corner = { 0, 0, 1, 1 };
    CHECK(SUCCEEDED(atlas->Lock(&locked, &corner)));
    CHECK(SUCCEEDED(atlas->Unlock()));
    CHECK(DrawAndRead(backend, 0xffffffff, atlas) == 0x123456);
    atlas->Release();

    CheckConversion(backend);
    for (int i = 1; i < argc; ++i)
        if (!CheckDdj(backend, argv[i]))
        {
            printf("FAIL %s\n", argv[i]);
            ++g_failures;
        }
    if (argc > 1)
        printf("%d DDJ file(s) loaded and compared\n", argc - 1);

    backend.Shutdown();
    DestroyWindow(window);
    printf(g_failures ? "%d failure(s)\n" : "all checks passed\n", g_failures);
    return g_failures ? 1 : 0;
}
