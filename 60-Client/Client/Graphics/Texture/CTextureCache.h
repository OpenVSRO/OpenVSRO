#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // IDirect3DTexture9
#include "BSLib/PoolStl.h"   // LString / LList / LMap
#include "STextureCacheEntry.h"

// CGame has more than one base, so its member-function pointers are 8 bytes ({function, this
// adjustment}); the keyword makes the forward declaration use that representation.
class __multiple_inheritance CGame;

// CTextureCache: the reference-counted, name-keyed texture cache CGame embeds twice (+0x688 the media
// textures, +0x6C0 the particle textures). No RTTI (the index calls its constructor / destructor
// ConstructCallbackCache / DestroyCallbackCache); name ours. Same scheme as SNGGlyphCache: every
// loaded texture sits in m_map; an entry whose reference count drops to 0 is parked in m_lru, and
// the oldest parked ones are released while more than m_dwMaxEntries are parked. Textures are loaded
// and released through the owner's member functions (CGame::LoadMediaTexture / ReleaseTexture,
// LoadParticleTexture / ReleaseParticleTexture). The rest of the client reaches the media cache
// through the free entry points below (0x5008F0 / 0x500460 / 0x500470).
class CTextureCache
{
public:
    typedef bool (CGame::*PFN_LOAD)(const LString& strName, IDirect3DTexture9** ppTexture);
    typedef void (CGame::*PFN_RELEASE)(IDirect3DTexture9* pTexture);

    // 0x848AB0: empty list and map, no owner or callbacks, 256 parked entries at most.
    CTextureCache();
    // 0x848B50: the member destructors (map, then list); the textures are not released here.
    ~CTextureCache();

    // 0x841100 (index DrainDeferredCallbackQueue): release every parked texture through the owner's
    // release callback and drop its entry, oldest first.
    void DrainParked();

    // 0x500670 (index AcquireCacheEntry): the texture of strName with one more reference. A cached
    // entry leaves the parked list when it had no reference; an unknown name is loaded through the
    // owner's load callback and cached with one reference. NULL when it cannot be loaded.
    IDirect3DTexture9* Acquire(const LString& strName);
    // 0x5000D0 (index ReleaseCacheEntryLru): drop one reference of the cached strName (the name must
    // be cached). With a parking limit the entry that loses its last reference is parked (the oldest
    // parked ones are released while m_dwMaxEntries or more are parked); without one the texture is
    // released at once and the entry dropped (0 returned). The remaining reference count.
    int Release(const LString& strName);
    // 0x500250 (index ReleaseCacheEntry): drop one reference; the last one releases the texture at
    // once and drops the entry (no parking). The remaining reference count.
    int ReleaseNow(const LString& strName);

public:
    LList<const LString*>::Type                  m_lru;            // +0x00 keys of the parked entries, oldest first
    LMap<LString, STextureCacheEntry>::Type      m_map;            // +0x0C name -> entry
    CGame*                                       m_pOwner;         // +0x18
    DWORD                                        m_dwReserved1C;   // +0x1C
    PFN_LOAD                                     m_pfnLoad;        // +0x20
    PFN_RELEASE                                  m_pfnRelease;     // +0x28
    DWORD                                        m_dwMaxEntries;   // +0x30 256
    DWORD                                        m_dwReserved34;   // +0x34

private:
    CTextureCache(const CTextureCache&);              // not defined
    CTextureCache& operator=(const CTextureCache&);   // not defined
};
C_ASSERT(sizeof(CTextureCache::PFN_LOAD) == 8);
C_ASSERT(sizeof(CTextureCache) == 0x38);
C_ASSERT(offsetof(CTextureCache, m_map)          == 0x0C);
C_ASSERT(offsetof(CTextureCache, m_pOwner)       == 0x18);
C_ASSERT(offsetof(CTextureCache, m_pfnLoad)      == 0x20);
C_ASSERT(offsetof(CTextureCache, m_pfnRelease)   == 0x28);
C_ASSERT(offsetof(CTextureCache, m_dwMaxEntries) == 0x30);

// The media-texture cache of the game (g_Game.m_mediaTextures, 0x00EED508) for the rest of the
// client (interface windows, text boards, the world's texture callbacks). Free functions of the
// original (cdecl).
// 0x5008F0: CTextureCache::Acquire.
IDirect3DTexture9* AcquireCachedTextureByName(const LString& strName);
// 0x500460: CTextureCache::Release.
int ReleaseCachedTextureByName(const LString& strName);
// 0x500470: CTextureCache::ReleaseNow.
int ReleaseCachedTextureNow(const LString& strName);
// 0x500490: CTextureCache::ReleaseNow on the Particles.pk2 cache (g_Game.m_particleTextures;
// CGlobalEffectManager::ClearSkillEffectTables).
int ReleaseParticleTextureNow(const LString& strName);
// 0x500900: CTextureCache::Acquire on the Particles.pk2 cache (the skill effect readers).
IDirect3DTexture9* AcquireParticleTexture(const LString& strName);
