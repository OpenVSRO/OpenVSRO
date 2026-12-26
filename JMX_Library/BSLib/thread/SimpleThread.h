#pragma once

#include <windows.h>

// Thread object whose thread procedure calls the virtual Run (the original: through a per-object
// code thunk in the object, 14 bytes at +04).
// Threads are always created suspended; m_bSuspended mirrors that.
class CSimpleThread
{
public:
    CSimpleThread();
    virtual ~CSimpleThread();                       // 0

    virtual void __stdcall Run(void* pArg);         // 1

    BOOL Create(void* pArg, unsigned nStackSize, int nPriority);
    BOOL Close();
    BOOL Suspend();
    BOOL Resume();

protected:
    static unsigned __stdcall ThunkProc(CSimpleThread* pThis, void* pArg);
    // The thread procedure: the object and the argument come in a heap block it frees.
    static unsigned __stdcall StartProc(void* pParam);

public:
    HANDLE   m_hThread;         // +14
    BOOL     m_bSuspended;      // +18
    unsigned m_dwThreadID;      // +1C
};
