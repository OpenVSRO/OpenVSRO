#pragma once

#include "BSLib/PoolStl.h"   // LString

// The animation-set names of the character models: a static table of 20 LStrings at 0x00EC6280
// (0x1C bytes each, up to 0x00EC64B0), built by the static initialiser 0xD77650 of CObjCharacter.cpp
// and torn down by its atexit handler 0xD7D500. A model plays the animations of the set its weapon
// (CCObjCharacter::GetWeaponAnimationSet) or its visual change (VisualData::pAnimationSet) selects;
// the entries are compared by address. Entries 17..19 stay empty.
enum EAnimationSet
{
    ANIMSET_DEFAULT        = 0,    // "default"
    ANIMSET_SWORD          = 1,    // "sword"         (CH sword, blade)
    ANIMSET_SPEAR          = 2,    // "spear"         (spear, glaive)
    ANIMSET_BOW            = 3,    // "bow"           (bow, crossbow)
    ANIMSET_CART           = 4,    // "cart"          (riding)
    ANIMSET_ONEHAND_STAFF  = 5,    // "onehand_staff"
    ANIMSET_ONEHAND_SWORD  = 6,    // "onehand_sword" (EU one-handed sword)
    ANIMSET_TWOHAND_SWORD  = 7,    // "twohand_sword"
    ANIMSET_DAGGER         = 8,    // "dagger"
    ANIMSET_DUAL_AXE       = 9,    // "dual_axe"
    ANIMSET_HARP           = 10,   // "harf"
    ANIMSET_TWOHAND_STAFF  = 11,   // "twohand_staff"
    ANIMSET_DARK_STAFF     = 12,   // "onehand_staff" (a second entry with the same name)
    ANIMSET_AVATAR_WING    = 13,   // "avatar_wing"
    ANIMSET_AVATAR_NASRUN1 = 14,   // "avatar_nasrun1"
    ANIMSET_AVATAR_NASRUN2 = 15,   // "avatar_nasrun2"
    ANIMSET_AVATAR_NASRUN3 = 16,   // "avatar_nasrun3"
    ANIMSET_COUNT          = 20
};

// 0x00EC6280 (defined in CCObjCharacter.cpp).
extern LString g_aAnimationSetNames[ANIMSET_COUNT];

// 0xA5B300 (CObjCharacter.cpp): the table entry whose name equals *pstrName, else NULL.
const LString* FindAnimationSetByName(const LString* pstrName);
