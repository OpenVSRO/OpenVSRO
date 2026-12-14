#pragma once

#include "IModData.h"
#include "BSLib/PoolStl.h"   // LVector (pooled std::vector over POOLSTL_ALLOCATOR)

// ModDataMtrl (RTTI .?AUModDataMtrl@@; vftable 0xE0C5C4, 5 slots) : public IModData.
//
// The material model-data: the biggest ModData* payload. On top of the inherited IModData header +
// 28-byte payload it carries two scalar header words, two owned pooled vectors (a per-"layer" record
// list and an optional texture-coordinate-frame list gated by a flag bit), four scalar words, a
// 16-byte render/sampler-state block and a trailing word.
//
// Overrides the destructor (vslot 0), CopyPayload (vslot 2), Serialize (vslot 3) and
// DeserializePayload (vslot 4); OnSlot1 (vslot 1) seeds the default keys.
//
// Layout note: the ctor and the (de)serialize/copy bodies prove the field offsets below. The two
// LVector members replace ~50 inlined std::vector<T> template instantiations the decompiler emitted
// for this class (reserve/resize/insert/erase/iterator helpers of the 20-byte and 8-byte element
// types): those collapse into the members and are not separate methods. Field names for the opaque
// scalars/states follow the repo precedent (CPrim::m_dw04); the render-state byte roles are inferred.

// +0x30 element (20 bytes): a leading selector word plus a 4-word data block.
struct MtrlLayer
{
    unsigned int m_slot;        // +0x00: written/read on its own, ahead of the data block
    float        m_data[4];     // +0x04: 16-byte colour block r, g, b, a (serialized/copied as one block)
};
C_ASSERT(offsetof(MtrlLayer, m_data) == 0x04);
C_ASSERT(sizeof(MtrlLayer) == 20);

// +0x40 element (8 bytes): a texture-coordinate-frame record (index + scalar).
struct MtrlTexFrame
{
    unsigned int m_index;       // +0x00
    float        m_value;       // +0x04
};
C_ASSERT(sizeof(MtrlTexFrame) == 8);

// +0x60 block (16 bytes): render/sampler-state defaults, serialized/copied as four words. The
// individual byte roles are inferred from the ctor defaults; the layout (12 bytes + one float) is exact.
struct MtrlRenderState
{
    unsigned char m_srcBlend;     // +0x00 (ctor 5)
    unsigned char m_dstBlend;     // +0x01 (ctor 6)
    unsigned char m_blendOp;      // +0x02 (ctor 5)
    unsigned char m_colorWrite;   // +0x03 (ctor 0)
    unsigned char m_addrU;        // +0x04 (ctor 2)
    unsigned char m_addrV;        // +0x05 (ctor 2)
    unsigned char m_minFilter;    // +0x06 (ctor 2)
    unsigned char m_magFilter;    // +0x07 (ctor 2)
    unsigned char m_alphaRef;     // +0x08 (ctor 0x80) - CopyPayload returns this byte
    unsigned char m_mipFilter;    // +0x09 (ctor 7)
    unsigned char m_stateA;       // +0x0A (ctor 100)
    unsigned char m_stateB;       // +0x0B (ctor 200)
    float         m_mipLodBias;   // +0x0C (ctor 1.0)
};
C_ASSERT(offsetof(MtrlRenderState, m_mipLodBias) == 0x0C);
C_ASSERT(sizeof(MtrlRenderState) == 16);

struct ModDataMtrl : public IModData
{
    // 0xC09A40: seed the inherited header/payload and all material fields.
    ModDataMtrl();
    // 0xC09F20 (scalar-deleting thunk) -> 0xC09E70 (member dtor): only the two LVector teardowns +
    // the base vptr reset, all compiler-emitted, so the body is empty.
    virtual ~ModDataMtrl();
    // 0xC625D0 (vslot 1): the default keys -- two layers (frame 0 and 1000, grey 0.58 / alpha 1) and two
    // texture frames (frame 0 and 1000, value 10), each list reserved for two first.
    virtual void OnSlot1();
    // 0xC62A80 (vslot 2): base payload, the two header words + m_dw2C, the two vectors (the frame
    // list only when flag bit 2 is set), the scalar words, the render-state block and m_dw70.
    virtual char CopyPayload(const IModData* src);
    // 0xC5CEE0 (vslot 3): base payload, then the material fields.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC626C0 (vslot 4): base payload, then the material fields.
    virtual int DeserializePayload(SModDataArchive* ar);

    unsigned int m_dw24;    // +0x24: serialized header word (ctor 1000)
    unsigned int m_flags;   // +0x28: serialized header word (ctor 2); bit 2 (0x4) => frame list present
    unsigned int m_dw2C;    // +0x2C: copied but NOT serialized (ctor 1)

    LVector<MtrlLayer>::Type    m_layers;      // +0x30: layer records (proxy +0x30, first/last/end)
    LVector<MtrlTexFrame>::Type m_texFrames;   // +0x40: texture-coordinate frames (gated by m_flags&4)

    unsigned int    m_dw50;         // +0x50: serialized scalar word
    unsigned int    m_dw54;         // +0x54
    unsigned int    m_dw58;         // +0x58
    unsigned int    m_dw5C;         // +0x5C
    MtrlRenderState m_renderState;   // +0x60: 16-byte render/sampler-state block
    unsigned int    m_dw70;         // +0x70: trailing serialized word (ctor 0)
};

C_ASSERT(offsetof(ModDataMtrl, m_dw24) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataMtrl, m_flags) == (sizeof(void*) == 8 ? 44 : 0x28));
C_ASSERT(offsetof(ModDataMtrl, m_dw2C) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(offsetof(ModDataMtrl, m_layers) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(ModDataMtrl, m_texFrames) == (sizeof(void*) == 8 ? 80 : 0x40));
C_ASSERT(offsetof(ModDataMtrl, m_dw50) == (sizeof(void*) == 8 ? 104 : 0x50));
C_ASSERT(offsetof(ModDataMtrl, m_dw5C) == (sizeof(void*) == 8 ? 116 : 0x5C));
C_ASSERT(offsetof(ModDataMtrl, m_renderState) == (sizeof(void*) == 8 ? 120 : 0x60));
C_ASSERT(offsetof(ModDataMtrl, m_dw70) == (sizeof(void*) == 8 ? 136 : 0x70));
C_ASSERT(sizeof(ModDataMtrl) == (sizeof(void*) == 8 ? 144 : 0x74));
