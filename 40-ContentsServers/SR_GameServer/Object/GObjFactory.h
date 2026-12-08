#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GObjIDAllocator.h"

// GObjFactory.cpp: CGObjFactory (GameMembers.h) and its free functions:
// CGObjFactory::CreateItem (BuyBackList.h), CGObjFactory::Release (GameWorldExtern.h),
// CGObjFactory::Dump (GameServerExtern.h) and CGObjFactory::ReleaseGameID (GObj.h).

class CGObj;
class CDBTable;

// ---------------------------------------------------------------------------------------------
// Provided by the parts of the object classes: the pool getters of sub_489DE0 (each takes an
// object from its pool, Reset (slot 0) and returns it). By TypeID1-2-3(-4).

CGObj* GObjPool_NewPC();                // sub_4DE260 (GS33): 1-1
CGObj* GObjPool_New1_2_1();             // sub_4C0E70 (GS29): 1-2-1 (monsters)
CGObj* GObjPool_New1_2_2();             // sub_4C5DC0 (GS30): 1-2-2 (NPC NPCs)
CGObj* GObjPool_New1_2_3();             // sub_4D1860 (GS32): 1-2-3, other TypeID4
CGObj* GObjPool_New1_2_3_2();           // sub_4D2DF0 (GS32)
CGObj* GObjPool_New1_2_3_3();           // sub_4D5B80 (GS32)
CGObj* GObjPool_New1_2_3_4();           // sub_4D6DD0 (GS32)
CGObj* GObjPool_New1_2_3_5();           // sub_4D9650 (GS33)
CGObj* GObjPool_New1_2_3_6();           // sub_4D9C90 (GS33)
CGObj* GObjPool_New1_2_3_7();           // sub_4D9FE0 (GS33)
CGObj* GObjPool_New1_2_3_8();           // sub_4DA230 (GS33)
CGObj* GObjPool_New1_2_4();             // sub_4CCDA0 (GS31)
CGObj* GObjPool_New1_2_5();             // sub_4CEDE0 (GS31)
CGObj* GObjPool_New3_1();               // sub_4959F0 (GS22): equipment
CGObj* GObjPool_New3_2_1();             // sub_492B70 (GS21)
CGObj* GObjPool_New3_2_2();             // sub_493A10 (GS22)
CGObj* GObjPool_New3_2_3();             // sub_4A2D70 (GS24)
CGObj* GObjPool_New3_3();               // sub_49A840 (GS23): expendables
CGObj* GObjPool_New4_1();               // sub_52EB20 (GS46)
CGObj* GObjPool_New4_2();               // sub_52DB80 (GS45)
CGObj* GObjPool_New5_2();               // sub_48C950 (GS20b): CGSkillObject
CGObj* GObjPool_New5_3();               // sub_611850 (GS81)

// sub_974290: CDBTable::GetRecordUsage (BSLib/DB/Database.h).
