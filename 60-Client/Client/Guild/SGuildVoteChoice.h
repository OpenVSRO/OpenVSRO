#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGuildVoteChoice: one choice of a guild vote (the list element of SGuildVote::listChoices, 8 bytes):
// the choice id and its vote count (GetVoteCount 0x99D530 / IncrementVoteCount 0x99D570 /
// DecrementVoteCount 0x99D5D0).
struct SGuildVoteChoice
{
    DWORD dwChoiceId;   // +0x00 GetVoteCount key
    BYTE  byCount;      // +0x04
    BYTE  abyReserved05[3];
};
C_ASSERT(sizeof(SGuildVoteChoice) == 0x08);
C_ASSERT(offsetof(SGuildVoteChoice, byCount) == 0x04);
