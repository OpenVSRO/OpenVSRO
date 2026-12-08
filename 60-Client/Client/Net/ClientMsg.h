#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"          // LList

class CMsgStreamBuffer;

// CClientMsg (RTTI .?AVCClientMsg@@, vftable 0xDD2BB0: scalar deleting destructor only). Holds two
// std::list<CMsgStreamBuffer*> (allocator_nonthread, 12-byte nodes). The constructor fills through +27,
// which is a lower bound on the original size, not proof of it; +10..+1B are untouched by the three
// supplied bodies. Member names ours. The receive list is the one drained on destruction.
class CClientMsg
{
public:
    // 0x8336E0: construct the two empty lists.
    CClientMsg();
    // 0x834A40 (scalar deleting 0x834AF0): pop and release every received stream, then clear both lists.
    virtual ~CClientMsg();                                                      // 0

public:
    // 0x834920: the front received stream (NULL when the receive list is empty), removed from the list.
    CMsgStreamBuffer* PopFrontStream();
    // 0x834720: take the received packets of the network object (CClientNet receive queue) into
    // streams (offered to the message hook first, else queued in m_listRecv). 1.
    char PollNetworkStreams();
    // 0x8348A0: append pStream to the received list (CIFConsole Dump_Msg feeds a fake packet this way).
    void QueueMessage(CMsgStreamBuffer* pStream);

public:
    LList<CMsgStreamBuffer*>::Type  m_listRecv;     // +04 received streams
    DWORD                           m_dw10;         // +10 untouched by the constructor
    DWORD                           m_dw14;         // +14 untouched by the constructor
    DWORD                           m_dw18;         // +18 untouched by the constructor
    LList<CMsgStreamBuffer*>::Type  m_listSend;     // +1C send streams
};

C_ASSERT(FIELD_OFFSET(CClientMsg, m_listSend) == 0x1C);

// 0x832C60 (__stdcall): delete a non-null stream through its scalar deleting destructor. A free helper,
// not a member of either class.
void __stdcall ReleaseMessageStream(CMsgStreamBuffer* pStream);

struct D3DXVECTOR3;

// 0x834BC0: hand the camera frame (position, front and up vectors) to the camera-frame listener
// (0x00EED340, its vtable slot 4) when there is one. Nothing in this client sets the listener.
void DispatchOptionalClientCallback(const D3DXVECTOR3* pPosition, const D3DXVECTOR3* pFront,
                                    const D3DXVECTOR3* pTop);
