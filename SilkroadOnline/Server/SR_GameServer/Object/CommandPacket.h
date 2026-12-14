#pragma once

#include "BSNet/Msg.h"

// Size of a complete narrow string field, including its 16-bit length.
inline WORD ReadableCommandStringSize(const CMsg& msg, WORD offset = 0)
{
    const WORD unread = msg.GetUnreadSize();
    if (unread < offset + sizeof(WORD))
        return 0;
    const BYTE* length = msg.m_pData + msg.m_wReadPos + offset;
    const WORD size = MAKEWORD(length[0], length[1]);
    return size <= unread - offset - sizeof(WORD) ? WORD(size + sizeof(WORD)) : 0;
}
