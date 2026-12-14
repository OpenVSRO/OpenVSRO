#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LList / LMap
#include "SSoundCacheEntry.h"

class IPrimSound;
// Left incomplete here on purpose: CSoundCache is a member of CGEffSoundBody, so the original formed
// its member-function pointers before the class was defined and got the general (unknown inheritance)
// representation, 16 bytes {function, this adjustment, vbptr offset, vbtable index} -- the layout
// below depends on it (C_ASSERT).
class CGEffSoundBody;

// CSoundCache: the reference-counted, name-keyed sound cache the sound body embeds (CGEffSoundBody
// +0x70, sizeof 0x44). No RTTI; name ours (index owner '?': ctor 0xA76400 / dtor 0xA764B0, Acquire
// 0xA6E730, Release 0xA6E890, PurgeIdle 0xA6EA10). The same scheme as CTextureCache: every loaded
// sound sits in m_map; an entry whose reference count drops to 0 is parked in m_lru, and the oldest
// parked ones are released while m_dwMaxEntries or more are parked. Sounds are loaded and released
// through the owner's member functions (CGEffSoundBody::LoadCachedSound / ReleaseCachedSound).
// Packed to 4 like the original: the compiler aligns the general member-function pointers of the
// incomplete owner to 8, which would pad the class to 0x48.
#pragma pack(push, 4)
class CSoundCache
{
public:
    typedef bool (CGEffSoundBody::*PFN_LOAD)(const LString& strName, IPrimSound** ppSound);
    typedef void (CGEffSoundBody::*PFN_RELEASE)(IPrimSound* pSound);
    // The visitor of ForEach (cdecl).
    typedef void (__cdecl* PFN_VISIT)(IPrimSound* pSound, LONG lParam);

    // 0xA76400: empty list and map, no owner or callbacks, 64 parked entries at most.
    CSoundCache();
    // 0xA764B0: the member destructors (map, then list); the sounds are not released here.
    ~CSoundCache();

    // 0xA6E730: the sound of strName with one more reference. A cached entry leaves the parked list
    // when it had no reference; an unknown name is loaded through the owner's load callback and cached
    // with one reference. NULL when the callback fails.
    IPrimSound* Acquire(const LString& strName);
    // 0xA6E890: drop one reference of the cached strName (the name must be cached). With a parking
    // limit the entry that loses its last reference is parked (the oldest parked ones are released
    // while m_dwMaxEntries or more are parked); without one the sound is released at once and the
    // entry dropped (0 returned). The remaining reference count.
    int Release(const LString& strName);
    // 0xA6EA10: release every parked sound through the owner's release callback and drop its entry,
    // oldest first.
    void PurgeIdle();
    // 0xA6E6C0: pfnVisit(sound, lParam) for every cached sound (parked or not), in name order.
    void ForEach(PFN_VISIT pfnVisit, LONG lParam);

public:
    LList<const LString*>::Type             m_lru;            // +0x00 keys of the parked entries, oldest first
    LMap<LString, SSoundCacheEntry>::Type   m_map;            // +0x0C name -> entry
    CGEffSoundBody*                         m_pOwner;         // +0x18
    DWORD                                   m_dwReserved1C;   // +0x1C
    PFN_LOAD                                m_pfnLoad;        // +0x20
    PFN_RELEASE                             m_pfnRelease;     // +0x30
    DWORD                                   m_dwMaxEntries;   // +0x40 64

private:
    CSoundCache(const CSoundCache&);              // not defined
    CSoundCache& operator=(const CSoundCache&);   // not defined
};
#pragma pack(pop)
C_ASSERT(sizeof(CSoundCache::PFN_LOAD) == (sizeof(void*) == 8 ? 24 : 16));
C_ASSERT(offsetof(CSoundCache, m_map) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CSoundCache, m_pOwner) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(CSoundCache, m_pfnLoad) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(CSoundCache, m_pfnRelease) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(offsetof(CSoundCache, m_dwMaxEntries) == (sizeof(void*) == 8 ? 92 : 0x40));
C_ASSERT(sizeof(CSoundCache) == (sizeof(void*) == 8 ? 96 : 0x44));
