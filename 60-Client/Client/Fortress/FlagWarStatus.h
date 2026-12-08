#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LMap

class CMsgStreamBuffer;

// The capture-the-flag event ("flag war") state of the client: one global object at 0x00EE75C4 whose
// members the original addresses as separate globals: the per-zone states (+0x00, below) and the
// "join offered" flag (+0x0C, g_dwFlagWarJoinOffered in CIF_NPCTalk.cpp).

// 0x00EE75C4: per event zone its state (0 = enterable, 1 = its master key was picked up); cleared when
// a game starts.
extern LMap<DWORD, DWORD>::Type g_mapEventZoneState;

// 0x4F8890 (a member of the 0x00EE75C4 object; CNetProcessIn::OnStatusMessage 0x871D50, packet 0x34B1):
// the flag war status message: the announcement of byKind (and its sub kind for 0xFF) in the
// notification line and the system messages, the arena timer window shown / started / hidden, the
// master-key zones marked, the join box opened. Without the interface the packet is rewound for a
// later retry: 0; else 1.
int HandleFlagWarStatusPacket(CMsgStreamBuffer* pMsg);

// 0x4F6F40 (a member of the 0x00EE75C4 object; NetProcessInObject 0x8AB0E0 passes 0x3013, the own
// character's data): message 0x3013 hides the arena window while the local player is in no event team.
// Always 1.
int OnFlagWarMessage(DWORD dwMsgId, int nParam);
