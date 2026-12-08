#pragma once

#include <windows.h>

// CEELinkedList<T> (RTTI .?AV?$CEELinkedList@VT@@@@; 1-slot vftable = the deleting destructor). An
// intrusive doubly linked list of T: the list never allocates or frees nodes; every T carries the two
// link members and the list header stores WHICH two (pointer-to-data-member values passed to the
// constructor), so one T can sit in several lists at once. The destructor touches nothing but its vptr.
//
// Layout: vptr, prev link, next link, count, head, tail. Its size follows the compiler's
// pointer-to-member representation: 0x18 when T is complete at the first instantiation (a member
// pointer is one offset dword: CEFGroup / CEFUpdater / CEFStoredObject lists), 0x30 when T is only
// forward-declared there (the 12-byte general representation, 8-aligned: CEFElement / CEFEffect /
// CEFController lists, which is why their owners forward-declare T before holding the list).
//
// Instantiations (ctor / Append / Remove / deleting dtor):
//   CEFUpdater      0xC85A60 / 0xCC1BC0 / -        / 0xC85CB0
//   CEFGroup        0xC85C00 / 0xC85AE0 / 0xC87410 / 0xC85C90
//   CEFStoredObject 0xCC1960 / 0xCC1A40 / 0xCC1DB0 / 0xCC1D20
//   CEFElement      0xC859F0 / 0xC87360 / 0xC873A0 / 0xC85C70
//   CEFEffect       0xC8E820 / -        / -        / 0xC8FE80
//   CEFController   0xCC19A0 / 0xCC1A80 / 0xCC1B50 / 0xCC1D40 (InsertBefore 0xCC1AC0, PopFront 0xCB8900)
// Iteration is written inline by the callers: for (T* p = list.GetHead(); p; p = list.GetNext(p)).
template <class T>
class CEELinkedList
{
public:
    typedef T* T::*LinkPtr;

    // 0xCC19A0 (CEFController) / 0xCC1960 (CEFStoredObject) / ...: the two link members, an empty list.
    CEELinkedList(LinkPtr pPrev, LinkPtr pNext)
        : m_pPrev(pPrev), m_pNext(pNext), m_nCount(0), m_pHead(NULL), m_pTail(NULL)
    {
    }

    // 0xCC1D10 (CEFController) / 0xCC1D00 (CEFStoredObject): the vptr only; nodes are not touched.
    virtual ~CEELinkedList()
    {
    }

    T* GetHead() const { return m_pHead; }                   // 0xCC1C00 / 0xC8E860
    T* GetTail() const { return m_pTail; }                   // 0xC85A50 / 0xC85A40
    int GetCount() const { return m_nCount; }                // 0xCC1990 / 0xCC19F0
    T* GetNext(T* pNode) const { return pNode->*m_pNext; }   // 0xCC19E0
    T* GetPrev(T* pNode) const { return pNode->*m_pPrev; }   // 0xCA94E0 / 0xCC1D80

    // 0xC85A90 / 0xC85A30: forget every node (their links are left as they are).
    void Clear()
    {
        m_nCount = 0;
        m_pHead = NULL;
        m_pTail = NULL;
    }

    // 0xCC1A80 / 0xCC1A40 / 0xC85AE0 / 0xC87360: append at the tail (no check that the node is free).
    T* Append(T* pNode)
    {
        if (m_nCount)
            m_pTail->*m_pNext = pNode;
        else
            m_pHead = pNode;
        pNode->*m_pPrev = m_pTail;
        pNode->*m_pNext = NULL;
        ++m_nCount;
        m_pTail = pNode;
        return pNode;
    }

    // 0xCC1AC0: insert pNode before pBefore; a NULL pBefore appends at the tail.
    T* InsertBefore(T* pNode, T* pBefore)
    {
        if (pBefore == m_pHead)
        {
            m_pHead = pNode;
            pNode->*m_pPrev = NULL;
        }
        else if (pBefore == NULL)
        {
            m_pTail->*m_pNext = pNode;
            pNode->*m_pPrev = m_pTail;
        }
        else
        {
            (pBefore->*m_pPrev)->*m_pNext = pNode;
            pNode->*m_pPrev = pBefore->*m_pPrev;
        }

        if (pBefore == NULL)
        {
            m_pTail = pNode;
            pNode->*m_pNext = NULL;
        }
        else
        {
            pBefore->*m_pPrev = pNode;
            pNode->*m_pNext = pBefore;
        }
        ++m_nCount;
        return pNode;
    }

    // 0xCC1B50 / 0xCC1DB0 / 0xC87410 / 0xC873A0: unlink pNode and return its successor. No membership
    // check, the count always drops, and the removed node keeps its own links.
    T* Remove(T* pNode)
    {
        --m_nCount;
        if (pNode == m_pHead)
            m_pHead = pNode->*m_pNext;
        if (pNode == m_pTail)
            m_pTail = pNode->*m_pPrev;
        if (pNode->*m_pPrev)
            (pNode->*m_pPrev)->*m_pNext = pNode->*m_pNext;
        if (pNode->*m_pNext)
            (pNode->*m_pNext)->*m_pPrev = pNode->*m_pPrev;
        return pNode->*m_pNext;
    }

    // 0xCB8900: unlink the head (its links cleared) and return it, NULL when the list is empty.
    T* PopFront()
    {
        if (!m_nCount)
            return NULL;
        --m_nCount;
        T* pNode = m_pHead;
        m_pHead = pNode->*m_pNext;
        if (m_pHead)
            m_pHead->*m_pPrev = NULL;
        else
            m_pTail = NULL;
        pNode->*m_pPrev = NULL;
        pNode->*m_pNext = NULL;
        return pNode;
    }

public:
    LinkPtr m_pPrev;    // the T member holding the previous node
    LinkPtr m_pNext;    // the T member holding the next node
    int     m_nCount;
    T*      m_pHead;
    T*      m_pTail;
};
