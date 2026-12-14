#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "CEELinkedList.h"
#include "CEEGlobalData.h"
#include "CEEStaticProgram.h"
#include "CEEStaticCommand.h"
#include "CEEProgram.h"
#include "CEFChunkObj.h"
#include "SEFRenderData.h"

// CEFController is deliberately only declared here: CEELinkedList<CEFController> must see it
// incomplete (the 0x30 list form of the original); CEFController.h includes this header first.
class CEFController;
class CEFEffect;
class CEFUpdater;
class IEESaveArchive;
class CJArchiveFm;

// CEFStoredObject (RTTI .?AVCEFStoredObject@@, base CEFChunkObj<CEFStoredObject,512>, vftable 0xE0FB10,
// 8 slots; sizeof 0x260, pool 0x01114F40). One node of a loaded effect file (.efp, CEFStoredEffect is
// the root): its programs - command lists the runtime updaters run each frame - its view / render /
// extinct commands, the render states and resources, the transform link depths, and its child nodes.
// In the effect tool (g_bEFControllerMode) the node also keeps its controllers, which build the
// programs (ApplyControllers); the game only loads the built programs.
//
// VTABLE (declaration order == slot order):
//   0 Recycle 0xCB8D30 (CEFChunkObj)   1 ~CEFStoredObject (deleting 0xCC2DC0)   2 Reset 0xCC1E20
//   3 DetachAndRelease 0xCC1E80   4 ApplyControllers 0xCC1EF0   5 ResetPrograms 0xCC28F0
//   6 SavePrograms 0xCC2510   7 LoadPrograms 0xCC3500
class CEFStoredObject : public CEFChunkObj<CEFStoredObject, 512>
{
public:
    // 0xCC3760 (inlined into the pool's Alloc 0xCC3940). The link depths and flags are left to
    // ResetPrograms.
    CEFStoredObject();

    // 0xCC2B00. Neither unlinks the node nor releases the children: callers go through Reset /
    // DetachAndRelease first.
    virtual ~CEFStoredObject();

    // 0xCC1E20 (vslot 2): release every child, drop the controllers (controller mode), reset the programs.
    virtual void Reset();

    // 0xCC1E80 (vslot 3): unlink from the parent, release like Reset, then back into the pool.
    virtual void DetachAndRelease();

    // 0xCC1EF0 (vslot 4): rebuild the programs from the controllers (links pass, apply pass), let the
    // parameters and programs recompute, then the same for every child.
    virtual void ApplyControllers();

    // 0xCC28F0 (vslot 5): every program, command, render setting and parameter back to its default
    // (the animations held by the "BSAnimation" parameter are released).
    virtual void ResetPrograms();

    // 0xCC2510 (vslot 6)
    virtual void SavePrograms(IEESaveArchive* pArchive);

    // 0xCC3500 (vslot 7)
    virtual void LoadPrograms(CJArchiveFm* pArchive);

    // The pool hook (no work for this class; the pool's Alloc does not call it out of line).
    void ResetForPool(int /*bHandOut*/)
    {
    }

    // 0xCC18F0: the parameters and the per-frame programs recompute after the controllers ran.
    void EvaluatePrograms();

    // 0xCC20B0: the runtime updater tree of this node and its children for pEffect.
    CEFUpdater* InstantiateUpdater(CEFEffect* pEffect);

    // 0xCC3A10: a new child node, reset and appended.
    CEFStoredObject* AddChild();

    // 0xCC3A40: this node from the archive (controller block or its size skipped, programs, then the
    // children recursively).
    void Load(CJArchiveFm* pArchive);

    // 0xCC27E0: this node and its children (controller block with its size, programs, children).
    void SaveTree(IEESaveArchive* pArchive);

    // 0xCC2F30: one controller from the archive (an existing one of that class is reused).
    void LoadController(CJArchiveFm* pArchive);

    // 0xCC2640: the controller registered under that name, NULL if the node has none.
    CEFController* FindController(const char* name);

    // 0xCC2C30: remove and delete the controller registered under that name.
    void RemoveController(const char* name);

    // 0xCC3E10 (effect tool): add a controller of that registry name, sorted by its order, after
    // removing the controllers it excludes; NULL when the node already has one.
    CEFController* AddController(const char* name);

public:
    LString                         m_name;                     // +0x004 (controller mode only)
    CEFStoredObject*                m_pParent;                  // +0x020
    CEFStoredObject*                m_pPrevSibling;             // +0x024 m_children links of the parent
    CEFStoredObject*                m_pNextSibling;             // +0x028
    CEELinkedList<CEFStoredObject>  m_children;                 // +0x02C
    CEELinkedList<CEFController>    m_controllers;              // +0x048 sorted by m_sortKey
    CEEGlobalData                   m_globalData;               // +0x078
    CEEStaticProgram                m_beginProgram;             // +0x090 run first by the updater
    CEEStaticProgram                m_emitProgram;              // +0x0B4 ("StaticEmit")
    CEEStaticProgram                m_updateProgram;            // +0x0D8
    CEEStaticCommand                m_extinctCommand;           // +0x0FC "NeverExtinct" / "NormalTimeExtinct" / ...
    CEEStaticProgram                m_transformProgram;         // +0x130 run after the first transform pass
    BYTE                            m_bResolveMatrix;           // +0x154 a descendant links its position / matrix here
    BYTE                            m_bSavePosition;            // +0x155 a descendant anchors its position here
    int                             m_nPositionTransformDepth;  // +0x158 levels up to the position source
    int                             m_nMatrixTransformDepth;    // +0x15C -1: none
    int                             m_nDisplacementTransformDepth; // +0x160
    BYTE                            m_bConcatenateExtraMatrix;  // +0x164 a "SetRVelocity" source exists
    int                             m_nPositionAnchorDepth;     // +0x168
    BYTE                            m_bComposeMatrix130;        // +0x16C a "SetShapeRotVel" source exists
    CEEStaticCommand                m_viewCommand;              // +0x170 "ViewNone" / "ViewBillboard" / ...
    SEFRenderData                   m_renderData;               // +0x1A4
    CEEStaticCommand                m_renderCommand;            // +0x1D8 "RenderNone" / ...
    CEEProgram                      m_frameProgram;             // +0x20C
    CEEProgram                      m_userProgram;              // +0x234 the CEFCProgram controller's sources
};

C_ASSERT(sizeof(CEELinkedList<CEFStoredObject>) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CEELinkedList<CEFController>) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(CEFStoredObject, m_name) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(offsetof(CEFStoredObject, m_pParent) == (sizeof(void*) == 8 ? 40 : 0x020));
C_ASSERT(offsetof(CEFStoredObject, m_children) == (sizeof(void*) == 8 ? 64 : 0x02C));
C_ASSERT(offsetof(CEFStoredObject, m_controllers) == (sizeof(void*) == 8 ? 104 : 0x048));
C_ASSERT(offsetof(CEFStoredObject, m_globalData) == (sizeof(void*) == 8 ? 160 : 0x078));
C_ASSERT(offsetof(CEFStoredObject, m_beginProgram) == (sizeof(void*) == 8 ? 200 : 0x090));
C_ASSERT(offsetof(CEFStoredObject, m_extinctCommand) == (sizeof(void*) == 8 ? 368 : 0x0FC));
C_ASSERT(offsetof(CEFStoredObject, m_transformProgram) == (sizeof(void*) == 8 ? 456 : 0x130));
C_ASSERT(offsetof(CEFStoredObject, m_bResolveMatrix) == (sizeof(void*) == 8 ? 512 : 0x154));
C_ASSERT(offsetof(CEFStoredObject, m_nPositionTransformDepth) == (sizeof(void*) == 8 ? 516 : 0x158));
C_ASSERT(offsetof(CEFStoredObject, m_bConcatenateExtraMatrix) == (sizeof(void*) == 8 ? 528 : 0x164));
C_ASSERT(offsetof(CEFStoredObject, m_nPositionAnchorDepth) == (sizeof(void*) == 8 ? 532 : 0x168));
C_ASSERT(offsetof(CEFStoredObject, m_viewCommand) == (sizeof(void*) == 8 ? 544 : 0x170));
C_ASSERT(offsetof(CEFStoredObject, m_renderData) == (sizeof(void*) == 8 ? 632 : 0x1A4));
C_ASSERT(offsetof(CEFStoredObject, m_renderCommand) == (sizeof(void*) == 8 ? 696 : 0x1D8));
C_ASSERT(offsetof(CEFStoredObject, m_frameProgram) == (sizeof(void*) == 8 ? 784 : 0x20C));
C_ASSERT(offsetof(CEFStoredObject, m_userProgram) == (sizeof(void*) == 8 ? 848 : 0x234));
C_ASSERT(sizeof(CEFStoredObject) == (sizeof(void*) == 8 ? 912 : 0x260));
