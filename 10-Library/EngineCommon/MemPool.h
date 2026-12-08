#pragma once

#include "EngineCommon/AllocPool.h"

// CMemPool<qwTypeName, T, nCount, nFlag> (IMemory.h): the typed pool of plain objects, one RTTI
// class per instantiation, e.g. .?AV?$CMemPool@$0EOFGENDADADDAAAA@USNavMeshInst@@$0DOI@$00@@
// = CMemPool<0x4E564D3030330000 ("NVM003"), SNavMeshInst, 1000, 1>. The object is the item's
// whole payload (CAllocPool of sizeof(T)). Freed objects are poisoned (0xFEEEFEEE) and their
// items go back to the free list; the last item in use frees all blocks.
//
// SR_GameServer: vftable of one slot (the scalar deleting destructor, e.g. 0x9ACE30), 0x50 bytes;
// the static constructors (0x9AC7A0 ...) are the base constructor and the vftable store, the
// destructor (0x9AC820 ...) the two vftable stores and FreeAll.
// sro_client: one more DWORD (+50, a notification callback, NULL from the constructor) and a
// second slot calling it (e.g. 0x42EB40); the destructor (0x42EAD0 ...) runs FreeAll(TRUE) once in
// its own body and once more in CAllocPool's.
template <unsigned __int64 qwTypeName, class T, int nCount, int nFlag>
class CMemPool : public CAllocPool
{
public:
#ifdef SRO_CLIENT
    // Inline in the static constructors (e.g. 0x42EA40): CAllocPool(.., nFlag, FALSE).
    CMemPool() : CAllocPool(qwTypeName, sizeof(T), nCount, nFlag, FALSE)
    {
        m_pfnNotify = NULL;
    }
    virtual ~CMemPool()
    {
        FreeAll(TRUE);
    }
    // 0x42EB40 ...: the callback with the argument when one is set.
    virtual void Notify(void* pArg)
    {
        if (m_pfnNotify)
            m_pfnNotify(pArg);
    }
#else
    // Inline in the static constructors (e.g. 0x9AC7A0).
    CMemPool() : CAllocPool(qwTypeName, sizeof(T), nCount) {}
    virtual ~CMemPool() {}
#endif

    // An object from the pool, constructed (NULL when Alloc returned NULL; sub_9AC880,
    // sub_98EB20, sub_99ADD0).
    T* New()
    {
        void* p = Alloc();
        return p ? new (p) T : NULL;
    }
    // A raw object (the pool of a POD type does not construct it; sub_98EBF0).
    T* AllocRaw() { return static_cast<T*>(Alloc()); }
    // CheckFree, the destructor, then back to the free list (sub_9AC8E0, sub_98EB80, sub_99AE30).
    void Delete(T* p)
    {
        CheckFree(p);
        p->~T();
        PushFree(p);
    }
    // CheckFree, then back to the free list (no destructor).
    void FreeRaw(T* p)
    {
        CheckFree(p);
        PushFree(p);
    }

#ifdef SRO_CLIENT
public:
    void (__cdecl* m_pfnNotify)(void* pArg);    // +50
#endif
};
