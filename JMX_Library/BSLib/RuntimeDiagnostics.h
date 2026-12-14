#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

// Local diagnostics only. No network submission, GUI, engine or SQL dependency.
namespace RuntimeDiagnostics
{
inline HMODULE LoadSystemDbgHelp()
{
    char path[MAX_PATH];
    UINT size = GetSystemDirectoryA(path, MAX_PATH);
    if (!size || size >= MAX_PATH || strcat_s(path, "\\dbghelp.dll")) return NULL;
    return LoadLibraryA(path);
}

inline bool ReportDirectory(char* path)
{
    DWORD size = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (!size || size >= MAX_PATH) return false;
    char* slash = strrchr(path, '\\');
    if (!slash) return false;
    slash[1] = 0;
    if (strcat_s(path, MAX_PATH, "Report")) return false;
    return CreateDirectoryA(path, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}

struct CrashFiles
{
    char text[MAX_PATH];
    char dump[MAX_PATH];
    DWORD error;
};

#pragma pack(push, 4)
struct DumpException
{
    DWORD thread;
    EXCEPTION_POINTERS* exception;
    BOOL clientPointers;
};
#pragma pack(pop)
typedef char DumpExceptionPacking[(offsetof(DumpException, exception) == 4 &&
    sizeof(DumpException) == (sizeof(void*) == 8 ? 16 : 12)) ? 1 : -1];
typedef BOOL (WINAPI* WriteDump)(HANDLE, DWORD, HANDLE, DWORD, DumpException*, void*, void*);

inline bool WriteCrash(EXCEPTION_POINTERS* exception, DWORD thread, CrashFiles* output = NULL)
{
    CrashFiles files; memset(&files, 0, sizeof(files));
    char folder[MAX_PATH], executable[MAX_PATH];
    if (!ReportDirectory(folder) || !GetModuleFileNameA(NULL, executable, MAX_PATH)) return false;
    const char* name = strrchr(executable, '\\'); name = name ? name + 1 : executable;
    SYSTEMTIME time; GetLocalTime(&time);
    static volatile LONG serial = 0;
    char base[MAX_PATH];
    if (sprintf_s(base, "%s\\%s-%lu-%04u%02u%02u-%02u%02u%02u-%03u-%ld",
        folder, name, GetCurrentProcessId(), time.wYear, time.wMonth, time.wDay,
        time.wHour, time.wMinute, time.wSecond, time.wMilliseconds,
        InterlockedIncrement(&serial)) < 0) return false;
    if (sprintf_s(files.text, "%s.txt", base) < 0 ||
        sprintf_s(files.dump, "%s.dmp", base) < 0) return false;

    FILE* text = NULL;
    fopen_s(&text, files.text, "wb");
    if (text)
    {
        fprintf(text, "Executable: %s\r\nArchitecture: %s\r\nProcess: %lu\r\nThread: %lu\r\n",
            executable, sizeof(void*) == 8 ? "AMD64" : "x86", GetCurrentProcessId(), thread);
        fprintf(text, "CaptureType: %s\r\n", !exception ? "initialization snapshot (no exception)" :
            (exception->ExceptionRecord && exception->ExceptionRecord->ExceptionCode == 0xE0421880 ?
             "diagnostics self-test (intentional)" : "exception"));
        if (exception && exception->ExceptionRecord)
        {
            EXCEPTION_RECORD* record = exception->ExceptionRecord;
            fprintf(text, "ExceptionCode: 0x%08lX\r\nExceptionAddress: %p\r\n",
                record->ExceptionCode, record->ExceptionAddress);
            MEMORY_BASIC_INFORMATION memory;
            char image[MAX_PATH];
            if (VirtualQuery(record->ExceptionAddress, &memory, sizeof(memory)) &&
                GetModuleFileNameA((HMODULE)memory.AllocationBase, image, MAX_PATH))
                fprintf(text, "FaultModule: %s\r\nModuleOffset: 0x%I64X\r\n", image,
                    (unsigned __int64)((UINT_PTR)record->ExceptionAddress - (UINT_PTR)memory.AllocationBase));
            for (DWORD i = 0; i < record->NumberParameters && i < EXCEPTION_MAXIMUM_PARAMETERS; ++i)
                fprintf(text, "ExceptionParameter[%lu]: 0x%I64X\r\n", i,
                    (unsigned __int64)record->ExceptionInformation[i]);
        }
        fflush(text);
    }

    // The adjacent legacy dbghelp.dll may be x86. Load the matching Windows system DLL.
    HMODULE library = LoadSystemDbgHelp();
    WriteDump writeDump = library ? (WriteDump)GetProcAddress(library, "MiniDumpWriteDump") : NULL;
    bool success = false;
    static volatile LONG dumpBusy = 0;
    bool locked = InterlockedCompareExchange(&dumpBusy, 1, 0) == 0;
    if (writeDump && locked)
    {
        HANDLE file = CreateFileA(files.dump, GENERIC_WRITE, FILE_SHARE_READ, NULL,
            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE)
        {
            DumpException info = { thread, exception, FALSE };
            // Normal dump plus thread information: stacks, contexts and exception are retained.
            success = writeDump(GetCurrentProcess(), GetCurrentProcessId(), file, 0x1000,
                exception ? &info : NULL, NULL, NULL) != FALSE;
            if (!success) files.error = GetLastError();
            FlushFileBuffers(file); CloseHandle(file);
        }
        else files.error = GetLastError();
    }
    else files.error = !locked ? ERROR_BUSY : (library ? ERROR_PROC_NOT_FOUND : GetLastError());
    if (locked) InterlockedExchange(&dumpBusy, 0);
    if (library) FreeLibrary(library);
    if (text)
    {
        fprintf(text, "Dump: %s\r\nDumpStatus: %s\r\nDumpWin32Error: %lu\r\n",
            files.dump, success ? "written" : "failed", files.error);
        fclose(text);
    }
    if (output) *output = files;
    return success;
}
}
