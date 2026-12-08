#pragma once

#ifndef AUTOFILEMANAGER_LAUNCHER
#include <winsock2.h>
#endif
#include <windows.h>

#include <string>

class IFileManager;

// AutoFileManager.h: the owner of GFXFileManager.dll (RTTI CAutoFileManager, vftable of 1 slot,
// 0x0C bytes). It loads the DLL and creates file managers with it; m_nRef counts the managers
// that are not released, and the DLL is not unloaded while it is not 0.
//
// One source for two builds:
// - the server's navigation data loader (the member CMapLoader +0x1C; SR_GameServer);
// - the launcher (Client\Launcher, vftable 0x492b44: one owner for Media.pk2, one for the pack
//   file set of the file transfer manager, CPackFileManager in 20-Framework\ClientNet\FileTransMgrFM.h). Its
//   build defines AUTOFILEMANAGER_LAUNCHER. Its strings are the launcher's LString
//   (BSLib\PoolStl.h, which the launcher includes before this header), FreeDll and
//   ReleaseObject are members, the destructor is inline and CreateObject takes its parameters in
//   another order.

#ifdef AUTOFILEMANAGER_LAUNCHER
#include "BSLib/PoolStl.h"
typedef LString AUTOFM_STRING;
#else
typedef std::string AUTOFM_STRING;
#endif

class CAutoFileManager
{
public:
    // Server: inline in CMapLoader's static constructor (chunk 123).
    CAutoFileManager()
        : m_hDll(NULL), m_nRef(0)
    {
    }
#ifdef AUTOFILEMANAGER_LAUNCHER
    // Launcher: deleting destructor 0x401090: unloads the DLL like FreeDll.
    virtual ~CAutoFileManager()                                                 // 0
    {
        FreeDll();
    }

    // Launcher 0x408560: unloads the current DLL (fails like FreeDll) and loads strPath.
    bool LoadDll(AUTOFM_STRING strPath);
    // Launcher 0x401050: "Ref != 0" message box and false while managers are alive, else
    // unloads the DLL. True when nothing was loaded.
    bool FreeDll();

    // Launcher 0x408670: creates a manager of dwType and opens the container strName with it
    // (the key pszKey and nMode go to OpenContainer). NULL without a DLL or when the container
    // does not open (the manager is released again).
    IFileManager* CreateObject(AUTOFM_STRING strName, DWORD dwType, int nMode, DWORD dwOption,
                                  const char* pszKey);
    // Inline in its callers: hands pObject back to the DLL (when one is loaded) and counts it.
    void ReleaseObject(IFileManager* pObject);
#else
    // CAutoFileManager::scalar_deleting_dtor (0x9B2DC0, chunk 58; inline in ~CMapLoader):
    // "Ref != 0" message box while managers are alive, else the DLL is unloaded.
    virtual ~CAutoFileManager();                                                // 0

    // sub_9B2C90 (owner in esi, retn 0x1C): unloads the current DLL (a "Ref != 0" message box
    // and false while managers are alive) and loads strPath. al: the result; the upper bytes of
    // eax are left from the last call (no caller reads them).
    bool LoadDll(AUTOFM_STRING strPath);
    // sub_9B2B40 (owner in ecx, dwOption in edx): a manager of dwType (SetCallback(dwOption)
    // unless it is 0) that opens the container strName with pszKey / nMode. NULL without a DLL
    // or when the container does not open (the manager is released again).
    IFileManager* CreateObject(DWORD dwOption, AUTOFM_STRING strName, DWORD dwType, int nMode,
                               const char* pszKey);
#ifdef SRO_CLIENT
    // sro_client (CPackFileManager::ReleaseAll 0x4C7810): the launcher's two helpers, used by the
    // shared 20-Framework\ClientNet\FileTransMgrFM.cpp. Not in the server build.
    bool FreeDll();
    void ReleaseObject(IFileManager* pObject);
#endif
#endif

public:
    HMODULE m_hDll;     // +04
    int     m_nRef;     // +08
};

C_ASSERT(sizeof(CAutoFileManager) == 0x0C);
