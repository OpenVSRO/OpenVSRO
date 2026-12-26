#pragma once

#include <windows.h>
#include <list>
#include <string.h>
#include <string>

#include "BSLib/BSAlloc.h"
#include "BSLib/BSDebug.h"
#include "BSLib/Que.h"
#include "BSLib/thread/SynchObject.h"

void NetEngineLog(DWORD dwFlags, const char* pszFormat, ...);

// Flags of the AllocItemBlock failure log.
// AgentServer 0x468170 (and the other instances)
#define CHUNK_ALLOCATOR_LOG_FLAGS 0x2000000

// The part of a chunk pool that does not depend on the type of its objects: the free list, the
// blocks and the counters. Not in the original, where every pool has its own copy of this code: the
// compiler would have to generate it for each of the several hundred pooled classes.
class CChunkPool
{
public:
    // 0x46e980: NULL or empty -> "Unknown".
    void SetName(const char* pszName)
    {
        if (pszName && lstrlenA(pszName) > 0)
            m_strName.assign(pszName, strlen(pszName));
        else
            m_strName.assign("Unknown", 7);
    }

    void GetStats(DWORD& dwTotal, DWORD& dwUsed, DWORD& dwFree)
    {
        dwTotal = m_nCapacity;
        dwUsed = m_nInUse;
        if (m_nInUse > m_nCapacity)
            BSAssertFail();
        dwFree = dwTotal >= dwUsed ? dwTotal - dwUsed : 0;
    }

protected:
    CChunkPool(DWORD dwInitParam, int nItemsPerBlock, const char* pszName)
    {
        m_nItemsPerBlock = nItemsPerBlock;
        m_nInUse = 0;
        m_dwInitParam = dwInitParam;
        m_dw4 = 0;
        m_nCapacity = 0;
        SetName(pszName);
    }

    ~CChunkPool()
    {
    }

    // The next free object, NULL when the free list is empty.
    void* TakeFreeItem()
    {
        void* p;
        m_FreeQue.Pop(p);
        return p;
    }

    void ReturnItem(void* p)
    {
        if (!p)
        {
            BSAssertFail();
            return;
        }
        m_FreeQue.Push(p);
        --m_nInUse;
    }

    // Takes over an array of m_nItemsPerBlock objects of nItemSize bytes.
    void AddBlock(void* pBlock, size_t nItemSize)
    {
        m_Blocks.push_back(pBlock);
        for (int i = 0; i < m_nItemsPerBlock; ++i)
            m_FreeQue.Push((BYTE*)pBlock + i * nItemSize);
        m_nCapacity = m_nItemsPerBlock * (DWORD)m_Blocks.size();
    }

    // Forgets every block; pfnDelete deletes one.
    void ReleaseBlocks(void (*pfnDelete)(void* pBlock))
    {
        for (BlockList::iterator it = m_Blocks.begin(); it != m_Blocks.end(); ++it)
            pfnDelete(*it);
        m_Blocks.clear();
        m_FreeQue.m_Que.clear();
        m_nInUse = 0;
        m_nCapacity = 0;
    }

    typedef std::list<void*, BSAlloc<void*>::Type> BlockList;

public:
    DWORD_PTR     m_dw4;
    int           m_nItemsPerBlock;
    CQue<void*>   m_FreeQue;
    BlockList     m_Blocks;
    DWORD         m_dwInitParam;
    DWORD         m_nInUse;
    DWORD         m_nCapacity;
    std::string   m_strName;
};

// Pool that allocates T in arrays of m_nItemsPerBlock and hands them out from a free list.
// m_pfnInit (may be NULL) runs on every object taken from the free list.
template <class T>
class CChunkAllocatorST : public CChunkPool
{
public:
    typedef void (T::*PFN_INIT)(DWORD);

    // AgentServer 0x46f8d0: the pool has a name (m_strName), "Unknown" when none is given.
    CChunkAllocatorST(PFN_INIT pfnInit = NULL, DWORD dwInitParam = 0, int nItemsPerBlock = 500,
                      const char* pszName = NULL)
        : CChunkPool(dwInitParam, nItemsPerBlock, pszName)
    {
        m_pfnInit = pfnInit;
    }

    ~CChunkAllocatorST()
    {
        FreeAllBlocks();
    }

    T* Alloc()
    {
        T* p = PopFree();
        if (!p)
        {
            AllocItemBlock();
            p = PopFree();
        }
        if (!p)
            return NULL;
        ++m_nInUse;
        return p;
    }

    void Free(T* p)
    {
        ReturnItem(p);
    }

    T* PopFree()
    {
        T* p = static_cast<T*>(TakeFreeItem());
        if (p && m_pfnInit)
            (p->*m_pfnInit)(m_dwInitParam);
        return p;
    }

    // Adds one block when the free list is empty.
    BOOL AllocItemBlock()
    {
        if (m_nItemsPerBlock <= 0 || m_FreeQue.GetSize())
            return FALSE;

        T* pBlock = new T[m_nItemsPerBlock];
        if (!pBlock)
        {
            NetEngineLog(CHUNK_ALLOCATOR_LOG_FLAGS, "CChunkAllocatorST::AllocItemBlock() Failed");
            return FALSE;
        }
        AddBlock(pBlock, sizeof(T));
        return TRUE;
    }

    void FreeAllBlocks()
    {
        ReleaseBlocks(&DeleteBlock);
    }

private:
    static void DeleteBlock(void* pBlock)
    {
        delete[] static_cast<T*>(pBlock);
    }

public:
    PFN_INIT      m_pfnInit;
};

// Same pool behind a critical section.
template <class T>
class CChunkAllocatorMT : public CChunkAllocatorST<T>
{
public:
    typedef typename CChunkAllocatorST<T>::PFN_INIT PFN_INIT;

    // AgentServer 0x46dd20
    CChunkAllocatorMT(PFN_INIT pfnInit = NULL, DWORD dwInitParam = 0, int nItemsPerBlock = 500,
                      const char* pszName = NULL)
        : CChunkAllocatorST<T>(pfnInit, dwInitParam, nItemsPerBlock, pszName)
    {
    }

    ~CChunkAllocatorMT()
    {
        CSingleLockBS lock(&m_cs, TRUE);
        this->FreeAllBlocks();
    }

    T* Alloc()
    {
        CSingleLockBS lock(&m_cs, TRUE);
        return CChunkAllocatorST<T>::Alloc();
    }

    void Free(T* p)
    {
        CSingleLockBS lock(&m_cs, TRUE);
        CChunkAllocatorST<T>::Free(p);
    }

    void GetStats(DWORD& dwTotal, DWORD& dwUsed, DWORD& dwFree)
    {
        CSingleLockBS lock(&m_cs, TRUE);
        CChunkAllocatorST<T>::GetStats(dwTotal, dwUsed, dwFree);
    }

public:
    CCriticalSectionBS m_cs;            // +0x5C
};
