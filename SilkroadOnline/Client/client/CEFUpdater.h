#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3

#include "CEELinkedList.h"
#include "CEFChunkObj.h"
// First: CEELinkedList<CEFElement> is instantiated there with CEFElement incomplete (0x30 form).
#include "CEFGroup.h"

class CEFStoredObject;
class CEFEffect;
struct SEFStaticEmit;

// CEFUpdater (RTTI .?AVCEFUpdater@@, base CEFChunkObj<CEFUpdater,1024>; vftable 0xE0EBCC, 3 slots;
// sizeof 0xE0, pool 0x01114E20). The runtime twin of one stored effect node: the effect's tree of
// updaters mirrors the stored object tree (CEFStoredObject::InstantiateUpdater). An updater holds
// the groups that emit into it and the elements they emitted, and each frame runs the node's programs
// on them (emission, key commands, transforms) before updating its children.
//
// VTABLE (declaration order == slot order):
//   0 Recycle 0xC86C00 (CEFChunkObj)   1 ~CEFUpdater (deleting 0xC869A0)   2 Update 0xC85F20
class CEFUpdater : public CEFChunkObj<CEFUpdater, 1024>
{
public:
    // 0xC85D30 (inlined into the pool's Alloc 0xCC1F80)
    CEFUpdater();

    // 0xC85E50 (the scalar deleting destructor 0xC869A0 is compiler-generated)
    virtual ~CEFUpdater();

    // 0xC85F20 (vslot 2): one frame - drain the retire queue, run the node's programs, compose the
    // element transforms, update the children, then the extinct command.
    virtual void Update();

    // 0xC85E80: the pool hook; a handed-out updater starts with an empty retire queue.
    void ResetForPool(int bHandOut);

    // 0xC85EA0: release the children, retire every element and group, then back into the pool.
    void ReleaseHierarchy();

    // 0xC863A0: the transform pass of the elements again (CEFEffect::Render after the effect moved),
    // then the children.
    void UpdateElementTransforms();

    // 0xC865A0: move every element (and the children's elements) by *pDelta.
    void TranslateElements(const D3DXVECTOR3* pDelta);

    // 0xC86CD0: nCount new elements in pGroup, each with a new group per child updater.
    void SpawnElements(CEFGroup* pGroup, int nCount);

    // The life commands of the stored object (SEECFuncP0<CEFUpdater>, "NeverExtinct" /
    // "NormalTimeLoop" / "NormalTimeExtinct"): every element ages by the frames of the effect's last
    // update; the node's frame count (CEEGlobalData::m_nFrameCount of the stored object) is its life.
    // 0xC84D80: no ageing for an element at frame 1; an element of a node without frames retires.
    void AgeElementsNeverExtinct();
    // 0xC84DD0: the age wraps around the life.
    void AgeElementsLoop();
    // 0xC84E20: an element at the end of its life stays at the last frame and retires.
    void AgeElementsExtinct();

    // 0xC84E70 (the "StaticEmit" command of the emit program): emission of every group by the frame
    // of its source element.
    void StaticEmit(const SEFStaticEmit* pEmit);

    // 0xC84F90 (a SEECFuncP0<CEFUpdater> command): the key commands of the user program for the frame
    // of every element.
    void RunUserProgram();

    // 0xCAA820: the elements of this updater and of all its descendants.
    int GetSubtreeElementCount();

public:
    CEFStoredObject*            m_pStoredObject;        // +0x04 the node this updater runs
    CEFEffect*                  m_pEffect;              // +0x08 the effect the tree belongs to
    CEFUpdater*                 m_pPrevSibling;         // +0x0C m_children links of the parent
    CEFUpdater*                 m_pNextSibling;         // +0x10
    CEELinkedList<CEFUpdater>   m_children;             // +0x14
    CEELinkedList<CEFGroup>     m_groups;               // +0x2C the groups emitting into this updater
    CEELinkedList<CEFElement>   m_elements;             // +0x48 (+0x44 is the 8-byte alignment gap)
    CEELinkedList<CEFElement>   m_retiredElements;      // +0x78 retire queue (QueueRetirement)
    CEFGroup*                   m_pGroupTailSnapshot;   // +0xA8 m_groups tail after the begin program
    CEFElement*                 m_pElementTailSnapshot; // +0xAC m_elements tail after the begin program
    CEELinkedList<CEFElement>   m_transformElements;    // +0xB0
};

C_ASSERT(sizeof(CEELinkedList<CEFUpdater>) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(CEFUpdater, m_pStoredObject) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CEFUpdater, m_pEffect) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CEFUpdater, m_pPrevSibling) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CEFUpdater, m_children) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(offsetof(CEFUpdater, m_groups) == (sizeof(void*) == 8 ? 80 : 0x2C));
C_ASSERT(offsetof(CEFUpdater, m_elements) == (sizeof(void*) == 8 ? 120 : 0x48));
C_ASSERT(offsetof(CEFUpdater, m_retiredElements) == (sizeof(void*) == 8 ? 176 : 0x78));
C_ASSERT(offsetof(CEFUpdater, m_pGroupTailSnapshot) == (sizeof(void*) == 8 ? 232 : 0xA8));
C_ASSERT(offsetof(CEFUpdater, m_pElementTailSnapshot) == (sizeof(void*) == 8 ? 240 : 0xAC));
C_ASSERT(offsetof(CEFUpdater, m_transformElements) == (sizeof(void*) == 8 ? 248 : 0xB0));
C_ASSERT(sizeof(CEFUpdater) == (sizeof(void*) == 8 ? 304 : 0xE0));
