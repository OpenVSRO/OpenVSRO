#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CGameWorld;
class CSiegeFortressMgr;
struct RefTeleLink;

// GObjPC_Teleport.cpp: the teleport request 0x705A of a player at a teleport object (answer
// 0xB05A): CGObjPC::OnTeleportRequest (sub_4F2B50, GameWorldExtern.h). The kinds of the request:
// 1 back to the town, 2 a link of the teleport (gold, siege, job gates and the instance worlds),
// 3 a point of the spawn description of the object (or the instance world of its first link with
// RunTimeTeleportMethod 1), 5 a return point (BYTE 2 / 3 of the request).

class CMsg;

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS77 / GS86

// CGObjPC::GetTeleportPoint (sub_4E0A40): GObjPCState.h (GS34).
// CGameWorld slots 26 (+0x68), 27 (+0x6C) and 54 (+0xD8): CGameWorld::CreateEntry /
// GetEntryKind / CreateRelayEntry (GameWorld.h).
// sub_635340 (GS86; fortress ID in eax; manager, player, error pushed): the fortress of the ID
// lets the player through its gate (FALSE without the fortress); the error goes to *pwError.
// CSiegeFortressMgr::CanPassGate (SiegeFortress.h).
