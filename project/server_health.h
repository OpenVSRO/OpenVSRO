#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>

// ABI-independent process health. Logging severity alone never establishes failure.
namespace ServerHealth {
enum Status { Loading, Ready, Offline, Error };
struct Snapshot { Status status; bool initialized; int database; DWORD failures; char phase[80],detail[384]; };
struct State {
    CRITICAL_SECTION lock;Snapshot value;char path[MAX_PATH];
    State(){InitializeCriticalSection(&lock);ZeroMemory(&value,sizeof(value));value.status=Loading;strcpy_s(value.phase,"Starting");strcpy_s(value.detail,"Waiting for server initialization");path[0]=0;}
    ~State(){DeleteCriticalSection(&lock);}
};
inline State& Get(){static State state;return state;}
inline const char* Name(Status status){return status==Ready?"Ready":status==Offline?"Offline":status==Error?"Error":"Loading";}
inline const char* DatabaseName(int database){return database==2?"Connected":database==3?"Error":database==1?"Initializing":"Not used yet";}
inline void Read(Snapshot* out){State& s=Get();EnterCriticalSection(&s.lock);*out=s.value;LeaveCriticalSection(&s.lock);}
inline void Persist(State& s)
{
    if(!s.path[0]){
        char exe[MAX_PATH],name[MAX_PATH],folder[MAX_PATH];DWORD size=GetModuleFileNameA(NULL,exe,MAX_PATH);
        char* slash=size&&size<MAX_PATH?strrchr(exe,'\\'):NULL;if(!slash)return;
        strcpy_s(name,slash+1);*slash=0;
        if(sprintf_s(folder,"%s\\Report",exe)<0)return;
        if(!CreateDirectoryA(folder,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
        if(sprintf_s(s.path,"%s\\%s-%lu.health",folder,name,GetCurrentProcessId())<0){s.path[0]=0;return;}
    }
    char detail[384],phase[80];strcpy_s(detail,s.value.detail);strcpy_s(phase,s.value.phase);
    for(size_t i=0;i<strlen(detail);++i)if(detail[i]=='\r'||detail[i]=='\n')detail[i]=' ';
    for(size_t i=0;i<strlen(phase);++i)if(phase[i]=='\r'||phase[i]=='\n')phase[i]=' ';
    char text[1024],temp[MAX_PATH];SYSTEMTIME time;GetLocalTime(&time);
    int size=sprintf_s(text,"[Health]\r\nPID=%lu\r\nState=%s\r\nInitialized=%d\r\nDatabase=%s\r\nFailures=%lu\r\nPhase=%s\r\nDetail=%s\r\nUpdated=%04u-%02u-%02u %02u:%02u:%02u\r\n",GetCurrentProcessId(),Name(s.value.status),s.value.initialized?1:0,DatabaseName(s.value.database),s.value.failures,phase,detail,time.wYear,time.wMonth,time.wDay,time.wHour,time.wMinute,time.wSecond);
    if(size<=0||sprintf_s(temp,"%s.tmp",s.path)<0)return;
    HANDLE file=CreateFileA(temp,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;DWORD written;BOOL success=WriteFile(file,text,size,&written,NULL);CloseHandle(file);
    if(success&&written==(DWORD)size)MoveFileExA(temp,s.path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
inline void Phase(const char* phase,const char* detail)
{
    State& s=Get();EnterCriticalSection(&s.lock);
    if(s.value.status!=Error){s.value.status=Loading;strncpy_s(s.value.phase,phase,_TRUNCATE);strncpy_s(s.value.detail,detail,_TRUNCATE);Persist(s);}
    LeaveCriticalSection(&s.lock);
}
inline void Fail(const char* phase,const char* detail,bool database=false)
{
    State& s=Get();EnterCriticalSection(&s.lock);s.value.failures++;
    if(database)s.value.database=3;
    if(s.value.status!=Error){strncpy_s(s.value.phase,phase,_TRUNCATE);strncpy_s(s.value.detail,detail,_TRUNCATE);}s.value.status=Error;Persist(s);LeaveCriticalSection(&s.lock);
}
inline void Complete()
{
    State& s=Get();EnterCriticalSection(&s.lock);s.value.initialized=true;
    if(s.value.status!=Error&&s.value.status!=Offline){s.value.status=Ready;strcpy_s(s.value.phase,"Initialization complete");strcpy_s(s.value.detail,"Required startup stages completed successfully");}
    Persist(s);LeaveCriticalSection(&s.lock);
}
inline void Disconnected(const char* detail)
{
    State& s=Get();EnterCriticalSection(&s.lock);
    if(s.value.status!=Error){s.value.status=Offline;strcpy_s(s.value.phase,"Connection unavailable");strncpy_s(s.value.detail,detail,_TRUNCATE);Persist(s);}
    LeaveCriticalSection(&s.lock);
}
inline void Reconnected()
{
    State& s=Get();EnterCriticalSection(&s.lock);
    if(s.value.status==Offline){s.value.status=s.value.initialized?Ready:Loading;strcpy_s(s.value.phase,"Parent connection restored");strcpy_s(s.value.detail,"Certification parent is connected");Persist(s);}
    LeaveCriticalSection(&s.lock);
}
inline void Database(bool connected)
{
    State& s=Get();EnterCriticalSection(&s.lock);if(s.value.database!=3){s.value.database=connected?2:1;Persist(s);}LeaveCriticalSection(&s.lock);
}
inline void Stop(){Snapshot current;Read(&current);if(current.status!=Offline)Disconnected("Server shutdown requested");}
inline bool Contains(const char* text,const char* part)
{
    size_t size=strlen(part);for(;*text;++text)if(_strnicmp(text,part,size)==0)return true;return false;
}
inline void ObserveLog(const char* text)
{
    if(Contains(text,"local overlap job exception")||Contains(text,"Local data initialization failed")||Contains(text,"Module initialization failed"))
        Fail("Data / module initialization",text);
    else if(Contains(text,"Database Connection was lost"))Fail("Database connection","Database connection was lost; see the event report",true);
}
}
