#include "CDDJD3D.h"
#include <string.h>   // memset
#include <stdlib.h>   // free (operator delete maps to free in this CRT)

// 0x00B8DA00
CDDJD3D::CDDJD3D()
    : m_pD3D(NULL), m_pDevice(NULL), m_bDeviceLost(0)
{
}

// 0x00B8DA20  (reached directly and via the scalar deleting destructor at 0x00B8E060)
// Release order: device (+8) first, then the D3D object (+4).
CDDJD3D::~CDDJD3D()
{
    if (m_pDevice)
    {
        m_pDevice->Release();
        m_pDevice = NULL;
    }
    if (m_pD3D)
    {
        m_pD3D->Release();
        m_pD3D = NULL;
    }
}

// 0x00B8DC00 (vslot 1)
int CDDJD3D::OnLostDevice()
{
    return 0;
}

// 0x00B8DC10 (vslot 2)
int CDDJD3D::OnResetDevice()
{
    return 0;
}

// 0x00B8DA60
int CDDJD3D::CreateDevice(HWND hWnd)
{
    // The binary passes the literal 0x1F (31) as the SDK version. D3D_SDK_VERSION is the correct
    // symbolic form; the original hard-coded 31 (older than DX9c's 32 - a header/version mismatch quirk).
    m_pD3D = Direct3DCreate9(D3D_SDK_VERSION /* original: 0x1F = 31 */); // quirk
    if (!m_pD3D)
    {
        MessageBoxA(hWnd,
            "Could not initialize Direct3D.  Please ensure that this program was compiled with header "
            "files matching the installed version of DirectX.",
            NULL, 0);
        return 0;
    }

    // 8x8 placeholder backbuffer, COPY swap, windowed. hDeviceWindow is left 0 (quirk); hWnd is passed
    // to CreateDevice only as the focus window. BackBufferFormat UNKNOWN with Windowed=TRUE.
    D3DPRESENT_PARAMETERS pp;
    memset(&pp, 0, sizeof(pp));
    pp.BackBufferWidth  = 8;
    pp.BackBufferHeight = 8;
    pp.SwapEffect       = D3DSWAPEFFECT_COPY;
    pp.hDeviceWindow    = NULL;               // quirk: left 0
    pp.Windowed         = TRUE;

    if (FAILED(m_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd,
                                    D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &m_pDevice)))
    {
        MessageBoxA(hWnd,
            "Unable to create Direct3D Device.  Please make sure your desktop color depth is 16 or 32 bit.",
            NULL, 0);
        return 0;
    }

    D3DCAPS9 caps;
    m_pDevice->GetDeviceCaps(&caps);
    if (caps.PrimitiveMiscCaps & D3DPMISCCAPS_NULLREFERENCE)
    {
        // quirk: returns 0 but keeps the device alive (the dtor releases it later).
        MessageBoxA(hWnd,
            "This program uses the reference rendering device.  Your computer has a reduced-functionality "
            "reference device installed.  You can still use this program to manipulate textures, but the "
            "textures will not be visible in this program.  ",
            NULL, 0);
        return 0;
    }

    return 1;
}

// 0x00B8DB60
// quirk: m_bDeviceLost is never set nonzero anywhere in this class, so the body below is effectively a
// no-op and this always returns 1 in practice. Reproduced faithfully.
int CDDJD3D::RestoreLostDevice()
{
    if (m_bDeviceLost)
    {
        HRESULT hr = m_pDevice->TestCooperativeLevel();
        if (hr == D3DERR_DEVICELOST)
            return 0;
        if (hr == D3DERR_DEVICENOTRESET)
        {
            OnLostDevice();

            D3DPRESENT_PARAMETERS pp;   // same 8x8 COPY windowed image as CreateDevice
            memset(&pp, 0, sizeof(pp));
            pp.BackBufferWidth  = 8;
            pp.BackBufferHeight = 8;
            pp.SwapEffect       = D3DSWAPEFFECT_COPY;
            pp.hDeviceWindow    = NULL;
            pp.Windowed         = TRUE;

            if (FAILED(m_pDevice->Reset(&pp)))
                return 0;
            OnResetDevice();
            m_bDeviceLost = 0;
        }
        // quirk: for any other hr (including S_OK) the flag stays set and the function still returns 1.
    }
    return 1;
}

// 0x00B8E060 (vslot 0) scalar deleting destructor: run ~CDDJD3D, then free if the delete flag is set.
// The compiler emits this thunk from the virtual destructor above; operator delete == free in this CRT.
