#pragma once

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

// Independent of the GUI, network engine and SQL connection. Never records packet bodies.
namespace RuntimeReport
{
struct State
{
    CRITICAL_SECTION lock;
    char path[MAX_PATH];
    bool packets;
    State() : packets(false) { path[0] = 0; InitializeCriticalSection(&lock); }
    ~State() { DeleteCriticalSection(&lock); }
};
inline State& GetState() { static State state; return state; }

inline void Write(const char* category, const char* format, ...)
{
    State& state = GetState();
    EnterCriticalSection(&state.lock);
    if (!state.path[0])
    {
        char module[MAX_PATH];
        DWORD size = GetModuleFileNameA(NULL, module, MAX_PATH);
        char* slash = size && size < MAX_PATH ? strrchr(module, '\\') : NULL;
        if (!slash) { LeaveCriticalSection(&state.lock); return; }
        char name[MAX_PATH];
        strcpy_s(name, slash + 1);
        *slash = 0;
        char folder[MAX_PATH];
        if (sprintf_s(folder, "%s\\Report", module) < 0 ||
            (!CreateDirectoryA(folder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) ||
            sprintf_s(state.path, "%s\\%s-%lu.txt", folder, name, GetCurrentProcessId()) < 0)
        { state.path[0] = 0; LeaveCriticalSection(&state.lock); return; }
    }
    HANDLE file = CreateFileA(state.path, FILE_APPEND_DATA | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER length;
        if (GetFileSizeEx(file, &length) && length.QuadPart >= 16 * 1024 * 1024)
        {
            CloseHandle(file);
            char previous[MAX_PATH];
            if (sprintf_s(previous, "%s.previous", state.path) >= 0)
                MoveFileExA(state.path, previous, MOVEFILE_REPLACE_EXISTING);
            file = CreateFileA(state.path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
                OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        }
        if (file != INVALID_HANDLE_VALUE)
        {
            char message[8192];
            va_list args;
            va_start(args, format);
            _vsnprintf_s(message, sizeof(message), _TRUNCATE, format, args);
            va_end(args);
            SYSTEMTIME time; GetLocalTime(&time);
            char line[8448];
            int count = sprintf_s(line, "%04u-%02u-%02u %02u:%02u:%02u.%03u tid=%lu [%s] %s\r\n",
                time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute,
                time.wSecond, time.wMilliseconds, GetCurrentThreadId(), category, message);
            DWORD written;
            if (count > 0) WriteFile(file, line, count, &written, NULL);
            CloseHandle(file);
        }
    }
    LeaveCriticalSection(&state.lock);
}
}
