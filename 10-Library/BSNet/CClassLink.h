#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"
#include "CClassLinkTraits.h"

// Intrusive list of all objects of class T (one list per class, kept in statics). An object is
// linked by Link() (or by the constructor when ms_bAutoLink is set). Removing the node the current
// iteration stands on moves the iterator to the next node and sets bit 0 of ms_dwIterFlags, so
// loops that close objects while walking keep their place.
//
// One shared template for the servers (BSNet sessions, SR_GameServer objects) and the client
// (CClassLink<CIEntity>, <CIObject>, <CIGIDObject>, <CICharactor>, ...). Object layout (0x10):
// +0 vptr, +4 linked flag, +8 prev, +0xC next. A link has no owner back-pointer; the owner is the
// link address minus the member offset. The six statics of one instantiation are contiguous in the
// original's .data (auto-link flag, count, head, tail, iteration cursor, cursor flags), e.g.
// GatewayServer CClassLink<CSession> 0x4FAD58..0x4FAD6C, sro_client CClassLink<CIEntity>
// 0xED7D10..0xED7D24.
template <class T>
class CClassLink
{
public:
    // sro_client CClassLink<CIEntity> 0xB93930.
    CClassLink()
    {
        m_bLinked = FALSE;
        if (ms_bAutoLink)
            Link();
    }

    // sro_client CClassLink<CIEntity>: scalar deleting dtor 0xB93AC0 (frees with CRT free).
    virtual ~CClassLink()                                               // 0
    {
        Unlink();
    }

    // SessionList_Append / SessionList_PushBack: appends unless already linked.
    void Link()
    {
        if (m_bLinked)
            return;
        m_bLinked = TRUE;
        ++ms_nCount;
        if (ms_pHead)
        {
            CClassLink* pTail = ms_pTail;
            pTail->m_pNext = this;
            ms_pTail = this;
            m_pPrev = pTail;
        }
        else
        {
            ms_pHead = this;
            ms_pTail = this;
            m_pPrev = NULL;
        }
        m_pNext = NULL;
    }

    // SessionList_Unlink; sro_client CClassLink<CIEntity> 0xB938C0.
    void Unlink()
    {
        if (!m_bLinked)
            return;
        m_bLinked = FALSE;
        if (this == ms_pIter)
        {
            ms_dwIterFlags |= 1;
            ms_pIter = m_pNext;
        }
        if (CClassLinkTraits<T>::bAssertHead && !ms_pHead)
            BSAssertFail();
        --ms_nCount;
        if (m_pPrev)
            m_pPrev->m_pNext = m_pNext;
        else
            ms_pHead = m_pNext;
        if (m_pNext)
            m_pNext->m_pPrev = m_pPrev;
        else
            ms_pTail = m_pPrev;
        m_pNext = NULL;
        m_pPrev = NULL;
    }

    // Iteration over the list as the loops of the original do it (not thread safe by itself).
    static CClassLink* IterFirst()
    {
        ms_dwIterFlags &= ~1;
        ms_pIter = ms_pHead;
        return ms_pIter;
    }

    static CClassLink* IterNext()
    {
        if (ms_dwIterFlags & 1)
        {
            ms_dwIterFlags &= ~1;
            return ms_pIter;
        }
        ms_pIter = ms_pIter->m_pNext;
        return ms_pIter;
    }

public:
    BOOL        m_bLinked;      // +4
    CClassLink* m_pPrev;        // +8   not initialised by the constructor
    CClassLink* m_pNext;        // +C   not initialised by the constructor

    static BOOL         ms_bAutoLink;       // GatewayServer 0x4FAD58 (never set there)
    static int          ms_nCount;          // GatewayServer 0x4FAD5C
    static CClassLink*  ms_pHead;           // GatewayServer 0x4FAD60
    static CClassLink*  ms_pTail;           // GatewayServer 0x4FAD64
    static CClassLink*  ms_pIter;           // GatewayServer 0x4FAD68
    static DWORD        ms_dwIterFlags;     // GatewayServer 0x4FAD6C
};

template <class T> BOOL CClassLink<T>::ms_bAutoLink = FALSE;
template <class T> int CClassLink<T>::ms_nCount = 0;
template <class T> CClassLink<T>* CClassLink<T>::ms_pHead = NULL;
template <class T> CClassLink<T>* CClassLink<T>::ms_pTail = NULL;
template <class T> CClassLink<T>* CClassLink<T>::ms_pIter = NULL;
template <class T> DWORD CClassLink<T>::ms_dwIterFlags = 0;
