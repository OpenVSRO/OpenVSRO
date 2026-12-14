#pragma once

// CWorldMapGuideData.h: CWorldMapGuideData, one row of worldmapguidedata.txt as held by the
// three non-MAP_MANAGER sections of that file. Despite the single class, the object is a
// THREE-SECTION record (sizeof 0x118, one vptr, no base): the loader (0x952890) does
// `new 0x118; ctor 0x971120;` for each of the AREA / MONSTER / QUEST sections and then calls ONE
// of the three section readers, so every instance fills only ONE of three disjoint regions and
// the other two stay default-constructed (and largely uninitialised -- original quirk). The
// three regions are modelled as named sub-structs:
//   region A  MONSTER  +0x04..+0x7F  (Parse          0x970640, loader case 3, GDM map +0x7A8)
//   region B  AREA     +0x80..+0xD3  (ReadLocalGuide 0x96FD80, loader case 2, GDM map +0x7D0)
//   region C  QUEST    +0xD4..+0x117 (ReadEventGuide 0x970110, loader case 4, GDM map +0x808)
// The MAP_MANAGER section instead builds the separate 0x40 record CWorldMapGuideDataManager.
// Field meaning-names below are provisional (from the section strings MAP_MANAGER/AREA/MONSTER/
// QUEST); the byte layout, offsets, init/destroy order and call flow are exact. RTTI
// .?AVCWorldMapGuideData@@, vftable 0xDE0FD0, 1 slot (scalar deleting dtor 0x9711D0). No pool
// (CRTDunBlock belongs to a sibling instantiation, not this class). One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE, DWORD, BOOL

#include "BSLib/PoolStl.h"          // LWString, LVector, LSet
#include "client/CWorldMapGuideDataManager.h"   // CWorldMapGuideDataManager (typed pGuide pointers)

class CStringProcessW;
struct STRING_SEPARATORS_W;

// vecPairs element (region A): a parsed "AxB" pair; 8 bytes.
struct SIntPair
{
    int first;      // +0
    int second;     // +4
};
C_ASSERT(sizeof(SIntPair) == 8);

// Region A (MONSTER section, filled by Parse). 0x7C bytes, object +0x04..+0x7F. The original has
// an out-of-line ctor (0x971080) and dtor (0x9704F0) for this aggregate; the compiler-generated
// ctor/dtor of this struct reproduces the same work (two empty strings, a set head node, an empty
// vector, pGuide=0).
struct SMonsterGuide
{
    // 0x971080: only pGuide is zeroed; the strings/set/vector default-construct themselves. The
    // scalar fields (dwObjectParam, bSub, nA..nG) are left UNINITIALISED to match the original ctor
    // (operator new does not zero -- quirk; meaningful only for a MONSTER-section instance).
    SMonsterGuide() : pGuide(NULL) {}

    LWString                     strName;        // +0x00 (obj +0x04) token2
    DWORD                        dwObjectParam;  // +0x1C (obj +0x20) 'sub' branch only; uninit otherwise // quirk
    LWString                     strText;        // +0x20 (obj +0x24) 'main' branch text
    CWorldMapGuideDataManager*   pGuide;         // +0x3C (obj +0x40) FindNamedRecordAt1924(token3); NULL on miss
    BYTE                         bSub;           // +0x40 (obj +0x44) 0=main, 1=sub; uninit otherwise // quirk
    int                          nA;             // +0x44 (obj +0x48) ReadInt
    int                          nB;             // +0x48 (obj +0x4C)
    int                          nC;             // +0x4C (obj +0x50)
    int                          nD;             // +0x50 (obj +0x54) after 2 skipped tokens
    int                          nE;             // +0x54 (obj +0x58)
    int                          nF;             // +0x58 (obj +0x5C)
    int                          nG;             // +0x5C (obj +0x60)
    LSet<DWORD>::Type            setIds;         // +0x60 (obj +0x64) hex id list
    LVector<SIntPair>::Type      vecPairs;       // +0x6C (obj +0x70) "AxB" pair list
};

// Region B (AREA section, filled by ReadLocalGuide). Object +0x80..+0xD3. The original has an
// out-of-line dtor (0x96FB50) for the two strings; the compiler-generated dtor reproduces it.
struct SAreaGuide
{
    // Only pGuide is zeroed by the ctor; nA..nE and bSub stay uninitialised (quirk).
    SAreaGuide() : pGuide(NULL) {}

    LWString                     strName;        // +0x00 (obj +0x80) token2
    LWString                     strText;        // +0x1C (obj +0x9C) token3
    CWorldMapGuideDataManager*   pGuide;         // +0x38 (obj +0xB8) FindNamedRecordAt1924(token4); NULL on miss
    BYTE                         bSub;           // +0x3C (obj +0xBC) token5: main=0, sub=1
    int                          nA;             // +0x40 (obj +0xC0) ReadInt
    int                          nB;             // +0x44 (obj +0xC4)
    int                          nC;             // +0x48 (obj +0xC8)
    int                          nD;             // +0x4C (obj +0xCC)
    int                          nE;             // +0x50 (obj +0xD0)
};

// Region C (QUEST section, filled by ReadEventGuide). Object +0xD4..+0x117.
struct SQuestGuide
{
    // Only pGuide is zeroed by the ctor; bFlag and nA..nD stay uninitialised (quirk).
    SQuestGuide() : pGuide(NULL) {}

    LWString                     strName;        // +0x00 (obj +0xD4) token2
    BYTE                         bFlag;          // +0x1C (obj +0xF0) (BYTE)ReadInt -- truncated to 8 bits // BUG(CL-0989)
    CWorldMapGuideDataManager*   pGuide;         // +0x20 (obj +0xF4) FindNamedRecordAt1924(token3); NULL on miss
    int                          nA;             // +0x24 (obj +0xF8) ReadInt, after 2 skipped tokens
    int                          nB;             // +0x28 (obj +0xFC)
    int                          nC;             // +0x2C (obj +0x100)
    int                          nD;             // +0x30 (obj +0x104)
    LVector<LWString>::Type      vecNames;       // +0x34 (obj +0x108) comma-split name list
};

// CWorldMapGuideData (vftable 0xDE0FD0, slot 0 = scalar deleting dtor 0x9711D0), size 0x118.
// No base class.
class CWorldMapGuideData
{
public:
    // 0x971120
    CWorldMapGuideData();
    // 0x9705E0 (scalar deleting dtor 0x9711D0, vtable slot 0)
    virtual ~CWorldMapGuideData();                                          // slot 0

    // 0x96FD80 (AREA section, loader case 2). Reads one row into region B, copies strName into
    // *pOutKey (the map key) and returns it.
    LWString* ReadLocalGuide(LWString* pOutKey, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x970640 (MONSTER section, loader case 3). Reads one row into region A; returns the key.
    LWString* Parse(LWString* pOutKey, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x970110 (QUEST section, loader case 4). Reads one row into region C; returns the key.
    LWString* ReadEventGuide(LWString* pOutKey, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMonsterGuide   m_monster;      // +0x04 region A (MONSTER)
    SAreaGuide      m_area;         // +0x80 region B (AREA)
    SQuestGuide     m_quest;        // +0xD4 region C (QUEST)
};

C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster.dwObjectParam) == (sizeof(void*) == 8 ? 40 : 0x020));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster.strText)       == (sizeof(void*) == 8 ? 48 : 0x024));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster.pGuide)        == (sizeof(void*) == 8 ? 80 : 0x040));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster.bSub)          == (sizeof(void*) == 8 ? 88 : 0x044));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster.setIds)        == (sizeof(void*) == 8 ? 120 : 0x064));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_monster.vecPairs)      == (sizeof(void*) == 8 ? 136 : 0x070));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_area.strName)          == (sizeof(void*) == 8 ? 160 : 0x080));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_area.strText)          == (sizeof(void*) == 8 ? 192 : 0x09C));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_area.pGuide)           == (sizeof(void*) == 8 ? 224 : 0x0B8));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_area.bSub)             == (sizeof(void*) == 8 ? 232 : 0x0BC));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_area.nE)               == (sizeof(void*) == 8 ? 252 : 0x0D0));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_quest.strName)         == (sizeof(void*) == 8 ? 256 : 0x0D4));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_quest.bFlag)           == (sizeof(void*) == 8 ? 288 : 0x0F0));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_quest.pGuide)          == (sizeof(void*) == 8 ? 296 : 0x0F4));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideData, m_quest.vecNames)        == (sizeof(void*) == 8 ? 320 : 0x108));
C_ASSERT(sizeof(LWString) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(CWorldMapGuideData) == (sizeof(void*) == 8 ? 344 : 0x118));
