#include "CrashDump.h"
#include "BSLib/RuntimeDiagnostics.h"

BYTE g_bCrashDumpWritten = 0;

struct CRASHDUMP_REQUEST
{
    DWORD dwThreadID;
    EXCEPTION_POINTERS* pExceptionInfo;
};

// Retains the original framework entry points for all server variants.
DWORD WINAPI CrashDump_WriteDump(LPVOID parameter)
{
    CRASHDUMP_REQUEST* request = (CRASHDUMP_REQUEST*)parameter;
    bool written = RuntimeDiagnostics::WriteCrash(request->pExceptionInfo, request->dwThreadID);
    if (written) g_bCrashDumpWritten = 1;
    return EXCEPTION_EXECUTE_HANDLER;
}

LONG WINAPI CrashDump_TopLevelExceptionFilter(EXCEPTION_POINTERS* exception)
{
    if (!exception) return EXCEPTION_EXECUTE_HANDLER;
    CRASHDUMP_REQUEST request = { GetCurrentThreadId(), exception };
    if (exception->ExceptionRecord && exception->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW)
    {
        HANDLE worker = CreateThread(NULL, 0x20000, CrashDump_WriteDump, &request, 0, NULL);
        if (worker)
        {
            WaitForSingleObject(worker, INFINITE);
            CloseHandle(worker);
            return EXCEPTION_EXECUTE_HANDLER;
        }
    }
    return CrashDump_WriteDump(&request);
}

void CrashDump_InstallFilter()
{
    SetUnhandledExceptionFilter(CrashDump_TopLevelExceptionFilter);
}
