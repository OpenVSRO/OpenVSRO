#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"

// Base of the singletons, RTTI CSingletonT<class T> (always the last base of its class, no data,
// no virtuals). The constructor asserts that there is no instance yet and registers
// static_cast<T*>(this) before the members of the class are built; the destructor clears it after
// them (GlobalManager 0x45DBE0 / 0x45DC00, GatewayServer CIBUVProcess). The framework's own CSystem
// and CFileSystem come from the older library build without the assert (GlobalManager 0x4D4590,
// SR_GameServer 0x981BD2): explicit specializations next to those classes. ms_pInstance is the
// global the modules read (g_pShardDB = CSingletonT<CShardDB>::ms_pInstance, ...).
template <class T>
class CSingletonT
{
public:
    CSingletonT()
    {
        if (ms_pInstance)
            BSAssertFail();
        ms_pInstance = static_cast<T*>(this);
    }

    ~CSingletonT()
    {
        ms_pInstance = NULL;
    }

    static T* GetInstance()
    {
        return ms_pInstance;
    }

public:
    static T* ms_pInstance;
};

template <class T>
T* CSingletonT<T>::ms_pInstance = NULL;
