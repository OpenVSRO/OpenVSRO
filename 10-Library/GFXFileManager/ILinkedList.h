#pragma once

#include <windows.h>

class ILinkedNode;

// ILinkedList.h: ILinkedList (RTTI .?AVILinkedList@@, vftable 0x10032D88, 2 slots, 0x14 bytes), the
// texts of one CWin32ListCtrl row (the item's lParam; LVN_GETDISPINFO reads node iSubItem). The
// constructor is inlined in CWin32ListCtrl::InsertItem 0x100103B5 (operator new(0x14)).

class ILinkedList
{
public:
    ILinkedList()
        : m_nCount(0), m_pHead(NULL), m_pLast(NULL), m_dw10(0)
    {
    }
    // 0x10010159 (scalar deleting destructor, slot 0); body 0x100100EE: every node deleted, then
    // ClearNodes.
    virtual ~ILinkedList();
    // 0x1000FD78 (slot 1): ClearName (node slot 1) on every node.
    virtual void ClearNodes();

    // 0x1001012D: pNode appended (owner set); FALSE for NULL.
    BOOL Add(ILinkedNode* pNode);

    // 0x100100A5 (cdecl): pNode linked behind the last node of the chain *ppHead.
    static void AppendNode(ILinkedNode** ppHead, ILinkedNode* pNode);
    // 0x100100CF (cdecl): *ppNode = pList->m_pHead.
    static void GetHead(ILinkedList* pList, ILinkedNode** ppNode);
    // 0x100100DD (cdecl): *ppNode = (*ppNode)->m_pNext.
    static void Next(ILinkedNode** ppNode);

public:
    int             m_nCount;   // +04
    ILinkedNode*    m_pHead;    // +08
    ILinkedNode*    m_pLast;    // +0C the node Add appended last
    // +10: 0 in the constructor and the destructor, not read by any function of the dump.
    DWORD           m_dw10;     // +10
};

C_ASSERT(FIELD_OFFSET(ILinkedList, m_pHead) == 8);
C_ASSERT(FIELD_OFFSET(ILinkedList, m_dw10) == 0x10);
C_ASSERT(sizeof(ILinkedList) == 0x14);
