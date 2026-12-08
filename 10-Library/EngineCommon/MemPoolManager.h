#pragma once

#ifdef SRO_CLIENT

#include <map>

#include "EngineCommon/AllocPool.h"

// CMemPoolManager (IMemory.h, sro_client only; RTTI .?AVCMemPoolManager@@, vftable 0xE08E38 with
// the scalar deleting destructor 0xB93680, 0x14 bytes): the client's size-class allocator. Every
// requested size gets its own CAllocPool (type name "CMEMPMGR", items of the size + 4, automatic
// block size); an allocation is the item's object with the owning pool in its first DWORD, the
// caller gets the address behind it. The one instance is g_MemPoolManager (0xED7CD8); WinMain
// clears it after the message loop (ClearAll), its atexit destructor clears it again.
class CMemPoolManager
{
public:
    // 0xB935B0: an empty map, m_nFlag 0.
    CMemPoolManager();
    // 0xB935F0: ClearAll, then the map's destructor.
    virtual ~CMemPoolManager();                                                 // 0

    // 0xB9C340: the pool of nSize + 4 bytes (created on first use: CAllocPool("CMEMPMGR",
    // nSize + 4, -1, m_nFlag, FALSE) with the object at +4 of the item (m_nObjOffset 4,
    // m_nObjSize2 nSize); a failed new crashes on those stores), an item from it, the pool in its
    // first DWORD; returns the address behind it.
    void* Alloc(size_t nSize);
    // 0xB960B0: the pool from the DWORD before p; none asserts "MemCacheConfer(%X)" (905) and
    // returns FALSE. Else CheckFree of the item, which goes back to the pool's free list (not
    // poisoned; the last item in use frees the pool's blocks); TRUE.
    BOOL Free(void* p);
    // 0x831F30: every pool is deleted (slot 0 with 1), then the map is cleared.
    void ClearAll();

public:
    DWORD   m_nFlag;                                // +04 the flag of the pools it creates
    std::map<size_t, CAllocPool*>   m_mapPool;      // +08 item size (nSize + 4) -> pool
};

extern CMemPoolManager g_MemPoolManager;    // 0xED7CD8

// 0xB9C6B0 / 0xB96130 (__cdecl, many client callers): g_MemPoolManager.Alloc / Free.
void* MemCacheAlloc(size_t nSize);
BOOL MemCacheFree(void* p);

#endif  // SRO_CLIENT
