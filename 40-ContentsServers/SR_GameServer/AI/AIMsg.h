#pragma once
#include <winsock2.h>
#include <windows.h>
#include <vector>
#include "BSLib/BSDebug.h"
#include "AINest.h"                // AI::CNest
#include "AIFactoryObj.h"

namespace AI
{

class CAIMsg : public CFactoryObj
{
public:
    // AI::CAIMsg::ctor (0x54A730): no type, an empty stream of 256 bytes.
    CAIMsg();
    // AI::CAIMsg::dtor (0x54A7A0, vector deleting 0x5534C0)
    virtual ~CAIMsg();                                                          // 0
    // vf03 (0x54A7F0): the stream is empty and not read; 0.
    virtual int Reset();                                                        // 3

    // sub_53D360 (size in ax, destination in edx, message in esi): wSize bytes of the stream
    // (zeros when the message is not being read; throws (int)0 past the end). Returns what
    // memcpy / memset return.
    void* Read(void* pDest, WORD wSize);

    // Inlined by OnMsg1 .. OnMsg4: a read still open is asserted and closed, then the
    // stream is read from the start.
    void BeginRead()
    {
        if (m_bReading == 1)
        {
            BSAssertFail();
            m_bReading = 0;
            m_nReadPos = m_nSize;
        }
        m_bReading = 1;
        m_nReadPos = 0;
    }
    void EndRead()
    {
        m_bReading = 0;
        m_nReadPos = m_nSize;
    }
    // Inlined by CallForHelp / CallMonstersAround: the value is appended (throws (int)0
    // beyond the capacity).
    template <typename T> void Write(const T& value)
    {
        if (m_nSize + (int)sizeof(T) > (int)m_dwCapacity)
            throw 0;
        *(T*)(m_abData + m_nSize) = value;
        m_nSize += sizeof(T);
    }

public:
    WORD            m_wType;                // +10 the handler (1 .. 4, AI::CTactics::ProcessMsg)
    BYTE            m_bReading;             // +12
    BYTE            m_b13;                  // +13
    DWORD           m_dwCapacity;           // +14 the size of m_abData
    int             m_nReadPos;             // +18
    int             m_nSize;                // +1C
    BYTE            m_abData[0x100];        // +20
};

C_ASSERT(FIELD_OFFSET(CAIMsg, m_wType) == 0x10);

C_ASSERT(FIELD_OFFSET(CAIMsg, m_abData) == 0x20);

C_ASSERT(sizeof(CAIMsg) == 0x120);

}  // namespace AI
