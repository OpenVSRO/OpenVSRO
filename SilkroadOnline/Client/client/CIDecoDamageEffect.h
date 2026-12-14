#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LList / LString
#include "CIDeco.h"
#include "SActiveEffect.h"

class CICharactor;
class CIObject;
struct SSkillEffectDef;
struct SSkillResult;

// CIDecoDamageEffect (RTTI .?AVCIDecoDamageEffect@@, vftable 0xDE5624, 17 slots): the decoration a skill hit
// leaves on its victim: the hit effect(s) of the engine effect manager (the weapon / skill effect and the
// victim's own blood effect), the damage sound after a 100 ms delay, and the victim's reaction (health,
// knock-back, state change, camera tween, hit number). Created by CIDecoSkill (ApplySkillResults and the
// other hit paths) with MemCacheAlloc(0x7C) + the constructor, then InitializeDamageEffects; adopted by the
// victim through CICharactor::AddAttachedEntity. No runtime-class record of its own: its slots 0 / 1 are
// CIDeco's. sizeof 0x7C.
//
// vftable (declaration order is slot order; slots 0-13 are CIEntity's, 16 is CIDeco's):
//   2 ~CIDecoDamageEffect / scalar dtor (0xA48FC0)   14 IsRunning (0xA49820)   15 Draw (0xA496E0)
class CIDecoDamageEffect : public CIDeco
{
public:
    // 0xA48F20 (the running effects released, the list of effects cleared, its head freed, then ~CIDeco);
    // scalar deleting thunk 0xA48FC0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIDecoDamageEffect();

    // 0xA49820 (slot 14): until the sound is played, count the frame time and play it once more than
    // 100 ms have passed; then run every effect (alpha 255, Update with the frame ticks) and release and
    // drop the finished ones. 0 when no effect is left (the character deletes the decoration), else 1.
    virtual int IsRunning();
    // 0xA496E0 (slot 15): draw every running effect (effect slot 1).
    virtual void Draw();

public:
    // 0xA49020: the CIDeco base, the CIDecoDamageEffect vptr, an empty effect list, sound not played yet.
    CIDecoDamageEffect();

    // 0xA49290 (`retn 0x24`): start the hit of pResult on pVictim. With effect detail on (and an effect
    // file and an attacker) the effect pEffectFile is created at the attacker's model transform, its
    // origin the victim's effect origin (or *pEffectPos), the victim (and a character attacker) gets the
    // skill's coloured light, and with bCharacterHitEffect the victim's own hit effect follows. Then the
    // result type moves the victim (4: to the knock-back position, 5: a skill motion towards the push
    // position), the camera tweens when the local player hits, the damage is taken from the victim's
    // health and its state is changed (dead 1, hit 11) with the hit number spawned.
    // pSkillRow: the skill effect row (its light), NULL for none; nSoundParam is the cue parameter of the
    // damage sound; nSoundMode selects the cue source (see PlayDamageSound).
    void InitializeDamageEffects(const SSkillEffectDef* pSkillRow, CIObject* pAttacker, CICharactor* pVictim,
                                 const LString* pEffectFile, const SSkillResult* pResult, int nSoundParam,
                                 int nSoundMode, int bCharacterHitEffect, const D3DXVECTOR3* pEffectPos);

    // 0xA49780: mark the sound as played and play it: with nSoundMode 0 "snd_cridmg" (critical hits, then
    // "snd_dmg" when that cue does not exist) or "snd_dmg" on the attacker, else "snd_ddmg" on the
    // victim.
    void PlayDamageSound();

public:
    LList<SActiveEffect>::Type m_listEffects;   // +0x54 the running effects
    DWORD                      m_dwSoundPlayed; // +0x60 0, 1 once PlayDamageSound ran
    DWORD                      m_dwSoundMode;   // +0x64 InitializeDamageEffects nSoundMode (0: the attacker's
                                                //       damage cue, else the victim's "snd_ddmg")
    DWORD                      m_dw68;          // +0x68 never touched
    DWORD                      m_dwSoundParam;  // +0x6C InitializeDamageEffects nSoundParam (cue parameter)
    DWORD                      m_dwAttackerId;  // +0x70 entity id of the attacker (cue of nSoundMode 0)
    DWORD                      m_dwVictimId;    // +0x74 entity id of the victim (cue of nSoundMode != 0)
    BYTE                       m_byHitFlags;    // +0x78 SSkillResult::byFlags (FLAG_CRITICAL selects "snd_cridmg")
    BYTE                       m_abyPad79[3];   // +0x79

private:
    CIDecoDamageEffect(const CIDecoDamageEffect&);              // not defined; no copy reached in the original
    CIDecoDamageEffect& operator=(const CIDecoDamageEffect&);   // not defined
};

C_ASSERT(sizeof(LList<SActiveEffect>::Type) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(CIDecoDamageEffect) == (sizeof(void*) == 8 ? 176 : 0x7C));
C_ASSERT(offsetof(CIDecoDamageEffect, m_listEffects) == (sizeof(void*) == 8 ? 128 : 0x54));
C_ASSERT(offsetof(CIDecoDamageEffect, m_dwSoundPlayed) == (sizeof(void*) == 8 ? 144 : 0x60));
C_ASSERT(offsetof(CIDecoDamageEffect, m_dwSoundMode) == (sizeof(void*) == 8 ? 148 : 0x64));
C_ASSERT(offsetof(CIDecoDamageEffect, m_dw68) == (sizeof(void*) == 8 ? 152 : 0x68));
C_ASSERT(offsetof(CIDecoDamageEffect, m_dwSoundParam) == (sizeof(void*) == 8 ? 156 : 0x6C));
C_ASSERT(offsetof(CIDecoDamageEffect, m_dwAttackerId) == (sizeof(void*) == 8 ? 160 : 0x70));
C_ASSERT(offsetof(CIDecoDamageEffect, m_dwVictimId) == (sizeof(void*) == 8 ? 164 : 0x74));
C_ASSERT(offsetof(CIDecoDamageEffect, m_byHitFlags) == (sizeof(void*) == 8 ? 168 : 0x78));
C_ASSERT(offsetof(CIDecoDamageEffect, m_abyPad79) == (sizeof(void*) == 8 ? 169 : 0x79));
