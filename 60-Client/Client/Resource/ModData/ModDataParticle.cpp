#include "ModDataParticle.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)
#include <ctype.h>
#include <string.h>

// The SModDataArchive the slots receive is the IModData view of a CJArchiveFm (shared +0x20 cursor /
// +0x24 end). Reinterpret to the real reader so the per-field moves are its ReadValue/WriteValue, the
// name moves go through the real Read/Write, and the inlined Flush/Refill paths collapse into those
// members - exactly as ModDataMtrl does.
static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// A pooled narrow name is streamed as a DWORD length followed by that many raw bytes. These mirror the
// original's inlined archive string paths: the save side (length = _mbstrlen of the buffer, then the
// bytes) and the load side (0xA09210: a DWORD length, resize, then Read the bytes).
static void WriteName(CJArchiveFm* fm, const LString& name)
{
    int length = (int)::strlen(name.c_str());   // _mbstrlen over a single-byte string
    fm->WriteValue(length);
    if ( length > 0 )
        fm->Write(name.data(), (UINT)length);
}

static void ReadName(CJArchiveFm* fm, LString& name)
{
    int length = 0;
    fm->ReadValue(length);
    name.resize((size_t)length);
    if ( length > 0 )
        fm->Read(&name[0], (UINT)length);
}

// 0xC5E320: both names empty, every scalar zero (LVector::resize default-constructs each element this
// way before the stream overwrites it). The two LString members are default-constructed empty.
ParticleKeyframe::ParticleKeyframe()
    : m_id(0), m_f3C(0.0f), m_f40(0.0f), m_f44(0.0f), m_scratch48(0), m_dw4C(0),
      m_b50(0), m_b51(0), m_b52(0), m_hasExtra(0), m_dw54(0), m_dw58(0), m_dw5C(0)
{
}

// 0xC0A800: seed the inherited header/payload; m_keyframes default-constructs empty.
ModDataParticle::ModDataParticle()
{
    m_header = 0xFFFFFFFF;
    m_value  = 0.5f;          // ds:flt_E1B7E0
    m_word1  = 1;
    m_word2  = 48;
    m_word3  = 0xFFFFFFFF;
    m_word4  = 1;
    m_word5  = 0;
    m_byte1  = 0;
    m_byte2  = 0;
    m_byte3  = 0;
    m_byte4  = 0;
}

// 0xC0ABF0 (member dtor; 0xC0AC80 is the scalar-deleting thunk): the original body is the inlined vector
// teardown (destroy range + pool-free) and the base vptr reset, all compiler-emitted, so this is empty.
ModDataParticle::~ModDataParticle()
{
}

// 0xC645F0 (vslot 2): copy the base payload, then resize to the source count and copy every keyframe.
char ModDataParticle::CopyPayload(const IModData* src)
{
    IModData::CopyPayload(src);
    const ModDataParticle* p = static_cast<const ModDataParticle*>(src);

    int count = (int)p->m_keyframes.size();
    m_keyframes.resize((size_t)count);   // reserve + resize + uninitialized-copy, all inlined originally

    char result = 0;
    for ( int i = 0; i < count; ++i )
    {
        const ParticleKeyframe& s = p->m_keyframes[i];
        ParticleKeyframe&       d = m_keyframes[i];
        d.m_id    = s.m_id;
        d.m_nameA = s.m_nameA;   // 0x425BF0 string assign
        d.m_nameB = s.m_nameB;
        d.m_f3C   = s.m_f3C;
        d.m_f40   = s.m_f40;
        d.m_f44   = s.m_f44;
        // m_scratch48 (+0x48) is deliberately not copied, matching the original.
        d.m_dw4C  = s.m_dw4C;
        d.m_b50   = s.m_b50;
        d.m_b51   = s.m_b51;
        d.m_b52   = s.m_b52;
        d.m_hasExtra = s.m_hasExtra;
        d.m_dw54  = s.m_dw54;
        d.m_dw58  = s.m_dw58;
        d.m_dw5C  = s.m_dw5C;
        result = (char)s.m_dw5C;   // original leaves the last element's +0x5C low byte in eax
    }
    return result;
}

// 0xC5E3C0 (vslot 3): append the keyframe count then every keyframe after the base payload. Note the
// original lowercases each byte of m_nameA in place (via _towlower_l) before writing it - a save-time
// mutation of the live object, reproduced faithfully here.
int ModDataParticle::Serialize(SModDataArchive* ar)
{
    if ( !IModData::Serialize(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);

    int count = (int)m_keyframes.size();
    fm->WriteValue(count);
    for ( int i = 0; i < count; ++i )
    {
        ParticleKeyframe& k = m_keyframes[i];

        // Lowercase m_nameA in place, then write id + both names.
        for ( size_t c = 0; c < k.m_nameA.size(); ++c )
            k.m_nameA[c] = (char)::tolower((unsigned char)k.m_nameA[c]);

        fm->WriteValue(k.m_id);
        WriteName(fm, k.m_nameA);
        WriteName(fm, k.m_nameB);

        fm->WriteValue(k.m_f3C);   // +0x3C
        fm->WriteValue(k.m_f40);   // +0x40
        fm->WriteValue(k.m_f44);   // +0x44
        fm->WriteValue(k.m_dw4C);  // +0x4C
        fm->WriteValue(k.m_b50);   // +0x50
        fm->WriteValue(k.m_b51);   // +0x51
        fm->WriteValue(k.m_b52);   // +0x52
        fm->WriteValue(k.m_hasExtra);  // +0x53
        if ( k.m_hasExtra )
        {
            fm->WriteValue(k.m_dw54);  // +0x54
            fm->WriteValue(k.m_dw58);  // +0x58
            fm->WriteValue(k.m_dw5C);  // +0x5C
        }
    }
    return 1;
}

// 0xC643B0 (vslot 4): read the keyframe count then every keyframe back after the base payload.
int ModDataParticle::DeserializePayload(SModDataArchive* ar)
{
    if ( !IModData::DeserializePayload(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);

    int count = 0;
    fm->ReadValue(count);
    m_keyframes.resize((size_t)count);
    for ( int i = 0; i < count; ++i )
    {
        ParticleKeyframe& k = m_keyframes[i];
        fm->ReadValue(k.m_id);
        ReadName(fm, k.m_nameA);
        ReadName(fm, k.m_nameB);

        fm->ReadValue(k.m_f3C);    // +0x3C
        fm->ReadValue(k.m_f40);    // +0x40
        fm->ReadValue(k.m_f44);    // +0x44
        fm->ReadValue(k.m_dw4C);   // +0x4C
        fm->ReadValue(k.m_b50);    // +0x50
        fm->ReadValue(k.m_b51);    // +0x51
        fm->ReadValue(k.m_b52);    // +0x52
        fm->ReadValue(k.m_hasExtra);   // +0x53
        if ( k.m_hasExtra )
        {
            fm->ReadValue(k.m_dw54);   // +0x54
            fm->ReadValue(k.m_dw58);   // +0x58
            fm->ReadValue(k.m_dw5C);   // +0x5C
        }
    }
    return 1;
}
