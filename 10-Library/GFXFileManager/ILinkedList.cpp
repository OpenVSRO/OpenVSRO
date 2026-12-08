#include "ILinkedList.h"

#include "ILinkedNode.h"

// ILinkedList.cpp: the texts of one CWin32ListCtrl row, a chain of ILinkedNode objects.

// 0x10010159 (scalar deleting destructor); body 0x100100EE
ILinkedList::~ILinkedList()
{
    // Every node deleted on its own (its link cut first, so it does not take the chain along).
    while (m_pHead != NULL)
    {
        ILinkedNode* pNext = m_pHead->m_pNext;
        m_pHead->m_pNext = NULL;
        delete m_pHead;
        m_pHead = pNext;
    }
    m_pHead = NULL;
    m_dw10 = 0;
    ClearNodes();
}

// 0x1000FD78
void ILinkedList::ClearNodes()
{
    for (ILinkedNode* pNode = m_pHead; pNode != NULL; pNode = pNode->m_pNext)
        pNode->ClearName();
}

// 0x1001012D
BOOL ILinkedList::Add(ILinkedNode* pNode)
{
    if (pNode == NULL)
        return FALSE;
    pNode->m_pOwner = this;
    AppendNode(&m_pHead, pNode);
    ++m_nCount;
    m_pLast = pNode;
    return TRUE;
}

// 0x100100A5
void ILinkedList::AppendNode(ILinkedNode** ppHead, ILinkedNode* pNode)
{
    if (pNode == NULL)
        return;
    if (*ppHead == NULL)
    {
        *ppHead = pNode;
        return;
    }
    ILinkedNode* pTail = *ppHead;
    while (pTail->m_pNext != NULL)
        pTail = pTail->m_pNext;
    pTail->m_pNext = pNode;
    pNode->m_pPrev = pTail;
}

// 0x100100CF
void ILinkedList::GetHead(ILinkedList* pList, ILinkedNode** ppNode)
{
    *ppNode = pList->m_pHead;
}

// 0x100100DD
void ILinkedList::Next(ILinkedNode** ppNode)
{
    *ppNode = (*ppNode)->m_pNext;
}
