#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;

// The asynchronous jobs of a character (CGObjChar): timed state changes that run in the game
// world pass. RTTI .?AUAsyncJob@@ (a struct; the base of AJStateChanger); its interface is the
// vftable of AJStateChanger (0xadf210).
struct AsyncJob
{
public:
    virtual void Init(CGObjChar* pOwner) = 0;                   // 0
    virtual void Clear() = 0;                                   // 1
    // One pass of fElapsed seconds; 0 when the job is done (the manager releases it).
    virtual int Update(float fElapsed) = 0;                     // 2
    // Back to the job's pool.
    virtual void ReturnToPool() = 0;                            // 3
    virtual BOOL IsMatch(int nType, int nValue) = 0;            // 4
    virtual BYTE GetType() = 0;                                 // 5

public:
    DWORD   m_dwLocked;     // +4 a job with this set is not removed by RemoveJob
};
