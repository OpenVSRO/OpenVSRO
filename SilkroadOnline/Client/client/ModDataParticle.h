#pragma once

#include "IModData.h"
#include "BSLib/PoolStl.h"   // LVector (pooled std::vector) + LString (pooled std::string)

// ModDataParticle (RTTI .?AUModDataParticle@@; vftable 0xE0C670, 5 slots) : public IModData.
//
// The particle model-data: on top of the inherited IModData header + 28-byte payload it owns a single
// pooled vector of 96-byte keyframe records. Each keyframe carries an id word, two pooled narrow names,
// three floats, a scratch word, a data word, four flag bytes and an optional trailing 12-byte block
// (present in the stream only when the fourth flag byte is set).
//
// Overrides the destructor (vslot 0), CopyPayload (vslot 2), Serialize (vslot 3) and
// DeserializePayload (vslot 4); OnSlot1 (vslot 1) is inherited unchanged.
//
// Layout note: the ~40 inlined std::vector<ParticleKeyframe> template bodies the decompiler emitted for
// this class (0xC09370 tidy, 0xC0A880..0xC0ABB0 checked-iterator helpers, 0xC63920 reserve/grow,
// 0xC64260/0xC5E320/0xC61310 resize + default-construct + uninitialized-copy) collapse into the single
// LVector member and are NOT ported as separate methods. Likewise the inlined LString buffer/SSO bodies
// collapse into the two LString keyframe fields.

// +0x?? keyframe element (96 bytes). 0xC5E320 is its default constructor (both names empty, every scalar
// zero); LVector::resize default-constructs each element the same way before the stream overwrites it.
struct ParticleKeyframe
{
    ParticleKeyframe();          // 0xC5E320

    unsigned int  m_id;          // +0x00  serialized/copied id word
    LString       m_nameA;       // +0x04  first pooled narrow name (proxy +0x04, buffer +0x08)
    LString       m_nameB;       // +0x20  second pooled narrow name (proxy +0x20, buffer +0x24)
    float         m_f3C;         // +0x3C
    float         m_f40;         // +0x40
    float         m_f44;         // +0x44
    unsigned int  m_scratch48;   // +0x48  runtime-only: never serialized, never copied
    unsigned int  m_dw4C;        // +0x4C
    unsigned char m_b50;         // +0x50
    unsigned char m_b51;         // +0x51
    unsigned char m_b52;         // +0x52
    unsigned char m_hasExtra;    // +0x53  flag: the +0x54..+0x5C block is present in the stream
    unsigned int  m_dw54;        // +0x54  (serialized/read only when m_hasExtra)
    unsigned int  m_dw58;        // +0x58
    unsigned int  m_dw5C;        // +0x5C
};

C_ASSERT(offsetof(ParticleKeyframe, m_nameA) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(ParticleKeyframe, m_nameB) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(ParticleKeyframe, m_f3C) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(ParticleKeyframe, m_scratch48) == (sizeof(void*) == 8 ? 84 : 0x48));
C_ASSERT(offsetof(ParticleKeyframe, m_dw4C) == (sizeof(void*) == 8 ? 88 : 0x4C));
C_ASSERT(offsetof(ParticleKeyframe, m_b50) == (sizeof(void*) == 8 ? 92 : 0x50));
C_ASSERT(offsetof(ParticleKeyframe, m_hasExtra) == (sizeof(void*) == 8 ? 95 : 0x53));
C_ASSERT(offsetof(ParticleKeyframe, m_dw54) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(ParticleKeyframe, m_dw5C) == (sizeof(void*) == 8 ? 104 : 0x5C));
C_ASSERT(sizeof(ParticleKeyframe) == (sizeof(void*) == 8 ? 112 : 0x60));

struct ModDataParticle : public IModData
{
    // 0xC0A800: seed the inherited header/payload; the keyframe vector is default-constructed empty.
    ModDataParticle();
    // 0xC0AC80 (scalar-deleting thunk) -> 0xC0ABF0 (member dtor): only the vector teardown (destroy
    // range + pool-free) and the base vptr reset, all compiler-emitted, so the body is empty.
    virtual ~ModDataParticle();
    // 0xC645F0 (vslot 2): base payload, then resize to the source count and copy every keyframe.
    virtual char CopyPayload(const IModData* src);
    // 0xC5E3C0 (vslot 3): base payload, then the keyframe count and every keyframe.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC643B0 (vslot 4): base payload, then the keyframe count and every keyframe.
    virtual int DeserializePayload(SModDataArchive* ar);

    LVector<ParticleKeyframe>::Type m_keyframes;   // +0x24 (proxy +0x24, first +0x28, last +0x2C, end +0x30)
};

C_ASSERT(offsetof(ModDataParticle, m_keyframes) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(ModDataParticle) == (sizeof(void*) == 8 ? 64 : 0x34));
