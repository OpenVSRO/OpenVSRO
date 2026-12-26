#include "AutoFileManager.h"

#include "GFXFileManager/FileManager.h"
#include "GFXFileManager/GFXFileManager.h"

CAutoFileManager::CAutoFileManager()
    : m_hDll(NULL)
    , m_nRef(0)
{
}

CAutoFileManager::~CAutoFileManager()
{
    FreeDll();
}

bool CAutoFileManager::LoadDll(std::string strPath)
{
    if (m_hDll != NULL)
    {
        if (m_nRef != 0)
        {
            ::MessageBoxA(NULL, "Ref != 0", "FreeDll Fail!", 0);
            return false;
        }
        FreeLibrary(m_hDll);
        m_hDll = NULL;
    }
    m_hDll = LoadLibraryA(strPath.c_str());
    return m_hDll != NULL;
}

bool CAutoFileManager::FreeDll()
{
    if (m_hDll != NULL)
    {
        if (m_nRef != 0)
        {
            ::MessageBoxA(NULL, "Ref != 0", "FreeDll Fail!", 0);
            return false;
        }
        FreeLibrary(m_hDll);
        m_hDll = NULL;
    }
    return true;
}

IFileManager* CAutoFileManager::CreateObject(std::string strName, DWORD dwType, int nMode,
                                             DWORD_PTR dwOption, const char* pszKey)
{
    if (m_hDll == NULL)
        return NULL;

    IFileManager* pObject = NULL;
    PFN_GFXDLL_CREATE_OBJECT pfnCreate =
        (PFN_GFXDLL_CREATE_OBJECT)GetProcAddress(m_hDll, "GFXDllCreateObject");
    pfnCreate(dwType, &pObject, GFXDLL_INTERFACE_VERSION);
    if (dwOption != 0)
        pObject->SetCallback((PFN_FM_CALLBACK)dwOption);
    ++m_nRef;

    if (pObject->OpenContainer(strName.c_str(), pszKey, (BYTE)nMode))
        return pObject;

    ReleaseObject(pObject);
    return NULL;
}

void CAutoFileManager::ReleaseObject(IFileManager* pObject)
{
    if (m_hDll == NULL)
        return;
    if (pObject == NULL)
        return;

    PFN_GFXDLL_RELEASE_OBJECT pfnRelease =
        (PFN_GFXDLL_RELEASE_OBJECT)GetProcAddress(m_hDll, "GFXDllReleaseObject");
    pfnRelease(pObject);
    --m_nRef;
}
