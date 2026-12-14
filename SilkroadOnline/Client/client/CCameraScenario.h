#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3, D3DXMATRIX
#include "BSLib/PoolStl.h"        // LList, LWString
#include "SCameraScenarioEntry.h"
#include "SCameraScenarioFrame.h"

class CCameraWorking;

// CCameraScenario (no RTTI, name ours; code next to CCameraWorking): a camera fly-through built from keys
// (SCameraScenarioEntry, each a camera at a time in a region). m_pPath plays it (Evaluate); m_pPreviewPath
// samples it once into m_lstFrames (RebuildFrames) for the camera editor object CCamerWorkingObject to
// draw. CGScript keeps one at m_pCameraTrack (S_CameraCreate / S_CameraInsert / S_CameraStart), the editor
// object one of its own. Allocated with a plain operator new (0x6C bytes). The keys and frames come from
// the tracked size-class pool and are given back to it.
class CCameraScenario
{
public:
    // 0x4E6E30: no keys, 10 frames per key span, two new camera paths.
    CCameraScenario();
    // 0x4E7CB0: Clear, then the two paths deleted.
    ~CCameraScenario();

    // 0x4DF0B0: nSubdivisions frames per key span in the preview (0: 10). Returns nSubdivisions.
    int   SetSubdivisions(int nSubdivisions);
    // 0x4DF0D0: the preview frames.
    LList<SCameraScenarioFrame*>::Type* GetFrames() { return &m_lstFrames; }
    // 0x4DF0E0: the current key's frame orientation scaled by 1.5 (drawn by the editor object).
    D3DXMATRIX* GetCurrentFrameMatrix() { return &m_matCurrent; }

    // 0x4E7000: both paths reset, the keys and the frames given back to the pool.
    void  Clear();
    // 0x4E6940: the play path rebuilt from the keys. FALSE when there are none.
    BOOL  Rebuild();
    // 0x4E7D60 (reached through the thunk 0x4E7EB0): a key at fTime (unless the last added key has the
    // same time in hundredths of a second) appended, made current, and the preview rebuilt. FALSE when
    // it was not added.
    BOOL  AddEntry(float fExtra, float fTime, const WORD* pwRegionId, const D3DXVECTOR3* pvPosition,
                   const float* pfTrack);
    // 0x4E75F0: the current key removed (the next one becomes current when it was the first, else the
    // previous one) and the preview rebuilt. FALSE without a current key.
    BOOL  RemoveCurrentEntry();
    // 0x4E5E00: advance the play path by fSeconds: its region, look-at point (relative to the first
    // key's region) and pitch / yaw / roll / distance. FALSE when the path has no keys (the outputs
    // untouched) or there are no keys any more (the outputs left as the path's raw sample).
    BOOL  Evaluate(float fSeconds, WORD* pwRegionId, D3DXVECTOR3* pvLookAt, float* pfTrack);

    // 0x4E6F90: the keys given back to the pool, the list emptied.
    void  ClearEntries();
    // 0x4E6F20: the preview frames given back to the pool, the list emptied.
    void  ClearFrames();
    // 0x4E7030: a new preview frame of the camera at *pvLookAt with pfTrack (pitch, yaw, roll,
    // distance) appended; nKind FRAME_BETWEEN scales its orientation by 0.5. Returns the orientation.
    // fTime and pwRegionId are not used.
    D3DXMATRIX* BuildFrame(float fTime, const WORD* pwRegionId, const D3DXVECTOR3* pvLookAt,
                           const float* pfTrack, int nKind);
    // 0x4E72A0: the preview path rebuilt from the keys, then sampled into the frames: a key frame at
    // every key (its orientation copied to the key) and m_nSubdivisions - 1 in-between frames per
    // span; m_matCurrent from the current key.
    void  RebuildFrames();

    // 0x4E4CC0: the time of the last key, 0 without keys.
    float GetLastEntryTime();
    // 0x4E4CF0 / 0x4E4DD0: the key after / before the current one made current (nothing at the end /
    // start), m_matCurrent its frame orientation scaled by 1.5.
    void  SelectNextEntry();
    void  SelectPrevEntry();
    // 0x4E4EB0: the keys written to *pstrPath as a UTF-16 camera script (one S_CameraInsert line each).
    // FALSE when the file cannot be created.
    BOOL  SaveScript(const LWString* pstrPath);

    // The frame kinds of BuildFrame.
    enum { FRAME_KEY = 1, FRAME_BETWEEN = 2 };

public:
    CCameraWorking* m_pPath;                          // +0x00 the play path (Evaluate)
    CCameraWorking* m_pPreviewPath;                   // +0x04 the path the preview frames are sampled from
    UINT            m_nSubdivisions;                  // +0x08 the frames per key span
    LList<SCameraScenarioEntry*>::Type m_lstEntries;  // +0x0C the keys (pool blocks)
    LList<SCameraScenarioFrame*>::Type m_lstFrames;   // +0x18 the preview frames (pool blocks)
    D3DXMATRIX      m_matCurrent;                     // +0x24 (RebuildFrames)
    SCameraScenarioEntry* m_pCurrentEntry;            // +0x64 the key the editor works on
    SCameraScenarioEntry* m_pLastEntry;               // +0x68 the key added last

private:
    CCameraScenario(const CCameraScenario&);              // not defined
    CCameraScenario& operator=(const CCameraScenario&);   // not defined
};

C_ASSERT(offsetof(CCameraScenario, m_pPreviewPath) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CCameraScenario, m_nSubdivisions) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CCameraScenario, m_lstEntries) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CCameraScenario, m_lstFrames) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(CCameraScenario, m_matCurrent) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(CCameraScenario, m_pCurrentEntry) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(offsetof(CCameraScenario, m_pLastEntry) == (sizeof(void*) == 8 ? 128 : 0x68));
C_ASSERT(sizeof(CCameraScenario) == (sizeof(void*) == 8 ? 136 : 0x6C));

// 0x4DFF90 (code outside any IDA function): the position *pvPosition (relative to region 0) carried into
// its region cell of fRegionSize (the sector bytes wrap), then expressed relative to the region
// *pwRegionId, into *pvOut (y unchanged).
void RelocateRegionPosition(const D3DXVECTOR3* pvPosition, const WORD* pwRegionId, D3DXVECTOR3* pvOut,
                            float fRegionSize);
