#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// One entity event (0x10 bytes): an element of CIEntity's deferred event queue
// (LVector<SEntityEvent>, CIEntity::QueueEvent 0xB949D0, drained by ProcessQueuedEvents 0xB946A0)
// and the argument of CIEntity::HandleQueuedEvent (slot 12). The original's (dead) senders
// 0xB948A0 / 0xB94AC0 fill it as {sender entity id, three caller arguments}; the meaning of the
// three arguments is defined by the overriding HandleQueuedEvent of the receiving class.
struct SEntityEvent
{
    DWORD dwSenderId;   // +0x00  CIEntity::m_dwEntityId of the sending entity
    DWORD dwArg1;       // +0x04
    DWORD dwArg2;       // +0x08
    DWORD dwArg3;       // +0x0C
};

C_ASSERT(sizeof(SEntityEvent) == 0x10);
C_ASSERT(offsetof(SEntityEvent, dwSenderId) == 0x00);
C_ASSERT(offsetof(SEntityEvent, dwArg1)     == 0x04);
C_ASSERT(offsetof(SEntityEvent, dwArg2)     == 0x08);
C_ASSERT(offsetof(SEntityEvent, dwArg3)     == 0x0C);
