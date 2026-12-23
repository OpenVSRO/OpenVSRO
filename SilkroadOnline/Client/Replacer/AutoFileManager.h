#pragma once

#include <windows.h>
#include <string>

class IFileManager;

// AutoFileManager.h: the owner of GFXFileManager.dll (RTTI CAutoFileManager, one
// vtable slot, 0x0C bytes). It loads the DLL and creates file managers with it;
// m_nRef counts the managers that are not released, and the DLL is not unloaded
// while it is not 0. Replacer's copy is the std::string build with the launcher's
// CreateObject parameter order.
class CAutoFileManager
{
public:
    CAutoFileManager();
    virtual ~CAutoFileManager();                                            // 0

    // Unloads the current DLL (fails while managers are alive) and loads strPath.
    bool LoadDll(std::string strPath);
    // Unloads the DLL. True when nothing was loaded. The "Ref != 0" message box
    // and false while managers are alive.
    bool FreeDll();
    // Creates a manager of dwType and opens the container strName with it (the
    // key pszKey and nMode go to OpenContainer; dwOption, when not 0, is the
    // dll callback of slot 41). NULL without a DLL or when the container does
    // not open (the manager is released again).
    IFileManager* CreateObject(std::string strName, DWORD dwType, int nMode,
                               DWORD dwOption, const char* pszKey);
    // Hands pObject back to the DLL and counts it down. Nothing without a DLL
    // or a null object.
    void ReleaseObject(IFileManager* pObject);

public:
    HMODULE m_hDll;     // +04
    int     m_nRef;     // +08
};

C_ASSERT(sizeof(CAutoFileManager) == 0x0C);
