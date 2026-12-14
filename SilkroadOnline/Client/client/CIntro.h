#pragma once

#include <windows.h>          // WORD
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LVector / LSet / LString / LWString
#include "SIntroCameraKey.h"

class CGWnd;
class IFileManager;

// CIntro (RTTI .?AVCIntro@@, vftable 0xD8AE24 with the scalar deleting destructor 0x56DE20 only): the
// intro of the title screen. LoadCameraScript reads a camera script (a [CAMERA] section of
// "S_CameraInsert" keys and the "AREA=" name, a [SCRIPT] section of client-script text); CPSTitle flies
// the camera along the keys, and StartScriptPlayback runs the script text in a CGScript window. The
// one instance is the static object g_Intro (0x00EE7BE8, constructed by the dynamic initializer
// 0xD660B0, destroyed at exit by 0xD7C140). sizeof 0x5C (from the layout; no allocation site).
class CIntro
{
public:
    // 0x56DD80
    CIntro();
    // 0x56DC00 (scalar deleting 0x56DE20): ReleaseScript, the keys freed, then the members.
    virtual ~CIntro();

    // 0x56CB10: read the camera script pszPath (narrow) through pFileManager: the keys, the area name and
    // the script text. Without the file the 14 built-in keys of region 0x694E. bStartScript: then
    // StartScriptPlayback. Nothing without a file manager.
    void LoadCameraScript(const LString& strPath, IFileManager* pFileManager, char bStartScript);
    // 0x56B380: with script text: release every script, create the CGScript window (no parent) and run
    // the text in it in the area m_strArea.
    void StartScriptPlayback();
    // 0x56A950 (index name ReleaseMovie): clear the script window and unregister it.
    void ReleaseScript();
    // 0x56BE40: the region, position and the four track values of the last key. 0 (and nothing
    // written) without keys.
    int  GetLastCameraKeyframe(WORD* pRegionId, D3DXVECTOR3* pPosition, float* pTrack) const;

    // 0x56A990 (inlined accessor): the keys of the camera path.
    LVector<SIntroCameraKey*>::Type& GetCameraKeys() { return m_cameraKeys; }
    // 0x56A980 (inlined accessor): the regions the path touches (each key's and its neighbours').
    LSet<WORD>::Type& GetRegions() { return m_regions; }
    // 0x56A940 (inlined accessor): the CGScript window of the running script, NULL when none.
    CGWnd* GetScriptWnd() const { return m_pScriptWnd; }

private:
    // 0x56C870: add the region of *pKey and, for a field region (bit 15 clear), the regions its
    // position runs into past the region edges (1920 units per region).
    void CollectNeighboringRegions(const SIntroCameraKey* pKey);
    // LoadCameraScript without the file: the 14 built-in keys.
    void AddDefaultCameraKeys();

public:
    LWString                         m_strArea;      // +0x04 the "AREA=" value of the [CAMERA] section
    LWString                         m_strScript;    // +0x20 the [SCRIPT] lines, joined by "\r\n"
    LVector<SIntroCameraKey*>::Type  m_cameraKeys;   // +0x3C the camera path (owned)
    LSet<WORD>::Type                 m_regions;      // +0x4C
    CGWnd*                           m_pScriptWnd;   // +0x58 the CGScript window (StartScriptPlayback)

private:
    CIntro(const CIntro&);              // not defined
    CIntro& operator=(const CIntro&);   // not defined
};

C_ASSERT(offsetof(CIntro, m_strArea) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CIntro, m_strScript) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CIntro, m_cameraKeys) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(CIntro, m_regions) == (sizeof(void*) == 8 ? 96 : 0x4C));
C_ASSERT(offsetof(CIntro, m_pScriptWnd) == (sizeof(void*) == 8 ? 112 : 0x58));
C_ASSERT(sizeof(CIntro) == (sizeof(void*) == 8 ? 120 : 0x5C));

// 0x00EE7BE8
extern CIntro g_Intro;
