#pragma once
#include "GFXFileManager/GFXFileManager.h"
#include "client/EasyFx.h"
#include "client/CEFStoredEffect.h"
#include "client/CEFEffect.h"
#include "client/IEasyFxSystem.h"
#include "client/IEasyFxEffect.h"
#include "client/EFGlobal.h"
#include "client/CRStateMgr.h"
#include "BSLib/BSDebug.h"
#include <stdio.h>
#include <share.h>

static FILE* s_effectCheckReport = NULL;
static bool s_effectCheckIncomplete = false;
static void EffectCheckOutput(const char* text)
{
    if (strncmp(text, "Cannot load particle ", 21) == 0 || strncmp(text, "Particle draw failed", 20) == 0)
        s_effectCheckIncomplete = true;
    if (s_effectCheckReport) { fprintf(s_effectCheckReport, "%s\n", text); fflush(s_effectCheckReport); }
}

static bool CheckOneClientEffect(IEasyFxSystem* system, const char* path, bool run, bool render, IDirect3DDevice9* device)
{
    const int startDrawCalls = g_RStateMgr.m_nDrawCallCount;
    s_effectCheckIncomplete = false;
    fprintf(s_effectCheckReport, "BEGIN %s\n", path);
    fflush(s_effectCheckReport);
    CEFStoredEffect* effect = CEFChunkObj<CEFStoredEffect, 256>::Allocate();
    BOOL loaded = effect->LoadFromFile(LString(path));
    if (loaded && run)
    {
        g_bEFBatchRender = TRUE;
        IEasyFxEffect* runtime = NULL;
        LString name(path);
        loaded = system->CreateEffect(&name, &runtime) && runtime;
        if (runtime)
        {
            if (static_cast<CEFEffect*>(runtime)->m_bHidden)
            {
                EffectCheckOutput("FAIL: recycled effect retained its hidden state");
                loaded = FALSE;
            }
            int peakElements = 0;
            int frames = 0;
            for (int frame = 0; frame < 120; ++frame)
            {
                const bool alive = runtime->Update(1) != 0;
                const int count = static_cast<CEFEffect*>(runtime)->m_elements.GetCount();
                if (count > peakElements) peakElements = count;
                if (alive && render)
                {
                    device->BeginScene();
                    runtime->Render();
                    device->EndScene();
                }
                ++frames;
                if (!alive) break;
            }
            if (s_effectCheckReport) fprintf(s_effectCheckReport, "Runtime frames=%d peakElements=%d drawCalls=%d\n", frames, peakElements, g_RStateMgr.m_nDrawCallCount - startDrawCalls);
            runtime->SetHidden(TRUE);
            runtime->Release();
            if (render)
                device->Present(NULL, NULL, NULL, NULL);
        }
    }
    if (s_effectCheckReport) fprintf(s_effectCheckReport, "%s: %s\n", path,
        !loaded ? "FAIL" : s_effectCheckIncomplete ? "PARTIAL" : "PASS");
    effect->DetachAndRelease();
    fflush(s_effectCheckReport);
    return loaded != FALSE && !s_effectCheckIncomplete;
}

static int RunClientEffectCheck(const char* path, bool run = false, bool render = false, bool list = false)
{
    LString cleanPath(path);
    if (cleanPath.size() >= 2 && cleanPath[0] == '"' && cleanPath[cleanPath.size() - 1] == '"')
        cleanPath = cleanPath.substr(1, cleanPath.size() - 2);
    path = cleanPath.c_str();
    CreateDirectoryA("Report", NULL);
    s_effectCheckReport = _fsopen("Report\\EffectCheck.txt", "ab", _SH_DENYNO);
    if (!s_effectCheckReport) return 5;
    BSDebugSetOutputCallback(EffectCheckOutput);
    HWND window = NULL;
    IDirect3D9* d3d = NULL;
    IDirect3DDevice9* device = NULL;
    if (render)
    {
        window = CreateWindowA("STATIC", "Effect renderer check", WS_POPUP, 0, 0, 256, 256, NULL, NULL, GetModuleHandle(NULL), NULL);
        d3d = Direct3DCreate9(D3D_SDK_VERSION);
        D3DPRESENT_PARAMETERS parameters = {};
        parameters.Windowed = TRUE;
        parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
        parameters.hDeviceWindow = window;
        parameters.BackBufferWidth = parameters.BackBufferHeight = 256;
        parameters.BackBufferFormat = D3DFMT_UNKNOWN;
        if (!d3d || FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING, &parameters, &device))) return 3;
        g_RStateMgr.SetDevice(device);
        g_RStateMgr.ResetCachedStates();
    }
    HMODULE module = LoadLibraryA("GFXFileManager.dll");
    PFN_GFXDLL_CREATE_OBJECT create = module ? reinterpret_cast<PFN_GFXDLL_CREATE_OBJECT>(
        GetProcAddress(module, MAKEINTRESOURCEA(1))) : NULL;
    IFileManager* files = NULL;
    if (create) create(2, &files, GFXDLL_INTERFACE_VERSION);
    if (!files || !files->OpenContainer("Particles", NULL, 0)) return 2;
    IEasyFxSystem* system = NULL;
    InitializeEasyFx(&system, files, 0);
    if (render)
    {
        system->RestoreDeviceObjects();
        D3DXMATRIX identity;
        D3DXMatrixIdentity(&identity);
        system->SetViewMatrix(&identity);
        system->SetProjectionMatrix(&identity);
        device->SetTransform(D3DTS_VIEW, &identity);
        device->SetTransform(D3DTS_PROJECTION, &identity);
    }
    bool loaded = true;
    if (list)
    {
        FILE* manifest = NULL;
        fopen_s(&manifest, path, "rb");
        if (!manifest) return 4;
        char name[MAX_PATH * 4];
        while (fgets(name, sizeof(name), manifest))
        {
            name[strcspn(name, "\r\n")] = 0;
            if (*name && !CheckOneClientEffect(system, name, run, render, device)) loaded = false;
        }
        fclose(manifest);
    }
    else loaded = CheckOneClientEffect(system, path, run, render, device);
    ShutdownEasyFx();
    if (render)
    {
        ReleaseEFDeviceObjects();
        g_RStateMgr.SetDevice(NULL);
        device->Release();
        d3d->Release();
        DestroyWindow(window);
    }
    BSDebugSetOutputCallback(NULL);
    if (s_effectCheckReport) { fclose(s_effectCheckReport); s_effectCheckReport = NULL; }
    return loaded ? 0 : 1;
}
