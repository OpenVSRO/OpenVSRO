#pragma once

#include <windows.h>

#include "BSLib/thread/ServiceObject.h"

class CTask;
class CThreadManager;

// The job of the engine's I/O tasks (listener, session sockets, datagrams): its threads run the
// handlers of the engine's CNetIoContext. The tasks share the context, so stopping one stops the I/O
// of the engine.
class CProactor : public CServiceObject
{
    BS_DECLARE_DYNCREATE(CProactor)

public:
    virtual DWORD Run(volatile LONG* pbStop, INT_PTR nIndex);
    virtual int SignalStop();
};

// Sets up a task registered by CNetEngine::RegisterProactor: message queue, job created from pClass
// and initialised with (pTask, pParam). Returns the job's Initialize result.
BOOL Proactor_Create(CRuntimeClass* pClass, CTask* pTask, CThreadManager* pThreadManager,
                     void* pParam);
