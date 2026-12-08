#pragma once

#include <windows.h>

struct SGhostEquipment;

// The ghost-user cheat of the GM console (NetProcessInObject.cpp, "makeghostuser <count> <radius>",
// CIFConsole::CmdMakeGhostUser 0x54C280): random user characters with random gear are spawned around the
// local player by feeding locally built single-spawn messages (0x3015) to the current process. Free
// functions (cdecl); names ours.

// 0x8ABBD0: a random usable character id of the country byCountry (0 / 3 China, 1 Europe); 0 after an
// assert for another country.
DWORD SelectRandomCharacterReference(BYTE byCountry);

// 0x8AC500: the item of code name pszCodeName with a random plus value 0..9 appended to pEquip; FALSE when
// there is no such item.
BOOL  AppendNamedEquipment(SGhostEquipment* pEquip, const wchar_t* pszCodeName);

// 0x8AC610: the best existing items for nLevel (from its degree down): the weapon of nWeaponKind (2..15),
// the six armor parts of nArmorClass (1 clothes, 2 light, 3 heavy; skipped when negative) and, for the
// one-handed kinds, a shield. bRare picks the "_RARE" variants of the weapon and the shield.
void  BuildEquipmentData(SGhostEquipment* pEquip, BYTE byCountry, DWORD dwGender, int nLevel, int nArmorClass,
                         int nWeaponKind, BOOL bRare);

// 0x8ACE90: random gear (level, armor class, weapon kind of the country) for the character dwRefObjId;
// FALSE when it has no record.
BOOL  BuildRandomCharacterEquipment(DWORD dwRefObjId, SGhostEquipment* pEquip);

// 0x8AD030: spawn nCount ghost users at random walkable points up to fRadius around the local player, and
// report the time taken in the system message window.
void  SpawnGhostUsers(int nCount, float fRadius);
