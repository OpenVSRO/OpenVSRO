#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>

#include "BSLib/BSDebug.h"

// InstancePool.h: AI::CInstancePool<T> (RTTI AI::CInstancePool<AI::CTactics>, vftable 0xAF9694,
// 0x24 bytes), the tactics of CGameAI (+04): one array of 50000 objects with the IDs 1 .. 50000
// (slot 22 SetID), a free list and the map of the objects in use by ID (slot 23 GetID). Taking
// an object (free list -> map) is inlined by its callers.

namespace AI
{

template <class T>
class CInstancePool
{
public:
    // The size of the array (a constant in Initialize, also stored in +20).
    enum { INSTANCE_COUNT = 50000 };

    typedef std::list<T*>           FreeList;
    typedef std::map<DWORD, T*>     UsedMap;

    // sub_54D4F0 (__stdcall)
    CInstancePool()
    {
        m_pInstances = NULL;
        m_dwCount = 0;
    }

    // CInstancePool_CTactics_AI_AI::dtor (0x54D560, deleting vf00 0x54E620)
    virtual ~CInstancePool()                                                    // 0
    {
        Clear();
    }

    // sub_54D5E0 (__stdcall): the array of 50000 objects, numbered from 1, all free. Returns 1.
    // Not in the original: the count is a parameter (server.cfg AITacticsCount), 50000 by default.
    BYTE Initialize(DWORD dwCount = INSTANCE_COUNT)
    {
        m_dwCount = dwCount;
        m_pInstances = new T[dwCount];
        DWORD dwID = 0;
        for (DWORD i = 0; i < dwCount; ++i)
        {
            T* pObj = &m_pInstances[i];
            pObj->SetID(++dwID);
            m_listFree.push_back(pObj);
        }
        return 1;
    }

    // sub_54D700 (pool in edi): the lists are emptied and the array deleted (through
    // T::vector_deleting_dtor 0x54E640). Returns 1.
    BYTE Clear()
    {
        m_listFree.clear();
        m_mapUsed.clear();
        if (m_pInstances)
        {
            delete[] m_pInstances;
            m_pInstances = NULL;
        }
        return 1;
    }

    // sub_5ED220 (pool in eax; CGameAI::AllocTactics, a copy in the GameWorld.obj range): the
    // first free object goes to the used map by its ID; NULL when none is free.
    T* Alloc()
    {
        if (m_listFree.empty())
            return NULL;
        T* pObj = m_listFree.front();
        m_listFree.erase(m_listFree.begin());
        m_mapUsed.insert(typename UsedMap::value_type(pObj->GetID(), pObj));
        return pObj;
    }

    // sub_54D770 (pool in eax; object pushed): the object in use with the object's ID is free
    // again. FALSE (asserted) when no object of the ID is in use.
    BYTE Free(T* pObj)
    {
        typename UsedMap::iterator it = m_mapUsed.find(pObj->GetID());
        if (it == m_mapUsed.end())
        {
            BSAssertFail();
            return FALSE;
        }
        m_mapUsed.erase(it);
        m_listFree.push_back(pObj);
        return TRUE;
    }

    // Not in the original: the number of free objects.
    DWORD GetFreeCount() const
    {
        return (DWORD)m_listFree.size();
    }

public:
    T*                  m_pInstances;           // +04 new T[50000]
    FreeList            m_listFree;             // +08
    UsedMap             m_mapUsed;              // +14 by ID
    DWORD               m_dwCount;              // +20
};

} // namespace AI
