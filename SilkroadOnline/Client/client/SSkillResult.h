#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3

// SSkillResult (no RTTI; name from CIDecoSkill::m_pResult 0xE0, "SSkillResult*"): one hit of a skill as the
// server reports it, the record CIDecoDamageEffect::InitializeDamageEffects applies to the victim; also the
// 0x40-byte element of CIDecoMoveObj's hit vector (which reuses wKnockRegion / vKnockPos for the victim's
// position when the projectile starts).

struct SHealthUpdate;
class CMsgStreamBuffer;

struct SSkillResult
{
    // Values of byType.
    enum
    {
        TYPE_BLOCK     = 2,    // blocked: no health change, the "snd_blocking" cue
        TYPE_KNOCKBACK = 4,    // the victim moves to vKnockPos (state 4)
        TYPE_PUSH      = 5,    // the victim is pushed by a skill motion towards vPushPos
        TYPE_NO_DAMAGE = 7,    // no health change, no hit effect on the character
    };
    // Bits of byFlags.
    enum
    {
        FLAG_UNKNOWN_1 = 1,    // set alone by CBattleArenaMgr::PlayArenaEffect (the score number)
        FLAG_CRITICAL  = 2,    // "snd_cridmg" instead of "snd_dmg"
    };

    // Every field 0 (the original's default element of the result vectors sets dwTargetGID and pRef only).
    SSkillResult();
    // The element copy of the result vectors (inlined in 0xA4F250): the bytes, one more reference on pRef.
    SSkillResult(const SSkillResult& other);
    SSkillResult& operator=(const SSkillResult& other);
    // The element destructor of the result vectors (0xA4AE60 / 0xA502F0): ReleaseHealthUpdate.
    ~SSkillResult();

    // 0xA55E00 (index ReadSkillResult, owner free): one hit of the skill result packet: the type byte (bit 7:
    // the victim dies), then by type the flags / damage dword, the extra value and the knock-back / push place.
    void Read(CMsgStreamBuffer* pMsg);
    // The inlined release (0x4DE3E0 and the result loops): drop the reference on pRef (SHealthUpdate::Release)
    // and forget the victim.
    void ReleaseHealthUpdate();


    DWORD       dwSkillId;          // +0x00 the skill of the result (CIDecoSkill::ReadSkillResults)
    DWORD       dwTargetGID;        // +0x04 the victim
    BYTE        byKilled;           // +0x08 nonzero: the victim dies (state 1)
    BYTE        byType;             // +0x09 TYPE_*
    BYTE        byFlags;            // +0x0A FLAG_*
    BYTE        byReserved0B;       // +0x0B
    int         nDamage;            // +0x0C health taken (the hit number)
    DWORD       dwExtra;            // +0x10 the second value of the hit record
    BYTE        bApplied;           // +0x14 CIDecoMoveObj: the hit has been shown
    BYTE        abyPad15[3];        // +0x15
    float       fNearestDistance;   // +0x18 CIDecoMoveObj: the smallest squared distance of the projectile so far
    WORD        wKnockRegion;       // +0x1C region of vKnockPos (TYPE_KNOCKBACK)
    WORD        wReserved1E;        // +0x1E
    D3DXVECTOR3 vKnockPos;          // +0x20
    WORD        wPushRegion;        // +0x2C first argument of CIDecoSkill::BeginSkillMovement (TYPE_PUSH)
    WORD        wReserved2E;        // +0x2E
    D3DXVECTOR3 vPushPos;           // +0x30
    SHealthUpdate* pRef;            // +0x3C the victim's pending health change this hit holds a reference on,
                                    //       released once the hit is shown (NULL)
};
C_ASSERT(sizeof(SSkillResult) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(offsetof(SSkillResult, dwTargetGID)      == 0x04);
C_ASSERT(offsetof(SSkillResult, bApplied)         == 0x14);
C_ASSERT(offsetof(SSkillResult, fNearestDistance) == 0x18);
C_ASSERT(offsetof(SSkillResult, pRef) == (sizeof(void*) == 8 ? 64 : 0x3C));
C_ASSERT(offsetof(SSkillResult, byKilled)     == 0x08);
C_ASSERT(offsetof(SSkillResult, byType)       == 0x09);
C_ASSERT(offsetof(SSkillResult, byFlags)      == 0x0A);
C_ASSERT(offsetof(SSkillResult, nDamage)      == 0x0C);
C_ASSERT(offsetof(SSkillResult, wKnockRegion) == 0x1C);
C_ASSERT(offsetof(SSkillResult, vKnockPos)    == 0x20);
C_ASSERT(offsetof(SSkillResult, wPushRegion)  == 0x2C);
C_ASSERT(offsetof(SSkillResult, vPushPos)     == 0x30);
