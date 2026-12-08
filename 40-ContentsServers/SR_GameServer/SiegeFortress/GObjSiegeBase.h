#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "SR_GameServer/Object/GObjNPC.h"

class CByteStream;
class CGameWorldMgr;
class CGCharSkillBlock;
class CGuild;
class CMsg;
class CSiegeFortressMgr;

// GObjSiegeBase.h: what the siege objects (GObjSiegeObject.h) and the siege structures
// (GObjSiegeStruct.h) need from the parts they are built on. CGObjNPC is in GObjNPC.h.

// ---------------------------------------------------------------------------------------------
// Provided by the other parts

// GS86, fortress ID in eax, the manager and the ID pushed:
// sub_635130: the siege object of the fortress is saved (Initialize_15, asserted without one);
// sub_635100: the siege object is removed (Initialize_14);
// sub_634F90: the structure of the RefEventStructID is saved (Initialize_22).
// CSiegeFortressMgr::SaveObject (SiegeFortress.h).
// CSiegeFortressMgr::RemoveObject (SiegeFortress.h).
// CSiegeFortressMgr::SaveStruct (SiegeFortress.h).

// sub_5F86C0 (GS77, manager in ecx): the packet to the players of the game world and layer.
// CGameWorldMgr::SendToWorldLayer: GameWorldMgr.h.

// ---------------------------------------------------------------------------------------------
// Shared by both siege classes

// GObjSiegeObject.cpp: the part of CGObjNPC::WriteToStream (0x4C3CB0) after slot 293, inlined in
// slot 294 of both siege classes (the stream flags, the name, the available interactions).
void GObjSiege_WriteNPCPart(CGObjNPC* pNPC, CByteStream* pStream);
// GObjSiegeStruct.cpp:

// sub_4CEFE0 (slot 346 of CGObjSiegeObject and of CGObjSiegeStruct, one body): the parameters
// of the character from the record level and the reference object (RefObjChar), the resists as
// source values of the skill block; dwArg1 == 1 recomputes the parameters before parameter 140.
void GObjSiege_LoadRefParams(CGObjNPC* pNPC, DWORD dwArg1);
