#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof

class CMsgStreamBuffer;

// SNetObjectList (no RTTI; name ours after the asserts "FindObjList(wSvr) == NULL" of NetProcessInObject.cpp):
// one group-spawn list of CNetProcessIn (m_lstObjectLists): the server key and the stream that collects
// the spawn / despawn records of the group (begin 0x3017, data 0x3019, end 0x3018). List node 0x10.
struct SNetObjectList
{
    WORD              wServer;      // +0x00 the key (always 0 in this client)
    WORD              wPad02;       // +0x02
    CMsgStreamBuffer* pStream;      // +0x04 the collected records (owned; message id 0x3019)
};

C_ASSERT(offsetof(SNetObjectList, pStream) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SNetObjectList) == (sizeof(void*) == 8 ? 16 : 0x08));
