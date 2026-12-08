#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// STexEmptyBlock: one free run of rows of a texture page (the element of STexData::Empties, list node 12
// bytes = the two links + this). No RTTI; name ours ("Empties" is the original list name).
struct STexEmptyBlock
{
    WORD wOffset;   // +0x00 the first free row
    WORD wLength;   // +0x02 the free rows

    STexEmptyBlock(int nOffset, int nLength) : wOffset((WORD)nOffset), wLength((WORD)nLength) {}
};
C_ASSERT(sizeof(STexEmptyBlock) == 4);
C_ASSERT(offsetof(STexEmptyBlock, wLength) == 2);
