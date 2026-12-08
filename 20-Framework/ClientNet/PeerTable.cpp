#include "PeerTable.h"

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

// BUG(LD-003): the entries still in the slots are not returned to the pool.
void CPeerTable::Clear()
{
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

    // BUG(LD-002): the test is inverted: a taken slot is left alone and an empty one resets
    // and frees the NULL entry (access violation).
    PEER_ENTRY* pEntry = m_vecSlots[bySlot];
    if (pEntry)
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
