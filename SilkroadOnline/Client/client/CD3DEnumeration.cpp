#include "client/CD3DEnumeration.h"

#include <stdlib.h>      // qsort

#include "client/D3DAdapterInfo.h"
#include "client/D3DDeviceInfo.h"
#include "client/D3DDeviceCombo.h"

// --- free static format-bit helpers of the SDK framework (d3denumeration.cpp). Index owners "free". ---

// 0xBB24F0: colour-channel bits of a display/back-buffer format.
static int GetColorChannelBits(D3DFORMAT fmt)
{
    switch (fmt)
    {
    case D3DFMT_R8G8B8:
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:      return 8;
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:      return 5;
    case D3DFMT_A4R4G4B4:
    case D3DFMT_X4R4G4B4:      return 4;
    case D3DFMT_R3G3B2:
    case D3DFMT_A8R3G3B2:      return 2;
    case D3DFMT_A2B10G10R10:
    case D3DFMT_A2R10G10B10:   return 10;
    default:                   return 0;
    }
}

// 0xBB2560: alpha-channel bits of a back-buffer format.
static int GetAlphaChannelBits(D3DFORMAT fmt)
{
    switch (fmt)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_A8R3G3B2:      return 8;
    case D3DFMT_A1R5G5B5:      return 1;
    case D3DFMT_A4R4G4B4:      return 4;
    case D3DFMT_A2B10G10R10:
    case D3DFMT_A2R10G10B10:   return 2;
    default:                   return 0;
    }
}

// 0xBB25D0: depth bits of a depth-stencil format.
static int GetDepthBits(D3DFORMAT fmt)
{
    switch (fmt)
    {
    case D3DFMT_D32:           return 32;
    case D3DFMT_D15S1:         return 15;
    case D3DFMT_D24S8:
    case D3DFMT_D24X8:
    case D3DFMT_D24X4S4:       return 24;
    case D3DFMT_D16:           return 16;
    default:                   return 0;
    }
}

// 0xBB2630: stencil bits of a depth-stencil format.
static int GetStencilBits(D3DFORMAT fmt)
{
    switch (fmt)
    {
    case D3DFMT_D15S1:         return 1;
    case D3DFMT_D24S8:         return 8;
    case D3DFMT_D24X4S4:       return 4;
    default:                   return 0;
    }
}

// 0xBB2750: qsort comparator over D3DDISPLAYMODE: Width, Height, Format, RefreshRate ascending.
static int __cdecl SortModesCallback(const void* pArg1, const void* pArg2)
{
    const D3DDISPLAYMODE* pModeA = (const D3DDISPLAYMODE*)pArg1;
    const D3DDISPLAYMODE* pModeB = (const D3DDISPLAYMODE*)pArg2;
    if (pModeA->Width  > pModeB->Width)  return 1;
    if (pModeA->Width  < pModeB->Width)  return -1;
    if (pModeA->Height > pModeB->Height) return 1;
    if (pModeA->Height < pModeB->Height) return -1;
    if (pModeA->Format > pModeB->Format) return 1;
    if (pModeA->Format < pModeB->Format) return -1;
    if (pModeA->RefreshRate > pModeB->RefreshRate) return 1;
    if (pModeA->RefreshRate < pModeB->RefreshRate) return -1;
    return 0;
}

// 0x00BB2710
CD3DEnumeration::CD3DEnumeration()
{
    m_pAdapterInfoList          = NULL;   // +0x08
    m_pAllowedAdapterFormatList = NULL;   // +0x2C
    m_dwMinFullscreenWidth      = 640;
    m_dwMinFullscreenHeight     = 480;
    m_dwMinColorChannelBits     = 5;
    m_dwMinAlphaChannelBits     = 0;
    m_dwMinDepthBits            = 15;
    m_dwMinStencilBits          = 0;
    m_bUsesDepthBuffer          = 0;
    m_bUsesMixedVP              = 1;
    m_bRequiresWindowed         = 0;
    m_bRequiresFullscreen       = 0;
}

// 0x00BB2C40
CD3DEnumeration::~CD3DEnumeration()
{
    if (m_pAdapterInfoList)
    {
        for (UINT i = 0; i < m_pAdapterInfoList->Count(); ++i)
        {
            D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)m_pAdapterInfoList->GetPtr(i);
            if (pAdapterInfo)
                delete pAdapterInfo;
        }
        delete m_pAdapterInfoList;
    }
    if (m_pAllowedAdapterFormatList)
    {
        delete m_pAllowedAdapterFormatList;
        m_pAllowedAdapterFormatList = NULL;
    }
}

// 0x00BB3260
HRESULT CD3DEnumeration::Enumerate()
{
    // The set of adapter formats actually supported this run (accumulated over all adapters, deduped).
    // Destructed on every return path.
    CArrayList adapterFormatList(AL_VALUE, sizeof(D3DFORMAT));

    if (!m_pD3D)
        return E_FAIL;

    // A previous enumeration's lists are freed as the destructor frees them.
    if (m_pAdapterInfoList)
    {
        for (UINT i = 0; i < m_pAdapterInfoList->Count(); ++i)
        {
            D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)m_pAdapterInfoList->GetPtr(i);
            if (pAdapterInfo)
                delete pAdapterInfo;
        }
        delete m_pAdapterInfoList;
    }
    if (m_pAllowedAdapterFormatList)
        delete m_pAllowedAdapterFormatList;
    m_pAdapterInfoList          = new CArrayList(AL_REFERENCE, 0);
    m_pAllowedAdapterFormatList = new CArrayList(AL_VALUE, sizeof(D3DFORMAT));
    if (!m_pAllowedAdapterFormatList)
        return E_OUTOFMEMORY;

    static const D3DFORMAT kAllowedAdapterFormats[] =
    {
        D3DFMT_X8R8G8B8, D3DFMT_X1R5G5B5, D3DFMT_R5G6B5, D3DFMT_A2R10G10B10,
    };
    for (int i = 0; i < 4; ++i)
    {
        D3DFORMAT adapterFmt = kAllowedAdapterFormats[i];
        HRESULT hr = m_pAllowedAdapterFormatList->Add(&adapterFmt);
        if (hr < 0)
            return hr;
    }

    UINT nAdapterCount = m_pD3D->GetAdapterCount();
    for (UINT ordinal = 0; ordinal < nAdapterCount; ++ordinal)
    {
        D3DAdapterInfo* pAdapterInfo = new D3DAdapterInfo;
        if (!pAdapterInfo)
            return E_OUTOFMEMORY;

        pAdapterInfo->pDisplayModeList = new CArrayList(AL_VALUE, sizeof(D3DDISPLAYMODE));
        pAdapterInfo->pDeviceInfoList  = new CArrayList(AL_REFERENCE, 0);
        if (!pAdapterInfo->pDisplayModeList || !pAdapterInfo->pDeviceInfoList)
        {
            delete pAdapterInfo;
            return E_OUTOFMEMORY;
        }

        pAdapterInfo->AdapterOrdinal = ordinal;
        m_pD3D->GetAdapterIdentifier(ordinal, 0, &pAdapterInfo->AdapterIdentifier);

        for (UINT f = 0; f < m_pAllowedAdapterFormatList->Count(); ++f)
        {
            D3DFORMAT adapterFmt = *(D3DFORMAT*)m_pAllowedAdapterFormatList->GetPtr(f);
            UINT nModeCount = m_pD3D->GetAdapterModeCount(ordinal, adapterFmt);
            for (UINT m = 0; m < nModeCount; ++m)
            {
                D3DDISPLAYMODE mode;
                m_pD3D->EnumAdapterModes(ordinal, adapterFmt, m, &mode);
                if (mode.Width  >= m_dwMinFullscreenWidth &&
                    mode.Height >= m_dwMinFullscreenHeight &&
                    (UINT)GetColorChannelBits(mode.Format) >= m_dwMinColorChannelBits)
                {
                    pAdapterInfo->pDisplayModeList->Add(&mode);
                    if (!adapterFormatList.Contains(&mode.Format))
                        adapterFormatList.Add(&mode.Format);
                }
            }
        }

        // Sort the accepted modes in place (base = address of entry 0; harmless when the list is empty).
        qsort(pAdapterInfo->pDisplayModeList->GetPtr(0), pAdapterInfo->pDisplayModeList->Count(),
              sizeof(D3DDISPLAYMODE), SortModesCallback);

        HRESULT hr = EnumerateDevices(pAdapterInfo, &adapterFormatList);
        if (hr < 0)
        {
            delete pAdapterInfo;
            return hr;
        }

        if (pAdapterInfo->pDeviceInfoList->Count() > 0)
            m_pAdapterInfoList->Add(pAdapterInfo);
        else
            delete pAdapterInfo;
    }

    return S_OK;
}

// 0x00BB3100
HRESULT CD3DEnumeration::EnumerateDevices(D3DAdapterInfo* pAdapterInfo, CArrayList* pAdapterFormatList)
{
    static const D3DDEVTYPE kDeviceTypes[] = { D3DDEVTYPE_HAL, D3DDEVTYPE_SW, D3DDEVTYPE_REF };
    for (int i = 0; i < 3; ++i)
    {
        D3DDEVTYPE deviceType = kDeviceTypes[i];

        D3DDeviceInfo* pDeviceInfo = new D3DDeviceInfo;
        if (!pDeviceInfo)
            return E_OUTOFMEMORY;

        pDeviceInfo->pDeviceComboList = new CArrayList(AL_REFERENCE, 0);
        if (!pDeviceInfo->pDeviceComboList)
        {
            delete pDeviceInfo;
            return E_OUTOFMEMORY;
        }

        pDeviceInfo->AdapterOrdinal = pAdapterInfo->AdapterOrdinal;
        pDeviceInfo->DeviceType     = deviceType;

        if (FAILED(m_pD3D->GetDeviceCaps(pAdapterInfo->AdapterOrdinal, deviceType, &pDeviceInfo->Caps)))
        {
            delete pDeviceInfo;
            continue;
        }

        HRESULT hr = EnumerateDeviceCombos(pDeviceInfo, pAdapterFormatList);
        if (hr < 0)
        {
            delete pDeviceInfo;
            return hr;
        }

        if (pDeviceInfo->pDeviceComboList->Count() > 0)
            pAdapterInfo->pDeviceInfoList->Add(pDeviceInfo);
        else
            delete pDeviceInfo;
    }

    return S_OK;
}

// 0x00BB2D80
HRESULT CD3DEnumeration::EnumerateDeviceCombos(D3DDeviceInfo* pDeviceInfo, CArrayList* pAdapterFormatList)
{
    static const D3DFORMAT kBackBufferFormats[] =
    {
        D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_A2R10G10B10,
        D3DFMT_R5G6B5,   D3DFMT_A1R5G5B5, D3DFMT_X1R5G5B5,
    };

    for (UINT a = 0; a < pAdapterFormatList->Count(); ++a)
    {
        D3DFORMAT adapterFmt = *(D3DFORMAT*)pAdapterFormatList->GetPtr(a);
        for (int b = 0; b < 6; ++b)
        {
            D3DFORMAT backBufferFmt = kBackBufferFormats[b];
            if ((UINT)GetAlphaChannelBits(backBufferFmt) < m_dwMinAlphaChannelBits)
                continue;

            for (int windowed = 0; windowed < 2; ++windowed)
            {
                if (windowed && m_bRequiresFullscreen)
                    continue;
                if (!windowed && m_bRequiresWindowed)
                    continue;
                if (FAILED(m_pD3D->CheckDeviceType(pDeviceInfo->AdapterOrdinal, pDeviceInfo->DeviceType,
                                                   adapterFmt, backBufferFmt, (BOOL)windowed)))
                    continue;

                D3DDeviceCombo* pDeviceCombo = new D3DDeviceCombo;
                if (!pDeviceCombo)
                    return E_OUTOFMEMORY;

                pDeviceCombo->pDepthStencilFormatList   = new CArrayList(AL_VALUE, sizeof(D3DFORMAT));
                pDeviceCombo->pMultiSampleTypeList      = new CArrayList(AL_VALUE, sizeof(D3DMULTISAMPLE_TYPE));
                pDeviceCombo->pMultiSampleQualityList   = new CArrayList(AL_VALUE, sizeof(DWORD));
                pDeviceCombo->pDSMSConflictList         = new CArrayList(AL_VALUE, sizeof(DSMSConflict));
                pDeviceCombo->pVertexProcessingTypeList = new CArrayList(AL_VALUE, sizeof(VERTEXPROCESSING_TYPE));
                pDeviceCombo->pPresentIntervalList      = new CArrayList(AL_VALUE, sizeof(UINT));
                if (!pDeviceCombo->pDepthStencilFormatList || !pDeviceCombo->pMultiSampleTypeList ||
                    !pDeviceCombo->pMultiSampleQualityList || !pDeviceCombo->pDSMSConflictList ||
                    !pDeviceCombo->pVertexProcessingTypeList || !pDeviceCombo->pPresentIntervalList)
                {
                    delete pDeviceCombo;
                    return E_OUTOFMEMORY;
                }

                pDeviceCombo->AdapterOrdinal   = pDeviceInfo->AdapterOrdinal;
                pDeviceCombo->DeviceType       = pDeviceInfo->DeviceType;
                pDeviceCombo->AdapterFormat    = adapterFmt;
                pDeviceCombo->BackBufferFormat = backBufferFmt;
                pDeviceCombo->IsWindowed       = windowed;   // quirk: original writes only the low byte

                if (m_bUsesDepthBuffer)
                {
                    BuildDepthStencilFormatList(pDeviceCombo);
                    if (pDeviceCombo->pDepthStencilFormatList->Count() == 0)
                    {
                        delete pDeviceCombo;
                        continue;
                    }
                }

                BuildMultiSampleTypeList(pDeviceCombo);
                if (pDeviceCombo->pMultiSampleTypeList->Count() == 0)
                {
                    delete pDeviceCombo;
                    continue;
                }

                BuildDepthStencilMultiSampleConflictList(pDeviceCombo);

                BuildVertexProcessingTypeList(pDeviceInfo, pDeviceCombo);
                if (pDeviceCombo->pVertexProcessingTypeList->Count() == 0)
                {
                    delete pDeviceCombo;
                    continue;
                }

                BuildPresentIntervalList(pDeviceInfo, pDeviceCombo);
                pDeviceInfo->pDeviceComboList->Add(pDeviceCombo);
            }
        }
    }

    return S_OK;
}

// 0x00BB27D0
void CD3DEnumeration::BuildDepthStencilFormatList(D3DDeviceCombo* pDeviceCombo)
{
    static const D3DFORMAT kDepthStencilFormats[] =
    {
        D3DFMT_D16, D3DFMT_D15S1, D3DFMT_D24X8, D3DFMT_D24S8, D3DFMT_D24X4S4, D3DFMT_D32,
    };
    for (int i = 0; i < 6; ++i)
    {
        D3DFORMAT dsFmt = kDepthStencilFormats[i];
        if ((UINT)GetDepthBits(dsFmt)   >= m_dwMinDepthBits &&
            (UINT)GetStencilBits(dsFmt) >= m_dwMinStencilBits &&
            SUCCEEDED(m_pD3D->CheckDeviceFormat(pDeviceCombo->AdapterOrdinal, pDeviceCombo->DeviceType,
                                                pDeviceCombo->AdapterFormat, D3DUSAGE_DEPTHSTENCIL,
                                                D3DRTYPE_SURFACE, dsFmt)) &&
            SUCCEEDED(m_pD3D->CheckDepthStencilMatch(pDeviceCombo->AdapterOrdinal, pDeviceCombo->DeviceType,
                                                     pDeviceCombo->AdapterFormat, pDeviceCombo->BackBufferFormat,
                                                     dsFmt)))
        {
            pDeviceCombo->pDepthStencilFormatList->Add(&dsFmt);
        }
    }
}

// 0x00BB28A0
void CD3DEnumeration::BuildMultiSampleTypeList(D3DDeviceCombo* pDeviceCombo)
{
    for (UINT t = 0; t <= 16; ++t)
    {
        D3DMULTISAMPLE_TYPE multiSampleType = (D3DMULTISAMPLE_TYPE)t;
        DWORD dwQualityLevels = 0;
        if (SUCCEEDED(m_pD3D->CheckDeviceMultiSampleType(pDeviceCombo->AdapterOrdinal, pDeviceCombo->DeviceType,
                                                         pDeviceCombo->BackBufferFormat,
                                                         (BOOL)(BYTE)pDeviceCombo->IsWindowed,
                                                         multiSampleType, &dwQualityLevels)))
        {
            pDeviceCombo->pMultiSampleTypeList->Add(&multiSampleType);
            pDeviceCombo->pMultiSampleQualityList->Add(&dwQualityLevels);
        }
    }
}

// 0x00BB2990
void CD3DEnumeration::BuildVertexProcessingTypeList(D3DDeviceInfo* pDeviceInfo, D3DDeviceCombo* pDeviceCombo)
{
    if (pDeviceInfo->Caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)
    {
        if (pDeviceInfo->Caps.DevCaps & D3DDEVCAPS_PUREDEVICE)
        {
            if (!m_ConfirmDeviceCallback ||
                m_ConfirmDeviceCallback(&pDeviceInfo->Caps, PURE_HARDWARE_VP,
                                        pDeviceCombo->AdapterFormat, pDeviceCombo->BackBufferFormat))
            {
                VERTEXPROCESSING_TYPE vp = PURE_HARDWARE_VP;
                pDeviceCombo->pVertexProcessingTypeList->Add(&vp);
            }
        }
        if (!m_ConfirmDeviceCallback ||
            m_ConfirmDeviceCallback(&pDeviceInfo->Caps, HARDWARE_VP,
                                    pDeviceCombo->AdapterFormat, pDeviceCombo->BackBufferFormat))
        {
            VERTEXPROCESSING_TYPE vp = HARDWARE_VP;
            pDeviceCombo->pVertexProcessingTypeList->Add(&vp);
        }
        if (m_bUsesMixedVP &&
            (!m_ConfirmDeviceCallback ||
             m_ConfirmDeviceCallback(&pDeviceInfo->Caps, MIXED_VP,
                                     pDeviceCombo->AdapterFormat, pDeviceCombo->BackBufferFormat)))
        {
            VERTEXPROCESSING_TYPE vp = MIXED_VP;
            pDeviceCombo->pVertexProcessingTypeList->Add(&vp);
        }
    }
    if (!m_ConfirmDeviceCallback ||
        m_ConfirmDeviceCallback(&pDeviceInfo->Caps, SOFTWARE_VP,
                                pDeviceCombo->AdapterFormat, pDeviceCombo->BackBufferFormat))
    {
        VERTEXPROCESSING_TYPE vp = SOFTWARE_VP;
        pDeviceCombo->pVertexProcessingTypeList->Add(&vp);
    }
}

// 0x00BB2CB0
void CD3DEnumeration::BuildDepthStencilMultiSampleConflictList(D3DDeviceCombo* pDeviceCombo)
{
    for (UINT i = 0; i < pDeviceCombo->pDepthStencilFormatList->Count(); ++i)
    {
        D3DFORMAT dsFmt = *(D3DFORMAT*)pDeviceCombo->pDepthStencilFormatList->GetPtr(i);
        for (UINT j = 0; j < pDeviceCombo->pMultiSampleTypeList->Count(); ++j)
        {
            D3DMULTISAMPLE_TYPE multiSampleType = *(D3DMULTISAMPLE_TYPE*)pDeviceCombo->pMultiSampleTypeList->GetPtr(j);
            if (FAILED(m_pD3D->CheckDeviceMultiSampleType(pDeviceCombo->AdapterOrdinal, pDeviceCombo->DeviceType,
                                                          dsFmt, (BOOL)(BYTE)pDeviceCombo->IsWindowed,
                                                          multiSampleType, NULL)))
            {
                DSMSConflict conflict;
                conflict.DepthStencilFormat = dsFmt;
                conflict.MultiSampleType    = multiSampleType;
                pDeviceCombo->pDSMSConflictList->Add(&conflict);
            }
        }
    }
}

// 0x00BB2A90 (static __stdcall)
void CD3DEnumeration::BuildPresentIntervalList(D3DDeviceInfo* pDeviceInfo, D3DDeviceCombo* pDeviceCombo)
{
    static const UINT kPresentIntervals[] =
    {
        D3DPRESENT_INTERVAL_IMMEDIATE, D3DPRESENT_INTERVAL_DEFAULT, D3DPRESENT_INTERVAL_ONE,
        D3DPRESENT_INTERVAL_TWO,       D3DPRESENT_INTERVAL_THREE,   D3DPRESENT_INTERVAL_FOUR,
    };
    for (int i = 0; i < 6; ++i)
    {
        UINT interval = kPresentIntervals[i];
        if (pDeviceCombo->IsWindowed &&
            (interval == D3DPRESENT_INTERVAL_TWO ||
             interval == D3DPRESENT_INTERVAL_THREE ||
             interval == D3DPRESENT_INTERVAL_FOUR))
            continue;
        if (interval == D3DPRESENT_INTERVAL_DEFAULT ||
            (pDeviceInfo->Caps.PresentationIntervals & interval))
        {
            pDeviceCombo->pPresentIntervalList->Add(&interval);
        }
    }
}
