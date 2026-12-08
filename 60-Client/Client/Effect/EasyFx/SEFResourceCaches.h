#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                                   // IDirect3DTexture9

#include "BSLib/PoolStl.h"                          // LString
#include "Landscape/MapEngine/MapObject/SRefCache.h"

class CEFMesh;
class CPrimAnimation;

// SEFResourceCaches (no RTTI, the name is ours; the global object 0x01119ED0 of EASYFXLIB\EFGlobal.cpp,
// constructor 0xCB86D0 / destructor 0xCB8660 run by the static initializer 0xD7B830). The shared
// resources of the effect files, cached by file name with reference counts: the textures the stored
// objects draw with, the .bms shapes of the mesh elements and the .ban animations of the BAN
// controllers. Each cache keeps up to 256 unreferenced entries before releasing the oldest; the owner
// argument of their callbacks is this object (unused by them). The free functions of EFGlobal.h
// (AcquireEF*ByName / ReleaseEF* / GetEF*Name) are the only users.
struct SEFResourceCaches
{
    typedef SRefCache<LString, IDirect3DTexture9*>  TextureCache;
    typedef SRefCache<LString, CEFMesh*>            MeshCache;
    typedef SRefCache<LString, CPrimAnimation*>     AnimationCache;

    // The compiler-generated cache destructors: 0xCB7FD0 / 0xCB80F0 / 0xCB8210 (textures / meshes /
    // animations).
    // 0xCB86D0: the three caches (0xCB7F40 / 0xCB8060 / 0xCB8180: 256 retained each) and their
    // callbacks.
    SEFResourceCaches();

    // 0xCB0E90: the texture of that name from the effect file manager (a DDJ file); always TRUE (a NULL
    // texture when it cannot be read).
    static BOOL LoadTexture(void* pOwner, const LString& name, IDirect3DTexture9** ppTexture);
    // 0xCB1D50: the shape of that .bms file (its positions and first texture coordinates in the effect
    // vertex format, white, and its triangles); always TRUE.
    static BOOL LoadMesh(void* pOwner, const LString& name, CEFMesh** ppMesh);
    // 0xCB3590: the .ban animation of that name; FALSE (and none) when it cannot be loaded.
    static BOOL LoadAnimation(void* pOwner, const LString& name, CPrimAnimation** ppAnimation);

    // 0xCAFCD0 / 0xCAFCF0 / 0xCAFD10: release a value the caches drop.
    static void ReleaseTexture(void* pOwner, IDirect3DTexture9* pTexture);
    static void ReleaseMesh(void* pOwner, CEFMesh* pMesh);
    static void ReleaseAnimation(void* pOwner, CPrimAnimation* pAnimation);

    TextureCache    m_textures;     // +0x00
    MeshCache       m_meshes;       // +0x28
    AnimationCache  m_animations;   // +0x50
};

C_ASSERT(sizeof(SRefCache<LString, CEFMesh*>) == 0x28);
C_ASSERT(offsetof(SEFResourceCaches, m_meshes)     == 0x28);
C_ASSERT(offsetof(SEFResourceCaches, m_animations) == 0x50);
C_ASSERT(sizeof(SEFResourceCaches) == 0x78);
