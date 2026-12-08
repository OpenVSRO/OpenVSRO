#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CGObjPC;
class CMsg;
class CBattleArenaManager;
struct trs_wait_response;

// GObjPC_Party.cpp (part 42): the party requests of a player (answers 0xB060 / 0xB062 / 0xB06C /
// 0xB06D) and the checks CPartyManager asks for. CGObjPC::LeaveParty (sub_5144E0) is declared in
// GObjPCProvidedA.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS68 (CPartyManager; the callers assert the manager, it is not passed)

// sub_5BE1A0: CPartyManager::RemoveMember (Party.h).
// sub_5BE280 / sub_5BE2F0: CPartyManager::InviteToNewParty / InviteToParty (Party.h).
// sub_5BDF50: CPartyManager::NewShardMsg (Party.h).
// sub_5BF560 / sub_5BF570: CPartyManager::RequestMatchingList / RequestMatchingJoin (Party.h).

// The battle arena (sub_6675C0 / sub_662290): CBattleArenaManager::FindArena /
// CBattleArenaInfo::GetTeam (BattleArena.h).
