#pragma once

#include <windows.h>

#include "EngineCommon/InstPool.h"

// CEFChunkObj<T,N> (RTTI .?AV?$CEFChunkObj@VT@@$0N@@@; vptr only, 1 slot). The pooled-allocation base
// of the EasyFx runtime objects: every T lives in one CInstPool<"P0000?", T, N, 1> and is handed back to
// it through Recycle (slot 0) instead of being deleted. Instantiations and their pools:
//   CEFStoredObject 512 (0x01114F40, Alloc 0xCC3940, Free 0xCB8A00, Recycle 0xCB8D30)
//   CEFGroup 8192 (0x01114D60, Alloc 0xC869C0, Free 0xC881B0, Recycle 0xC88C40)
//   CEFElement 8192 (0x01114E80, Alloc 0xC86C30, Free 0xC866A0, Recycle 0xC86BD0)
//   CEFEffect 128 (0x01114DC0, Alloc 0xCAEA40, Free 0xCAA850)
//   CEFUpdater 1024 (0x01114E20, Alloc 0xCC1F80, Free 0xC86820, Recycle 0xC86C00)
// T supplies ResetForPool(int) (the pool's hand-out / take-back hook).
template <class T, int N>
class CEFChunkObj
{
public:
    typedef CInstPool<0x50303030303F0000ui64, T, N, 1> Pool;

    // slot 0: back into the pool (the object is not destroyed; the pool keeps it for reuse).
    virtual void Recycle()
    {
        ms_pool.Free(static_cast<T*>(this));
    }

    // A pooled instance (a recycled one first, else a newly constructed one).
    static T* Allocate()
    {
        return ms_pool.Alloc();
    }

    static Pool ms_pool;
};

template <class T, int N>
typename CEFChunkObj<T, N>::Pool CEFChunkObj<T, N>::ms_pool;
