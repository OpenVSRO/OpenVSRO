#pragma once

#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "CEFController.h"
#include "SEFRenderStates.h"

// CEFCShape (RTTI .?AVCEFCShape@@, base CEFController, vftable 0xE0FAC8, 7 slots; sizeof 0x64; factory
// 0xCC1680). What the node draws: the render command ("RenderNone", "RenderShape", ...), the render
// states and per resource a shape with the textures it uses, all by name. The links pass hands them
// to the stored object's render command and render data (resources acquired from the EasyFx caches)
// and refreshes the render resources of every running effect.
class CEFCShape : public CEFController
{
public:
    // One resource entry: a shape and its textures (0x2C, the stride of m_entries).
    struct SEntry
    {
        LString                 shapeName;      // +0x00
        LVector<LString>::Type  textureNames;   // +0x1C
    };

    // 0xCC1410
    CEFCShape();

    // (the scalar deleting destructor 0xCC1500 is compiler-generated: the entries, the name, the base)

    // 0xCC1680: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB95C0 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBB860 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCC1760 (vslot 3): an old CullMode of 2 is read as 3.
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCBF660 (vslot 5)
    virtual void ApplyLinks();

public:
    LString                 m_renderCommand;    // +0x14 the render command's source name
    LVector<SEntry>::Type   m_entries;          // +0x30
    SEFRenderStates         m_states;           // +0x40

    // 0xE0F94C
    static const SEERuntimeClass classCEFCShape;
};

C_ASSERT(sizeof(CEFCShape::SEntry) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(CEFCShape, m_renderCommand) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(offsetof(CEFCShape, m_entries) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(offsetof(CEFCShape, m_states) == (sizeof(void*) == 8 ? 96 : 0x40));
C_ASSERT(sizeof(CEFCShape) == (sizeof(void*) == 8 ? 136 : 0x64));
