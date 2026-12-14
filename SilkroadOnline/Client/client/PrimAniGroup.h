#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR2
#include "BSLib/PoolStl.h"   // LString / LMap / LVector
#include "SAnimationEventKey.h"
#include "EngineCommon/MemPool.h"   // CMemPool<tag,T,count,flag>

class CJArchiveFm;
class CPrim;
class CPrimAnimation;

// SAniTypeEntry (no RTTI; name ours): one animation type of a PrimAniGroup. Pool-allocated from
// g_poolAniTypeEntry (0x1113FF0, CMemPool<"S00041", SAniTypeEntry, 1000, 1>, element 0x24; its New /
// Delete are the only constructor and destructor).
struct SAniTypeEntry
{
    SAniTypeEntry()
        : pAnimation(0), fCurveScale(0.0f)
    {
    }

    typedef LMap<DWORD, SAnimationEventKey>::Type EventMap;
    typedef LVector<D3DXVECTOR2>::Type            CurveVector;

    CPrimAnimation* pAnimation;   // +0x00 the animation played for the type (one of the resource
                                  //        object's animations; NULL: none)
    EventMap        mapEvents;    // +0x04 the animation events by their time (SAnimationEventKey::dw00)
    CurveVector     vecCurve;     // +0x10 the blend curve (x, y) points; written as (0,0)-(1,1) when empty
    float           fCurveScale;  // +0x20 stored with the curve
};
C_ASSERT(offsetof(SAniTypeEntry, mapEvents) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SAniTypeEntry, vecCurve) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SAniTypeEntry, fCurveScale) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(SAniTypeEntry) == (sizeof(void*) == 8 ? 56 : 0x24));

// PrimAniGroup (RTTI .?AUPrimAniGroup@@, a struct; no vftable): a named animation group of a resource
// object (CResObject::m_vecAnimGroups / m_hashAnimGroups): the animation of each animation type.
// Pool-allocated from g_poolPrimAniGroup (0x1113318, CMemPool<"S00056", PrimAniGroup, 1000, 1>, element
// 0x28; allocation 0xBE17A0 / 0xBE0840, free 0xBE1A60).
struct PrimAniGroup
{
    typedef LMap<DWORD, SAniTypeEntry*>::Type TypeMap;
    typedef LVector<CPrim*>::Type             PrimitiveVector;

    // 0xBE0340
    PrimAniGroup();
    // 0xBE03C0: the entries return to their pool, then the members destroy themselves.
    ~PrimAniGroup();

    // 0xC0F650: return every entry to its pool and empty the map.
    void ClearAnimationTypes();
    // 0xC0E950: the entry of nType (NULL: none).
    SAniTypeEntry* FindAnimationType(DWORD nType);
    // 0xC0F470: set the animation of nType (the entry is created when absent).
    SAniTypeEntry* SetAnimationType(DWORD nType, CPrimAnimation* pAnimation);
    // 0xC0F8A0: drop the entry of nType; returns the number of entries left.
    int RemoveAnimationType(DWORD nType);
    // 0xC0E660: the entries (type, animation index in vecAnimations, events, curve).
    void WriteAnimationTypes(CJArchiveFm* pAr, const PrimitiveVector& vecAnimations);
    // 0xC0F500: the entries back; the animation indices refer to vecAnimations.
    void ReadAnimationTypes(CJArchiveFm* pAr, const PrimitiveVector& vecAnimations);

    LString strName;    // +0x00 the group name (the key in m_hashAnimGroups)
    TypeMap mapTypes;   // +0x1C the entries by animation type
};
C_ASSERT(offsetof(PrimAniGroup, mapTypes) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(PrimAniGroup) == (sizeof(void*) == 8 ? 48 : 0x28));

// The pools (static initialisers 0xD79250 / 0xD79C30).
extern CMemPool<0x5330303035360000ui64, PrimAniGroup,  1000, 1> g_poolPrimAniGroup;   // 0x1113318 "S00056"
extern CMemPool<0x5330303034310000ui64, SAniTypeEntry, 1000, 1> g_poolAniTypeEntry;   // 0x1113FF0 "S00041"

// The animation event / curve streams of an entry (free functions of the animation code).
// 0xBFE130: the event count, then the first four words of each event.
BOOL WriteAnimationEvents(CJArchiveFm* pAr, const SAniTypeEntry::EventMap& mapEvents);
// 0xC00EB0: the events back (an event with a zero second word is skipped).
BOOL ReadAnimationEvents(CJArchiveFm* pAr, SAniTypeEntry::EventMap& mapEvents);
// 0xBFC620 (__stdcall; CRTAnimation::SampleRange): the blend curve at t: 0 up to t 0, 1 from t 1, t itself
// for an empty curve; otherwise the piecewise-linear curve through (0,0), the points and (1,1).
float EvaluateBlendCurve(const SAniTypeEntry::CurveVector& curve, float t);
// 0xC00770: the point count, fScale, the points (an empty curve is first set to (0,0)-(1,1)).
BOOL WriteAnimationCurve(CJArchiveFm* pAr, SAniTypeEntry::CurveVector& vecCurve, float fScale);
// 0xC00890: the curve back; 0 when the stream holds no points.
BOOL ReadAnimationCurve(CJArchiveFm* pAr, SAniTypeEntry::CurveVector& vecCurve, float* pfScale);
