#include "CD3D11Backend.h"
#include "CD3D11FailureLog.h"
#include <d3dcompiler.h>
#include <algorithm>
#include <string.h>

CD3D11FrameStats::CD3D11FrameStats()
    : m_log(NULL), m_hasLast(false), m_historyPos(0), m_historyCount(0), m_frameIndex(0)
{
    m_frequency.QuadPart = 0;
    m_last.QuadPart = 0;
    m_start.QuadPart = 0;
    memset(m_history, 0, sizeof(m_history));
}

CD3D11FrameStats::~CD3D11FrameStats()
{
    Shutdown();
}

void CD3D11FrameStats::Initialize()
{
    Shutdown();
    if (!QueryPerformanceFrequency(&m_frequency) || m_frequency.QuadPart <= 0)
    {
        m_frequency.QuadPart = 0;
        return;
    }

    char value[1024];
    const DWORD length = GetEnvironmentVariableA("OPENVSRO_DX11_FRAME_LOG", value,
                                                 sizeof(value));
    if (length == 0 || length >= sizeof(value))
        return;
    if (length == 1 && value[0] == '0')
        return;

    const char* path = (length == 1 && value[0] == '1') ? "dx11_frame_times.csv" : value;
    if (fopen_s(&m_log, path, "w") != 0 || !m_log)
    {
        m_log = NULL;
        return;
    }
}

void CD3D11FrameStats::Shutdown()
{
    if (m_log)
    {
        WriteSummary();
        fclose(m_log);
        m_log = NULL;
    }
    m_hasLast = false;
    m_historyPos = 0;
    m_historyCount = 0;
    m_frameIndex = 0;
}

void CD3D11FrameStats::RecordPresent()
{
    if (m_frequency.QuadPart == 0)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!m_hasLast)
    {
        m_last = now;
        m_start = now;
        m_hasLast = true;
        if (m_log)
        {
            // The start stamp and t_ms share this clock: device creation can precede the first
            // presented frame by the whole startup load.
            SYSTEMTIME st;
            GetLocalTime(&st);
            fprintf(m_log, "# start=%04u-%02u-%02u %02u:%02u:%02u.%03u\n",
                    static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth),
                    static_cast<unsigned>(st.wDay), static_cast<unsigned>(st.wHour),
                    static_cast<unsigned>(st.wMinute), static_cast<unsigned>(st.wSecond),
                    static_cast<unsigned>(st.wMilliseconds));
            fputs("# frame,t_ms,frame_ms\n", m_log);
            fflush(m_log);
        }
        return;
    }

    const double scale = 1000.0 / static_cast<double>(m_frequency.QuadPart);
    const double frameMs = static_cast<double>(now.QuadPart - m_last.QuadPart) * scale;
    const double elapsedMs = static_cast<double>(now.QuadPart - m_start.QuadPart) * scale;
    m_last = now;

    m_history[m_historyPos] = static_cast<float>(frameMs);
    m_historyPos = (m_historyPos + 1) % kHistorySize;
    if (m_historyCount < kHistorySize)
        ++m_historyCount;

    if (m_log)
    {
        fprintf(m_log, "%llu,%.3f,%.3f\n", m_frameIndex, elapsedMs, frameMs);
        // Flush per frame: the client is usually terminated without a clean Shutdown, and a
        // 60-frame buffer would drop the last seconds of a run.
        fflush(m_log);
        if ((m_frameIndex % 300) == 299)
            WriteSummary();
    }
    ++m_frameIndex;
}

void CD3D11FrameStats::WriteSummary()
{
    if (!m_log || m_historyCount == 0)
        return;

    float sorted[kHistorySize];
    double sum = 0.0;
    for (UINT i = 0; i < m_historyCount; ++i)
    {
        sorted[i] = m_history[i];
        sum += sorted[i];
    }
    std::sort(sorted, sorted + m_historyCount);

    UINT over50 = 0;
    for (UINT i = 0; i < m_historyCount; ++i)
    {
        if (sorted[i] > 50.0f)
            ++over50;
    }
    const UINT p50 = static_cast<UINT>((m_historyCount - 1) * 0.50 + 0.5);
    const UINT p95 = static_cast<UINT>((m_historyCount - 1) * 0.95 + 0.5);
    fprintf(m_log,
            "# window samples=%u avg_ms=%.3f p50_ms=%.3f p95_ms=%.3f max_ms=%.3f over50=%u\n",
            m_historyCount, sum / m_historyCount, sorted[p50], sorted[p95],
            sorted[m_historyCount - 1], over50);
    fflush(m_log);
}

CD3D11Backend::CD3D11Backend()
    : m_swapChain(NULL), m_device(NULL), m_context(NULL), m_backBuffer(NULL),
      m_vertexShader(NULL), m_pixelShader(NULL), m_inputLayout(NULL),
      m_vertexBuffer(NULL), m_screenSizeBuffer(NULL), m_sampler(NULL),
      m_blendState(NULL), m_whiteTexture(NULL), m_width(0), m_height(0), m_in2D(false)
{
}

CD3D11Backend::~CD3D11Backend()
{
    Shutdown();
}

HRESULT CD3D11Backend::Initialize(HWND window, UINT width, UINT height, bool windowed)
{
    if (!window || width == 0 || height == 0)
        return E_INVALIDARG;
    if (IsInitialized())
        return E_UNEXPECTED;

    DXGI_SWAP_CHAIN_DESC desc = {};
    desc.BufferDesc.Width = width;
    desc.BufferDesc.Height = height;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferDesc.RefreshRate.Numerator = 60;
    desc.BufferDesc.RefreshRate.Denominator = 1;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.OutputWindow = window;
    desc.Windowed = windowed ? TRUE : FALSE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL requested[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };
    D3D_FEATURE_LEVEL obtained;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, requested,
        ARRAYSIZE(requested), D3D11_SDK_VERSION, &desc, &m_swapChain,
        &m_device, &obtained, &m_context);
    if (FAILED(hr))
    {
        Shutdown();
        return hr;
    }

    IDXGIFactory* factory = NULL;
    if (SUCCEEDED(m_swapChain->GetParent(__uuidof(IDXGIFactory), reinterpret_cast<void**>(&factory))))
    {
        factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
        factory->Release();
    }
    hr = CreateBackBuffer();
    if (SUCCEEDED(hr))
    {
        m_width = width;
        m_height = height;
        hr = Create2DPipeline();
    }
    if (SUCCEEDED(hr))
        m_frameStats.Initialize();
    if (FAILED(hr))
        Shutdown();
    return hr;
}

HRESULT CD3D11Backend::CreateBackBuffer()
{
    ID3D11Texture2D* texture = NULL;
    HRESULT hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                        reinterpret_cast<void**>(&texture));
    if (SUCCEEDED(hr))
        hr = m_device->CreateRenderTargetView(texture, NULL, &m_backBuffer);
    if (texture)
        texture->Release();
    return hr;
}

HRESULT CD3D11Backend::Create2DPipeline()
{
    static const char shader[] =
        "cbuffer Screen : register(b0) { float2 size; float2 pad; };"
        "struct V { float2 p:POSITION; float4 c:COLOR; float2 uv:TEXCOORD0; };"
        "struct P { float4 p:SV_POSITION; float4 c:COLOR; float2 uv:TEXCOORD0; };"
        "P VS(V i) { P o; o.p=float4(i.p.x/size.x*2-1,1-i.p.y/size.y*2,0,1);"
        "o.c=i.c; o.uv=i.uv; return o; }"
        "Texture2D tex0:register(t0); SamplerState samp0:register(s0);"
        "float4 PS(P i):SV_TARGET { return tex0.Sample(samp0,i.uv)*i.c; }";

    ID3DBlob* vs = NULL;
    ID3DBlob* ps = NULL;
    ID3DBlob* errors = NULL;
    D3D11_INPUT_ELEMENT_DESC elements[3] = {};
    D3D11_BUFFER_DESC buffer = {};
    D3D11_SAMPLER_DESC sampler = {};
    D3D11_BLEND_DESC blend = {};
    D3D11_TEXTURE2D_DESC white = {};
    D3D11_SUBRESOURCE_DATA data = {};
    ID3D11Texture2D* texture = NULL;
    UINT32 pixel = 0xffffffff;
    static const D3D11_INPUT_ELEMENT_DESC inputElements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_B8G8R8A8_UNORM, 0, 8,   // a D3DCOLOR
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12,
          D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };
    HRESULT hr = D3DCompile(shader, sizeof(shader) - 1, "OpenVSRO.D3D11.2D", NULL, NULL,
                            "VS", "vs_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &vs, &errors);
    if (FAILED(hr))
        CD3D11Failure::Report("2D VS compile", hr, CD3D11Failure::BlobText(errors));
    if (errors)
    {
        errors->Release();
        errors = NULL;
    }
    if (FAILED(hr))
        goto done;
    hr = D3DCompile(shader, sizeof(shader) - 1, "OpenVSRO.D3D11.2D", NULL, NULL,
                    "PS", "ps_4_0", D3DCOMPILE_ENABLE_STRICTNESS, 0, &ps, &errors);
    if (FAILED(hr))
        CD3D11Failure::Report("2D PS compile", hr, CD3D11Failure::BlobText(errors));
    if (errors)
    {
        errors->Release();
        errors = NULL;
    }
    if (FAILED(hr))
        goto done;
    hr = m_device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), NULL,
                                     &m_vertexShader);
    if (FAILED(hr))
    {
        CD3D11Failure::Report("2D VS create", hr, std::string());
        goto done;
    }
    hr = m_device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), NULL,
                                    &m_pixelShader);
    if (FAILED(hr))
    {
        CD3D11Failure::Report("2D PS create", hr, std::string());
        goto done;
    }

    hr = m_device->CreateInputLayout(inputElements, ARRAYSIZE(inputElements), vs->GetBufferPointer(),
                                    vs->GetBufferSize(), &m_inputLayout);
    if (FAILED(hr))
    {
        CD3D11Failure::Report("2D VS CreateInputLayout", hr,
                              "elements=POSITION:0,COLOR:0,TEXCOORD:0 (stream 0, offsets 0/8/12)");
        goto done;
    }

    buffer.ByteWidth = sizeof(Vertex) * 6;
    buffer.Usage = D3D11_USAGE_DYNAMIC;
    buffer.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buffer.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    hr = m_device->CreateBuffer(&buffer, NULL, &m_vertexBuffer);
    if (FAILED(hr))
        goto done;

    buffer = D3D11_BUFFER_DESC();
    buffer.ByteWidth = 16;
    buffer.Usage = D3D11_USAGE_DYNAMIC;
    buffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    buffer.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    hr = m_device->CreateBuffer(&buffer, NULL, &m_screenSizeBuffer);
    if (FAILED(hr))
        goto done;

    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    hr = m_device->CreateSamplerState(&sampler, &m_sampler);
    if (FAILED(hr))
        goto done;

    blend.RenderTarget[0].BlendEnable = TRUE;
    blend.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    hr = m_device->CreateBlendState(&blend, &m_blendState);
    if (FAILED(hr))
        goto done;

    white.Width = white.Height = 1;
    white.MipLevels = white.ArraySize = 1;
    white.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    white.SampleDesc.Count = 1;
    white.Usage = D3D11_USAGE_IMMUTABLE;
    white.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    data.pSysMem = &pixel;
    data.SysMemPitch = sizeof(pixel);
    hr = m_device->CreateTexture2D(&white, &data, &texture);
    if (SUCCEEDED(hr))
        hr = m_device->CreateShaderResourceView(texture, NULL, &m_whiteTexture);
    if (texture)
        texture->Release();

done:
    if (vs)
        vs->Release();
    if (ps)
        ps->Release();
    if (errors)
        errors->Release();
    return hr;
}

HRESULT CD3D11Backend::Resize(UINT width, UINT height)
{
    if (!IsInitialized() || width == 0 || height == 0)
        return E_INVALIDARG;

    if (m_backBuffer)
    {
        m_backBuffer->Release();
        m_backBuffer = NULL;
    }
    HRESULT hr = m_swapChain->ResizeBuffers(0, width, height,
                                           DXGI_FORMAT_UNKNOWN, 0);
    // Not in the original (dx11): right after SetFullscreenState the chain can still be
    // transitioning and ResizeBuffers fails transiently; one retry after a present-less pump
    // usually lands it. Without this, CreateTargets never runs and every draw is discarded
    // until the next reset.
    if (FAILED(hr))
        hr = m_swapChain->ResizeBuffers(0, width, height,
                                        DXGI_FORMAT_UNKNOWN, 0);
    if (SUCCEEDED(hr))
        hr = CreateBackBuffer();
    if (SUCCEEDED(hr))
    {
        m_width = width;
        m_height = height;
    }
    return hr;
}

HRESULT CD3D11Backend::Begin2D()
{
    if (!IsInitialized() || m_in2D)
        return E_UNEXPECTED;

    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(m_width);
    viewport.Height = static_cast<float>(m_height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &viewport);
    m_context->OMSetRenderTargets(1, &m_backBuffer, NULL);
    m_context->OMSetBlendState(m_blendState, NULL, 0xffffffff);
    m_context->IASetInputLayout(m_inputLayout);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->VSSetShader(m_vertexShader, NULL, 0);
    m_context->PSSetShader(m_pixelShader, NULL, 0);
    m_context->PSSetSamplers(0, 1, &m_sampler);

    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_context->Map(m_screenSizeBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(hr))
        return hr;
    float screen[4] = { static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 0.0f };
    memcpy(mapped.pData, screen, sizeof(screen));
    m_context->Unmap(m_screenSizeBuffer, 0);
    m_context->VSSetConstantBuffers(0, 1, &m_screenSizeBuffer);
    m_in2D = true;
    return S_OK;
}

HRESULT CD3D11Backend::DrawQuad(float left, float top, float right, float bottom,
                                UINT32 color, ID3D11ShaderResourceView* texture)
{
    if (!m_in2D || right <= left || bottom <= top)
        return E_INVALIDARG;

    const Vertex vertices[6] = {
        { left, top, color, 0.0f, 0.0f }, { right, top, color, 1.0f, 0.0f },
        { right, bottom, color, 1.0f, 1.0f }, { left, top, color, 0.0f, 0.0f },
        { right, bottom, color, 1.0f, 1.0f }, { left, bottom, color, 0.0f, 1.0f }
    };
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_context->Map(m_vertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(hr))
        return hr;
    memcpy(mapped.pData, vertices, sizeof(vertices));
    m_context->Unmap(m_vertexBuffer, 0);

    UINT stride = sizeof(Vertex), offset = 0;
    m_context->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);
    ID3D11ShaderResourceView* view = texture ? texture : m_whiteTexture;
    m_context->PSSetShaderResources(0, 1, &view);
    m_context->Draw(ARRAYSIZE(vertices), 0);
    ID3D11ShaderResourceView* nullView = NULL;
    m_context->PSSetShaderResources(0, 1, &nullView);
    return S_OK;
}

void CD3D11Backend::End2D()
{
    m_in2D = false;
}

HRESULT CD3D11Backend::Present(UINT syncInterval)
{
    if (!IsInitialized())
        return E_UNEXPECTED;
    m_frameStats.RecordPresent();
    HRESULT hr = m_swapChain->Present(syncInterval, 0);
    // Not in the original (dx11): after a fullscreen resize the chain can report occluded; the
    // frame is simply presented again next tick. Without this the screen stays on the last
    // presented buffer (sky/water) until some unrelated present succeeds.
    if (hr == DXGI_STATUS_OCCLUDED)
        hr = S_OK;
    return hr;
}

void CD3D11Backend::Shutdown()
{
    m_frameStats.Shutdown();
    m_in2D = false;
    if (m_whiteTexture) { m_whiteTexture->Release(); m_whiteTexture = NULL; }
    if (m_blendState) { m_blendState->Release(); m_blendState = NULL; }
    if (m_sampler) { m_sampler->Release(); m_sampler = NULL; }
    if (m_screenSizeBuffer) { m_screenSizeBuffer->Release(); m_screenSizeBuffer = NULL; }
    if (m_vertexBuffer) { m_vertexBuffer->Release(); m_vertexBuffer = NULL; }
    if (m_inputLayout) { m_inputLayout->Release(); m_inputLayout = NULL; }
    if (m_pixelShader) { m_pixelShader->Release(); m_pixelShader = NULL; }
    if (m_vertexShader) { m_vertexShader->Release(); m_vertexShader = NULL; }
    if (m_backBuffer)
    {
        m_backBuffer->Release();
        m_backBuffer = NULL;
    }
    if (m_context)
    {
        m_context->ClearState();
        m_context->Flush();
        m_context->Release();
        m_context = NULL;
    }
    if (m_swapChain)
    {
        SetFullscreen(false);        // a fullscreen chain cannot be released
        m_swapChain->Release();
        m_swapChain = NULL;
    }
    if (m_device)
    {
        m_device->Release();
        m_device = NULL;
    }
    m_width = m_height = 0;
}

void CD3D11Backend::SetFullscreen(bool fullscreen)
{
    if (m_swapChain)
        m_swapChain->SetFullscreenState(fullscreen ? TRUE : FALSE, NULL);
}
