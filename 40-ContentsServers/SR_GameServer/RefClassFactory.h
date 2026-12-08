#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "BSNet/NetEngineLog.h"

// RefClassFactory.h: AI::CRefClassFactory<T> (RTTI AI::CRefClassFactory<AI::CAIMsg>, vftable
// 0xAF96A4, 0x7C bytes; the original RefClassFactory.h of sr_gameserver), the factory of the
// reference counted AI messages of CGameAI (+9C). T is a CFactoryObj: the factory gives every
// object it hands out a free ID (+04), no references (+08) and itself as the owner (+0C).

namespace AI
{

class CAIMsg;

// The name of the pool of a factory (folded into the pool constructor sub_54F130).
template <class T>
struct RefClassFactoryName;

template <>
struct RefClassFactoryName<CAIMsg>
{
    static const char* Get() { return "AI::CAIMsg"; }
};

template <class T>
class CRefClassFactory
{
public:
    typedef std::map<DWORD, T*>     ObjMap;
    typedef std::list<DWORD>        IDList;

    // sub_54D9E0 (__stdcall): the pool (500 per block, no init function), no IDs yet.
    CRefClassFactory()
        : m_Pool(NULL, 0, 500, RefClassFactoryName<T>::Get())
    {
        m_dwMaxID = 0;
    }

    // CRefClassFactory_CAIMsg_AI_AI::dtor (0x54DA70, deleting vf00 0x54E6C0): only the members
    // go (the pool frees its blocks); the owner calls Clear first.
    virtual ~CRefClassFactory()                                                 // 0
    {
    }

    // sub_54F0A0 (__stdcall; count pushed): nCount new IDs (after the highest one) go to the
    // free list. FALSE for fewer than 2 or when the IDs would wrap.
    BYTE Initialize(DWORD nCount)
    {
        if (nCount < 2)
            return FALSE;
        if (0xFFFFFFFF - m_dwMaxID < nCount)
            return FALSE;
        for (DWORD i = 1; i <= nCount; ++i)
            m_listFreeID.push_back(m_dwMaxID + i);
        m_dwMaxID += nCount;
        return TRUE;
    }

    // sub_54DAF0 (__stdcall): an object of the pool with the first free ID, no references and
    // this factory as its owner (an object that still has an owner is asserted and given back
    // to it first). Without a free ID the object goes back to the pool and half as many IDs as
    // exist are added; NULL (asserted) when that fails.
    T* Alloc()
    {
        T* pObj;
        for (;;)
        {
            pObj = m_Pool.Alloc();
            if (!m_listFreeID.empty())
                break;
            m_Pool.Free(pObj);

            // CLAMP(n, 2, n / 2) of the original file, line 75: the upper bound is taken again
            // after the lower one was applied.
            // BUG(GS-1010): with fewer than 4 IDs the result is 1, which Initialize refuses.
            DWORD n = m_dwMaxID;
            if ((n >> 1) < 2)
            {
                NetEngineLog(0x2000001,
                             "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                             2.0, (double)(n >> 1),
                             "d:\\work2005\\source\\silkroadonline\\server\\sr_gameserver\\"
                             "RefClassFactory.h",
                             75);
                n = 2;
            }
            if (n >= 2)
            {
                if (n >= (n >> 1))
                    n >>= 1;
            }
            else
            {
                n = 2;
            }
            if (!Initialize(n))
            {
                BSAssertFail();
                return NULL;
            }
        }

        DWORD dwID = m_listFreeID.front();
        m_listFreeID.pop_front();
        pObj->Init();
        pObj->m_dw04 = dwID;
        if (pObj->m_pFactory)
        {
            BSAssertFail();
            if (pObj->m_pFactory)
            {
                static_cast<CRefClassFactory<T>*>(pObj->m_pFactory)->Free(pObj);
                pObj->m_pFactory = NULL;
            }
            else
            {
                BSAssertFail();
            }
        }
        pObj->m_pFactory = this;
        pObj->m_nRefCount = 0;
        if (m_mapObj.find(pObj->m_dw04) != m_mapObj.end())
            BSAssertFail();
        m_mapObj.insert(typename ObjMap::value_type(pObj->m_dw04, pObj));
        return pObj;
    }

    // sub_54CB30 (factory in eax; object pushed): the object goes back to the pool and its ID
    // to the free list. FALSE (asserted) when the factory does not know the ID (an ID of 0 is
    // asserted and looked up anyway).
    BYTE Free(T* pObj)
    {
        if (!pObj->m_dw04)
            BSAssertFail();
        DWORD dwID = pObj->m_dw04;
        typename ObjMap::iterator it = m_mapObj.find(dwID);
        if (it == m_mapObj.end())
        {
            BSAssertFail();
            return FALSE;
        }
        m_mapObj.erase(it);
        m_Pool.Free(pObj);
        m_listFreeID.push_back(dwID);
        return TRUE;
    }

    // Inlined by CGameAI::Release (0x54AF40): the objects and IDs are forgotten, the pool's
    // blocks freed, the IDs start again at 1.
    void Clear()
    {
        m_mapObj.clear();
        m_listFreeID.clear();
        m_Pool.FreeAllBlocks();                                         // sub_54F2A0
        m_dwMaxID = 0;
    }

public:
    CChunkAllocatorST<T>    m_Pool;                 // +04 "AI::CAIMsg"
    ObjMap                  m_mapObj;               // +60 the objects handed out, by ID
    IDList                  m_listFreeID;           // +6C
    DWORD                   m_dwMaxID;              // +78 the highest ID made
};

} // namespace AI
