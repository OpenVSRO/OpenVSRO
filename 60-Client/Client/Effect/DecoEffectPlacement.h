#pragma once

#include <windows.h>
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString

class CICharactor;
struct IEasyFxEffect;
struct SSkillEffectTarget;

// The free helpers the skill decorations (CIDecoSkill, CIDecoMoveObj, CIDecoStopObj) share to place and scale
// their effects on a character (__cdecl in the original; names from the index).

// 0xA50DC0 (index ShouldDisplayEntityEffect): whether the effects of the entity dwEntityId are shown under the
// effect detail option byDisplay: 0 none, 1 only monsters and the local character, anything else all.
bool ShouldDisplayEntityEffect(BYTE byDisplay, DWORD dwEntityId);

// 0xA51120 (index CreateScaledEntityEffect): start the effect file *pFile; with pOwner it is scaled for it
// (byScaleMode 1: its scaled height, 2: its scale times m_fUnknown44C when set). NULL when no effect started
// or pOwner's effects are hidden.
IEasyFxEffect* CreateScaledEntityEffect(const LString* pFile, BYTE byScaleMode, CICharactor* pOwner);

// 0xA4A140 (index ComputeAttachWorldPosition): the region / region position of the node pTarget->pName of
// pOwner's model (the ride's model with bUseRide; a node the model lacks is looked up on the ride), moved by
// pTarget's offset scaled by fScale (<= 0: the owner's height / scale). Returns pvPosition.
D3DXVECTOR3* ComputeAttachWorldPosition(CICharactor* pOwner, const SSkillEffectTarget* pTarget, WORD* pwRegion,
                                        D3DXVECTOR3* pvPosition, int bUseRide, float fScale);

// 0xA4A680 (index ComputeSkillAttachmentTransform): the transform of the target column pTarget on pOwner's
// model: the model's rotation (the node's transform with pTarget->pName, only its position unless the target
// keeps the node rotation; a node the model lacks is looked up on the ride), moved by the scaled, turned
// offset and (wKind bit 0) by the model height; its Y is relative to the owner's world height. Returns the
// model's world Y (0 without node and offset, when the transform is just the model rotation).
float ComputeSkillAttachmentTransform(CICharactor* pOwner, const SSkillEffectTarget* pTarget, D3DXMATRIX* pTransform);
