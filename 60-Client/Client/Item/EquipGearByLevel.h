#pragma once

#include <windows.h>

class CICharactor;

// EquipGearByLevel.h: the free gear helpers of icscriptobj.cpp (no class; cdecl, the character is the
// first argument). They dress a character from its level: the weapon, armour and shield code names
// of the level's item degree, tried from that degree downwards until an item exists.

// 0x9E2260: the item degree (1..14) of nLevel: the index of the first degree threshold above it
// (thresholds 1, 8, 16, 24, 32, 42, 52, 64, 76, 90, 104, 120, 141, 164).
int GetItemDegreeFromLevel(int nLevel);

// 0x9E3890: equip the item of the code name pszName on pChar. A user's (not a script object's)
// equipment goes to its equipment visual slot; anything else loads the item's model file (weapons:
// the "_l" / "_r" halves of a two-part weapon, or the "_f" model of the female variant) into the
// character model, with bAttachEffects also the item's palette effects. 0 when the item or its model
// file does not exist.
int TryEquipItemByName(CICharactor* pChar, int nGender, const wchar_t* pszName, int bAttachEffects);

// 0x9E3C40 (asserts icscriptobj.cpp:183 on an unknown race): clear state 3, then equip the weapon
// nWeaponKind (2..15; bRare: the _RARE variant with effects), the armour set of nArmorClass (1 clothes,
// 2 light, 3 heavy; negative: none) and, for one-handed weapons, a shield - each of the highest degree
// up to nLevel's that exists - refresh the model and enter state 3. byRace 0 / 3 CH, 1 EU; nGender
// nonzero = male.
BYTE EquipGearByLevelImpl(CICharactor* pChar, BYTE byRace, int nGender, int nLevel, int nArmorClass,
                          int nWeaponKind, int bRare);
