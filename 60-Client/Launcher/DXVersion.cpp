#include "DXVersion.h"

#include <objbase.h>
#include <oleauto.h>
#include <string.h>

// The DxDiag interfaces of dxdiag.h (DirectX SDK), as far as the detection uses them.
namespace
{

// {A65B8071-3BFE-4213-9A5B-491DA4461CA7}
const CLSID CLSID_DxDiagProvider =
    { 0xA65B8071, 0x3BFE, 0x4213, { 0x9A, 0x5B, 0x49, 0x1D, 0xA4, 0x46, 0x1C, 0xA7 } };
// {9C6B4CB0-23F8-49CC-A3ED-45A55000A6D2}
const IID IID_IDxDiagProvider =
    { 0x9C6B4CB0, 0x23F8, 0x49CC, { 0xA3, 0xED, 0x45, 0xA5, 0x50, 0x00, 0xA6, 0xD2 } };

enum
{
    DXDIAG_DX9_SDK_VERSION  = 111,
};

struct DXDIAG_INIT_PARAMS
{
    DWORD   dwSize;
    DWORD   dwDxDiagHeaderVersion;
    BOOL    bAllowWHQLChecks;
    LPVOID  pReserved;
};

struct IDxDiagContainer : public IUnknown
{
    virtual HRESULT __stdcall GetNumberOfChildContainers(DWORD* pdwCount) = 0;
    virtual HRESULT __stdcall EnumChildContainerNames(DWORD dwIndex, LPWSTR pwszContainer,
                                                      DWORD cchContainer) = 0;
    virtual HRESULT __stdcall GetChildContainer(LPCWSTR pwszContainer,
                                                IDxDiagContainer** ppInstance) = 0;
    virtual HRESULT __stdcall GetNumberOfProps(DWORD* pdwCount) = 0;
    virtual HRESULT __stdcall EnumPropNames(DWORD dwIndex, LPWSTR pwszPropName,
                                            DWORD cchPropName) = 0;
    virtual HRESULT __stdcall GetProp(LPCWSTR pwszPropName, VARIANT* pvarProp) = 0;
};

struct IDxDiagProvider : public IUnknown
{
    virtual HRESULT __stdcall Initialize(DXDIAG_INIT_PARAMS* pParams) = 0;
    virtual HRESULT __stdcall GetRootContainer(IDxDiagContainer** ppInstance) = 0;
};

ULARGE_INTEGER MakeInt64(WORD a, WORD b, WORD c, WORD d)
{
    ULARGE_INTEGER ull;
    ull.HighPart = MAKELONG(b, a);
    ull.LowPart = MAKELONG(d, c);
    return ull;
}

// The original copies the system directory and appends the file name before every query.
HRESULT GetSystemFileVersion(const char* pszSystemDir, const char* pszFile,
                             ULARGE_INTEGER* pllFileVersion)
{
    char szFile[512];
    strcpy_s(szFile, sizeof(szFile), pszSystemDir);
    strcat_s(szFile, sizeof(szFile), pszFile);
    return GetFileVersion(szFile, pllFileVersion);
}

void SetVersion(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter, DWORD dwMajor, DWORD dwMinor,
                char cLetter)
{
    if (pdwMajor)
        *pdwMajor = dwMajor;
    if (pdwMinor)
        *pdwMinor = dwMinor;
    if (pcLetter)
        *pcLetter = cLetter;
}

} // namespace

HRESULT GetDXVersion(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter)
{
    *pdwMajor = 0;
    *pdwMinor = 0;
    bool bGotDirectXVersion = false;
    char cLetter = ' ';
    *pcLetter = ' ';

    if (SUCCEEDED(GetDirectXVersionViaDxDiag(pdwMajor, pdwMinor, &cLetter))
        || SUCCEEDED(GetDirectXVersionViaFileVersions(pdwMajor, pdwMinor, &cLetter)))
    {
        bGotDirectXVersion = true;
    }

    *pcLetter = cLetter;
    return bGotDirectXVersion ? S_OK : E_FAIL;
}

HRESULT GetDirectXVersionViaDxDiag(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter)
{
    bool bGotDirectXVersion = false;
    bool bSuccessGettingMajor = false;
    bool bSuccessGettingMinor = false;
    bool bSuccessGettingLetter = false;

    // COM may already be initialised with another concurrency model; then it is not released.
    bool bCleanupCOM = SUCCEEDED(CoInitialize(NULL));

    IDxDiagProvider* pDxDiagProvider = NULL;
    HRESULT hr = CoCreateInstance(CLSID_DxDiagProvider, NULL, CLSCTX_INPROC_SERVER,
                                  IID_IDxDiagProvider, (LPVOID*)&pDxDiagProvider);
    if (SUCCEEDED(hr))
    {
        DXDIAG_INIT_PARAMS dxDiagInitParam;
        dxDiagInitParam.dwSize = sizeof(DXDIAG_INIT_PARAMS);
        dxDiagInitParam.dwDxDiagHeaderVersion = DXDIAG_DX9_SDK_VERSION;
        dxDiagInitParam.bAllowWHQLChecks = FALSE;
        dxDiagInitParam.pReserved = NULL;

        hr = pDxDiagProvider->Initialize(&dxDiagInitParam);
        if (SUCCEEDED(hr))
        {
            IDxDiagContainer* pDxDiagRoot = NULL;
            IDxDiagContainer* pDxDiagSystemInfo = NULL;
            hr = pDxDiagProvider->GetRootContainer(&pDxDiagRoot);
            if (SUCCEEDED(hr))
            {
                hr = pDxDiagRoot->GetChildContainer(L"DxDiag_SystemInfo", &pDxDiagSystemInfo);
                if (SUCCEEDED(hr))
                {
                    VARIANT var;
                    VariantInit(&var);

                    hr = pDxDiagSystemInfo->GetProp(L"dwDirectXVersionMajor", &var);
                    if (SUCCEEDED(hr) && var.vt == VT_UI4)
                    {
                        if (pdwMajor)
                            *pdwMajor = var.ulVal;
                        bSuccessGettingMajor = true;
                    }
                    VariantClear(&var);

                    hr = pDxDiagSystemInfo->GetProp(L"dwDirectXVersionMinor", &var);
                    if (SUCCEEDED(hr) && var.vt == VT_UI4)
                    {
                        if (pdwMinor)
                            *pdwMinor = var.ulVal;
                        bSuccessGettingMinor = true;
                    }
                    VariantClear(&var);

                    hr = pDxDiagSystemInfo->GetProp(L"szDirectXVersionLetter", &var);
                    if (SUCCEEDED(hr) && var.vt == VT_BSTR && var.bstrVal != NULL)
                    {
                        char szDestination[10];
                        WideCharToMultiByte(CP_ACP, 0, var.bstrVal, -1, szDestination,
                                            sizeof(szDestination), NULL, NULL);
                        if (pcLetter)
                            *pcLetter = szDestination[0];
                        bSuccessGettingLetter = true;
                    }
                    VariantClear(&var);

                    if (bSuccessGettingMajor && bSuccessGettingMinor && bSuccessGettingLetter)
                        bGotDirectXVersion = true;

                    pDxDiagSystemInfo->Release();
                }
                pDxDiagRoot->Release();
            }
        }
        pDxDiagProvider->Release();
    }

    if (bCleanupCOM)
        CoUninitialize();

    return bGotDirectXVersion ? S_OK : E_FAIL;
}

HRESULT GetDirectXVersionViaFileVersions(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter)
{
    ULARGE_INTEGER llFileVersion;
    char szPath[512];
    bool bFound = false;

    if (GetSystemDirectoryA(szPath, MAX_PATH) != 0)
    {
        szPath[MAX_PATH - 1] = 0;

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\ddraw.dll", &llFileVersion)))
        {
            if (CompareLargeInts(llFileVersion, MakeInt64(4, 2, 0, 95)) >= 0)
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 1, 0, ' ');
                bFound = true;
            }
            if (CompareLargeInts(llFileVersion, MakeInt64(4, 3, 0, 1096)) >= 0)
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 2, 0, ' ');
                bFound = true;
            }
            if (CompareLargeInts(llFileVersion, MakeInt64(4, 4, 0, 68)) >= 0)
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 3, 0, ' ');
                bFound = true;
            }
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\d3drg8x.dll", &llFileVersion))
            && CompareLargeInts(llFileVersion, MakeInt64(4, 4, 0, 70)) >= 0)
        {
            SetVersion(pdwMajor, pdwMinor, pcLetter, 3, 0, 'a');
            bFound = true;
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\ddraw.dll", &llFileVersion)))
        {
            if (CompareLargeInts(llFileVersion, MakeInt64(4, 5, 0, 155)) >= 0)
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 5, 0, ' ');
                bFound = true;
            }
            if (CompareLargeInts(llFileVersion, MakeInt64(4, 6, 0, 318)) >= 0)
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 6, 0, ' ');
                bFound = true;
            }
            if (CompareLargeInts(llFileVersion, MakeInt64(4, 6, 0, 436)) >= 0)
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 6, 1, ' ');
                bFound = true;
            }
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\dplayx.dll", &llFileVersion))
            && CompareLargeInts(llFileVersion, MakeInt64(4, 6, 3, 518)) >= 0)
        {
            SetVersion(pdwMajor, pdwMinor, pcLetter, 6, 1, 'a');
            bFound = true;
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\ddraw.dll", &llFileVersion))
            && CompareLargeInts(llFileVersion, MakeInt64(4, 7, 0, 700)) >= 0)
        {
            SetVersion(pdwMajor, pdwMinor, pcLetter, 7, 0, ' ');
            bFound = true;
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\dinput.dll", &llFileVersion))
            && CompareLargeInts(llFileVersion, MakeInt64(4, 7, 0, 716)) >= 0)
        {
            SetVersion(pdwMajor, pdwMinor, pcLetter, 7, 0, 'a');
            bFound = true;
        }

        // From DirectX 8.0 on the Windows 9x (4.x) and Windows 2000 / XP (5.x) files differ.
        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\ddraw.dll", &llFileVersion)))
        {
            WORD wPlatform = HIWORD(llFileVersion.HighPart);
            if ((wPlatform == 4
                 && CompareLargeInts(llFileVersion, MakeInt64(4, 8, 0, 400)) >= 0)
                || (wPlatform == 5
                    && CompareLargeInts(llFileVersion, MakeInt64(5, 1, 2258, 400)) >= 0))
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 8, 0, ' ');
                bFound = true;
            }
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\d3d8.dll", &llFileVersion)))
        {
            WORD wPlatform = HIWORD(llFileVersion.HighPart);
            if ((wPlatform == 4
                 && CompareLargeInts(llFileVersion, MakeInt64(4, 8, 1, 881)) >= 0)
                || (wPlatform == 5
                    && CompareLargeInts(llFileVersion, MakeInt64(5, 1, 2600, 881)) >= 0))
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 8, 1, ' ');
                bFound = true;
            }
            if ((wPlatform == 4
                 && CompareLargeInts(llFileVersion, MakeInt64(4, 8, 1, 901)) >= 0)
                || (wPlatform == 5
                    && CompareLargeInts(llFileVersion, MakeInt64(5, 1, 2600, 901)) >= 0))
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 8, 1, 'a');
                bFound = true;
            }
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\mpg2splt.ax", &llFileVersion))
            && CompareLargeInts(llFileVersion, MakeInt64(6, 3, 1, 885)) >= 0)
        {
            SetVersion(pdwMajor, pdwMinor, pcLetter, 8, 1, 'b');
            bFound = true;
        }

        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\dpnet.dll", &llFileVersion)))
        {
            WORD wPlatform = HIWORD(llFileVersion.HighPart);
            if ((wPlatform == 4
                 && CompareLargeInts(llFileVersion, MakeInt64(4, 9, 0, 134)) >= 0)
                || (wPlatform == 5
                    && CompareLargeInts(llFileVersion, MakeInt64(5, 2, 3677, 134)) >= 0))
            {
                SetVersion(pdwMajor, pdwMinor, pcLetter, 8, 2, ' ');
                bFound = true;
            }
        }

        // Any d3d9.dll means 9.0. Unlike the SDK sample the launcher reports the letter 'b' and
        // returns at once.
        if (SUCCEEDED(GetSystemFileVersion(szPath, "\\d3d9.dll", &llFileVersion)))
        {
            SetVersion(pdwMajor, pdwMinor, pcLetter, 9, 0, 'b');
            return S_OK;
        }

        if (bFound)
            return S_OK;
    }

    SetVersion(pdwMajor, pdwMinor, pcLetter, 0, 0, ' ');
    return S_OK;
}

HRESULT GetFileVersion(const char* pszPath, ULARGE_INTEGER* pllFileVersion)
{
    if (pszPath == NULL || pllFileVersion == NULL)
        return E_INVALIDARG;

    DWORD dwHandle;
    UINT cb = GetFileVersionInfoSizeA(pszPath, &dwHandle);
    if (cb > 0)
    {
        BYTE* pFileVersionBuffer = new BYTE[cb];
        if (pFileVersionBuffer == NULL)
            return E_OUTOFMEMORY;

        if (GetFileVersionInfoA(pszPath, 0, cb, pFileVersionBuffer))
        {
            VS_FIXEDFILEINFO* pVersion = NULL;
            if (VerQueryValueA(pFileVersionBuffer, "\\", (VOID**)&pVersion, &cb)
                && pVersion != NULL)
            {
                pllFileVersion->HighPart = pVersion->dwFileVersionMS;
                pllFileVersion->LowPart = pVersion->dwFileVersionLS;
                delete[] pFileVersionBuffer;
                return S_OK;
            }
        }
        delete[] pFileVersionBuffer;
    }
    return E_FAIL;
}

int CompareLargeInts(ULARGE_INTEGER ullParam1, ULARGE_INTEGER ullParam2)
{
    if (ullParam1.HighPart > ullParam2.HighPart)
        return 1;
    if (ullParam1.HighPart < ullParam2.HighPart)
        return -1;
    if (ullParam1.LowPart > ullParam2.LowPart)
        return 1;
    if (ullParam1.LowPart < ullParam2.LowPart)
        return -1;
    return 0;
}
