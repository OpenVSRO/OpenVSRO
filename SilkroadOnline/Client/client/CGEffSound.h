#pragma once

#include <stddef.h>   // offsetof
#include "CGObj.h"
#include "BSLib/PoolStl.h"              // LString / LVector
#include "EngineCommon/EngineMath.h"    // Vector3

class CIGIDObject;
class IPrimSound;

// CGEffSound (RTTI .?AVCGEffSound@@, vftable 0xDE6204, 30 slots). Abstract sound-effect base. Direct
// base CGObj at +0 (nonvirtual); full chain CGEffSound(+0) -> CGObj(+0) -> CObjChild(+0) -> CObj(+0),
// no further base. G37 proves only two seeds, both destructor bodies; CGEffSound adds no instance
// field of its own (no seed reads or writes past the inherited 0x20 prefix), and no constructor seed
// exists in the manifest. Exact allocation size is not proven (RTTI gives no sizeof, no CGEffSound
// alloc/stride), so 0x20 is the supported working layout matching the base; there may be an unproven
// tail. The derived CGEffSoundBody (a separate RTTI class, its own wave) carries the sound state.
//
// The vftable keeps CGObj's slots 0..1 and CObjChild's slots 3..6, overrides only slot 2 (the
// destructor), and adds 23 new pure-virtual slots 7..29:
//   slot 0 GetClassMetadataAddress (inherited CGObj, 0x629F60)
//   slot 1 GetClassMetadataValue   (inherited CGObj, 0x629F70)
//   slot 2 ~CGEffSound / scalar dtor (own override, 0xA634B0 / 0xA634C0)
//   slot 3 GetSharedDispatchMetadata (inherited CObjChild, 0xB924F0)
//   slot 4 ReturnMinusOneForArgument (inherited CObjChild, 0x46FDA0)
//   slot 5 OnTimer                   (inherited CObjChild, 0x46FD90)
//   slot 6 ReturnZeroForArgument     (inherited CObjChild, 0x46FD80)
//   slots 7..29  pure virtual sound operations, every entry 0xB436FD = __purecall
// The 23 pure slots are declared pure here so the compiler emits __purecall in each slot, matching the
// binary exactly; their signatures are the ones of the CGEffSoundBody overrides (argument counts from
// the overrides' retn and the call sites).
class CGEffSound : public CGObj
{
public:
    // 0xA634B0 nondeleting dtor; 0xA634C0 scalar deleting thunk (slot 2 override). The dtor installs
    // the CGEffSound vptr then tail-calls CGObj::~CGObj (base cleanup finally restores the CObj vptr);
    // it adds no CGEffSound cleanup. The thunk frees this via MemCacheFree (0xB96130) when its flags
    // bit 0 is set and returns the original this. EAX is the base-cleanup residue, not normalized.
    virtual ~CGEffSound();

    // slots 7..29: 23 pure-virtual sound operations (every entry is __purecall 0xB436FD in this base);
    // CGEffSoundBody 0xA6xxxx / 0xA7xxxx supplies them (see CGEffSoundBody.h for what each does).
    virtual int  ClearSoundTables() = 0;                                                   // slot 7
    virtual int  LoadSoundTables() = 0;                                                    // slot 8
    virtual int  PlayDispatchedSound(const wchar_t* pszName, CIGIDObject* pObject, int nParam) = 0;   // slot 9
    virtual int  PlayUiSound(const wchar_t* pszName) = 0;                                  // slot 10
    virtual int  PlayNamedDispatchedSound(const wchar_t* pszName, int nParam, CIGIDObject* pObject) = 0; // slot 11
    virtual int  PlayOneShotSound(const LString& strFile, const Vector3* pPosition, float fScale) = 0;  // slot 12
    virtual int  PlayLoopingSound(const LString& strFile, const Vector3* pPosition, float fScale) = 0;  // slot 13
    virtual int  StopNamedSound(const LString& strFile, int nUnused1, int nUnused2) = 0;  // slot 14
    virtual IPrimSound* CreateLoadedSound(const LString& strFile) = 0;                    // slot 15
    virtual void SetMasterVolume(LONG lVolume) = 0;                                        // slot 16
    virtual void SetEnvironmentVolume(LONG lVolume) = 0;                                   // slot 17
    virtual void SetMusicVolume(LONG lVolume) = 0;                                         // slot 18
    virtual int  StopMusic() = 0;                                                          // slot 19
    virtual int  GetMusicPriority() = 0;                                                   // slot 20
    virtual void SetMusicPriority(const char* pszFile, UINT nPriority, int nUnused) = 0;  // slot 21
    virtual void AppendMusicPriority(const char* pszFile, UINT nPriority) = 0;            // slot 22
    virtual void ClearMusicPriority(BOOL bAll, UINT nPriority) = 0;                       // slot 23
    virtual LVector<LString>::Type* GetPriorityQueue(int nPriority) = 0;                  // slot 24
    virtual int  AdvanceMusic(LONG lGeneration) = 0;                                       // slot 25
    virtual void SelectEnvironmentSoundSet(const char* pszArea) = 0;                       // slot 26
    virtual int  SetEnvironmentVariant(int nVariant) = 0;                                  // slot 27
    virtual void ReleaseEnvironmentSounds() = 0;                                           // slot 28
    virtual void SetSoundSoloFilter(const char* pszFile) = 0;                              // slot 29

protected:
    // 0xA63490 (non-SEED supplemental sequence): call CGObj::CGObj at the unchanged receiver, install
    // the CGEffSound vptr, return this. Initializes no CGEffSound storage. It is not one of the two
    // analyzed seeds, so it is left as the compiler-generated default constructor (same shape); it is
    // protected because the class is abstract and only a derived (CGEffSoundBody) ctor runs it.
    CGEffSound() {}
};

// CGEffSound declares no data member of its own, so its size equals the inherited 0x20 prefix.
C_ASSERT(sizeof(CGEffSound) == (sizeof(void*) == 8 ? 56 : 0x20));
