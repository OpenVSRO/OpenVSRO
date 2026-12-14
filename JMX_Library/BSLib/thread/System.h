#pragma once

#include <windows.h>

#include "BSLib/SingletonT.h"

class CSockSystem;
class CTaskManager;
class CThreadManager;

class CSystem;

// The library build of the singleton step of CSystem: no assert (GlobalManager 0x4D4590,
// SR_GameServer 0x981BD2).
template <>
class CSingletonT<CSystem>
{
public:
    CSingletonT();

    ~CSingletonT()
    {
        ms_pInstance = NULL;
    }

    static CSystem* GetInstance()
    {
        return ms_pInstance;
    }

public:
    static CSystem* ms_pInstance;
};

// Owner of the network engine's process-wide subsystems. One static instance (g_System) is
// built before main; CNetEngine reaches it through CSystem::GetInstance().
class CSystem : public CSingletonT<CSystem>
{
public:
    CSystem();
    virtual ~CSystem();                         // 0

    // Cleans up Winsock, stops all queues and joins workers before deleting tasks,
    // the thread manager and the socket system.
    void ReleaseSubsystems();

public:
    CSockSystem*    m_pSockSystem;      // +4
    CTaskManager*   m_pTaskManager;     // +8
    CThreadManager* m_pThreadManager;   // +C
};

C_ASSERT(FIELD_OFFSET(CSystem, m_pSockSystem) == sizeof(void*));
C_ASSERT(sizeof(CSystem) == 4 * sizeof(void*));

extern CSystem g_System;
