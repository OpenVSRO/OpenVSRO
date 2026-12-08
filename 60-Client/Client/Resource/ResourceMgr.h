#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "IResourceMgr.h"
#include "BSLib/PoolStl.h"   // LMap / LString : the client's pooled (allocator_nonthread) std::map / string

class CPrim;
class CCompoundObj;
class CDungeonObj;
class IResObject;

// Container remodel (2026-12-02): the seven primitive caches and the resource cache are now REAL pooled
// std::map members (LMap over std::allocator_nonthread). Each proved to be std::map<std::string, void*>:
// a 0x30-byte red-black node (links +0x00/+0x04/+0x08, key string +0x0C, mapped resource/primitive pointer
// +0x28, colour +0x2C, nil sentinel +0x2D). Under this toolchain (_SECURE_SCL=1) a std::map control block
// is 12 bytes, so the eight maps land at exactly the offsets the original object uses (+0x04 .. +0x64) and
// the library tree/iterator/sentinel thunks the prior pass kept are gone. See ResourceMgr.cpp.

// CResourceMgr (RTTI .?AVCResourceMgr@@, vftable 0xE0B88C): the primitive / compound / resource manager.
// Reconstructed occupied extent 0x64. Seven primitive caches (material sets, meshes, branches, animations,
// textures, sounds, and a seventh bucket the factory never fills) and one resource-object cache. Member
// names ours. The seven primitive caches match factory kinds 0..5 plus one unused. Source compiland:
// objengine\ResourceMgr.cpp; the acquire templates are inline in objengine\ResourceMgr.h (their asserts
// name it).
//
// The cache helpers below (FindPrimitive .. ReleaseResObjectRef) are, in the original, members of a
// one-pointer wrapper around the manager: the caller stores the manager pointer in a local and passes the
// local's address as the receiver (so the primitives' callers write `void* mgr = ...; f(&mgr, ...)`). They
// are plain CResourceMgr members here; the behaviour is the same.
class CResourceMgr : public IResourceMgr
{
public:
    // Each cache maps a narrow resource key (LString, pooled) to the cached resource / primitive pointer.
    typedef LMap<LString, void*>::Type ResourceCache;

    CResourceMgr();                                                             // 0xBED5A0
    virtual ~CResourceMgr();                                                    // 0xBED0F0 (scalar 0xBED640)

    // 0xBEB9E0: release every cached resource and primitive through the type dispatchers, then empty every
    // cache (the original keeps the map sentinels and returns the resource sentinel; no repo caller uses the
    // return, so this returns NULL). Not the destructor.
    void* Clear();
    // 0xBEA840: every live compound object (g_liveCompounds) refreshes its resource animations (slot 64)
    // and its geometry / animation (slot 27); CGlobalObj::SetOption19C calls it when the CPU-blending
    // option changes.
    void NotifyAllRegisteredObjects();

    // --- the primitive cache (kinds 0..5) ---
    // 0xBEAC40: the cached primitive of kind nKind named strKey, or NULL.
    CPrim* FindPrimitive(short nKind, const LString& strKey);
    // 0xBED860: create a primitive of kind nKind and let it load strKey (slot 1); cache it on success.
    // A failed load destroys it and returns NULL, except for a sound (kind 5): the unloaded, uncached
    // primitive is returned (a missing sound file is not an error).
    CPrim* LoadPrimitive(short nKind, const LString& strKey, void* pLoadContext);
    // 0xBCF590 (inline template of ResourceMgr.h): the cached or newly loaded primitive with one more
    // reference in *ppOut; 1 on success. A failure asserts "%s Loading Failed." (not for a sound) and
    // stores NULL.
    int AcquirePrimitive(short nKind, const LString& strKey, void* pLoadContext, CPrim** ppOut);
    // 0xBEBB20: drop one reference; at zero the primitive leaves its cache and is destroyed (0 is
    // returned), else the remaining count.
    int ReleasePrimitiveRef(CPrim* pPrim);

    // --- the resource-object cache ---
    // 0xBEACC0: the cached resource object named strKey, or NULL (nKind is not used).
    IResObject* FindResObject(short nKind, const LString& strKey);
    // 0xBED8D0: open strKey, check its "JMXVRES 0109" header, read its general info, create the object
    // of that type, initialise it (slot 5) and load it (slot 7, which gets pLoadAux); cache it. NULL on
    // any failure.
    IResObject* LoadResObject(DWORD dwPackedType, const LString& strKey, void* pLoadAux);
    // 0xBEDBA0 (inline template of ResourceMgr.h): the cached or newly loaded resource object with one
    // more reference in *ppOut; 1 on success. A failure asserts (unless the low type word is 5) and stores
    // NULL.
    int AcquireResObject(DWORD dwPackedType, const LString& strKey, void* pLoadAux, IResObject** ppOut);
    // 0xBEBBD0: drop one reference; at zero the object leaves its cache and is destroyed. Returns the
    // remaining count.
    int ReleaseResObjectRef(IResObject* pResource);

    // --- vtable overrides, in slot order (bodies at the listed addresses) ---
    virtual void* CreateCompoundFromResource(void* pResource, int nOption);     // 0  0xBEC340
    virtual int   DestroyDungeonObject(void* pDungeon);                         // 1  0xBEA830
    virtual int   ReleaseResourceObject(void* pResource);                       // 2  0xBEC7B0
    virtual int   AcquireDungeonObject(void* pszKey, int nContext, void** ppOut); // 3 0xBEC820
    virtual int   AcquireResourceObject(void* pszKey, void* pLoadAux, void** ppOut); // 4 0xBEDC40
    virtual int   AcquireCompoundObject(void* pszKey, const int* pnLod, void** ppOut); // 5 0xBEC7F0
    virtual void* AcquireAnimation(void* pszKey, int bInitialize);              // 6  0xBEDC70
    virtual int   ReleasePrimitive(void* pPrim);                               // 7  0xBEC7D0
    virtual void* CreateCompoundByType(int nPackedType);                       // 8  0xBE9330
    virtual void* CreateSoundInterface();                                      // 9  0xBE9340
    virtual int   DestroySoundInterface(void* pInterface);                     // 10 0xBEA610
    virtual void* CreateDxSound();                                             // 11 0xBE7CC0
    virtual int   DestroyDxSound(void* pDxSound);                              // 12 0xBE7D30
    virtual void* CreateFrustum();                                             // 13 0xBE7D50
    virtual int   DestroyFrustum(void* pFrustum);                              // 14 0xBE7DC0
    virtual void* CreateDynamicVertexBuffer(int nDesc, int nCountOption, int nFormat); // 15 0xBE7DE0
    virtual int   DestroyDynamicVertexBuffer(void* pInterface);                // 16 0xBE7F40
    virtual void* CreateStaticVertexBuffer(int nDesc, int nCountOption, int nFormat);  // 17 0xBE7E90
    virtual int   DestroyStaticVertexBuffer(void* pInterface);                 // 18 0xBE7F60
    virtual void* CreateDynamicIndexBuffer(const UINT* pnCount);               // 19 0xBE7F80
    virtual int   DestroyDynamicIndexBuffer(void* pWrapper);                   // 20 0xBE8720
    virtual void* CreateStaticIndexBuffer(const UINT* pnCount);                // 21 0xBE8020
    virtual int   DestroyStaticIndexBuffer(void* pWrapper);                    // 22 0xBE8740
    virtual int   DestroyCompoundObject(void* pCompound);                      // 23 0xBEA640

public:
    ResourceCache m_primCache[7];       // +04 primitive caches (kinds 0..5 plus one unused)
    ResourceCache m_resCache;           // +58 resource-object cache
};

C_ASSERT(offsetof(CResourceMgr, m_primCache) == 0x04);
C_ASSERT(offsetof(CResourceMgr, m_resCache)  == 0x58);
C_ASSERT(sizeof(CResourceMgr) == 0x64);

// 0xBE91D0: construct a primitive of signed-16 kind 0..5 from its global pool (an invalid kind returns
// NULL).
CPrim* CreatePrimitiveByKind(short nKind);
// 0xBEA480: return a primitive to the pool of its kind (0..5; any other kind is left alone).
void DestroyPrimitive(CPrim* pPrim);

// 0xBE9250: construct a resource object of signed-16 kind 0..7 from its pool: 0 a character (CResChar),
// 5 an attachable (CResAttachable), the rest a simple object (CResObjSimple); NULL otherwise.
IResObject* CreateResObjectByType(short nKind);
// 0xBEA510: return a resource object to the pool of its kind (the low word of its packed type).
void DestroyResObject(IResObject* pResource);

// 0xBE92B0: construct a compound object for a packed type (high word 2 or 3; the low word selects
// character 0, building 2 or simple) from its pool.
CCompoundObj* CreateCompoundByPackedType(DWORD dwPackedType);
// 0xBEA580: return a compound object to the pool of its kind (the low word of its general info's packed
// type: 0 character, 2 building, else simple).
void DestroyCompound(CCompoundObj* pCompound);
// 0xBEBC60: open strKey, check its "JMXVCPD 0101" header, read its general info, create the compound of
// that type, apply the info (slot 41) and load it (slot 76, at level *pnLod or 0). NULL on any failure.
CCompoundObj* LoadCompoundFile(const LString& strKey, const int* pnLod);
// 0xBEC690 (inline template of ResourceMgr.h): the compound cache is disabled (0xBE7C70 always misses),
// so this loads strKey; 1 on success. A failure asserts (unless the low type word is 5) and stores NULL.
int AcquireCompoundByType(DWORD dwPackedType, const LString& strKey, const int* pnLod, CCompoundObj** ppOut);

// 0xBEBEE0: open strKey, check its "JMXVDOF 0101" header, read its general info, create a dungeon object,
// apply the info and load it. NULL on any failure.
CDungeonObj* LoadDungeonFile(const LString& strKey);
// 0xBEC720: the dungeon cache is disabled (0xBE7C90 always misses), so this loads strKey; 1 on success.
// A failure asserts (unless the low type word is 5) and stores NULL.
int AcquireDungeonByType(DWORD dwPackedType, const LString& strKey, CDungeonObj** ppOut);

// 0xBEAFD0: the part of strPath after its last '\\' into strOut (empty when it has none).
void ExtractFileName(const LString& strPath, LString& strOut);
// 0xBEB090: the part of strPath up to and including its last '\\' into strOut (empty when it has none).
void ExtractDirectory(const LString& strPath, LString& strOut);
