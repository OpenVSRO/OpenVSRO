#pragma once

#include "IModData.h"
#include "BSLib/PoolStl.h"   // LString (LoadTexture)

class CPrim;

// ModDataProgEquipPow (RTTI .?AUModDataProgEquipPow@@; vftable 0xE0C4C8). An IModData payload for a
// "programmed equipment power" modifier (the glow of upgraded equipment, drawn by CRTModProgEquipPow).
// Only the destructor is overridden (vslot 0); Serialize, DeserializePayload, CopyPayload and OnSlot1 are
// inherited from IModData unchanged. The payload owns a pooled texture primitive at +0x2C that is
// released at teardown. The fields from +0x24 are those CRTModProgEquipPow reads.
// The modifier class id of the payload (category 7, variant 0; ModDataFactory.h).
enum { PROG_EQUIP_POW_CLASS_ID = 0x70000 };

struct ModDataProgEquipPow : public IModData
{
    // 0xC03C40 (body) / 0xC03CA0 (scalar-deleting thunk): release the +0x2C resource, then the base
    // vptr reset (compiler-emitted).
    // Inlined in the factory CreateModData (0xC0B460): the defaults and no texture yet; the other
    // fields stay unset until the payload is read.
    ModDataProgEquipPow() : m_pResource(NULL) { InitDefaults(0x110); }
    virtual ~ModDataProgEquipPow();

    // 0xC5B8F0: release the +0x2C primitive (CResourceMgr::ReleasePrimitiveRef) and clear it.
    void ReleaseResource();
    // 0xC5D550: drop the old texture, then acquire the texture *pPath (resource kind 4) into +0x2C;
    // TRUE when a texture was produced.
    BOOL LoadTexture(const LString* pPath);

    float         m_fScrollU;        // +0x24: texture scroll speed (units per 20 ms)
    float         m_fScrollV;        // +0x28
    CPrim*        m_pResource;       // +0x2C: pooled texture primitive (a CPrimTexture), released at
                                     //        teardown via 0xC5B8F0; bound to stage 0
    DWORD         m_dwStage0ColorOp; // +0x30: D3DTSS_COLOROP of stage 0
    DWORD         m_dwStage1ColorOp; // +0x34: D3DTSS_COLOROP of stage 1
    float         m_afColorFrom[3];  // +0x38: r, g, b of the pulse start (the texture factor)
    float         m_afColorTo[3];    // +0x44: r, g, b of the pulse end
    DWORD         m_dwPulsePeriod;   // +0x50: ms per half pulse (0: a constant colour)
    BOOL          m_bAlphaTest;      // +0x54: alpha test (GREATEREQUAL 1) instead of the default
};

C_ASSERT(offsetof(ModDataProgEquipPow, m_fScrollU) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataProgEquipPow, m_pResource) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(offsetof(ModDataProgEquipPow, m_dwStage0ColorOp) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(ModDataProgEquipPow, m_afColorFrom) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(offsetof(ModDataProgEquipPow, m_afColorTo) == (sizeof(void*) == 8 ? 76 : 0x44));
C_ASSERT(offsetof(ModDataProgEquipPow, m_dwPulsePeriod) == (sizeof(void*) == 8 ? 88 : 0x50));
C_ASSERT(offsetof(ModDataProgEquipPow, m_bAlphaTest) == (sizeof(void*) == 8 ? 92 : 0x54));
