#include "client/renderer/GfxTypes.h"
#include "DXUtil.h"
#include <mmsystem.h>        // timeGetTime
#include <string.h>          // strcpy_s, strstr

// The DirectX 9 SDK sample-framework helpers (dxutil.cpp / d3dutil.cpp) as the client links them.
// The bodies follow the SDK code; the client's copies differ from the SDK text only where noted.

// 0xBAF340 (index name ApplicationTimer)
FLOAT __stdcall DXUtil_Timer(TIMER_COMMAND command)
{
    static BOOL     s_bTimerInitialized = FALSE;   // 0x01111474
    static BOOL     s_bUsingQPF         = FALSE;   // 0x01111470
    static BOOL     s_bTimerStopped     = TRUE;    // 0x00ED8370
    static LONGLONG s_llQPFTicksPerSec  = 0;       // 0x01111468

    // Initialize the timer: QueryPerformanceFrequency when supported, else timeGetTime (ms).
    if ( !s_bTimerInitialized )
    {
        s_bTimerInitialized = TRUE;
        LARGE_INTEGER qwTicksPerSec;
        s_bUsingQPF = QueryPerformanceFrequency(&qwTicksPerSec);
        if ( s_bUsingQPF )
            s_llQPFTicksPerSec = qwTicksPerSec.QuadPart;
    }

    if ( s_bUsingQPF )
    {
        static LONGLONG s_llStopTime        = 0;   // 0x01111460
        static LONGLONG s_llLastElapsedTime = 0;   // 0x01111458
        static LONGLONG s_llBaseTime        = 0;   // 0x01111450

        // The current time, or the stop time while stopped (except for START / GETABSOLUTETIME).
        LARGE_INTEGER qwTime;
        if ( s_llStopTime != 0 && command != TIMER_START && command != TIMER_GETABSOLUTETIME )
            qwTime.QuadPart = s_llStopTime;
        else
            QueryPerformanceCounter(&qwTime);

        switch ( command )
        {
        case TIMER_GETELAPSEDTIME:
        {
            double fElapsedTime = (double)(qwTime.QuadPart - s_llLastElapsedTime) / (double)s_llQPFTicksPerSec;
            s_llLastElapsedTime = qwTime.QuadPart;
            return (FLOAT)fElapsedTime;
        }
        case TIMER_GETAPPTIME:
            return (FLOAT)((double)(qwTime.QuadPart - s_llBaseTime) / (double)s_llQPFTicksPerSec);
        case TIMER_RESET:
            s_llBaseTime        = qwTime.QuadPart;
            s_llLastElapsedTime = qwTime.QuadPart;
            s_llStopTime        = 0;
            s_bTimerStopped     = FALSE;
            return 0.0f;
        case TIMER_START:
            if ( s_bTimerStopped )
                s_llBaseTime += qwTime.QuadPart - s_llStopTime;
            s_llStopTime        = 0;
            s_llLastElapsedTime = qwTime.QuadPart;
            s_bTimerStopped     = FALSE;
            return 0.0f;
        case TIMER_STOP:
            if ( !s_bTimerStopped )
            {
                s_llStopTime        = qwTime.QuadPart;
                s_llLastElapsedTime = qwTime.QuadPart;
                s_bTimerStopped     = TRUE;
            }
            return 0.0f;
        case TIMER_ADVANCE:
            // Advance the timer by 1/10th second.
            s_llStopTime += s_llQPFTicksPerSec / 10;
            return 0.0f;
        case TIMER_GETABSOLUTETIME:
            return (FLOAT)(qwTime.QuadPart / (double)s_llQPFTicksPerSec);
        default:
            return -1.0f;   // invalid command
        }
    }
    else
    {
        static double s_fLastElapsedTime = 0.0;    // 0x01111440
        static double s_fBaseTime        = 0.0;    // 0x01111438
        static double s_fStopTime        = 0.0;    // 0x01111448

        double fTime;
        if ( s_fStopTime != 0.0 && command != TIMER_START && command != TIMER_GETABSOLUTETIME )
            fTime = s_fStopTime;
        else
            fTime = timeGetTime() * 0.001;

        switch ( command )
        {
        case TIMER_GETELAPSEDTIME:
        {
            double fElapsedTime = fTime - s_fLastElapsedTime;
            s_fLastElapsedTime = fTime;
            return (FLOAT)fElapsedTime;
        }
        case TIMER_GETAPPTIME:
            return (FLOAT)(fTime - s_fBaseTime);
        case TIMER_RESET:
            s_fBaseTime        = fTime;
            s_fLastElapsedTime = fTime;
            s_fStopTime        = 0;
            s_bTimerStopped    = FALSE;
            return 0.0f;
        case TIMER_START:
            if ( s_bTimerStopped )
                s_fBaseTime += fTime - s_fStopTime;
            s_fStopTime        = 0.0f;
            s_fLastElapsedTime = fTime;
            s_bTimerStopped    = FALSE;
            return 0.0f;
        case TIMER_STOP:
            if ( !s_bTimerStopped )
            {
                s_fStopTime        = fTime;
                s_fLastElapsedTime = fTime;
                s_bTimerStopped    = TRUE;
            }
            return 0.0f;
        case TIMER_ADVANCE:
            s_fStopTime += 0.1f;   // float 0.1 promoted, as in the SDK
            return 0.0f;
        case TIMER_GETABSOLUTETIME:
            return (FLOAT)fTime;
        default:
            return -1.0f;   // invalid command
        }
    }
}

// 0xBAF820 (lib:dxutil). The client is an ANSI build (TCHAR = CHAR): a bounded copy. The client's
// copy uses strcpy_s (VC2005 CRT) where the SDK text has strncpy.
HRESULT DXUtil_ConvertAnsiStringToGenericCch(TCHAR* tstrDestination, const CHAR* strSource, int cchDestChar)
{
    if ( tstrDestination == NULL || strSource == NULL || cchDestChar < 1 )
        return E_INVALIDARG;

    strcpy_s(tstrDestination, cchDestChar, strSource);
    tstrDestination[cchDestChar - 1] = '\0';
    return S_OK;
}

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
// 0xBB3720 (index name SetDeviceCursor)
HRESULT D3DUtil_SetDeviceCursor(GfxDevice* pd3dDevice, HCURSOR hCursor, BOOL bAddWatermark)
{
    // The Windows cursor is drawn over the D3D11 frame; there is no device cursor to fill.
    (void)pd3dDevice, (void)bAddWatermark;
    SetCursor(hCursor);
    return S_OK;
}
#else
// 0xBB3720 (index name SetDeviceCursor)
HRESULT D3DUtil_SetDeviceCursor(GfxDevice* pd3dDevice, HCURSOR hCursor, BOOL bAddWatermark)
{
    HRESULT             hr             = E_FAIL;
    ICONINFO            iconinfo;
    BOOL                bBWCursor;
    GfxSurface*  pCursorSurface = NULL;
    HDC                 hdcColor       = NULL;
    HDC                 hdcMask        = NULL;
    HDC                 hdcScreen      = NULL;
    BITMAP              bm;
    DWORD               dwWidth;
    DWORD               dwHeightSrc;
    DWORD               dwHeightDest;
    BITMAPINFO          bmi;
    COLORREF*           pcrArrayColor  = NULL;
    COLORREF*           pcrArrayMask   = NULL;
    DWORD*              pBitmap;
    HGDIOBJ             hgdiobjOld;
    D3DLOCKED_RECT      lr;

    ZeroMemory(&iconinfo, sizeof(iconinfo));
    if ( !GetIconInfo(hCursor, &iconinfo) )
        goto End;

    if ( 0 == GetObject((HGDIOBJ)iconinfo.hbmMask, sizeof(BITMAP), (LPVOID)&bm) )
        goto End;
    dwWidth = bm.bmWidth;
    dwHeightSrc = bm.bmHeight;

    // A black-and-white cursor stacks the AND mask over the XOR mask in hbmMask.
    if ( iconinfo.hbmColor == NULL )
    {
        bBWCursor = TRUE;
        dwHeightDest = dwHeightSrc / 2;
    }
    else
    {
        bBWCursor = FALSE;
        dwHeightDest = dwHeightSrc;
    }

    // Create a surface for the fullscreen cursor.
    if ( FAILED(hr = pd3dDevice->CreateOffscreenPlainSurface(dwWidth, dwHeightDest, D3DFMT_A8R8G8B8,
                                                             D3DPOOL_SCRATCH, &pCursorSurface, NULL)) )
    {
        goto End;
    }

    pcrArrayMask = new DWORD[dwWidth * dwHeightSrc];

    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = dwWidth;
    bmi.bmiHeader.biHeight = dwHeightSrc;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    hdcScreen = GetDC(NULL);
    hdcMask = CreateCompatibleDC(hdcScreen);
    if ( hdcMask == NULL )
    {
        hr = E_FAIL;
        goto End;
    }
    hgdiobjOld = SelectObject(hdcMask, iconinfo.hbmMask);
    GetDIBits(hdcMask, iconinfo.hbmMask, 0, dwHeightSrc, pcrArrayMask, &bmi, DIB_RGB_COLORS);
    SelectObject(hdcMask, hgdiobjOld);

    if ( !bBWCursor )
    {
        pcrArrayColor = new DWORD[dwWidth * dwHeightDest];
        hdcColor = CreateCompatibleDC(hdcScreen);
        if ( hdcColor == NULL )
        {
            hr = E_FAIL;
            goto End;
        }
        SelectObject(hdcColor, iconinfo.hbmColor);
        GetDIBits(hdcColor, iconinfo.hbmColor, 0, dwHeightDest, pcrArrayColor, &bmi, DIB_RGB_COLORS);
    }

    // Transfer the cursor image into the surface (the DIB rows are bottom-up).
    pCursorSurface->LockRect(&lr, NULL, 0);
    pBitmap = (DWORD*)lr.pBits;
    for ( UINT y = 0; y < dwHeightDest; y++ )
    {
        for ( UINT x = 0; x < dwWidth; x++ )
        {
            COLORREF crColor;
            COLORREF crMask;
            if ( bBWCursor )
            {
                crColor = pcrArrayMask[dwWidth * (dwHeightDest - 1 - y) + x];
                crMask = pcrArrayMask[dwWidth * (dwHeightSrc - 1 - y) + x];
            }
            else
            {
                crColor = pcrArrayColor[dwWidth * (dwHeightDest - 1 - y) + x];
                crMask = pcrArrayMask[dwWidth * (dwHeightDest - 1 - y) + x];
            }
            if ( crMask == 0 )
                pBitmap[dwWidth * y + x] = 0xff000000 | crColor;
            else
                pBitmap[dwWidth * y + x] = 0x00000000;

            // bAddWatermark: small grey "D3D" letters in the upper-left corner, to tell the D3D cursor
            // from the Windows cursor.
            if ( bAddWatermark && x < 12 && y < 5 )
            {
                // 11.. 11.. 11.. .... CCC0
                // 1.1. ..1. 1.1. .... A2A0
                // 1.1. .1.. 1.1. .... A4A0
                // 1.1. ..1. 1.1. .... A2A0
                // 11.. 11.. 11.. .... CCC0
                const WORD wMask[5] = { 0xccc0, 0xa2a0, 0xa4a0, 0xa2a0, 0xccc0 };
                if ( wMask[y] & (1 << (15 - x)) )
                    pBitmap[dwWidth * y + x] |= 0xff808080;
            }
        }
    }
    pCursorSurface->UnlockRect();

    // Set the device cursor.
    if ( FAILED(hr = pd3dDevice->SetCursorProperties(iconinfo.xHotspot, iconinfo.yHotspot, pCursorSurface)) )
        goto End;

    hr = S_OK;

End:
    if ( iconinfo.hbmMask != NULL )
        DeleteObject(iconinfo.hbmMask);
    if ( iconinfo.hbmColor != NULL )
        DeleteObject(iconinfo.hbmColor);
    if ( hdcScreen != NULL )
        ReleaseDC(NULL, hdcScreen);
    if ( hdcColor != NULL )
        DeleteDC(hdcColor);
    if ( hdcMask != NULL )
        DeleteDC(hdcMask);
    delete[] pcrArrayColor;
    delete[] pcrArrayMask;
    if ( pCursorSurface != NULL )
        pCursorSurface->Release();
    return hr;
}
#endif

// 0xBB4140 (lib:d3dutil)
LPCTSTR D3DUtil_D3DFormatToString(D3DFORMAT format, bool bWithPrefix)
{
    LPCTSTR pstr = NULL;
    switch ( format )
    {
    case D3DFMT_UNKNOWN:             pstr = TEXT("D3DFMT_UNKNOWN"); break;
    case D3DFMT_R8G8B8:              pstr = TEXT("D3DFMT_R8G8B8"); break;
    case D3DFMT_A8R8G8B8:            pstr = TEXT("D3DFMT_A8R8G8B8"); break;
    case D3DFMT_X8R8G8B8:            pstr = TEXT("D3DFMT_X8R8G8B8"); break;
    case D3DFMT_R5G6B5:              pstr = TEXT("D3DFMT_R5G6B5"); break;
    case D3DFMT_X1R5G5B5:            pstr = TEXT("D3DFMT_X1R5G5B5"); break;
    case D3DFMT_A1R5G5B5:            pstr = TEXT("D3DFMT_A1R5G5B5"); break;
    case D3DFMT_A4R4G4B4:            pstr = TEXT("D3DFMT_A4R4G4B4"); break;
    case D3DFMT_R3G3B2:              pstr = TEXT("D3DFMT_R3G3B2"); break;
    case D3DFMT_A8:                  pstr = TEXT("D3DFMT_A8"); break;
    case D3DFMT_A8R3G3B2:            pstr = TEXT("D3DFMT_A8R3G3B2"); break;
    case D3DFMT_X4R4G4B4:            pstr = TEXT("D3DFMT_X4R4G4B4"); break;
    case D3DFMT_A2B10G10R10:         pstr = TEXT("D3DFMT_A2B10G10R10"); break;
    case D3DFMT_A8B8G8R8:            pstr = TEXT("D3DFMT_A8B8G8R8"); break;
    case D3DFMT_X8B8G8R8:            pstr = TEXT("D3DFMT_X8B8G8R8"); break;
    case D3DFMT_G16R16:              pstr = TEXT("D3DFMT_G16R16"); break;
    case D3DFMT_A2R10G10B10:         pstr = TEXT("D3DFMT_A2R10G10B10"); break;
    case D3DFMT_A16B16G16R16:        pstr = TEXT("D3DFMT_A16B16G16R16"); break;
    case D3DFMT_A8P8:                pstr = TEXT("D3DFMT_A8P8"); break;
    case D3DFMT_P8:                  pstr = TEXT("D3DFMT_P8"); break;
    case D3DFMT_L8:                  pstr = TEXT("D3DFMT_L8"); break;
    case D3DFMT_A8L8:                pstr = TEXT("D3DFMT_A8L8"); break;
    case D3DFMT_A4L4:                pstr = TEXT("D3DFMT_A4L4"); break;
    case D3DFMT_V8U8:                pstr = TEXT("D3DFMT_V8U8"); break;
    case D3DFMT_L6V5U5:              pstr = TEXT("D3DFMT_L6V5U5"); break;
    case D3DFMT_X8L8V8U8:            pstr = TEXT("D3DFMT_X8L8V8U8"); break;
    case D3DFMT_Q8W8V8U8:            pstr = TEXT("D3DFMT_Q8W8V8U8"); break;
    case D3DFMT_V16U16:              pstr = TEXT("D3DFMT_V16U16"); break;
    case D3DFMT_A2W10V10U10:         pstr = TEXT("D3DFMT_A2W10V10U10"); break;
    case D3DFMT_UYVY:                pstr = TEXT("D3DFMT_UYVY"); break;
    case D3DFMT_YUY2:                pstr = TEXT("D3DFMT_YUY2"); break;
    case D3DFMT_DXT1:                pstr = TEXT("D3DFMT_DXT1"); break;
    case D3DFMT_DXT2:                pstr = TEXT("D3DFMT_DXT2"); break;
    case D3DFMT_DXT3:                pstr = TEXT("D3DFMT_DXT3"); break;
    case D3DFMT_DXT4:                pstr = TEXT("D3DFMT_DXT4"); break;
    case D3DFMT_DXT5:                pstr = TEXT("D3DFMT_DXT5"); break;
    case D3DFMT_D16_LOCKABLE:        pstr = TEXT("D3DFMT_D16_LOCKABLE"); break;
    case D3DFMT_D32:                 pstr = TEXT("D3DFMT_D32"); break;
    case D3DFMT_D15S1:               pstr = TEXT("D3DFMT_D15S1"); break;
    case D3DFMT_D24S8:               pstr = TEXT("D3DFMT_D24S8"); break;
    case D3DFMT_D24X8:               pstr = TEXT("D3DFMT_D24X8"); break;
    case D3DFMT_D24X4S4:             pstr = TEXT("D3DFMT_D24X4S4"); break;
    case D3DFMT_D16:                 pstr = TEXT("D3DFMT_D16"); break;
    case D3DFMT_L16:                 pstr = TEXT("D3DFMT_L16"); break;
    case D3DFMT_VERTEXDATA:          pstr = TEXT("D3DFMT_VERTEXDATA"); break;
    case D3DFMT_INDEX16:             pstr = TEXT("D3DFMT_INDEX16"); break;
    case D3DFMT_INDEX32:             pstr = TEXT("D3DFMT_INDEX32"); break;
    case D3DFMT_Q16W16V16U16:        pstr = TEXT("D3DFMT_Q16W16V16U16"); break;
    case D3DFMT_MULTI2_ARGB8:        pstr = TEXT("D3DFMT_MULTI2_ARGB8"); break;
    case D3DFMT_R16F:                pstr = TEXT("D3DFMT_R16F"); break;
    case D3DFMT_G16R16F:             pstr = TEXT("D3DFMT_G16R16F"); break;
    case D3DFMT_A16B16G16R16F:       pstr = TEXT("D3DFMT_A16B16G16R16F"); break;
    case D3DFMT_R32F:                pstr = TEXT("D3DFMT_R32F"); break;
    case D3DFMT_G32R32F:             pstr = TEXT("D3DFMT_G32R32F"); break;
    case D3DFMT_A32B32G32R32F:       pstr = TEXT("D3DFMT_A32B32G32R32F"); break;
    case D3DFMT_CxV8U8:              pstr = TEXT("D3DFMT_CxV8U8"); break;
    default:                         pstr = TEXT("Unknown format"); break;
    }
    // The client's copy strips the prefix wherever "D3DFMT_" occurs (_mbsstr non-NULL); every name
    // above starts with it.
    if ( bWithPrefix || strstr(pstr, TEXT("D3DFMT_")) == NULL )
        return pstr;
    else
        return pstr + lstrlen(TEXT("D3DFMT_"));
}

// 0xBB4CD0 (lib:d3dutil)
LPCTSTR D3DUtil_D3DDevTypeToString(D3DDEVTYPE devType)
{
    switch ( devType )
    {
    case D3DDEVTYPE_HAL: return TEXT("D3DDEVTYPE_HAL");
    case D3DDEVTYPE_SW:  return TEXT("D3DDEVTYPE_SW");
    case D3DDEVTYPE_REF: return TEXT("D3DDEVTYPE_REF");
    default:             return TEXT("Unknown devType");
    }
}

// 0xBB4D00 (lib:d3dutil)
LPCTSTR D3DUtil_MultisampleTypeToString(D3DMULTISAMPLE_TYPE MultiSampleType)
{
    switch ( MultiSampleType )
    {
    case D3DMULTISAMPLE_NONE:       return TEXT("D3DMULTISAMPLE_NONE");
    case D3DMULTISAMPLE_NONMASKABLE: return TEXT("D3DMULTISAMPLE_NONMASKABLE");
    case D3DMULTISAMPLE_2_SAMPLES:  return TEXT("D3DMULTISAMPLE_2_SAMPLES");
    case D3DMULTISAMPLE_3_SAMPLES:  return TEXT("D3DMULTISAMPLE_3_SAMPLES");
    case D3DMULTISAMPLE_4_SAMPLES:  return TEXT("D3DMULTISAMPLE_4_SAMPLES");
    case D3DMULTISAMPLE_5_SAMPLES:  return TEXT("D3DMULTISAMPLE_5_SAMPLES");
    case D3DMULTISAMPLE_6_SAMPLES:  return TEXT("D3DMULTISAMPLE_6_SAMPLES");
    case D3DMULTISAMPLE_7_SAMPLES:  return TEXT("D3DMULTISAMPLE_7_SAMPLES");
    case D3DMULTISAMPLE_8_SAMPLES:  return TEXT("D3DMULTISAMPLE_8_SAMPLES");
    case D3DMULTISAMPLE_9_SAMPLES:  return TEXT("D3DMULTISAMPLE_9_SAMPLES");
    case D3DMULTISAMPLE_10_SAMPLES: return TEXT("D3DMULTISAMPLE_10_SAMPLES");
    case D3DMULTISAMPLE_11_SAMPLES: return TEXT("D3DMULTISAMPLE_11_SAMPLES");
    case D3DMULTISAMPLE_12_SAMPLES: return TEXT("D3DMULTISAMPLE_12_SAMPLES");
    case D3DMULTISAMPLE_13_SAMPLES: return TEXT("D3DMULTISAMPLE_13_SAMPLES");
    case D3DMULTISAMPLE_14_SAMPLES: return TEXT("D3DMULTISAMPLE_14_SAMPLES");
    case D3DMULTISAMPLE_15_SAMPLES: return TEXT("D3DMULTISAMPLE_15_SAMPLES");
    case D3DMULTISAMPLE_16_SAMPLES: return TEXT("D3DMULTISAMPLE_16_SAMPLES");
    default:                        return TEXT("Unknown Multisample Type");
    }
}

// 0xBB4E00 (lib:d3dutil)
LPCTSTR D3DUtil_PresentIntervalToString(UINT pi)
{
    switch ( pi )
    {
    case D3DPRESENT_INTERVAL_IMMEDIATE: return TEXT("D3DPRESENT_INTERVAL_IMMEDIATE");
    case D3DPRESENT_INTERVAL_DEFAULT:   return TEXT("D3DPRESENT_INTERVAL_DEFAULT");
    case D3DPRESENT_INTERVAL_ONE:       return TEXT("D3DPRESENT_INTERVAL_ONE");
    case D3DPRESENT_INTERVAL_TWO:       return TEXT("D3DPRESENT_INTERVAL_TWO");
    case D3DPRESENT_INTERVAL_THREE:     return TEXT("D3DPRESENT_INTERVAL_THREE");
    case D3DPRESENT_INTERVAL_FOUR:      return TEXT("D3DPRESENT_INTERVAL_FOUR");
    default:                            return TEXT("Unknown PresentInterval");
    }
}
