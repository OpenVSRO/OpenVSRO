#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SSummonPartyEntry: one party member of the party summon window (the value of
// CNIFSummonPartyUserWnd::m_listEntries, list node 0x10; AddUser 0x609D60 fills it), as
// CNIFSummonPartyUserSlot::SetEntry reads it.
struct SSummonPartyEntry
{
    DWORD dwPlayerId;          // +0x00 the party member (CCharacterDependentData::FindPartyPlayerById)
    BYTE  byState;             // +0x04 1 complete, 2 summon possible, 3 summon impossible (others: the
                               //       row is left as it was)
    BYTE  byLevel;             // +0x05
    WORD  wMinutes;            // +0x06 shown with "UIIT_STT_MINUTE"
};
C_ASSERT(sizeof(SSummonPartyEntry) == 8);
C_ASSERT(offsetof(SSummonPartyEntry, byState)  == 0x04);
C_ASSERT(offsetof(SSummonPartyEntry, byLevel)  == 0x05);
C_ASSERT(offsetof(SSummonPartyEntry, wMinutes) == 0x06);
