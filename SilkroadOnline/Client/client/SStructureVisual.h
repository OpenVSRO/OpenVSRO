#pragma once

#include <windows.h>
#include <stddef.h>                  // offsetof
#include "BSLib/PoolStl.h"           // LString, LWString, LVector
#include "SStructureStageEffect.h"

// SStructureVisual: the look of one attackable structure (CICATStruct) by its damage stage, one value
// of the structure visual table of ICATStruct.cpp (the map g_mapStructureVisual 0xEE7778, keyed by
// the ref object id; filled from atstructeffect.txt by ParseStructureVisualRecord). Name ours.
// sizeof 0x114: the map node is 0x10 + 0x114 (FindStageSound reads node + 0x64 + 28 * stage,
// GetStageSoundParam node + 0x118 + 4 * stage).
struct SStructureVisual
{
    enum
    {
        MODEL_STAGE_COUNT  = 3,   // 0 intact, 1 damaged, 2 broken
        EFFECT_STAGE_COUNT = 6,   // by the lost health
    };

    // 0x5313D0: the strings empty, the effect lists empty (eh vector constructors). The sound
    // parameters are not written there (the inserting callers leave them as their stack had them);
    // zero here.
    SStructureVisual()
    {
        for (int i = 0; i < MODEL_STAGE_COUNT; ++i)
            adwSoundParam[i] = 0;
    }

    LString                                astrModel[MODEL_STAGE_COUNT];       // +0x00 "#BSR" model files
    LWString                               awstrSound[MODEL_STAGE_COUNT];      // +0x54 "#SOUND" files (lower case)
    LVector<SStructureStageEffect>::Type   avecEffect[EFFECT_STAGE_COUNT];     // +0xA8 "#EFFECT" rows
    DWORD                                  adwSoundParam[MODEL_STAGE_COUNT];   // +0x108 "#SOUND" camera shake
};

C_ASSERT(offsetof(SStructureVisual, awstrSound) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(SStructureVisual, avecEffect) == (sizeof(void*) == 8 ? 192 : 0xA8));
C_ASSERT(offsetof(SStructureVisual, adwSoundParam) == (sizeof(void*) == 8 ? 336 : 0x108));
C_ASSERT(sizeof(SStructureVisual) == (sizeof(void*) == 8 ? 352 : 0x114));

class CICATStruct;
class ICompoundObj;
class CStringProcessW;
struct STRING_SEPARATORS_W;

// The structure visual table and the structure registry of ICATStruct.cpp (free cdecl functions,
// defined in CICATStruct.cpp).
// 0x5339F0: one atstructeffect.txt row (CGlobalDataManager::LoadData, data type 57): "#TARGET
// <codename>" selects the structure (*pdwRefObjId, 0 when unknown); "#BSR <stage> <file>",
// "#EFFECT <stage> <effect> <x> <y> <z> <int> <flag> <transition>" and "#SOUND <stage> <file>
// <param>" fill its look. FALSE for an unknown keyword.
BOOL ParseStructureVisualRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, DWORD* pdwRefObjId);
// 0x533450 / 0x533600 / 0x5337D0: the setters of the rows (the look is created on demand). FALSE for
// a stage out of range.
BOOL SetStageModel(DWORD dwRefObjId, int nStage, const LString& strModel);
BOOL SetStageSound(DWORD dwRefObjId, int nStage, const LWString& strSound, DWORD dwParam);
BOOL AddStageEffect(DWORD dwRefObjId, int nStage, const SStructureStageEffect& effect);
// 0x531460: the model file of model stage nStage (0..2) of dwRefObjId, or NULL.
LString* FindStageModel(DWORD dwRefObjId, int nStage);
// 0x5314D0: the sound of model stage nStage, or NULL.
LWString* FindStageSound(DWORD dwRefObjId, int nStage);
// 0x531540: the camera-shake parameter of model stage nStage (0 = none).
int GetStageSoundParam(DWORD dwRefObjId, int nStage);
// 0x5315A0: the effects of effect stage nStage (0..5), or NULL.
LVector<SStructureStageEffect>::Type* FindStageEffects(DWORD dwRefObjId, int nStage);
// 0x5340C0 / 0x531620: add / remove the structure under its structure id (CICATStruct::m_dwStructId).
// UnregisterStructure: TRUE when it was registered.
void RegisterStructure(CICATStruct* pStruct);
BOOL UnregisterStructure(CICATStruct* pStruct);
// 0x5316F0: the number of structures registered under dwStructId.
int CountRegisteredStructures(DWORD dwStructId);
// 0x531750 / 0x5317F0: every structure registered under dwStructId is broken (CICATStruct::IsBroken) /
// open (CICATStruct::IsOpen); TRUE when none is registered.
BOOL AreAllStructuresBroken(DWORD dwStructId);
BOOL AreAllStructuresOpen(DWORD dwStructId);
// 0x5306C0: forget every registered structure (the map's clear; CPSMission::ShowRegionLoadingScreen).
void ClearRegisteredStructures();
// 0x531890: the gate models of (dwFortressId, dwStructId) bound to the world (FindBoundControl, both
// sides): stop their animations; unless a structure of dwStructId is still registered, play the
// open animation (wFlags bit 1: animation 61) of side wFlags bit 0 when nDirection > 0, or when
// nDirection < 0 and a side was playing. Returns 1 when structures are registered, else whether a
// side was playing (0 when the selected side is not bound).
int UpdateStructureAnimation(DWORD dwFortressId, DWORD dwStructId, int nDirection, WORD wFlags);

// The model animation helpers of the bound world models (ICATStruct.cpp; also used by the control
// binder of Game.cpp).
// 0x52D4E0: play the animation (1, strName, nIndex) of pModel: a geometry animation is queued with
// fRange / dwMode / fBlend / dwFlags, a blend animation with dwMode / dwParam5 / fBlend / dwFlags.
// The animation handle, NULL when there is none.
void* PlayModelAnimation(ICompoundObj* pModel, const LString& strName, int nIndex, DWORD dwMode,
                         DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange);
// 0x52D460: stop the animation (1, strName, nIndex) of pModel (geometry command type 2, blend type 5,
// with dwParam). FALSE when there is none or it is not attached.
BOOL StopModelAnimation(ICompoundObj* pModel, const LString& strName, int nIndex, DWORD dwParam);
