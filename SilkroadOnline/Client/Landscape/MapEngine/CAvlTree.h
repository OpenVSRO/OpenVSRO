#pragma once

// CAvlTree<K, V>: an AVL tree whose nodes come from one fixed arena (RTTI .?AV?$CAvlTree@KE@@,
// .?AV?$CAvlTree@KPAUSBlockCache@@@@, .?AV?$CAvlTree@GE@@; vftables 0xDE4A5C / 0xDE4A64 / 0xDE4A6C, one
// slot: the scalar deleting destructor 0x9F7420 / 0x9F7450 / 0x9F7480). The map engine's visibility
// sets derive from it (fast_set<K>, fast_multi_map<K, V>); the four instances are SWorld's file-scope
// globals 0xEC54BC / 0xEC54E0 / 0xEC5504 / 0xEC5528 (constant-initialised: the vftable and zeros).
//
// The arena is one operator new block of nCapacity nodes (Create; SWorld::LoadEnvironmentAndObjectInfo)
// handed out in order and taken back all at once (Clear); the destructor frees it. A node keeps its
// parent, its children, its height (a leaf 0) and its balance (left height - right height). Equal keys
// are allowed only with m_bAllowDuplicates (they go to the left). The iteration is in key order
// (First / Next / End; the callers inline it).
//
// Per instantiation in the original (<unsigned long, unsigned char> / <unsigned long, SBlockCache*> /
// <unsigned short, unsigned char>): AllocateNode 0x9F8340 / 0x9F8370 / (inlined), InsertKey 0x9FEB90 /
// 0x9FEE40 / 0x9FF0F0, RotateRight 0x9F88F0 / 0x9F8CB0 / 0x9F9070, RotateLeftRight 0x9F89A0 /
// 0x9F8D60 / 0x9F9120, RotateRightLeft 0x9F8AC0 / 0x9F8E80 / 0x9F9240, RotateLeft 0x9F8BF0 / 0x9F8FB0 /
// 0x9F9370, RebalanceAfterInsert 0x9FCD60 / 0x9FCE80 / 0x9FCFA0 (the InsertKeys inline it),
// FindInsertionPosition 0x9F7260 and GetNodeOrdinal 0x9FC330 (<unsigned long, SBlockCache*>).
// <unsigned long, unsigned long> (RTTI .?AV?$CAvlTree@KK@@, vftable 0xDD2BDC, destructor 0x835740; the
// game's two distance indexes, fast_multi_map<DWORD, DWORD>): AllocateNode 0x849D60, InsertKey
// 0x84A350, RotateRight 0x849D90, RotateLeftRight 0x849E40, RotateRightLeft 0x849F60, RotateLeft
// 0x84A090, RebalanceAfterInsert 0x84A230 (an out-of-line copy nothing calls).

#include <windows.h>
#include <stdlib.h>   // free (operator new is malloc in this CRT)
#include <new>        // operator new

template <class K, class V>
class CAvlTree
{
public:
    struct SNode
    {
        SNode*      pParent;    // +0x00
        SNode*      pLeft;      // +0x04
        SNode*      pRight;     // +0x08
        DWORD       nHeight;    // +0x0C a leaf 0
        signed char nBalance;   // +0x10 left height - right height
        K           key;        // +0x14 (+0x12 for a 16-bit key)
        V           value;      // +0x18 (+0x14)
    };

    explicit CAvlTree(BOOL bAllowDuplicates)
        : m_dw04(0), m_pPool(NULL), m_pNext(NULL), m_nCapacity(0), m_nCount(0),
          m_bAllowDuplicates(bAllowDuplicates), m_pRoot(NULL), m_pEnd(NULL)
    {
    }

    // slot 0 (the scalar deleting destructors): the arena freed.
    virtual ~CAvlTree()
    {
        free(m_pPool);
    }

    // (Inline in SWorld::LoadEnvironmentAndObjectInfo 0xA291A0.) A new arena of nCapacity nodes, the
    // tree empty. The arena of a previous Create is freed.
    void Create(DWORD nCapacity)
    {
        free(m_pPool);
        m_pPool = static_cast<SNode*>(operator new(sizeof(SNode) * nCapacity));
        m_pNext = m_pPool;
        m_nCapacity = nCapacity;
        m_nCount = 0;
        m_pRoot = NULL;
    }

    // (Inline in the visibility code.) Every node back to the arena.
    void Clear()
    {
        m_pNext = m_pPool;
        m_nCount = 0;
        m_pRoot = NULL;
    }

    DWORD  GetCount() const { return m_nCount; }
    SNode* End() const      { return m_pEnd; }

    // (Inline.) The node of the smallest key (End() when empty).
    SNode* First() const
    {
        SNode* pNode = m_pRoot;
        if ( pNode )
        {
            while ( pNode->pLeft )
                pNode = pNode->pLeft;
        }
        return pNode ? pNode : m_pEnd;
    }

    // (Inline.) The in-order successor (NULL after the last node; m_pEnd is NULL).
    static SNode* Next(SNode* pNode)
    {
        if ( pNode->pRight )
        {
            SNode* pNext = pNode->pRight;
            while ( pNext->pLeft )
                pNext = pNext->pLeft;
            return pNext;
        }
        SNode* pParent = pNode->pParent;
        while ( pParent && pNode != pParent->pLeft )
        {
            pNode = pParent;
            pParent = pParent->pParent;
        }
        return pParent;
    }

    // (Inline.) The node of the largest key (End() when empty).
    SNode* Last() const
    {
        SNode* pNode = m_pRoot;
        if ( pNode )
        {
            while ( pNode->pRight )
                pNode = pNode->pRight;
        }
        return pNode ? pNode : m_pEnd;
    }

    // (Inline.) The in-order predecessor (NULL before the first node; m_pEnd is NULL).
    static SNode* Prev(SNode* pNode)
    {
        if ( pNode->pLeft )
        {
            SNode* pPrev = pNode->pLeft;
            while ( pPrev->pRight )
                pPrev = pPrev->pRight;
            return pPrev;
        }
        SNode* pParent = pNode->pParent;
        while ( pParent && pNode != pParent->pRight )
        {
            pNode = pParent;
            pParent = pParent->pParent;
        }
        return pParent;
    }

    // The node of key (with duplicates: the first one met), else the last node the search reached
    // (End() when empty).
    SNode* FindInsertionPosition(const K& key) const
    {
        SNode* pNode = m_pRoot;
        if ( !pNode )
            return m_pEnd;
        for ( ;; )
        {
            SNode* pChild;
            if ( key < pNode->key )
                pChild = pNode->pLeft;
            else if ( key > pNode->key )
                pChild = pNode->pRight;
            else
                break;
            if ( !pChild )
                break;
            pNode = pChild;
        }
        return pNode;
    }

    // The in-order index of pTarget (0 for the first node); -1 when it is not in the tree.
    int GetNodeOrdinal(const SNode* pTarget) const
    {
        SNode* pNode = First();
        if ( pNode == m_pEnd )
            return -1;
        int nOrdinal = 0;
        while ( pNode != pTarget )
        {
            pNode = Next(pNode);
            ++nOrdinal;
            if ( pNode == m_pEnd )
                return -1;
        }
        return nOrdinal;
    }

    // A new node of key, the tree rebalanced; its value is the caller's to set. NULL when the key is
    // there already and duplicates are not allowed, or when the arena is full (the original writes
    // the node through the NULL of AllocateNode).
    SNode* InsertKey(const K& key)
    {
        SNode* pParent = m_pRoot;
        if ( !pParent )
        {
            SNode* pRoot = AllocateNode();
            if ( !pRoot )
                return NULL;
            InitNode(pRoot, NULL, key);
            m_pRoot = pRoot;
            return pRoot;
        }
        for ( ;; )
        {
            if ( key > pParent->key )
            {
                if ( !pParent->pRight )
                {
                    SNode* pNode = AllocateNode();
                    if ( !pNode )
                        return NULL;
                    InitNode(pNode, pParent, key);
                    pParent->pRight = pNode;
                    RebalanceAfterInsert(pParent, GROW_RIGHT);
                    return pNode;
                }
                pParent = pParent->pRight;
                continue;
            }
            if ( key == pParent->key && !m_bAllowDuplicates )
                return NULL;
            if ( !pParent->pLeft )
                break;
            pParent = pParent->pLeft;
        }
        SNode* pNode = AllocateNode();
        if ( !pNode )
            return NULL;
        InitNode(pNode, pParent, key);
        pParent->pLeft = pNode;
        RebalanceAfterInsert(pParent, GROW_LEFT);
        return pNode;
    }

protected:
    // How the subtree under a node grew (RebalanceAfterInsert): a new left / right leaf, or the
    // left / right child grew on its left / right side.
    enum
    {
        GROW_LEFT           = 1,
        GROW_LEFT_RIGHT     = 2,
        GROW_LEFT_LEFT      = 3,
        GROW_RIGHT          = 4,
        GROW_RIGHT_LEFT     = 5,
        GROW_RIGHT_RIGHT    = 6,
    };

    // The next node of the arena; NULL when it is full.
    SNode* AllocateNode()
    {
        if ( m_pNext >= m_pPool + m_nCapacity )
            return NULL;
        ++m_nCount;
        return m_pNext++;
    }

    static void InitNode(SNode* pNode, SNode* pParent, const K& key)
    {
        pNode->pParent = pParent;
        pNode->pRight = NULL;
        pNode->pLeft = NULL;
        pNode->nHeight = 0;
        pNode->nBalance = 0;
        pNode->key = key;
    }

    // The height and balance of pNode from its children (a node with one child has height 1).
    static void UpdateHeight(SNode* pNode)
    {
        SNode* pLeft = pNode->pLeft;
        SNode* pRight = pNode->pRight;
        if ( pLeft && pRight )
        {
            pNode->nHeight = (pLeft->nHeight < pRight->nHeight ? pRight->nHeight : pLeft->nHeight) + 1;
            pNode->nBalance = (signed char)((BYTE)pLeft->nHeight - (BYTE)pRight->nHeight);
        }
        else if ( pLeft )
        {
            pNode->nHeight = 1;
            pNode->nBalance = 1;
        }
        else if ( pRight )
        {
            pNode->nHeight = 1;
            pNode->nBalance = -1;
        }
        else
        {
            pNode->nHeight = 0;
            pNode->nBalance = 0;
        }
    }

    // pNewChild takes pOldChild's place under pOldChild's parent (or as the root).
    void ReplaceChild(SNode* pOldChild, SNode* pNewChild)
    {
        SNode* pParent = pOldChild->pParent;
        if ( !pParent )
            m_pRoot = pNewChild;
        else if ( pParent->pLeft == pOldChild )
            pParent->pLeft = pNewChild;
        else
            pParent->pRight = pNewChild;
        pNewChild->pParent = pParent;
    }

    // The left child rises (left-left).
    void RotateRight(SNode* pNode)
    {
        SNode* pPivot = pNode->pLeft;
        SNode* pMoved = pPivot->pRight;
        ReplaceChild(pNode, pPivot);
        pPivot->pRight = pNode;
        pNode->pParent = pPivot;
        pNode->pLeft = pMoved;
        if ( pMoved )
            pMoved->pParent = pNode;
        UpdateHeight(pNode);
        UpdateHeight(pPivot);
    }

    // The right child rises (right-right).
    void RotateLeft(SNode* pNode)
    {
        SNode* pPivot = pNode->pRight;
        SNode* pMoved = pPivot->pLeft;
        ReplaceChild(pNode, pPivot);
        pPivot->pLeft = pNode;
        pNode->pParent = pPivot;
        pNode->pRight = pMoved;
        if ( pMoved )
            pMoved->pParent = pNode;
        UpdateHeight(pNode);
        UpdateHeight(pPivot);
    }

    // The left child's right child rises above both (left-right).
    void RotateLeftRight(SNode* pNode)
    {
        SNode* pLeft = pNode->pLeft;
        SNode* pPivot = pLeft->pRight;
        SNode* pPivotLeft = pPivot->pLeft;
        SNode* pPivotRight = pPivot->pRight;
        ReplaceChild(pNode, pPivot);
        pPivot->pLeft = pLeft;
        pPivot->pRight = pNode;
        pNode->pParent = pPivot;
        pLeft->pParent = pPivot;
        pNode->pLeft = pPivotRight;
        if ( pPivotRight )
            pPivotRight->pParent = pNode;
        pLeft->pRight = pPivotLeft;
        if ( pPivotLeft )
            pPivotLeft->pParent = pLeft;
        UpdateHeight(pLeft);
        UpdateHeight(pNode);
        UpdateHeight(pPivot);
    }

    // The right child's left child rises above both (right-left).
    void RotateRightLeft(SNode* pNode)
    {
        SNode* pRight = pNode->pRight;
        SNode* pPivot = pRight->pLeft;
        SNode* pPivotLeft = pPivot->pLeft;
        SNode* pPivotRight = pPivot->pRight;
        ReplaceChild(pNode, pPivot);
        pPivot->pLeft = pNode;
        pPivot->pRight = pRight;
        pRight->pParent = pPivot;
        pNode->pParent = pPivot;
        pNode->pRight = pPivotLeft;
        if ( pPivotLeft )
            pPivotLeft->pParent = pNode;
        pRight->pLeft = pPivotRight;
        if ( pPivotRight )
            pPivotRight->pParent = pRight;
        UpdateHeight(pNode);
        UpdateHeight(pRight);
        UpdateHeight(pPivot);
    }

    // Retrace from pNode (the new leaf's parent) to the root: the balances updated, the heights raised
    // until a subtree keeps its height; one rotation at the first node out of balance ends it.
    void RebalanceAfterInsert(SNode* pNode, UINT nGrowth)
    {
        DWORD nHeight = 1;
        for ( ;; )
        {
            switch ( nGrowth )
            {
            case GROW_LEFT:
                ++pNode->nBalance;
                break;
            case GROW_LEFT_RIGHT:
                if ( pNode->nBalance == 1 )
                {
                    RotateLeftRight(pNode);
                    return;
                }
                ++pNode->nBalance;
                break;
            case GROW_LEFT_LEFT:
                if ( pNode->nBalance == 1 )
                {
                    RotateRight(pNode);
                    return;
                }
                ++pNode->nBalance;
                break;
            case GROW_RIGHT:
                --pNode->nBalance;
                break;
            case GROW_RIGHT_LEFT:
                if ( pNode->nBalance == -1 )
                {
                    RotateRightLeft(pNode);
                    return;
                }
                --pNode->nBalance;
                break;
            case GROW_RIGHT_RIGHT:
                if ( pNode->nBalance == -1 )
                {
                    RotateLeft(pNode);
                    return;
                }
                --pNode->nBalance;
                break;
            }
            if ( pNode->nHeight >= nHeight )
                return;
            pNode->nHeight = nHeight++;
            SNode* pParent = pNode->pParent;
            if ( !pParent )
                return;
            BOOL bFromRight = pParent->pLeft != pNode;
            if ( nGrowth >= GROW_RIGHT )
                nGrowth = bFromRight ? GROW_RIGHT_RIGHT : GROW_LEFT_RIGHT;
            else
                nGrowth = bFromRight ? GROW_RIGHT_LEFT : GROW_LEFT_LEFT;
            pNode = pParent;
        }
    }

    DWORD   m_dw04;             // +0x04
    SNode*  m_pPool;            // +0x08 the arena (operator new)
    SNode*  m_pNext;            // +0x0C its next free node
    DWORD   m_nCapacity;        // +0x10 nodes in the arena
    DWORD   m_nCount;           // +0x14 nodes handed out
    BOOL    m_bAllowDuplicates; // +0x18
    SNode*  m_pRoot;            // +0x1C
    SNode*  m_pEnd;             // +0x20 the end of the iteration (NULL)
};
