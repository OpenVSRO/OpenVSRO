#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GameTriggerCommon.h"

// CGameTriggerCondition (vftable 0xB07E78, 0x78 bytes: the leaf conditions keep their pool's
// in-use byte at +0x78), its composite and the leaf conditions (pooled; the factories at
// 0x6919E0 .. 0x691C10). The constructors and the other slots come with later chunks.
// The leaves POSITION_EVENTZONE_IN / _OUT and MONSTER_KILL are declared here with the others;
// their bodies (0x68FFF0 .. 0x691A90) lie in the files.tsv range of GameTriggerCondition_2.cpp.

class CGameTrigger;

class CGameEventArg;

struct RefTriggerCondition;

class CGameTriggerVariable;

namespace AI
{
class CAIHive;
struct AI_HIVE_SLOT;
}

// The parameters of a condition by ValueCodeName128 (the values are not deleted by Clear).
typedef std::map<std::string, CGameTriggerParam*> GameTriggerParamMap;

// What a condition result leads to (OnTrue / OnFalse of the row).
enum
{
    GAME_TRIGGER_COND_NEXT          = 1,    // "NEXT"
    GAME_TRIGGER_COND_RETURN_TRUE   = 2,    // "RETURN_TRUE"
    GAME_TRIGGER_COND_RETURN_FALSE  = 3     // "RETURN_FALSE"
};

class CGameTriggerCondition : public CGameTriggerCommon
{
public:
    // CGameTriggerCondition::ctor (0x67D500, __stdcall): the base, the string and the map,
    // then Clear (called directly).
    CGameTriggerCondition();
    // CGameTriggerCondition::dtor (0x67D580): Clear (directly), the map, the string, the base.
    virtual ~CGameTriggerCondition();                                       // 0
    // CGameTriggerCondition::vf01 (0x67D620): the base's Clear, the sequence, the results, the
    // group name, the parameters (deleted) with the map nodes and the trigger.
    virtual void Clear();                                                   // 1
    // Slot 3: the test of the condition for the event of the type (its three bytes TID1 ..
    // TID3) and its argument: m_dwOnTrue or m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg) = 0;      // 3
    // Slot 4: the release to the pool of the leaf class.
    virtual void Release() = 0;                                             // 4
    // CGameTriggerCondition::vf05 (0x692120): the common row (SetFromRef), OnTrue / OnFalse
    // ("NEXT", "RETURN_TRUE", "RETURN_FALSE"; another text asserts), the sequence, the group
    // name and the trigger, then LoadParams. 1 on success; 0 for a NULL row or trigger.
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5

    // sub_6922E0 (group name in ecx, condition pushed; slot 5): a copy (CGameTriggerParam) of
    // every _RefTriggerConditionParam row of the group goes into the map by its
    // ValueCodeName128. A NULL row clears the map (asserted, FALSE). TRUE.
    BOOL LoadParams(const std::string& strGroup);

    // sub_691C60 (trigger in ebx, row in esi; CGameTrigger::LoadConditions): the leaf
    // condition of the row's _RefTriggerCommon (TID1 2; TID2 / TID3 pick the class) from its
    // pool, set up by slot 5. NULL for a NULL row or trigger and when slot 5 fails; NULL
    // (asserted) for an unknown type. A missing common row is not checked.
    static CGameTriggerCondition* Create(const RefTriggerCondition* pRef, CGameTrigger* pTrigger);
    // sub_691F30 (__cdecl): the order of the composite's list (Sequence ascending).
    static BOOL CompareSequence(const CGameTriggerCondition* pLeft,
                                const CGameTriggerCondition* pRight);

public:
    WORD                m_wSequence;        // +40 the row's Sequence
    DWORD               m_dwOnTrue;         // +44 GAME_TRIGGER_COND_*
    DWORD               m_dwOnFalse;        // +48 GAME_TRIGGER_COND_*
    std::string         m_strParamGroup;    // +4C ParamGroupCodeName128
    CGameTrigger*       m_pTrigger;         // +68
    GameTriggerParamMap m_mapParam;         // +6C
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_wSequence) == (sizeof(void*) == 8 ? 80 : 0x40));

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_strParamGroup) == (sizeof(void*) == 8 ? 96 : 0x4C));

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_mapParam) == (sizeof(void*) == 8 ? 136 : 0x6C));

C_ASSERT(sizeof(CGameTriggerCondition) == (sizeof(void*) == 8 ? 152 : 0x78));

// CGameTriggerConditionComposite (vftable 0xB07E94, 0x84 bytes; CGameTrigger +0x5C).
class CGameTriggerConditionComposite : public CGameTriggerCondition
{
public:
    // CGameTriggerConditionComposite::ctor (0x67D6E0, __stdcall): the base, the list, then
    // ClearConditions.
    CGameTriggerConditionComposite();
    // CGameTriggerConditionComposite::dtor (0x67D760): ReleaseConditions, the list, the base.
    virtual ~CGameTriggerConditionComposite();                              // 0
    // CGameTriggerConditionComposite::vf03 (0x691E30): RETURN_TRUE for an empty list; else the
    // conditions in order (the argument rewound before each, its read position 0) until one
    // answers other than NEXT, whose answer is returned. A NULL condition or the end of the
    // list asserts and gives RETURN_FALSE.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerConditionComposite::vf04 (0x691EC0): ReleaseConditions (the composite itself
    // is not pooled).
    virtual void Release();                                                 // 4

    // sub_691DB0 (composite in eax): every condition goes back to its pool (slot 4), then the
    // list is emptied.
    void ReleaseConditions();                                               // 0x691DB0
    // sub_691D90 (composite in eax; the ctor): ReleaseConditions when the list is not empty. 1.
    int ClearConditions();                                                  // 0x691D90

    // sub_691ED0 (__thiscall; CGameTrigger::LoadConditions): the condition goes to the end of
    // the list, then the list is sorted by CompareSequence. 1; 0 for a NULL condition.
    int AddCondition(CGameTriggerCondition* pCondition);                    // 0x691ED0

public:
    std::list<CGameTriggerCondition*> m_listCondition;  // +78
};

C_ASSERT(sizeof(CGameTriggerConditionComposite) == (sizeof(void*) == 8 ? 168 : 0x84));

// 2-1-1 / 2-1-2 (vftables 0xB085B0 / 0xB085CC, 0x80 bytes; Create 0x6919E0 / 0x691A30): a
// player enters (IN, the argument's flag 1) / leaves (OUT, flag 0) the event zone of
// EVENT_ZONE_SELECT. Chunk 76.
#define GAME_TRIGGER_CONDITION_EVENTZONE(Class)                                             \
    class Class : public CGameTriggerCondition                                              \
    {                                                                                       \
    public:                                                                                 \
        /* ctor (0x68FFF0 / 0x6902D0): the base, the base's Clear (directly), no zone. */   \
        Class();                                                                            \
        /* sub_690060 / sub_690340: the same reset, then the base. */                       \
        virtual ~Class();                                                   /* 0 */         \
        static Class* Create();                                                             \
        /* Slot 1: CGameTriggerCondition::vf01_wrap (0x6902B0, folded): the base's */       \
        /* Clear, m_pZoneRef NULL. */                                                       \
        virtual void Clear();                                               /* 1 */         \
        /* Slot 3 (vf03 0x690230 / 0x690510): for the event 1-3-1 three DWORDs and a */     \
        /* BYTE of the argument (the third DWORD the zone ID, the BYTE the flag; one */     \
        /* local 0x00010001 takes the others): the zone of m_pZoneRef and flag 1 (IN) / */  \
        /* 0 (OUT) answer m_dwOnTrue, else m_dwOnFalse. */                                  \
        virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);      /* 3 */         \
        /* Slot 4 (vf04 0x6919F0 / 0x691A40): the release to the pool. */                   \
        virtual void Release();                                             /* 4 */         \
        /* Slot 5 (vf05 0x6900D0 / 0x6903B0): the base's set-up, then the zone of the */    \
        /* parameter EVENT_ZONE_SELECT (GameReferenceData_FindEventZoneByName). 0 */        \
        /* (asserted for a missing parameter or no STRING) on failure. */                   \
        virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); /* 5 */  \
        void ResetForPool() { Clear(); }                                                    \
                                                                                            \
    public:                                                                                 \
        BYTE            m_bInUse;       /* +78 */                                           \
        const BYTE*     m_pZoneRef;     /* +7C the event zone reference (+0 the zone ID) */ \
                                                                                            \
        static CChunkAllocatorST<Class> s_Pool;                                             \
    };                                                                                      \
    C_ASSERT(FIELD_OFFSET(Class, m_pZoneRef) == (sizeof(void*) == 8 ? 160 : 0x7C));                                      \
    C_ASSERT(sizeof(Class) == (sizeof(void*) == 8 ? 168 : 0x80));

GAME_TRIGGER_CONDITION_EVENTZONE(CGameTriggerCondition_POSITION_EVENTZONE_IN)    // 2-1-1
GAME_TRIGGER_CONDITION_EVENTZONE(CGameTriggerCondition_POSITION_EVENTZONE_OUT)   // 2-1-2

// 2-2-1 (vftable 0xB085E8, 0x80 bytes; Create 0x691A80): a monster of the reference object of
// MONSTER_SELECT is killed. Chunk 76.
class CGameTriggerCondition_MONSTER_KILL : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_MONSTER_KILL::ctor (0x690590): the base, the base's Clear
    // (directly), m_dwRefObjID 0.
    CGameTriggerCondition_MONSTER_KILL();
    // sub_690600: the same reset, then the base.
    virtual ~CGameTriggerCondition_MONSTER_KILL();                          // 0

    static CGameTriggerCondition_MONSTER_KILL* Create();
    // Slot 1: CGameTriggerCondition::vf01_wrap (0x6902B0, folded): the base's Clear,
    // m_dwRefObjID 0.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_MONSTER_KILL::vf03 (0x6907D0): for the event 1-4-1 three DWORDs
    // and a BYTE of the argument (the third DWORD the killed object's game ID): a monster
    // (slot 10) of m_dwRefObjID (slot 1) found by CGame::FindObject (g_pGame asserted) answers
    // m_dwOnTrue, else m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerCondition_MONSTER_KILL::vf04 (0x691A90): the release to the pool.
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_MONSTER_KILL::vf05 (0x690670): the base's set-up (once; the
    // binary runs it twice), then the reference object of the code name MONSTER_SELECT
    // (CReferenceData::FindObjByCodeName) gives m_dwRefObjID. 0 (asserted for a missing
    // parameter or no STRING) on failure.
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE        m_bInUse;           // +78
    DWORD       m_dwRefObjID;       // +7C the monster's reference ID (the row's +8)

    static CChunkAllocatorST<CGameTriggerCondition_MONSTER_KILL> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_MONSTER_KILL, m_dwRefObjID) == (sizeof(void*) == 8 ? 156 : 0x7C));
C_ASSERT(sizeof(CGameTriggerCondition_MONSTER_KILL) == (sizeof(void*) == 8 ? 160 : 0x80));

// 2-2-2 (vftable 0xB08604, 0x8C bytes; Create 0x691AD0): the kills of the monsters of a hive in
// the trigger's world / layer reach the MaxTotalCount of its nests. The hive and its spawn slot
// are looked up at the first counted kill and kept.
class CGameTriggerCondition_MONSTER_HIVE_KILL : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_MONSTER_HIVE_KILL::ctor (0x690890): the base, the base's Clear
    // (called directly), the members 0.
    CGameTriggerCondition_MONSTER_HIVE_KILL();
    // sub_690910 (vector deleting slot 0 0x696950): the same reset, then the base.
    virtual ~CGameTriggerCondition_MONSTER_HIVE_KILL();                     // 0

    static CGameTriggerCondition_MONSTER_HIVE_KILL* Create();
    // CGameTriggerCondition_MONSTER_HIVE_KILL::vf01 (0x690BC0): the base's Clear, the members 0.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_MONSTER_HIVE_KILL::vf03 (0x690A70): for the event 1-4-1 the
    // argument's world / layer DWORD, a DWORD (not used) and the game ID of the killed object:
    // a living object (slot 10) of the hive m_dwHiveID (+0x1D20) counts. On each kill the
    // hive (CGameAI::FindHive) and its slot in the layer are looked up with
    // AI::CAIHive::GetNestMaxTotalCount (a failure answers m_dwOnFalse and is retried at the
    // next kill). Each kill raises the slot's dw34; m_dwOnTrue once it reaches m_dwMaxCount,
    // else m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerCondition_MONSTER_HIVE_KILL::vf04 (0x691AE0): the release to the pool ("why do
    // you about to delete already deleted !!!" and an assert when it is not in use).
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_MONSTER_HIVE_KILL::vf05 (0x690980, chunk 111): HIVE_MONSTER_SELECT
    // as m_dwHiveID (missing / not INT32: asserted, 0).
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE                m_bInUse;       // +78
    AI::CAIHive*        m_pHive;        // +7C
    AI::AI_HIVE_SLOT*   m_pSlot;        // +80 reserved, slot resolved per kill
    DWORD               m_dwHiveID;     // +84 (set by slot 5)
    SIZE_T              m_dwMaxCount;   // +88 AI::CAIHive::GetNestMaxTotalCount

    static CChunkAllocatorST<CGameTriggerCondition_MONSTER_HIVE_KILL> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_MONSTER_HIVE_KILL, m_pHive) == (sizeof(void*) == 8 ? 160 : 0x7C));
C_ASSERT(sizeof(CGameTriggerCondition_MONSTER_HIVE_KILL) == (sizeof(void*) == 8 ? 192 : 0x8C));

// 2-2-3 (vftable 0xB08620, 0x7C bytes; Create 0x691B20): a monster of the rarity is killed.
class CGameTriggerCondition_MONSTER_RARITY_KILL : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_MONSTER_RARITY_KILL::ctor (0x690BF0): the base, the base's Clear
    // (called directly), the rarity 0xFF.
    CGameTriggerCondition_MONSTER_RARITY_KILL();
    // sub_690C60 (vector deleting slot 0 0x6969B0): the same reset, then the base.
    virtual ~CGameTriggerCondition_MONSTER_RARITY_KILL();                   // 0

    static CGameTriggerCondition_MONSTER_RARITY_KILL* Create();
    // CGameTriggerCondition_MONSTER_RARITY_KILL::vf01 (0x690E50): the base's Clear, the rarity
    // 0xFF.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_MONSTER_RARITY_KILL::vf03 (0x690DD0): for the event 1-4-1 three
    // DWORDs and a BYTE of the argument go into one local (0x00010001 before); its low byte
    // equal to m_byRarity answers m_dwOnTrue, else m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerCondition_MONSTER_RARITY_KILL::vf04 (0x691B30): the release to the pool.
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_MONSTER_RARITY_KILL::vf05 (0x690CD0, chunk 111): the base's set-up
    // (once; twice in the binary), then NUM_INPUT as the rarity (missing / not INT32: asserted,
    // 0).
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE        m_bInUse;           // +78
    BYTE        m_byRarity;         // +79 (set by slot 5)

    static CChunkAllocatorST<CGameTriggerCondition_MONSTER_RARITY_KILL> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_MONSTER_RARITY_KILL, m_byRarity) == (sizeof(void*) == 8 ? 153 : 0x79));
C_ASSERT(sizeof(CGameTriggerCondition_MONSTER_RARITY_KILL) == (sizeof(void*) == 8 ? 160 : 0x7C));

// 2-2-4 (vftable 0xB0863C, 0x9C bytes; Create 0x691B70): the level of a killed monster against
// NUM_INPUT with the sign SIGN_SELECT. Chunk 76.
class CGameTriggerCondition_MONSTER_LEVEL_KILL : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_MONSTER_LEVEL_KILL::ctor (0x690E60): the base, the string, then
    // the reset of slot 1 (inlined).
    CGameTriggerCondition_MONSTER_LEVEL_KILL();
    // CGameTriggerCondition_MONSTER_LEVEL_KILL::dtor (0x690EF0): the same reset, then the
    // string and the base.
    virtual ~CGameTriggerCondition_MONSTER_LEVEL_KILL();                    // 0

    static CGameTriggerCondition_MONSTER_LEVEL_KILL* Create();
    // CGameTriggerCondition_MONSTER_LEVEL_KILL::vf01 (0x6911E0): the base's Clear, the sign
    // cleared, the level 0xFF. The binary returns the string clear's eax.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_MONSTER_LEVEL_KILL::vf03 (0x691110, chunk 111): for the event 1-4-1
    // the killed object (game ID of the argument): a monster whose level passes the sign
    // against m_byLevel answers m_dwOnTrue, else m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerCondition_MONSTER_LEVEL_KILL::vf04 (0x691B80): the release to the pool.
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_MONSTER_LEVEL_KILL::vf05 (0x690F90, chunk 111): the base's set-up
    // (once; twice in the binary), then SIGN_SELECT and NUM_INPUT.
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE            m_bInUse;       // +78
    std::string     m_strSign;      // +7C SIGN_SELECT
    BYTE            m_byLevel;      // +98 NUM_INPUT (0xFF after Clear)

    static CChunkAllocatorST<CGameTriggerCondition_MONSTER_LEVEL_KILL> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_MONSTER_LEVEL_KILL, m_strSign) == (sizeof(void*) == 8 ? 160 : 0x7C));
C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_MONSTER_LEVEL_KILL, m_byLevel) == (sizeof(void*) == 8 ? 192 : 0x98));
C_ASSERT(sizeof(CGameTriggerCondition_MONSTER_LEVEL_KILL) == (sizeof(void*) == 8 ? 200 : 0x9C));

// 2-3-1 (vftable 0xB08658, 0xA0 bytes; Create 0x691BC0): a trigger variable (VARIABLE_SELECT)
// against NUM_INPUT with the sign SIGN_SELECT. Chunk 76.
class CGameTriggerCondition_VARIABLE_SINGLE : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_VARIABLE_SINGLE::ctor (0x691200): the base, the string, then the
    // reset of slot 1 (inlined).
    CGameTriggerCondition_VARIABLE_SINGLE();
    // CGameTriggerCondition_VARIABLE_SINGLE::dtor (0x691290): the same reset, then the string
    // and the base.
    virtual ~CGameTriggerCondition_VARIABLE_SINGLE();                       // 0

    static CGameTriggerCondition_VARIABLE_SINGLE* Create();
    // CGameTriggerCondition_VARIABLE_SINGLE::vf01 (0x691670): the base's Clear, no variable,
    // the sign cleared, the value 0. The binary returns the string clear's eax.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_VARIABLE_SINGLE::vf03 (0x691600, chunk 111): the variable's value
    // against m_nValue with the sign. A missing variable returns m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerCondition_VARIABLE_SINGLE::vf04 (0x691BD0): the release to the pool.
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_VARIABLE_SINGLE::vf05 (0x691330, chunk 111): VARIABLE_SELECT (the
    // layer and trigger scopes resolved at first use), SIGN_SELECT, NUM_INPUT.
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE                    m_bInUse;       // +78
    CGameTriggerVariable*   m_pVariable;    // +7C (CGameWorldMgr::FindTriggerVariable)
    std::string             m_strSign;      // +80 SIGN_SELECT
    int                     m_nValue;       // +9C NUM_INPUT

    static CChunkAllocatorST<CGameTriggerCondition_VARIABLE_SINGLE> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_VARIABLE_SINGLE, m_pVariable) == (sizeof(void*) == 8 ? 160 : 0x7C));
C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_VARIABLE_SINGLE, m_strSign) == (sizeof(void*) == 8 ? 168 : 0x80));
C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_VARIABLE_SINGLE, m_nValue) == (sizeof(void*) == 8 ? 200 : 0x9C));
C_ASSERT(sizeof(CGameTriggerCondition_VARIABLE_SINGLE) == (sizeof(void*) == 8 ? 208 : 0xA0));

// 2-4-1 (vftable 0xB08674, 0x9C bytes; Create 0x691C10): the level of the player of the
// event's JID against NUM_INPUT with the sign SIGN_SELECT (slots 3 / 5: chunk 111).
class CGameTriggerCondition_USER_LEVEL : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_USER_LEVEL::ctor (0x6916A0): the base, the string, then the base's
    // Clear (called directly), the string cleared and +0x98 zero.
    CGameTriggerCondition_USER_LEVEL();
    // CGameTriggerCondition_USER_LEVEL::dtor (0x691730; slot 0 0x696AD0): the same reset, then
    // the string and the base.
    virtual ~CGameTriggerCondition_USER_LEVEL();                            // 0

    static CGameTriggerCondition_USER_LEVEL* Create();
    // CGameTriggerCondition_USER_LEVEL::vf01 (0x6919C0): the base's Clear, the string cleared,
    // +0x98 zero. The binary returns the string clear's eax.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_USER_LEVEL::vf03 (0x691940, chunk 111): the world / layer and the
    // JID of the argument; the player's level (slot 73) passes the sign against m_nLevel:
    // m_dwOnTrue, else (also without the player) m_dwOnFalse.
    virtual DWORD Test(const DWORD* pdwType, CGameEventArg* pArg);          // 3
    // CGameTriggerCondition_USER_LEVEL::vf04 (0x691C20): the release to the pool ("why do you
    // about to delete already deleted !!!" and an assert when it is not in use).
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_USER_LEVEL::vf05 (0x6917D0, chunk 111): SIGN_SELECT and NUM_INPUT
    // (a missing one asserted, 0).
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE        m_bInUse;           // +78
    std::string m_strSign;          // +7C SIGN_SELECT
    int         m_nLevel;           // +98 NUM_INPUT

    static CChunkAllocatorST<CGameTriggerCondition_USER_LEVEL> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_USER_LEVEL, m_strSign) == (sizeof(void*) == 8 ? 160 : 0x7C));
C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_USER_LEVEL, m_nLevel) == (sizeof(void*) == 8 ? 192 : 0x98));
C_ASSERT(sizeof(CGameTriggerCondition_USER_LEVEL) == (sizeof(void*) == 8 ? 200 : 0x9C));
