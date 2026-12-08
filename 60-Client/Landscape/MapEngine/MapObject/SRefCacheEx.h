#pragma once

// SRefCacheEx<K, V, A>: SRefCache whose values are made from creation arguments (no RTTI, the name is
// ours): the two 44-byte caches of SWorld at +0x23DF ("m_Object") / +0x240B ("m_Dungeon")
// (constructors 0xA28F60 / 0xA29080, destructors 0xA28FF0 / 0xA29110). SWorld's constructor leaves
// m_pfnLoad NULL for them and sets m_pfnCreate (+0x28): AcquireNew passes the caller's arguments
// (the placement record of the object) instead of the key.

#include "SRefCache.h"

template <class K, class V, class A>
struct SRefCacheEx : public SRefCache<K, V>
{
    // The owner's maker of a value from args (SWorld::CreateMapObject 0xA33530 / CreateMapDungeon
    // 0xA335B0): TRUE and *pValue set when it could be made.
    typedef BOOL (*PFN_CREATE)(void* pOwner, const A& args, V* pValue);

    explicit SRefCacheEx(DWORD nMaxRetained)
        : SRefCache<K, V>(nMaxRetained), m_pfnCreate(NULL)
    {
    }

    // 0xA1A1D0 (object) / 0xA34C50 (dungeon): Acquire, a missing key made by m_pfnCreate from args.
    V AcquireNew(const K& key, const A& args)
    {
        typename SRefCache<K, V>::EntryMap::iterator it = this->m_map.find(key);
        if ( it == this->m_map.end() )
        {
            V value = V();
            if ( !m_pfnCreate(this->m_pOwner, args, &value) )
                return V();
            this->InsertEntry(key, value);
            return value;
        }
        return this->AddReference(it->second);
    }

    PFN_CREATE  m_pfnCreate;    // +0x28
};
