#pragma once

#include <windows.h>    // DWORD, C_ASSERT
#include <stddef.h>     // offsetof

// SBuffToken: one entry of the local character's own-buff list (CICPlayer::m_listBuffTokens, an
// LList of 20-byte nodes = 8 + 12). CICharactor::ReadSpawnPosition (0x9D1300) appends one for every
// token buff of the local character's spawn packet; the node builder 0x9CAAF0 copies three dwords,
// the third is never set by the original (stack residue).
struct SBuffToken
{
    DWORD dwSkillId;    // +0x00 the buff skill
    DWORD dwToken;      // +0x04 the server's buff token
    DWORD dwUnused;     // +0x08 not set by the original
};
C_ASSERT(offsetof(SBuffToken, dwToken) == 0x04);
C_ASSERT(sizeof(SBuffToken) == 0x0C);
