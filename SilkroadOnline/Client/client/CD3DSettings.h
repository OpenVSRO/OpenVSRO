#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // D3DDISPLAYMODE, D3DFORMAT, D3DMULTISAMPLE_TYPE
#include "D3DAdapterInfo.h"
#include "D3DDeviceInfo.h"
#include "D3DDeviceCombo.h"  // VERTEXPROCESSING_TYPE

// CD3DSettings (no vtable, no RTTI; class name as in the DirectX 9 SDK sample framework, d3dapp.h).
// sizeof 0x6C. The chosen Direct3D configuration of the application: one adapter / device / device
// combo and its options for the windowed mode, one set for the fullscreen mode, and IsWindowed
// selecting which set is current. Embedded in CD3DApplication (+0x34, m_d3dSettings) and in
// CD3DSettingsDialog (+0x08); copied whole by the dialog (rep movsd of 0x1B dwords). The accessors
// are the SDK's inline ones (the client inlines them everywhere: `IsWindowed ? +x : +y` pairs).
class CD3DSettings
{
public:
    D3DAdapterInfo* PAdapterInfo()  { return IsWindowed ? pWindowed_AdapterInfo : pFullscreen_AdapterInfo; }
    D3DDeviceInfo*  PDeviceInfo()   { return IsWindowed ? pWindowed_DeviceInfo : pFullscreen_DeviceInfo; }
    D3DDeviceCombo* PDeviceCombo()  { return IsWindowed ? pWindowed_DeviceCombo : pFullscreen_DeviceCombo; }

    UINT       AdapterOrdinal()     { return PDeviceCombo()->AdapterOrdinal; }
    D3DDEVTYPE DevType()            { return PDeviceCombo()->DeviceType; }
    D3DFORMAT  BackBufferFormat()   { return PDeviceCombo()->BackBufferFormat; }

    D3DDISPLAYMODE& DisplayMode()   { return IsWindowed ? Windowed_DisplayMode : Fullscreen_DisplayMode; }
    D3DFORMAT  DepthStencilBufferFormat()
    { return IsWindowed ? Windowed_DepthStencilBufferFormat : Fullscreen_DepthStencilBufferFormat; }
    D3DMULTISAMPLE_TYPE MultisampleType()
    { return IsWindowed ? Windowed_MultisampleType : Fullscreen_MultisampleType; }
    DWORD      MultisampleQuality() { return IsWindowed ? Windowed_MultisampleQuality : Fullscreen_MultisampleQuality; }
    VERTEXPROCESSING_TYPE GetVertexProcessingType()
    { return IsWindowed ? Windowed_VertexProcessingType : Fullscreen_VertexProcessingType; }
    UINT       PresentInterval()    { return IsWindowed ? Windowed_PresentInterval : Fullscreen_PresentInterval; }

    // The SDK's inline setters (used by CD3DSettingsDialog): write the current mode's member.
    void SetAdapterInfo(D3DAdapterInfo* pAdapterInfo)
    { if (IsWindowed) pWindowed_AdapterInfo = pAdapterInfo; else pFullscreen_AdapterInfo = pAdapterInfo; }
    void SetDeviceInfo(D3DDeviceInfo* pDeviceInfo)
    { if (IsWindowed) pWindowed_DeviceInfo = pDeviceInfo; else pFullscreen_DeviceInfo = pDeviceInfo; }
    void SetDeviceCombo(D3DDeviceCombo* pDeviceCombo)
    { if (IsWindowed) pWindowed_DeviceCombo = pDeviceCombo; else pFullscreen_DeviceCombo = pDeviceCombo; }
    void SetDepthStencilBufferFormat(D3DFORMAT fmt)
    { if (IsWindowed) Windowed_DepthStencilBufferFormat = fmt; else Fullscreen_DepthStencilBufferFormat = fmt; }
    void SetMultisampleType(D3DMULTISAMPLE_TYPE mst)
    { if (IsWindowed) Windowed_MultisampleType = mst; else Fullscreen_MultisampleType = mst; }
    void SetMultisampleQuality(DWORD dwQuality)
    { if (IsWindowed) Windowed_MultisampleQuality = dwQuality; else Fullscreen_MultisampleQuality = dwQuality; }
    void SetVertexProcessingType(VERTEXPROCESSING_TYPE vpt)
    { if (IsWindowed) Windowed_VertexProcessingType = vpt; else Fullscreen_VertexProcessingType = vpt; }
    void SetPresentInterval(UINT pi)
    { if (IsWindowed) Windowed_PresentInterval = pi; else Fullscreen_PresentInterval = pi; }

public:
    bool                  IsWindowed;                            // +0x00
    D3DAdapterInfo*       pWindowed_AdapterInfo;                 // +0x04
    D3DDeviceInfo*        pWindowed_DeviceInfo;                  // +0x08
    D3DDeviceCombo*       pWindowed_DeviceCombo;                 // +0x0C
    D3DDISPLAYMODE        Windowed_DisplayMode;                  // +0x10 the desktop mode of adapter 0
    D3DFORMAT             Windowed_DepthStencilBufferFormat;     // +0x20
    D3DMULTISAMPLE_TYPE   Windowed_MultisampleType;              // +0x24
    DWORD                 Windowed_MultisampleQuality;           // +0x28
    VERTEXPROCESSING_TYPE Windowed_VertexProcessingType;         // +0x2C
    UINT                  Windowed_PresentInterval;              // +0x30
    int                   Windowed_Width;                        // +0x34 client width at selection time
    int                   Windowed_Height;                       // +0x38

    D3DAdapterInfo*       pFullscreen_AdapterInfo;               // +0x3C
    D3DDeviceInfo*        pFullscreen_DeviceInfo;                // +0x40
    D3DDeviceCombo*       pFullscreen_DeviceCombo;               // +0x44
    D3DDISPLAYMODE        Fullscreen_DisplayMode;                // +0x48
    D3DFORMAT             Fullscreen_DepthStencilBufferFormat;   // +0x58
    D3DMULTISAMPLE_TYPE   Fullscreen_MultisampleType;            // +0x5C
    DWORD                 Fullscreen_MultisampleQuality;         // +0x60
    VERTEXPROCESSING_TYPE Fullscreen_VertexProcessingType;       // +0x64
    UINT                  Fullscreen_PresentInterval;            // +0x68
};

C_ASSERT(offsetof(CD3DSettings, pWindowed_AdapterInfo) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CD3DSettings, Windowed_DisplayMode) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CD3DSettings, Windowed_DepthStencilBufferFormat) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(CD3DSettings, Windowed_VertexProcessingType) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(offsetof(CD3DSettings, Windowed_Width) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(offsetof(CD3DSettings, pFullscreen_AdapterInfo) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(CD3DSettings, Fullscreen_DisplayMode) == (sizeof(void*) == 8 ? 104 : 0x48));
C_ASSERT(offsetof(CD3DSettings, Fullscreen_DepthStencilBufferFormat) == (sizeof(void*) == 8 ? 120 : 0x58));
C_ASSERT(offsetof(CD3DSettings, Fullscreen_VertexProcessingType) == (sizeof(void*) == 8 ? 132 : 0x64));
C_ASSERT(offsetof(CD3DSettings, Fullscreen_PresentInterval) == (sizeof(void*) == 8 ? 136 : 0x68));
C_ASSERT(sizeof(CD3DSettings) == (sizeof(void*) == 8 ? 144 : 0x6C));
