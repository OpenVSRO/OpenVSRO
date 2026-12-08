#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

#include "Client/Effect/Engine/CEELinkedList.h"
#include "CEFChunkRefObj.h"

// CEFElement is deliberately only declared here: CEELinkedList<CEFElement> must see it incomplete (the
// 0x30 list form of the original); CEFElement.h includes this header before defining the element.
class CEFElement;
class CEFUpdater;

C_ASSERT(sizeof(CEELinkedList<CEFElement>) == 0x30);

// CEFGroup (RTTI .?AVCEFGroup@@, base CEFChunkRefObj<CEFGroup,8192>; vftable 0xE0EC4C, 5 slots, chunk
// table 0xE0EC44; sizeof 0x78, pool 0x01114D60). One emission group: the elements one source element
// (m_pSourceElement, the effect itself for the root group) emits through one child updater
// (m_pUpdater, the updater of a child node of the stored effect). The group is linked into the
// updater's group list and into the source element's group list; it keeps its own elements, the
// emission counter of the "StaticEmit" program and the four transform sources its elements follow.
//
// VTABLE (declaration order == slot order):
//   0 ~CEFGroup (deleting 0xC883A0)   1 RequestRetirement 0xC879B0   2 OnRetirementReady 0xC879F0
//   3 SetEmissionFinished 0xC88380    4 ResetCursors 0xC86DB0
class CEFGroup : public CEFChunkRefObj<CEFGroup, 8192>
{
public:
    // 0xC88320 (inlined into the pool's Alloc 0xC869C0)
    CEFGroup();

    // 0xC88390 (the scalar deleting destructor 0xC883A0 is compiler-generated)
    virtual ~CEFGroup();

    // 0xC879B0 (vslot 1): unlink the group from its updater and its source element, then retire it
    // once no element holds it.
    virtual char RequestRetirement();

    // 0xC879F0 (vslot 2): release the source element (retiring it when it was the last holder), then
    // back into the pool.
    virtual void OnRetirementReady();

    // 0xC88380 (vslot 3): the emission of the group has ended (CEFUpdater::StaticEmit); the effect
    // keeps running while a group still emits or holds elements.
    virtual char SetEmissionFinished(char bFinished);

    // 0xC86DB0 (vslot 4): pick the transform sources from the link depths of the updater's stored
    // object, clear the emission state.
    virtual void ResetCursors();

    // 0xC86DA0: the pool hook (nothing to do).
    void ResetForPool(int /*bHandOut*/)
    {
    }

public:
    BYTE                        m_bEmissionFinished;    // +0x10
    CEFGroup*                   m_pPrevSourceGroup;     // +0x14 CEFElement::m_groups links
    CEFGroup*                   m_pNextSourceGroup;     // +0x18
    CEFGroup*                   m_pPrevUpdaterGroup;    // +0x1C CEFUpdater::m_groups links
    CEFGroup*                   m_pNextUpdaterGroup;    // +0x20
    CEFUpdater*                 m_pUpdater;             // +0x24 the updater the group emits into
    CEFElement*                 m_pSourceElement;       // +0x28 the emitting element (holds a reference)
    CEELinkedList<CEFElement>   m_elements;             // +0x30 (+0x2C is the 8-byte alignment gap)
    float                       m_fEmitted;             // +0x60 elements emitted (a retired element gives one back)
    CEFElement*                 m_pPositionAnchor;      // +0x64 ancestor at m_nPositionAnchorDepth
    CEFElement*                 m_pPositionSource;      // +0x68 ancestor at m_nPositionTransformDepth
    CEFElement*                 m_pMatrixSource;        // +0x6C ancestor at m_nMatrixTransformDepth
    CEFElement*                 m_pDisplacementSource;  // +0x70 ancestor at m_nDisplacementTransformDepth
    BYTE                        m_bDetachRotation;      // +0x74 a negative matrix depth: new elements drop the rotation
};

C_ASSERT(offsetof(CEFGroup, m_bEmissionFinished)   == 0x10);
C_ASSERT(offsetof(CEFGroup, m_pPrevSourceGroup)    == 0x14);
C_ASSERT(offsetof(CEFGroup, m_pPrevUpdaterGroup)   == 0x1C);
C_ASSERT(offsetof(CEFGroup, m_pUpdater)            == 0x24);
C_ASSERT(offsetof(CEFGroup, m_pSourceElement)      == 0x28);
C_ASSERT(offsetof(CEFGroup, m_elements)            == 0x30);
C_ASSERT(offsetof(CEFGroup, m_fEmitted)            == 0x60);
C_ASSERT(offsetof(CEFGroup, m_pPositionAnchor)     == 0x64);
C_ASSERT(offsetof(CEFGroup, m_pDisplacementSource) == 0x70);
C_ASSERT(offsetof(CEFGroup, m_bDetachRotation)     == 0x74);
C_ASSERT(sizeof(CEFGroup) == 0x78);
