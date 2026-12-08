#include "SimpleThread.h"

#include <process.h>

#include "BSLib/BSDebug.h"

CSimpleThread::CSimpleThread()
{
    m_hThread = NULL;
    m_dwThreadID = 0;
    m_bSuspended = TRUE;
    // BUG(THREAD-001): the thunk is code in the object's (heap) memory; with DEP enforced the
    // new thread faults on its first instruction.
    InitThunk((DWORD_PTR)ThunkProc, this);
}

CSimpleThread::~CSimpleThread()
{
    Close();
}

void __stdcall CSimpleThread::Run(void*)
{
}

BOOL CSimpleThread::Create(void* pArg, unsigned nStackSize, int nPriority)
{
    if (m_hThread)
        return TRUE;

    m_hThread = (HANDLE)_beginthreadex(NULL, nStackSize,
                                       (unsigned (__stdcall*)(void*))GetCodeAddress(), pArg,
                                       CREATE_SUSPENDED, &m_dwThreadID);
    if (!m_hThread)
        return FALSE;

    SetThreadPriority(m_hThread, nPriority);
    return TRUE;
}

// Leaves the thread with a suspend count of exactly one.
BOOL CSimpleThread::Suspend()
{
    if (m_hThread && !m_bSuspended)
    {
        DWORD dwCount = SuspendThread(m_hThread);
        if (dwCount == (DWORD)-1)
        {
            m_bSuspended = FALSE;
            return FALSE;
        }
        for (DWORD i = dwCount; i > 0; --i)
            ResumeThread(m_hThread);
        m_bSuspended = TRUE;
    }
    return TRUE;
}

// Drops the suspend count to zero.
BOOL CSimpleThread::Resume()
{
    if (m_hThread && m_bSuspended == TRUE)
    {
        DWORD dwCount = ResumeThread(m_hThread);
        if (dwCount == (DWORD)-1)
            return FALSE;
        if (dwCount > 1)
        {
            for (DWORD i = dwCount - 1; i > 0; --i)
                ResumeThread(m_hThread);
        }
        m_bSuspended = FALSE;
    }
    return TRUE;
}
