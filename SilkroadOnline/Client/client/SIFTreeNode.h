#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LList

// SIFTreeNode (no RTTI, name ours): one node of a CIFTreeCtrl. The tree control embeds the root
// node; every other node is owned by the CIFButtonTree row window that shows it (allocated with
// operator new(0x38) in the row's constructor, deleted in its destructor). A node lists its child
// nodes (not owned) and records the row window's id, so the tree can find the row again.
// sizeof 0x38 (operator new(0x38) in CIFButtonTree::CIFButtonTree 0x650900; the tree's root at
// +0x370 is followed by its node map at +0x3A8).
struct SIFTreeNode
{
    // 0x650890: no children, no row window, no rows below. m_bCollapsed is left as it is.
    SIFTreeNode()
        : m_dwWindowId(0)
        , m_nVisibleRows(0)
    {
    }
    // 0x650620: the child list and the name released (implicit).

    BOOL                        m_bCollapsed;    // +0x00 the children are hidden (AddNode: 1; a click toggles)
    DWORD                       m_dw04;          // +0x04 (never written or read)
    LString                     m_strName;       // +0x08 (constructed empty, never used)
    DWORD                       m_dwWindowId;    // +0x24 the CIFButtonTree row showing the node (0: the root)
    int                         m_nVisibleRows;  // +0x28 the rows laid out below the node (LayoutChildren)
    LList<SIFTreeNode*>::Type   m_lstChildren;   // +0x2C the child nodes, in insertion order (not owned)
};

C_ASSERT(offsetof(SIFTreeNode, m_strName)      == 0x08);
C_ASSERT(offsetof(SIFTreeNode, m_dwWindowId) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SIFTreeNode, m_nVisibleRows) == (sizeof(void*) == 8 ? 44 : 0x28));
C_ASSERT(offsetof(SIFTreeNode, m_lstChildren) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(sizeof(SIFTreeNode) == (sizeof(void*) == 8 ? 64 : 0x38));
