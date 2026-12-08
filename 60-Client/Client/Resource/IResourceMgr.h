#pragma once

// IResourceMgr (RTTI .?AVIResourceMgr@@, vftable 0xE0AB24): the resource manager interface, sole base of
// CResourceMgr at +0. The 24 interface methods (vtable slots 0..23) plus the virtual destructor (slot 24)
// define the layout CResourceMgr overrides; the destructor is declared last so it keeps slot 24, as the
// binary has it (the scalar deleting destructor is slot 24, not slot 0). Argument shapes and return widths
// come from CResourceMgr's bodies; names are ours. The base constructor (0xBBDD70) and destructor
// (0xBBDD80) only write / restore this vptr.

#include <windows.h>    // UINT

class IResourceMgr
{
public:
    IResourceMgr();                                                             // 0xBBDD70

    // 0  slot 0  create a compound object from a resource object (NULL resource allowed).
    virtual void* CreateCompoundFromResource(void* pResource, int nOption) = 0;
    // 1  slot 1  release a dungeon object back to its pool; returns 0.
    virtual int   DestroyDungeonObject(void* pDungeon) = 0;
    // 2  slot 2  release one reference of a resource object.
    virtual int   ReleaseResourceObject(void* pResource) = 0;
    // 3  slot 3  acquire a dungeon object by key string; out pointer, int status.
    virtual int   AcquireDungeonObject(void* pszKey, int nContext, void** ppOut) = 0;
    // 4  slot 4  acquire a resource object by key string; out pointer, int status.
    virtual int   AcquireResourceObject(void* pszKey, void* pLoadAux, void** ppOut) = 0;
    // 5  slot 5  acquire a compound object by key string; out pointer, int status.
    virtual int   AcquireCompoundObject(void* pszKey, const int* pnLod, void** ppOut) = 0;
    // 6  slot 6  acquire (and optionally initialize) an animation primitive.
    virtual void* AcquireAnimation(void* pszKey, int bInitialize) = 0;
    // 7  slot 7  release one reference of a primitive.
    virtual int   ReleasePrimitive(void* pPrim) = 0;
    // 8  slot 8  create a compound object by packed type word.
    virtual void* CreateCompoundByType(int nPackedType) = 0;
    // 9  slot 9  create the sound primitive's secondary interface (payload + 0x38).
    virtual void* CreateSoundInterface() = 0;
    // 10 slot 10 release a sound interface (adjusts back to the primitive base).
    virtual int   DestroySoundInterface(void* pInterface) = 0;
    // 11 slot 11 create a CDxSound (0xE8 bytes).
    virtual void* CreateDxSound() = 0;
    // 12 slot 12 destroy a CDxSound.
    virtual int   DestroyDxSound(void* pDxSound) = 0;
    // 13 slot 13 create a CFrustum (0xCC bytes).
    virtual void* CreateFrustum() = 0;
    // 14 slot 14 destroy a CFrustum.
    virtual int   DestroyFrustum(void* pFrustum) = 0;
    // 15 slot 15 create a dynamic vertex buffer; returns the IVBDynamic at payload + 0x18.
    virtual void* CreateDynamicVertexBuffer(int nDesc, int nCountOption, int nFormat) = 0;
    // 16 slot 16 destroy a dynamic vertex buffer (secondary interface, adjusts back 0x18).
    virtual int   DestroyDynamicVertexBuffer(void* pInterface) = 0;
    // 17 slot 17 create a static vertex buffer; returns the IVBStatic at payload + 0x18.
    virtual void* CreateStaticVertexBuffer(int nDesc, int nCountOption, int nFormat) = 0;
    // 18 slot 18 destroy a static vertex buffer (secondary interface, adjusts back 0x18).
    virtual int   DestroyStaticVertexBuffer(void* pInterface) = 0;
    // 19 slot 19 create a dynamic index buffer wrapper (CIBDynamicW) for *pnCount indices.
    virtual void* CreateDynamicIndexBuffer(const UINT* pnCount) = 0;
    // 20 slot 20 destroy a dynamic index buffer wrapper.
    virtual int   DestroyDynamicIndexBuffer(void* pWrapper) = 0;
    // 21 slot 21 create a static index buffer wrapper (CIBStaticW) for *pnCount indices.
    virtual void* CreateStaticIndexBuffer(const UINT* pnCount) = 0;
    // 22 slot 22 destroy a static index buffer wrapper.
    virtual int   DestroyStaticIndexBuffer(void* pWrapper) = 0;
    // 23 slot 23 destroy a compound object.
    virtual int   DestroyCompoundObject(void* pCompound) = 0;
    // 24 slot 24 the virtual destructor (its scalar deleting thunk is the binary's slot 24).
    virtual ~IResourceMgr();                                                    // 0xBBDD80
};
