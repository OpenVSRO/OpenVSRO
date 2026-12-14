#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "SGuildVoteChoice.h"

// SGuildVote: a guild vote (the value of SGuildInfo::mapVotes, operator new 0x20). Constructor
// 0x99D110 (inlined in AddVote 0x99D7E0), destructor 0x99CFE0 (clears byState, then the choice list).
struct SGuildVote
{
    // 0x99D110
    SGuildVote() : byState(0), dwVoteId(0), byType(0), dwValue0C(0), dwValue10(0) {}
    // 0x99CFE0
    ~SGuildVote() { byState = 0; }

    // 0x99D530: the count of the choice dwChoiceId; -1 when there is none.
    char GetVoteCount(DWORD dwChoiceId) const;
    // 0x99D570: add one vote to the nIndex-th choice; its new count, -1 when there is none.
    char IncrementVoteCount(char nIndex);
    // 0x99D5D0: remove one vote from the nIndex-th choice; its new count, -1 when there is none.
    char DecrementVoteCount(char nIndex);

    BYTE                             byState;     // +0x00
    BYTE                             abyReserved01[3];
    DWORD                            dwVoteId;    // +0x04 the map key (GetPendingVoteValue returns it)
    BYTE                             byType;      // +0x08 FindVoteByTypeField key (0 = pending)
    BYTE                             abyReserved09[3];
    DWORD                            dwValue0C;   // +0x0C (SetVoteField12)
    DWORD                            dwValue10;   // +0x10
    LList<SGuildVoteChoice>::Type    listChoices; // +0x14
};
C_ASSERT(sizeof(SGuildVote) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SGuildVote, dwVoteId)    == 0x04);
C_ASSERT(offsetof(SGuildVote, byType)      == 0x08);
C_ASSERT(offsetof(SGuildVote, dwValue0C)   == 0x0C);
C_ASSERT(offsetof(SGuildVote, listChoices) == (sizeof(void*) == 8 ? 24 : 0x14));
