#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string.h>

#include "BSLib/ChunkAllocator.h"
#include "BSLib/PoolStl.h"
#include <string>
#include <vector>

// The containers of the network objects. The launcher builds them on its (locked) pooled allocator;
// in the game client this code runs on the network thread and the original allocates through the
// locked pool (std::allocator: 0x406700 / 0x40F7B0 in 0x4CE000..0x4E0000), never the client's
// unlocked LString / LVector pool, which only the main thread may touch.
#ifdef SRO_CLIENT
typedef std::string NetString;
template <class T> struct NetVector { typedef std::vector<T> Type; };
#else
typedef LString NetString;
template <class T> struct NetVector { typedef typename LVector<T>::Type Type; };
#endif

// A peer of the client network object's datagram peer table (60 bytes, pooled). The generated destructor
// is 0x407910.
struct PEER_ENTRY
{
    // 0x4084e0
    PEER_ENTRY()
    {
        Reset();
    }

    // Inlined in CPeerTable::Remove.
    void Reset()
    {
        m_w0 = 0;
        m_dw4 = 0;
        memset(&m_Addr, 0, sizeof(m_Addr));
        m_dw18 = 0;
        m_str1C.erase(m_str1C.begin(), m_str1C.end());
        m_b38 = 0;
    }

    WORD            m_w0;           // +0
    DWORD           m_dw4;          // +4
    sockaddr_in     m_Addr;         // +8   datagram address of the peer
    DWORD           m_dw18;         // +18
    NetString   m_str1C;        // +1C
    BYTE            m_b38;          // +38
};

C_ASSERT(FIELD_OFFSET(PEER_ENTRY, m_Addr) == 8);
C_ASSERT(FIELD_OFFSET(PEER_ENTRY, m_str1C) == 0x1C);
C_ASSERT(sizeof(PEER_ENTRY) == 0x3C);

typedef NetVector<PEER_ENTRY*>::Type PeerSlotVector;

// Fixed number of peer slots (a member of the program's CClientNetData). Slot 0 is the server:
// CClientNetBase sends to the server address for it.
class CPeerTable
{
public:
    // 0x407130
    CPeerTable();
    // 0x4071a0
    ~CPeerTable();

    // 0x407260: no slots.
    void Clear();
    // 0x407230: clears the table and makes nSlots empty slots.
    BOOL Resize(BYTE nSlots, WORD w14);
    // 0x407280: puts a pooled entry for the peer into an empty slot. NULL when the slot is out
    // of range or taken.
    PEER_ENTRY* Add(BYTE bySlot, const sockaddr_in* pAddr, WORD w0, DWORD dw4);
    // 0x407350
    BOOL Remove(BYTE bySlot);
    // 0x407310: the slot's entry; NULL when the slot is out of range or empty.
    PEER_ENTRY* GetSlot(BYTE bySlot);
    // 0x407410: the first slot and the slot count.
    PeerSlotVector::iterator Begin(BYTE* pnSlots);

public:
    BYTE                            m_nSlots;   // +0
    PeerSlotVector                  m_vecSlots; // +4
    WORD                            m_w14;      // +14
    BYTE                            m_nUsed;    // +16
    CChunkAllocatorST<PEER_ENTRY>   m_Pool;     // +18
};

C_ASSERT(FIELD_OFFSET(CPeerTable, m_w14) == 0x14);
C_ASSERT(FIELD_OFFSET(CPeerTable, m_Pool) == 0x18);
C_ASSERT(sizeof(CPeerTable) == 0x58);

// Values of peer pairs (the program's CClientNetData points to one, 0x14 bytes): row b, column a is at
// a + b * (m_nMax + 1). m_nMax is not initialised by the constructor.
struct PEER_PAIR_TABLE
{
    NetVector<WORD>::Type m_vecValues;  // +0
    BYTE                m_nMax;         // +10
};

C_ASSERT(sizeof(PEER_PAIR_TABLE) == 0x14);
