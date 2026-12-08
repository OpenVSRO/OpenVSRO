#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                       // IDirect3DTexture9

#include "BSLib/PoolStl.h"
#include "SEFRenderStates.h"

class IEESaveArchive;
class CJArchiveFm;
class CEFMesh;

// SEFRenderData (no RTTI; 0x34). What a stored effect node draws with: its render states and its
// render resources - per entry a mesh and the textures it uses, both held from the EasyFx resource
// caches (EFGlobal.h; by file name in the effect files). Embedded in CEFStoredObject
// at +0x1A4 (constructor 0xCC33C0 inline there, destructor 0xCC2A90).
struct SEFRenderData
{
    // One resource entry (operator new(0x14)).
    struct SResource
    {
        SResource()
            : pMesh(NULL)
        {
        }

        // 0xCBCDC0: the resources released, then the list storage.
        ~SResource()
        {
            ReleaseHandles();
        }

        CEFMesh*                                pMesh;      // +00 the shape (mesh cache)
        LVector<IDirect3DTexture9*>::Type       textures;   // +04 (texture cache)

        // 0xCBCC70: release the mesh and every texture and empty the list.
        void ReleaseHandles();
    };

    SEFRenderData()
    {
        states.SetDefaults();
    }

    // 0xCC2A90
    ~SEFRenderData();

    // 0xCBCEB0: default states; every resource entry released (its resources first).
    void Reset();

    // 0xCBF310: a new resource entry with the mesh of that name (no textures yet), appended.
    SResource* AddResource(LString& shapeName);

    SEFRenderStates                 states;     // +00
    LVector<SResource*>::Type       resources;  // +24
};

C_ASSERT(sizeof(SEFRenderData::SResource) == 0x14);
C_ASSERT(offsetof(SEFRenderData, resources) == 0x24);
C_ASSERT(sizeof(SEFRenderData) == 0x34);

// 0xCC2380: the 36 state bytes, the entry count, then every entry (0xCC2270: the mesh name, the
// texture count and every texture name 0xCC21C0).
IEESaveArchive& operator<<(IEESaveArchive& archive, SEFRenderData& data);

// 0xCC3400: the counterpart (0xCC32B0 per entry, 0xCC2DE0 per object); a CullMode of 2 is read as 3.
CJArchiveFm& operator>>(CJArchiveFm& archive, SEFRenderData& data);
