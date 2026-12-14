#pragma once
#include "BSNet/Msg.h"

// In-process queue payload only. Never use this encoding for network or persisted records.
template<class T> inline void WriteLocalJobPointer(CMsg* message, T* pointer)
{
    message->WriteBytes(&pointer, sizeof(pointer));
}
