#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "EngineCommon/EngineMath.h"             // Vector3
#include "NavMesh_New/RegionID.h"                // NavPlace
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GSkillObject.h"    // SKILLOBJ_TARGET
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/sTargetHitResult.h"

class CGObjChar;

class CMsg;

class CSkillAction;

class CSkillData;

namespace Skill
{

// SkillData.cpp: the data blocks of the skill system (namespace Skill). Every block has one
// virtual function (slot 0: back to its pool, +4 cleared) and the in-use byte +4; each kind has
// its own CChunkAllocatorST pool (the pools sit 0x60 bytes apart from 0xCE2698 on) and its own
// free list type CQue<Skill::sX> (the CQue_sX_Skill vftables). The New helpers take a block
// from the pool, clear what the kind needs and set the in-use byte; the Delete helpers give it
// back when the byte is set and clear the pointer.
//
// The pools, their dynamic initializers / atexit and the slot 0 bodies are of later chunks
// (24 / 25: the pool constructors and destructors; 45 / 86 / 121 / 123: the slot 0 bodies). The
// element types of the lists, maps and the second vector are not known yet (DWORD stand-ins).


// The in-use byte (+4) of every block; also for the kinds only forward declared here.
inline BYTE& Data_InUse(void* pData)
{
    return *((BYTE*)pData + 4);
}

// Skill::sSkillMastery (vftable 0xAFE160; slot 0 0x599E80, chunk 86; 0x14 bytes): a mastery of
// the skill block (the entries of CGCharSkillBlock::m_mapMastery; layout from sub_59A680).
struct sSkillMastery
{
    // The pool's array ctor (0x5A5F30, CChunkAllocatorST::AllocItemBlock) stores the vftable
    // only.
    sSkillMastery()
    {
    }
    virtual void Release();                     // 0 (0x599E80)

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    void*           pRecord;        // +08 the CInstanceSkillMastery record
    BYTE            byState;        // +0C 3: not usable
    BYTE            ab0D[3];        // +0D
    const void*     pRef;           // +10 the _RefSkillMastery row (RefSkillMasteryRow)
};

C_ASSERT(sizeof(sSkillMastery) == 0x14);

// Skill::sSkill (vftable 0xAFE158; slot 0 0x599EE0, chunk 86; 0x14 bytes): a learned skill.
struct sSkill
{
    // The pool's array ctor (0x5A61E0) stores the vftable only.
    sSkill()
    {
    }
    virtual void Release();                     // 0 (0x599EE0)

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    BYTE            byState;        // +0C 2: not usable
    BYTE            ab0D[3];        // +0D
    const CSkillData* pSkill;       // +10 the reference skill
};

C_ASSERT(sizeof(sSkill) == 0x14);

struct sHitResult;

struct sMoveResult;

struct sBowShotResult;

struct sHealData;

// The blocks +0x5C / +0x60 / +0x64 / +0x74 of the parameter block (sSkillActorData): only the
// slot 0 and the in-use byte are declared here; their layouts (and the pool constructors) come
// with chunks 24 / 25 / 81. Slots 0: 0x5AA360 / 0x5AA3C0 / 0x5AA420 / 0x5AA080. Chunk 106b
// added the members the kind 3 handler reads (the sizes are still not known).
struct sProtectionWallData
{
    virtual void Release();                     // 0 (0x5AA360)

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwHitsLeft;     // +08 0: the shield is used up (sub_5830B0 ends the buff)
};

struct sBuffOnOffData
{
    virtual void Release();                     // 0 (0x5AA3C0)

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwLastTick;     // +08 the last MP payment of an 'onff' buff (sub_5830B0)
};

struct sHawkAttackData
{
    virtual void Release();                     // 0 (0x5AA420)

    BYTE            byInUse;        // +04
};

struct sStoneData
{
    // Skill::sStoneData::vf00 (0x5AA080): a block in use goes back to g_SkillStoneDataPool;
    // else "why do you about to delete already deleted !!! [sStoneData]" and an assert.
    virtual void Release();                     // 0

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    // The tick of sub_5830B0: the first damage after 'stns'[0] from +08 (then 0), the next
    // ones every 'stns'[2] from +0C; +10 the damage passed on.
    DWORD           dwStartTime;    // +08
    DWORD           dwLastTick;     // +0C
    DWORD           dwDamage;       // +10
};

// Skill::sSkillActorData (vftable 0xAFE338; pool 0xCE2758, 0x7C bytes; the pool's array ctor in
// sub_5AFEC0): the parameter block of a skill action (sSkillActor +0x18 / +0x20; the callers
// that still read it by offset use SkillAction_Params). Typed here are the blocks
// ReleaseBlocks gives back; the other members keep their offsets in the gaps.
struct sSkillActorData
{
    // Skill::sSkillActorData::vf00 (0x5A9B80): a block in use is released (ReleaseBlocks) and
    // goes back to g_SkillActorDataPool; else "why do you about to delete already deleted !!!
    // [sSkillActorData]" and an assert.
    virtual void Release();                     // 0
    // sub_5A9A20 (block in eax): the result blocks +0x50 .. +0x64 back to their pools, the link
    // and parasite blocks +0x68 / +0x6C only with +0x20 1, the heal and stone blocks +0x70 /
    // +0x74; the action ID +0x0C (when set) goes back to g_SkillActionIDPool. The pointers are
    // cleared, +0x0C is kept.
    void ReleaseBlocks();

    BYTE                    byInUse;            // +04
    BYTE                    ab05[3];            // +05
    const CSkillData*       pSkill;             // +08
    DWORD                   dwActionID;         // +0C
    DWORD                   dw10;               // +10
    DWORD                   dw14;               // +14
    BYTE                    by18;               // +18
    BYTE                    ab19[7];            // +19
    BYTE                    by20;               // +20 1 after the pool's ctor
    BYTE                    ab21[3];            // +21
    DWORD                   adw24[8];           // +24 cleared by SkillParamBlock_New
    BYTE                    ab44[8];            // +44
    BYTE                    by4C;               // +4C
    BYTE                    ab4D[3];            // +4D
    sHitResult*             pHitResult;         // +50
    sMoveResult*            pMoveResult;        // +54 SkillPlace_New
    sBowShotResult*         pBowShotResult;     // +58 SkillFlight_New
    sProtectionWallData*    pProtectionWall;    // +5C
    sBuffOnOffData*         pBuffOnOff;         // +60
    sHawkAttackData*        pHawkAttack;        // +64
    sLinkSkillData*         pLinkSkill;         // +68
    sParasiteData*          pParasite;          // +6C
    sHealData*              pHeal;              // +70
    sStoneData*             pStone;             // +74
    DWORD                   dw78;               // +78
};

C_ASSERT(FIELD_OFFSET(sSkillActorData, by20) == 0x20);
C_ASSERT(FIELD_OFFSET(sSkillActorData, by4C) == 0x4C);

C_ASSERT(FIELD_OFFSET(sSkillActorData, pHitResult) == 0x50);

C_ASSERT(FIELD_OFFSET(sSkillActorData, pStone) == 0x74);

C_ASSERT(sizeof(sSkillActorData) == 0x7C);

// Skill::sSkillActor (slot 0 0x5A9EB0, chunk 123; 0x24 bytes): the skill action (CSkillAction
// of the handlers; SkillAction.h reads +0x14 / +0x18 through its own view).
struct sSkillActor
{
    // The pool's array ctor (CChunkAllocatorST<sSkillActor>::AllocItemBlock): the in-use byte
    // and +0x10 .. +0x20 cleared; +08 / +0C stay as they are.
    sSkillActor()
    {
        byInUse = 0;
        dw10 = 0;
        pTargetBlock = NULL;
        pData = NULL;
        pTargetBlock2 = NULL;
        pData2 = NULL;
    }
    virtual void Release();                     // 0 (sTargetHitResult.cpp)
    // sub_5A9AA0 (actor in edi): the target block +0x14 and the parameter block +0x18 back to
    // their pools, the second pair +0x1C / +0x20 only when set; +0x10 cleared. eax: a Delete
    // helper's leftover (the callers ignore it).
    void ReleaseData();

    BYTE                    byInUse;        // +04
    BYTE                    ab05[3];        // +05
    DWORD                   dw08;           // +08
    DWORD                   dw0C;           // +0C
    DWORD                   dw10;           // +10 1 when new
    BYTE*                   pTargetBlock;   // +14 sSkillPreEngageData (SkillTargetBlock_New)
    sSkillActorData*        pData;          // +18 the parameter block
    BYTE*                   pTargetBlock2;  // +1C
    sSkillActorData*        pData2;         // +20
};

C_ASSERT(sizeof(sSkillActor) == 0x24);

// A target position of a cast (0x0E bytes, packed): the region and the position; the vector
// +0x4C of the target block holds them (sub_5AA6F0 appends, sub_5AA630 writes the first).
#pragma pack(push, 2)
struct SKILL_TARGET_POS
{
    WORD            wRegionID;      // +00
    float           x;              // +02
    float           y;              // +06
    float           z;              // +0A
};
#pragma pack(pop)

C_ASSERT(sizeof(SKILL_TARGET_POS) == 0x0E);

// Skill::sSkillPreEngageData (vftable 0xAFE2C8; slot 0 0x5AA0F0, chunk 45; 0x5C bytes): the
// target block of a cast (BYTE* in the callers).
struct sSkillPreEngageData
{
    // sub_5A9610: the fields below; +08, +10 and +14 stay as they are.
    sSkillPreEngageData()
    {
        dw38 = 0;
        dw34 = 0;
        dw24 = 0;
        dw30 = 0;
        dw28 = 0;
        w2C = 0;
        byInUse = 0;
        byFlag = 0;
        fX = 0.0f;
        fY = 0.0f;
        fZ = 0.0f;
    }
    virtual void Release();                     // 0 (sTargetHitResult.cpp)

    // sub_5A95A0 (block in edi): the block is emptied before it goes back to
    // its pool.
    void Clear();
    // sub_5AA480 (message in edi; block, bFromRequest pushed): without bFromRequest the skill ID,
    // then the flags; +10 / +14 cleared; flag 1: the targets become the one read (by04 0, by05
    // 100), which is also the target ID / +14 when they are 0; flag 2: the positions become the
    // one read (region, 12 bytes). Each read follows the message's read direction. ax: the last
    // read's leftover; the callers ignore it.
    void Read(CMsg* pMsg, BOOL bFromRequest);
    // sub_5AA630 (block in eax, message in ebx): the skill ID, the flags, with flag 1 the first
    // target's game ID, with flag 2 the first position (region, 12 bytes). ax: a leftover; the
    // callers ignore it.
    void Write(CMsg* pMsg);

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwSkillID;      // +08
    BYTE            byFlag;         // +0C
    BYTE            ab0D[3];        // +0D
    DWORD           dwTargetID;     // +10
    DWORD           dw14;           // +14
    float           fX;             // +18
    float           fY;             // +1C
    float           fZ;             // +20
    union
    {
        struct
        {
            DWORD   dw24;           // +24
            DWORD   dw28;           // +28
            WORD    w2C;            // +2C
            WORD    w2E;            // +2E
            DWORD   dw30;           // +30
            DWORD   dw34;           // +34
            DWORD   dw38;           // +38
        };
        // The place of the first target (CGObj +0x7C) when the skill has 'fitp' (PreEngage).
        NavPlace    place;          // +24
    };
    std::vector<SKILLOBJ_TARGET> vecTargets;    // +3C (sub_48DBB0 appends)
    std::vector<SKILL_TARGET_POS> vecPos;       // +4C
};

C_ASSERT(FIELD_OFFSET(sSkillPreEngageData, vecTargets) == 0x3C);

C_ASSERT(sizeof(sSkillPreEngageData) == 0x5C);

// Skill::sSingleHitResult (slot 0 0x5AA160, chunk 45; pool 0xCE2B78): one hit on one target
// (the list +0x58 of the target hit result; sub_5855F0 writes it). The position is packed at
// +0x0E. The size is not checked here.
#pragma pack(push, 2)
struct sSingleHitResult
{
    // The pool's array ctor (CChunkAllocatorST<sSingleHitResult>::AllocItemBlock, 0x2C bytes
    // each): the position and the in-use byte cleared; the rest stays as it is.
    sSingleHitResult()
    {
        nZ = 0;
        nY = 0;
        nX = 0;
        byInUse = 0;
    }
    virtual void Release();                     // 0 (sTargetHitResult.cpp)

    BYTE            byInUse;        // +04
    BYTE            byKind;         // +05 0 hit, 2 blocked, 4 knocked down, 5 knocked back,
                                    //     7 the shield, 8 none; 0x80 the target died
    BYTE            byFlags;        // +06 1 / 2 normal / critical, 4, 8, 0x10, 0x20
    BYTE            by07;           // +07
    DWORD           dwStates;       // +08 the abnormal states of the hit (sub_590680)
    WORD            wRegionID;      // +0C the new place of a knocked target
    union
    {
        Vector3i    vPos;           // +0E (nX, nY, nZ name the same memory)
        struct
        {
            int     nX;             // +0E
            int     nY;             // +12
            int     nZ;             // +16
        };
    };
    WORD            wShieldLeft;    // +1A what the shield has left
    WORD            wShield1C;      // +1C
    WORD            w1E;            // +1E
    DWORD           dwDamage;       // +20
    DWORD           dwMagDamage;    // +24
    DWORD           dwPhyDamage;    // +28
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(sSingleHitResult, nX) == 0x0E);

C_ASSERT(FIELD_OFFSET(sSingleHitResult, dwDamage) == 0x20);

// Skill::sMoveResult (vftable 0xAFE310; slot 0 0x5AA2A0, chunk 45; 0x14 bytes): the place block
// (+6 region, +8 .. +10 the integer position).
struct sMoveResult
{
    // The pool's array ctor (CChunkAllocatorST<sMoveResult>::AllocItemBlock): the position and
    // the in-use byte cleared.
    sMoveResult()
    {
        nZ = 0;
        nY = 0;
        nX = 0;
        byInUse = 0;
    }
    virtual void Release();                     // 0 (sTargetHitResult.cpp)

    BYTE            byInUse;        // +04
    BYTE            by05;           // +05
    WORD            wRegionID;      // +06
    int             nX;             // +08
    int             nY;             // +0C
    int             nZ;             // +10
};

C_ASSERT(sizeof(sMoveResult) == 0x14);

// Skill::sBowShotResult (vftable 0xAFE318; slot 0 0x5AA300, chunk 86; 0x10 bytes): the flight
// block.
struct sBowShotResult
{
    // The pool's array ctor (0x5B2AC0): the in-use byte cleared.
    sBowShotResult()
    {
        byInUse = 0;
    }
    virtual void Release();                     // 0 (0x5AA300)

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwStartTick;    // +08
    DWORD           dwFlightTime;   // +0C
};

C_ASSERT(sizeof(sBowShotResult) == 0x10);

// The definition is in Object/GObjPC_MsgHandler.h. __single_inheritance fixes the member
// pointer of the incomplete type at 4 bytes: CChunkAllocatorST<sAbnormalStatus>::m_pfnInit is one
// DWORD (the pool 0xCE2BD8: +4 m_dw4, +8 the block size), also in the units that instantiate the
// pool before the definition (sTargetHitResult.cpp had the 16-byte general form, C4742).
struct __single_inheritance sAbnormalStatus;

// Skill::sHealData (slot 0 0x5A9E30; pool 0xCE2938): the heal of the parameter block +0x70
// (CGCharSkillBlock::ApplyHeal writes the amounts). The size is not checked here.
struct sHealData
{
    // The pool's array ctor (0x5B0D80, 0x14 bytes each): the in-use byte cleared.
    sHealData()
    {
        byInUse = 0;
    }
    virtual void Release();                     // 0 (0x5A9E30)

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    int             nHP;            // +0C
    int             nMP;            // +10
};

// Skill::sTargetHitResult (slot 0 0x5A9F90; pool 0xCE29F8): the hit of one target (the list +8
// of the hit result of the parameter block +0x50). The fields its New clears keep their
// neutral names; the size is not checked here.
struct sTargetHitResult
{
    sTargetHitResult();                         // sub_5A97D0
    // Skill::sTargetHitResult::vf00 (0x5A9F90): taken: the mark cleared, ClearHits,
    // ClearStatus and back to g_SkillTargetHitResultPool; else "why do you about to delete
    // already deleted !!! [sTargetHitResult]" and an assert.
    virtual void Release();                     // 0

    // sub_597950 (the list +0x64 in ebx): a new abnormal status (SkillAbnormalStatus_New) at
    // the end of listStatus; eax the status.
    sAbnormalStatus* NewStatus();
    // sub_593ED0 (target hit in eax, target pushed; sub_593800, CGCharSkillBlock::Update): every
    // status of listStatus joins the target's abnormal states (sub_4A4270); when one did, the
    // states are sent (sub_4A5C60). eax: the last result; the callers ignore it.
    void ApplyStatus(CGObjChar* pTarget);
    // sub_5AA7A0 / sub_5AA800 (the list in edi): every block of listHit / listStatus back to its
    // pool (SkillSingleHitResult_Delete / SkillAbnormalStatus_Delete), then the list is
    // emptied. eax: a leftover list node (the callers ignore it).
    void ClearHits();
    void ClearStatus();

    BYTE            byInUse;        // +04
    BYTE            by05;           // +05 the damage kind (sub_58E5F0: 0 .. 4)
    BYTE            ab06[2];        // +06
    DWORD           dwTargetID;     // +08
    BYTE            byAttackRate;   // +0C
    BYTE            byKnockdown;    // +0D 'ko' +4
    BYTE            byBlockRate;    // +0E
    BYTE            byCritical;     // +0F 'ck' +0
    DWORD           dw10;           // +10
    BYTE            byBlocked;      // +14 blocked hits
    BYTE            byHits;         // +15
    WORD            w16;            // +16
    DWORD           dwDamage;       // +18 the damage of all hits
    DWORD           dw1C;           // +1C the threat
    DWORD           dwStates;       // +20 the abnormal states of the 'cbuf' part
    DWORD           dw24;           // +24 1: the target moves (knocked down / back)
    WORD            wRegionID;      // +28 its new place
    WORD            w2A;            // +2A
    union
    {
        Vector3     vPos;           // +2C (fX, fY, fZ name the same memory)
        struct
        {
            float   fX;             // +2C
            float   fY;             // +30
            float   fZ;             // +34
        };
    };
    DWORD           dw38;           // +38
    DWORD           dw3C;           // +3C
    DWORD           dw40;           // +40 1: the target dies
    BYTE            byMoveKind;     // +44 8 knocked down, 16 knocked back
    BYTE            by45;           // +45
    WORD            w46;            // +46
    float           fMoveTime;      // +48
    DWORD           dw4C;           // +4C
    DWORD           dw50;           // +50
    DWORD           dw54;           // +54 1: a player's attack killed a living target
    std::list<sSingleHitResult*> listHit;       // +58
    std::list<sAbnormalStatus*> listStatus;     // +64
    sDamageReturnData* pDamageReturn;           // +70 'dmgr' / 'bldr': back to the attacker
    sDamageReturnData* pLinkShare;              // +74 'lkdr': to the partners of the links
    sDamageReturnData* pPartySplit;             // +78 'lkdd': to the party members nearby
};

C_ASSERT(FIELD_OFFSET(sTargetHitResult, dwTargetID) == 0x08);

C_ASSERT(FIELD_OFFSET(sTargetHitResult, fMoveTime) == 0x48);

C_ASSERT(FIELD_OFFSET(sTargetHitResult, listHit) == 0x58);

C_ASSERT(FIELD_OFFSET(sTargetHitResult, listStatus) == 0x64);

C_ASSERT(FIELD_OFFSET(sTargetHitResult, pPartySplit) == 0x78);

// Skill::sHitResult (vftable 0xAFE308; slot 0 0x5AA230, pool 0xCE2C38): the attack result of
// the parameter block +0x50 (sub_585730 writes it). The size is not checked here.
struct sHitResult
{
    sHitResult();                               // sub_5A99C0
    virtual void Release();                     // 0 (sTargetHitResult.cpp)

    // sub_597A00 (the list +8 in ebx): a new target hit result (SkillTargetHitResult_New) at
    // the end of listTarget; eax the target.
    sTargetHitResult* NewTarget();
    // sub_597990 (the list +8 in esi): every target goes back to its pool
    // (SkillTargetHitResult_Delete), then the list is emptied. eax is a leftover list node;
    // the only caller ignores it.
    void ClearTargets();

    BYTE            byInUse;        // +04
    BYTE            byHitCount;     // +05 hits per target ('mc' kind 2: its +4)
    BYTE            byHit;          // +06 the hit being computed
    BYTE            by07;           // +07
    std::list<sTargetHitResult*> listTarget;    // +08
};

C_ASSERT(FIELD_OFFSET(sHitResult, listTarget) == 0x08);

}  // namespace Skill

// ---------------------------------------------------------------------------------------------
// The pools, defined with the arguments of their dynamic initializers (no init function, 500
// per block, the name; LINKGAP pass): g_SkillMasteryPool / g_SkillPool in ZoeZoeRnd.cpp
// (0x5A2C40 / 0x5A2EC0), the others in sTargetHitResult.cpp (0x5AA860 .. 0x5AD560).

extern CChunkAllocatorST<Skill::sSkillMastery>        g_SkillMasteryPool;         // 0xCE2698

extern CChunkAllocatorST<Skill::sSkill>               g_SkillPool;                // 0xCE26F8

extern CChunkAllocatorST<Skill::sDamageReturnData>    g_SkillDamageReturnDataPool; // 0xCE2818

extern CChunkAllocatorST<Skill::sParasiteData>        g_SkillParasiteDataPool;    // 0xCE2878

extern CChunkAllocatorST<Skill::sLinkSkillData>       g_SkillLinkSkillDataPool;   // 0xCE28D8

extern CChunkAllocatorST<Skill::sHealData>            g_SkillHealDataPool;        // 0xCE2938

extern CChunkAllocatorST<Skill::sSkillActor>          g_SkillActorPool;           // 0xCE2998

extern CChunkAllocatorST<Skill::sTargetHitResult>     g_SkillTargetHitResultPool; // 0xCE29F8

extern CChunkAllocatorST<Skill::sSkillPreEngageData>  g_SkillPreEngageDataPool;   // 0xCE2B18

extern CChunkAllocatorST<Skill::sSingleHitResult>     g_SkillSingleHitResultPool; // 0xCE2B78

extern CChunkAllocatorST<Skill::sAbnormalStatus>      g_SkillAbnormalStatusPool;  // 0xCE2BD8

extern CChunkAllocatorST<Skill::sHitResult>           g_SkillHitResultPool;       // 0xCE2C38

extern CChunkAllocatorST<Skill::sMoveResult>         g_SkillMoveResultPool;      // 0xCE2C98

extern CChunkAllocatorST<Skill::sBowShotResult>       g_SkillBowShotResultPool;   // 0xCE2CF8

extern CChunkAllocatorST<Skill::sAfterEngageSkillActor> g_SkillParamStatusPool;    // 0xCE27B8

// Chunk 59: the pools of the parameter block and of its blocks (the Free addresses read with
// rizin). Defined in chunk 60 with the arguments of their dynamic initializers
// (sTargetHitResult.cpp).
extern CChunkAllocatorST<Skill::sSkillActorData>      g_SkillActorDataPool;       // 0xCE2758

extern CChunkAllocatorST<Skill::sStoneData>           g_SkillStoneDataPool;       // 0xCE2AB8

extern CChunkAllocatorST<Skill::sProtectionWallData>  g_SkillProtectionWallDataPool; // 0xCE2D58

extern CChunkAllocatorST<Skill::sBuffOnOffData>       g_SkillBuffOnOffDataPool;   // 0xCE2DB8

extern CChunkAllocatorST<Skill::sHawkAttackData>      g_SkillHawkAttackDataPool;  // 0xCE2E18

// The slot 0 (Release) of a block: a block in use goes back to its pool (the Free is a tail
// jump); else "why do you about to delete already deleted !!! [<name>]" and an assert. eax (the
// Free's or the assert's) is not read by the callers.
template <class T>
inline void SkillData_Release(CChunkAllocatorST<T>& pool, T* pData, const char* pszName)
{
    if (Skill::Data_InUse(pData))
    {
        Skill::Data_InUse(pData) = 0;
        pool.Free(pData);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", pszName);
        BSAssertFail();
    }
}

// ---------------------------------------------------------------------------------------------
// New / Delete (eax: the block; the Delete helpers leave the eax of the Free or the block)

// sub_599E50 (the pool's template Alloc, same body as 0x5E3400): a mastery from its pool, the
// in-use byte set.
Skill::sSkillMastery* SkillMastery_New();

// sub_599E60 (pointer in esi): the mastery back to its pool, the pointer NULL.
void SkillMastery_Delete(Skill::sSkillMastery** ppMastery);

// sub_599EB0: a learned skill from its pool.
Skill::sSkill* Skill_New();

// sub_599EC0 (pointer in esi): the skill back to its pool, the pointer NULL.
void Skill_Delete(Skill::sSkill** ppSkill);

// sub_5A9C40: a damage return block, +08 / +20 and its two lists cleared.
Skill::sDamageReturnData* SkillDamageReturnData_New();

// sub_5A9C70 (pointer in esi): the damage return block back to its pool while in use (pool
// 0xCE2818), the pointer NULL.
void SkillDamageReturnData_Delete(Skill::sDamageReturnData** ppData);

// sub_5A9CC0: a parasite block, its DWORDs +08 .. +10 and its map cleared.
Skill::sParasiteData* SkillParasiteData_New();

// sub_5A9D60: a link block, its DWORDs and its string cleared.
Skill::sLinkSkillData* SkillLinkData_New();

// sub_5A9DF0 (__thiscall; the skill in ecx is not used): a heal block, +08 .. +10 cleared.
BYTE* SkillHealData_New();

// sub_5A9F20 (__thiscall; ecx not used): a target hit result, the fields it names cleared.
Skill::sTargetHitResult* SkillTargetHitResult_New();

// sub_5A9F50 (pointer in ebx): the target hit result back to its pool (its lists +0x58 / +0x64
// released first), the pointer NULL.
void SkillTargetHitResult_Delete(Skill::sTargetHitResult** ppResult);

// sub_5AA130 / sub_5AA190 / sub_5AA1F0 (one template body with 0x5E3400; ecx not used): a
// single hit result / an abnormal status / a hit result from its pool, the in-use byte set.
Skill::sSingleHitResult* SkillSingleHitResult_New();

Skill::sAbnormalStatus* SkillAbnormalStatus_New();

Skill::sHitResult* SkillHitResult_New();

// sub_5AA140 (pointer in esi): the single hit result back to its pool, the pointer NULL.
void SkillSingleHitResult_Delete(Skill::sSingleHitResult** ppResult);

// sub_5AA1A0 (pointer in esi): the abnormal status back to its pool, the pointer NULL.
void SkillAbnormalStatus_Delete(Skill::sAbnormalStatus** ppStatus);

// sub_5A9BC0 (__thiscall; ecx not used): a recovery parameter block, its DWORDs +08 .. +1C and
// +24 .. +30 cleared (+20 is left as it is).
Skill::sAfterEngageSkillActor* SkillParamStatus_New();

// sub_5A9BF0 (pointer in esi): the recovery parameter block back to its pool (0xCE27B8) while
// in use, the pointer NULL.
void SkillParamStatus_Delete(Skill::sAfterEngageSkillActor** ppData);

// sub_5AA330 / sub_5AA390 / sub_5AA3F0 (one template body with 0x5E3400; sTargetHitResult.cpp
// with their pools): a Skill::sProtectionWallData / sBuffOnOffData / sHawkAttackData block
// (slot 0 0x5AA360 / 0x5AA3C0 / 0x5AA420), the in-use byte set. EngageSkill keeps them at +0x5C
// / +0x60 / +0x64 of the parameter block and sets their +8.
BYTE* SkillProtectionWallData_New();

BYTE* SkillBuffOnOffData_New();

BYTE* SkillHawkAttackData_New();

// sub_5AA050 (one template body with 0x5E3400; sTargetHitResult.cpp with the pool of
// Skill::sStoneData, slot 0 0x5AA080): a Skill::sStoneData block, the in-use byte set.
// SkillEngage_ApplyCharParams keeps it at +0x74 of the parameter block ('stns': +8 the tick,
// +0x10 the HP of the stone).
BYTE* SkillStoneData_New();

// SkillAction_New (sub_5A9E60) / SkillTargetBlock_New (sub_5AA0B0): GSkillObject.h;
// SkillPlace_New (sub_5AA270) / SkillFlight_New (sub_5AA2D0): SkillAction.h;
// AbnormalStatus_SetIndex (sub_5AA450): GCharAbnormalStatusMgr.h.

// sub_5AA600 (target ID in eax, flag in bl, skill ID in edi, block in esi; AISkill.cpp declares
// it too): with flag 1 and a target the target (by04 0, by05 100) is appended to the targets of
// the block; then the skill ID (+08) and the flag (+0C).
void SkillTargetBlock_Init(BYTE* pBlock, DWORD dwSkillID, DWORD dwTargetID, BYTE bTarget);

// sub_5AA0C0 (pointer in esi): a block in use is emptied (Clear) and goes back to its pool; the
// pointer becomes NULL. eax: the Free result or the block; the callers ignore it.
void SkillTargetBlock_Delete(BYTE** ppBlock);

// Chunk 59: the Delete helpers of the parameter block and its blocks (pointer in esi, ecx unused;
// sub_5AA200 has the pointer in edi). A block in use goes back to its pool (Free 0x5AB1C0 ..
// 0x5AD740, 0x5AAA40), the pointer becomes NULL. eax: the Free result or the block (the callers
// ignore it).
void SkillParasiteData_Delete(Skill::sParasiteData** ppData);          // 0x5A9D10
void SkillLinkSkillData_Delete(Skill::sLinkSkillData** ppData);        // 0x5A9DA0
void SkillHealData_Delete(Skill::sHealData** ppData);                  // 0x5A9E10
void SkillStoneData_Delete(Skill::sStoneData** ppData);                // 0x5AA060
// sub_5AA200: the targets of the hit result go back first (sHitResult::ClearTargets).
void SkillHitResult_Delete(Skill::sHitResult** ppResult);              // 0x5AA200
void SkillPlace_Delete(Skill::sMoveResult** ppPlace);                  // 0x5AA280
void SkillFlight_Delete(Skill::sBowShotResult** ppFlight);             // 0x5AA2E0
void SkillProtectionWallData_Delete(Skill::sProtectionWallData** ppData); // 0x5AA340
void SkillBuffOnOffData_Delete(Skill::sBuffOnOffData** ppData);        // 0x5AA3A0
void SkillHawkAttackData_Delete(Skill::sHawkAttackData** ppData);      // 0x5AA400
// sub_5A9B50: the blocks of a parameter block in use are released (ReleaseBlocks) first.
void SkillActorData_Delete(Skill::sSkillActorData** ppData);           // 0x5A9B50
