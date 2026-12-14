#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString
#include "SSkillEffectPhase.h"

// SSkillEffectTarget (no RTTI; name ours): one target column of a skill effect entry, the 0x18-byte run
// pTargetX / pOffsetX / wTargetKindX / vOffsetX of SSkillEffectPhase (column A at +0x3C, column B at +0x54).
// A decoration effect keeps a pointer to one of the two (SEffectSlot::pTarget) to place itself on the model
// node pName, displaced by *pOffset (ComputeAttachedEffectTransform). Never constructed: a view of the entry.
struct SSkillEffectTarget
{
    // The bit of wKind that keeps the node's rotation (else only its position is used).
    enum { KIND_KEEP_NODE_ROTATION = 0x02 };

    LString*     pName;      // +0x00 the model node, NULL for none
    D3DXVECTOR3* pOffset;    // +0x04 &vOffset, NULL when it is zero
    WORD         wKind;      // +0x08 SSkillEffectPhase::TARGET_*
    WORD         wReserved;  // +0x0A
    D3DXVECTOR3  vOffset;    // +0x0C

    // The target columns A / B of pPhase.
    static const SSkillEffectTarget* ColumnA(const SSkillEffectPhase* pPhase)
    {
        return reinterpret_cast<const SSkillEffectTarget*>(&pPhase->pTargetA);
    }
    static const SSkillEffectTarget* ColumnB(const SSkillEffectPhase* pPhase)
    {
        return reinterpret_cast<const SSkillEffectTarget*>(&pPhase->pTargetB);
    }

    // A target of the code itself (CIDecoSkill::SpawnBoneEffects 0xEC5E78: node "Bone01", no offset).
    SSkillEffectTarget(LString* pNodeName, WORD wTargetKind)
        : pName(pNodeName), pOffset(NULL), wKind(wTargetKind), wReserved(0), vOffset(0.0f, 0.0f, 0.0f)
    {
    }

private:
    SSkillEffectTarget();   // otherwise a view only
};

C_ASSERT(sizeof(SSkillEffectTarget) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(SSkillEffectTarget, pOffset) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SSkillEffectTarget, wKind) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SSkillEffectTarget, vOffset) == (sizeof(void*) == 8 ? 20 : 0x0C));
// The view matches both columns of the entry.
C_ASSERT(offsetof(SSkillEffectPhase, pOffsetA)     - offsetof(SSkillEffectPhase, pTargetA) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SSkillEffectPhase, wTargetKindA) - offsetof(SSkillEffectPhase, pTargetA) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SSkillEffectPhase, vOffsetA)     - offsetof(SSkillEffectPhase, pTargetA) == (sizeof(void*) == 8 ? 20 : 0x0C));
C_ASSERT(offsetof(SSkillEffectPhase, pOffsetB)     - offsetof(SSkillEffectPhase, pTargetB) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SSkillEffectPhase, wTargetKindB) - offsetof(SSkillEffectPhase, pTargetB) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SSkillEffectPhase, vOffsetB)     - offsetof(SSkillEffectPhase, pTargetB) == (sizeof(void*) == 8 ? 20 : 0x0C));
