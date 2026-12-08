#include "STimerListNode.h"

STimerListNode* STimerListNode::s_pCursor = NULL;   // 0x0110F814

// 0xB92470
void STimerListNode::LinkFront(CObjChild* pObject, STimerListNode** ppListHead)
{
    ppHead = ppListHead;
    pOwner = pObject;
    if (*ppListHead)
    {
        (*ppListHead)->pPrev = this;
        pNext = *ppListHead;
        pPrev = NULL;
        *ppHead = this;
    }
    else
    {
        *ppListHead = this;
        pNext = NULL;
        pPrev = NULL;
    }
}

// 0xB924B0
void STimerListNode::Unlink()
{
    if (s_pCursor == this)
        s_pCursor = pNext;

    if (*ppHead == this)
    {
        *ppHead = pNext;
        if (pNext)
            pNext->pPrev = NULL;
    }
    else
    {
        if (pNext)
            pNext->pPrev = pPrev;
        pPrev->pNext = pNext;
    }
}
