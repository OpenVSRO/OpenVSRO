#pragma once

#include "BSLib/PoolStl.h"       // LMap, LString
#include "IModData.h"
#include "SPrimSoundDesc.h"

struct SndSet;

// ModDataSound (RTTI .?AUModDataSound@@; vftable 0xE0C6C8, 5 slots) : public IModData. Source "objengine\"
// IResModData.cpp. The sound modifier of a model palette: the sound sets of its animations by name, and the
// description every sound of them is loaded with. The sets are owned (g_poolSndSet). Created by the
// modifier factory (0xC0B3F0: pool slot, then the constructor).
struct ModDataSound : public IModData
{
    typedef LMap<LString, SndSet*>::Type SetMap;

    // 0xC0B310: the payload defaults (header -1, value 0.5, words 1 / 16 / -1 / 1 / 0, bytes 0), no set.
    ModDataSound();
    // 0xC634B0 (scalar deleting thunk 0xC0B3D0): every set goes back to its pool, then the map empties.
    virtual ~ModDataSound();
    // slot 2 (0xC64090): the base payload, then a copy of every set of the source (the description is not
    // copied, nor are the sets already here dropped).
    virtual char CopyPayload(const IModData* src);
    // slot 3 (0xC604C0): the base, the set count, and (with sets) the description plus every set with its
    // lower-cased name.
    virtual int Serialize(SModDataArchive* ar);
    // slot 4 (0xC63F30): the base payload, the set count, and (with sets) the description plus every
    // named set; 0 when a set fails to load (that set is released).
    virtual int DeserializePayload(SModDataArchive* ar);

    // 0xC5FA20: the set named strKey. With none by that name: the first set (0 for an empty map) when
    // bFallbackToFirst, else 0. Called by CRTModSound::Initialize.
    SndSet* FindSndSet(const LString& strKey, int bFallbackToFirst);

    SetMap         m_sets;     // +0x24 (proxy +0x24, head +0x28, size +0x2C)
    SPrimSoundDesc m_desc;     // +0x30 what every sound of the sets is created from
};

C_ASSERT(offsetof(ModDataSound, m_sets) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataSound, m_desc) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(sizeof(ModDataSound) == (sizeof(void*) == 8 ? 104 : 0x60));
