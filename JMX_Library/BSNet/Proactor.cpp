#include "Proactor.h"

#include "BSLib/thread/Task.h"
#include "BSNet/NetEngine.h"
#include "BSNet/QueMT.h"

BS_IMPLEMENT_DYNCREATE(CProactor, &CServiceObject::classCServiceObject)

DWORD CProactor::Run(volatile LONG* pbStop, INT_PTR /*nIndex*/)
{
    if (*pbStop)
        return 0;
    InterlockedIncrement(&m_nActive);
    NetEngine_Cast(g_pNetEngine)->m_IoContext.Run();
    InterlockedDecrement(&m_nActive);
    return 0;
}

int CProactor::SignalStop()
{
    if (g_pNetEngine)
        NetEngine_Cast(g_pNetEngine)->m_IoContext.Stop();
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Proactor_Create

BOOL Proactor_Create(CRuntimeClass* pClass, CTask* pTask, CThreadManager* pThreadManager,
                     void* pParam)
{
    pTask->m_pThreadManager = pThreadManager;

    pTask->m_pQueue = new CQueMT<CMsg*>;
    pTask->m_desc.pOwner = pTask;

    CServiceObject* pJob = static_cast<CServiceObject*>(pClass->CreateObject());
    pTask->m_desc.pJob = pJob;
    if (!pJob)          // a class without factory, or a faulting one
        return FALSE;
    return pJob->Initialize(pTask, pParam);
}
