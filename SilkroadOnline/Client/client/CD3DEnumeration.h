#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3d9.h>        // IDirect3D9, D3DCAPS9, D3DFORMAT
#include "gfx/gfxmainframe/ArrayList.h"   // CArrayList (ported)

struct D3DAdapterInfo;
struct D3DDeviceInfo;
struct D3DDeviceCombo;

// CD3DEnumeration (RTTI .?AVCD3DEnumeration@@, vftable 0x00E0A1E0, 1 slot). Polymorphic root, no base.
// sizeof 0x30. The Direct3D adapter/device enumerator of the DirectX 9 SDK sample framework
// (d3denumeration): it walks every adapter, its acceptable display modes, device types and valid
// device-combos, and builds the owned D3DAdapterInfo -> D3DDeviceInfo -> D3DDeviceCombo tree. An
// embedded sub-object of CD3DApplication (its constructor is inlined at 0xBB0910). Member names as in
// the SDK framework; the client's copy added a virtual destructor. The one vtable slot is the scalar
// deleting destructor; the ordinary destructor virtually deletes each owned D3DAdapterInfo.
class CD3DEnumeration
{
public:
    // The application's device-confirmation callback (set by the owner; NULL = accept every device). It
    // receives the device caps and the candidate vertex-processing type / adapter / back-buffer formats.
    typedef BOOL (__cdecl* ConfirmDeviceCallback)(D3DCAPS9* pCaps, UINT dwVertexProcessingType,
                                                  D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat);

    // 0x00BB2710: install the vftable, clear the two owned lists, and set the app-requirement defaults.
    // m_pD3D and m_ConfirmDeviceCallback are left for the owner to install.
    CD3DEnumeration();

    // 0x00BB2C40 (scalar deleting dtor 0x00BB2D60, slot 0): delete each owned D3DAdapterInfo, the adapter
    // list, then the allowed-format list.
    virtual ~CD3DEnumeration();

    // 0x00BB3260: enumerate every adapter, its acceptable display modes and its devices into
    // m_pAdapterInfoList. Returns S_OK, or E_FAIL / E_OUTOFMEMORY / an Add failure.
    HRESULT Enumerate();

    // 0x00BB3100: for each device type (HAL, SW, REF) build a D3DDeviceInfo (caps + device-combos) and
    // add it to the adapter when any valid combo was found.
    HRESULT EnumerateDevices(D3DAdapterInfo* pAdapterInfo, CArrayList* pAdapterFormatList);

    // 0x00BB2D80: for each adapter/back-buffer format and windowed flag, build the valid D3DDeviceCombo.
    HRESULT EnumerateDeviceCombos(D3DDeviceInfo* pDeviceInfo, CArrayList* pAdapterFormatList);

    // 0x00BB27D0 / 0x00BB28A0 / 0x00BB2990 / 0x00BB2CB0: fill the option lists of one device-combo.
    void BuildDepthStencilFormatList(D3DDeviceCombo* pDeviceCombo);
    void BuildMultiSampleTypeList(D3DDeviceCombo* pDeviceCombo);
    void BuildVertexProcessingTypeList(D3DDeviceInfo* pDeviceInfo, D3DDeviceCombo* pDeviceCombo);
    void BuildDepthStencilMultiSampleConflictList(D3DDeviceCombo* pDeviceCombo);

    // 0x00BB2A90: static __stdcall (no this) -- fill the present-interval list from the device caps.
    static void BuildPresentIntervalList(D3DDeviceInfo* pDeviceInfo, D3DDeviceCombo* pDeviceCombo);

public:
    IDirect3D9*           m_pD3D;                       // +0x04 not set by the ctor (owner installs it)
    CArrayList*           m_pAdapterInfoList;           // +0x08 AL_REFERENCE, owns D3DAdapterInfo*
    ConfirmDeviceCallback m_ConfirmDeviceCallback;      // +0x0C NULL = accept (not set by the ctor)
    UINT                  m_dwMinFullscreenWidth;       // +0x10 default 640
    UINT                  m_dwMinFullscreenHeight;      // +0x14 default 480
    UINT                  m_dwMinColorChannelBits;      // +0x18 default 5
    UINT                  m_dwMinAlphaChannelBits;      // +0x1C default 0
    UINT                  m_dwMinDepthBits;             // +0x20 default 15
    UINT                  m_dwMinStencilBits;           // +0x24 default 0
    BYTE                  m_bUsesDepthBuffer;           // +0x28 default 0
    BYTE                  m_bUsesMixedVP;               // +0x29 default 1
    BYTE                  m_bRequiresWindowed;          // +0x2A default 0
    BYTE                  m_bRequiresFullscreen;        // +0x2B default 0
    CArrayList*           m_pAllowedAdapterFormatList;  // +0x2C AL_VALUE D3DFORMAT, built by Enumerate
};

C_ASSERT(offsetof(CD3DEnumeration, m_pD3D) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CD3DEnumeration, m_pAdapterInfoList) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CD3DEnumeration, m_ConfirmDeviceCallback) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CD3DEnumeration, m_dwMinFullscreenWidth) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CD3DEnumeration, m_dwMinDepthBits) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(CD3DEnumeration, m_bUsesDepthBuffer) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CD3DEnumeration, m_bUsesMixedVP) == (sizeof(void*) == 8 ? 57 : 0x29));
C_ASSERT(offsetof(CD3DEnumeration, m_pAllowedAdapterFormatList) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(sizeof(CD3DEnumeration) == (sizeof(void*) == 8 ? 72 : 0x30));
