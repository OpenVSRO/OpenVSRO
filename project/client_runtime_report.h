#pragma once
#include <windows.h>
#include <stdio.h>
#include <intrin.h>
#include "BSLib/RuntimeDiagnostics.h"
namespace ClientRuntimeReport {
inline SRWLOCK& Lock() { static SRWLOCK lock = SRWLOCK_INIT; return lock; }
inline ULONGLONG ClockMs() {
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter); QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart ? (ULONGLONG)(counter.QuadPart / frequency.QuadPart) * 1000 +
        (ULONGLONG)((counter.QuadPart % frequency.QuadPart) * 1000 / frequency.QuadPart) : GetTickCount();
}
inline HANDLE OpenTrace() {
    char folder[MAX_PATH], path[MAX_PATH];
    if (!RuntimeDiagnostics::ReportDirectory(folder)) return INVALID_HANDLE_VALUE;
    sprintf_s(path,"%s\\ClientTrace-%lu.txt",folder,GetCurrentProcessId());
    return CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
}
inline void Line(const char* text) {
    static HANDLE file=OpenTrace(); static unsigned long long total=0;
    AcquireSRWLockExclusive(&Lock());
    if(file!=INVALID_HANDLE_VALUE && total<64ULL*1024*1024) {
        DWORD written=0; WriteFile(file,text,(DWORD)strlen(text),&written,NULL); total+=written;
    }
    ReleaseSRWLockExclusive(&Lock());
}
inline void Event(const char* stage, unsigned opcode, int cursor, int size, const void* caller) {
    char line[384]; sprintf_s(line,"tick=%llu thread=%lu stage=%s opcode=%04X cursor=%d size=%d callerRVA=%llX\r\n",ClockMs(),GetCurrentThreadId(),stage,opcode,cursor,size,caller?(unsigned long long)((UINT_PTR)caller-(UINT_PTR)GetModuleHandle(NULL)):0);
    Line(line);
}
inline void Debug(const char* message) {
    char line[1400]; sprintf_s(line,"tick=%llu thread=%lu DEBUG %s\r\n",ClockMs(),GetCurrentThreadId(),message); Line(line);
}
struct State { volatile LONG64 started; volatile LONG thread; State():started(0),thread(0){} };
inline State& FrameState(){static State s;return s;}
inline LONG64 ReadStamp() {
    AcquireSRWLockShared(&Lock()); LONG64 value=FrameState().started; ReleaseSRWLockShared(&Lock()); return value;
}
inline void SetStamp(LONG64 value) {
    AcquireSRWLockExclusive(&Lock()); FrameState().started=value; ReleaseSRWLockExclusive(&Lock());
}
inline DWORD WINAPI Watch(void*) {
    LONG64 captured=0;
    for(;;) {
        Sleep(1000); LONG64 stamp=ReadStamp();
        if(stamp && stamp!=captured && ClockMs()-(ULONGLONG)stamp>15000) {
            captured=stamp; Event("FRAME_STALL",0,0,0,NULL);
            RuntimeDiagnostics::WriteCrash(NULL,(DWORD)FrameState().thread);
        }
    }
}
struct Frame {
    Frame(){ static HANDLE worker=CreateThread(NULL,0,Watch,NULL,0,NULL); (void)worker;
        FrameState().thread=GetCurrentThreadId(); SetStamp(ClockMs()); }
    ~Frame(){SetStamp(0);}
};
struct Packet {
    unsigned opcode; int* cursor; int size;
    Packet(unsigned op,int* c,int n):opcode(op),cursor(c),size(n){Event("RX_BEGIN",op,*c,n,_ReturnAddress());}
    ~Packet(){Event("RX_END",opcode,*cursor,size,_ReturnAddress());}
};
}
