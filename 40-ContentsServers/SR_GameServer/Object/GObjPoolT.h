#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GObj.h"

// The pools of the game object classes. Every class keeps a CChunkAllocatorST<class> (500 objects
// per block, named after the class); the getters of the object factory (GObjPool_New*, the
// CGObjFactory::NewObject table) take an object from it and slot 213 gives it back. The pool's own
// members (constructor, AllocItemBlock, PopFree, Free, FreeAllBlocks and the CQue of the free
// list) are the template instances of BSLib/ChunkAllocator.h.

// The getter (e.g. sub_493A10, sub_4959F0): an object of the pool (a new block when the free list
// is empty), reset (slot 0) and marked as alive (+0x140).
template <class T>
CGObj* GObjPool_New(CChunkAllocatorST<T>& pool)
{
    T* pObj = pool.Alloc();
    pObj->Reset();
    pObj->m_byInUse = 1;
    return pObj;
}

// Slot 213 of the pooled classes (e.g. CGItemEquip::vf213 0x495a30): a living object is marked
// dead, released (slot 214) and goes back to the pool; a dead one is logged and asserted. The
// caller's pointer is cleared either way.
template <class T>
void GObjPool_Delete(CChunkAllocatorST<T>& pool, CGObj** ppObj, const char* pszClassName)
{
    CGObj* pObj = *ppObj;
    if (!pObj)
        return;
    if (pObj->m_byInUse)
    {
        pObj->m_byInUse = 0;
        pObj->Release();
        pool.Free(static_cast<T*>(pObj));
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  pszClassName);
        BSAssertFail();
    }
    *ppObj = NULL;
}
