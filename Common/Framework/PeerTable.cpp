#include "Common/Framework/PeerTable.h"

CPeerTable::CPeerTable()
{
    m_w14 = 0;
    m_nSlots = 0;
    m_nUsed = 0;
}

CPeerTable::~CPeerTable()
{
    Clear();
}

void CPeerTable::Clear()
{
    for (PeerSlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it)
    {
        PEER_ENTRY* pEntry = *it;
        if (!pEntry)
            continue;
        pEntry->Reset();
        m_Pool.m_FreeQue.Push(pEntry);
        --m_Pool.m_nInUse;
    }
    m_nSlots = 0;
    m_w14 = 0;
    m_nUsed = 0;
    m_vecSlots.clear();
}

BOOL CPeerTable::Resize(BYTE nSlots, WORD w14)
{
    Clear();
    m_w14 = w14;
    m_nSlots = nSlots;
    m_nUsed = 0;
    m_vecSlots.resize(nSlots);
    return TRUE;
}

PEER_ENTRY* CPeerTable::Add(BYTE bySlot, const sockaddr_in* pAddr, WORD w0, DWORD dw4)
{
    if (m_vecSlots.size() <= bySlot)
        return NULL;
    if (m_vecSlots[bySlot])
        return NULL;

    PEER_ENTRY* pEntry = m_Pool.Alloc();
    pEntry->m_Addr = *pAddr;
    pEntry->m_w0 = w0;
    pEntry->m_dw4 = dw4;
    m_vecSlots[bySlot] = pEntry;
    ++m_nUsed;
    return pEntry;
}

BOOL CPeerTable::Remove(BYTE bySlot)
{
    if (m_vecSlots.size() <= bySlot)
        return FALSE;

    PEER_ENTRY* pEntry = m_vecSlots[bySlot];
    if (!pEntry)
        return FALSE;

    pEntry->Reset();
    m_Pool.m_FreeQue.Push(pEntry);
    --m_Pool.m_nInUse;
    m_vecSlots[bySlot] = NULL;
    --m_nUsed;
    return TRUE;
}

PEER_ENTRY* CPeerTable::GetSlot(BYTE bySlot)
{
    if (m_vecSlots.size() <= bySlot)
        return NULL;
    return m_vecSlots[bySlot];
}

PeerSlotVector::iterator CPeerTable::Begin(BYTE* pnSlots)
{
    *pnSlots = m_nSlots;
    return m_vecSlots.begin();
}
