#pragma once

struct IModData;

// The modifier-data factory of objengine ModPalette.cpp. A modifier's class id (IModData::m_header) holds
// the category in the high word and the variant in the low word; every class has its own pool
// (CMemPool "S00025".."S00036", 1000 objects, static initialisers 0xD798D0..0xD79BB0).
//   0/0 Mtrl  1/0 TexAni  1/1 MultiTex  1/2 MultiTexRev  3/0 Particle  4/0 EnvMap  4/1 BumpEnv
//   5/0 Sound  6/0 DyVertex  6/1 DyJoint  6/2 DyLattice  7/0 ProgEquipPow

// 0xC0B460: a new modifier of class id nClassId from its pool, NULL for an unknown id (or an exhausted
// pool). The header is not set: the callers store the class id.
IModData* CreateModData(int nClassId);

// 0xC061E0: give a modifier back to the pool of its class id (nothing for an unknown id).
void DestroyModData(IModData* pMod);
