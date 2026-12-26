#pragma once

#include <atomic>
#include <string>

#include "BSLib/thread/SynchObject.h"
#include "BSNet/Msg.h"

// CMsg pool owned by the network engine, for any number of threads. Not in the original (fix): lock-
// free lists of free messages instead of a critical section and a set of the messages in use, which
// every message of the process went through twice.
//
// The free messages are in several lists, each thread takes from one of them. A message goes back to
// the list it was taken from, so a thread that only allocates and one that only frees share no more
// than that list. CMsg::m_lInUse catches double allocation and double free.
class CMsgPool
{
public:
    typedef void (__cdecl* PFN_DUMP)(DWORD dwOpcode, DWORD dwCount);

    CMsgPool();
    ~CMsgPool();

    CMsg* Alloc();
    void Free(CMsg* pMsg);

    // 0x46e980: NULL or empty -> "Unknown".
    void SetName(const char* pszName);
    // Messages in all, handed out and free.
    void GetCounters(DWORD* pdwTotal, DWORD* pdwUsed, DWORD* pdwFree);

    // AgentServer 0x46e470: counts the handed-out messages per opcode (the inner opcode at data +10
    // for 0x2209 relay messages) and passes every count, then (0xFFFF, total), to the receiver.
    // Nothing without a receiver. While counting, with nThreshold above 10000, the text
    // of every 0x200A log message whose opcode count is already above nThreshold / 2 (the first
    // message of an opcode never is) is appended to <MM-DD-hh-mm>_LogContent.txt in the current
    // directory, at most 1000 lines of up to 500 characters.
    void DumpEntries(int nThreshold);

private:
    enum
    {
        LIST_COUNT  = 16,
        MAX_BLOCKS  = 8192,
        NO_MSG      = 0xFFFFFFFF,
    };

    // The head is the number of the first free message and a count that every change increases, so
    // that a list that changed and changed back is noticed.
    struct FREE_LIST
    {
        std::atomic<ULONGLONG>  qwHead;
        std::atomic<LONG>       nUsed;      // handed out from this list
        BYTE                    abPad[64 - 16];
    };

    static DWORD ThreadList();
    CMsg* FromNumber(DWORD dwNumber) const;
    void PushFree(FREE_LIST& list, CMsg* pMsg);
    CMsg* PopFree(FREE_LIST& list);
    CMsg* TakeFree(DWORD dwList);
    // Adds a block of m_nItemsPerBlock messages to a list. When the allocation throws, the
    // handed-out messages per opcode are appended to MsgAllocatorException.log. Under m_cs.
    BOOL AllocItemBlock(DWORD dwList);
    void WriteAllocatorExceptionLog();
    template <class F> void ForEachUsed(F f);

public:
    PFN_DUMP                m_pfnDump;          // set by CNetEngine::Initialize, NULL before
    volatile LONG           m_nItemsPerBlock;   // at most 0x10000

private:
    FREE_LIST               m_aList[LIST_COUNT];
    struct BLOCK
    {
        CMsg*   pMsgs;
        int     nCount;
    };
    BLOCK                   m_aBlock[MAX_BLOCKS];   // an entry never changes once it is set
    std::atomic<DWORD>      m_nBlocks;
    std::atomic<DWORD>      m_nCapacity;
    // New blocks, the dump, and freeing the big buffer of a message, which the dump may be reading.
    CCriticalSectionBS      m_cs;
    std::string             m_strName;
};
