#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>

#include "BSLib/ChunkAllocator.h"

class CGObj;

class CGObjChar;

class CMsg;

struct RefSkill;

struct GOBJ_PLACE;

namespace Skill
{
struct sSkillPreEngageData;
}

// GCharAutoCommandActor.cpp: the automatic commands of a character (attack, pick up, trace, skill,
// buff cancel) that the client queues with 0x7074 and the server carries out over several
// updates. The actor is the member +0x1BC0 of CGObjChar; it moves the character with the auto
// navigator (+0x1BF4, GCharAutoNavigator.h) and casts through the command source (+0x188).

// The kinds of a command (sAutoCommand +5, a BYTE of the 0x7074 request).
enum
{
    AUTO_CMD_ATTACK         = 1,    // the basic attack of the weapon
    AUTO_CMD_PICKUP         = 2,    // an item on the ground
    AUTO_CMD_TRACE          = 3,    // follow a player
    AUTO_CMD_SKILL          = 4,    // a skill of the character
    AUTO_CMD_CANCEL_BUFF    = 5,    // ends a buff of the character
};

// The states of a command (sAutoCommand +0x1C).
enum
{
    AUTO_CMD_STATE_INIT     = 0,    // ranges and target resolved by the handler
    AUTO_CMD_STATE_APPROACH = 1,    // the navigator walks into range
    AUTO_CMD_STATE_EXECUTE  = 2,    // the cast is pushed to the command source
    AUTO_CMD_STATE_WAIT     = 3,    // waiting for the cast (and its chain) to end
    AUTO_CMD_STATE_NEW      = 5,    // queued, not started
};

// ---------------------------------------------------------------------------------------------
// sAutoCommand (vftable 0xAECD04, 0x34 bytes): one queued command. The objects come from
// g_AutoCommandPool; slot 0 hands them back.

struct sAutoCommand
{
public:
    // Inlined in CChunkAllocatorST<sAutoCommand>::AllocItemBlock (sub_4AFCA0).
    sAutoCommand();

    // sAutoCommand::vf00 (0x4AC980): frees the target block and gives the command back to the
    // pool; a command that is not in use is logged and asserted.
    virtual void Release();                                 // 0

    // The fields Release resets (the order of sub_4AC920).
    void ResetFields();

public:
    BYTE                m_bInUse;           // +04 1 while handed out
    BYTE                m_byType;           // +05 AUTO_CMD_*
    BYTE                m_pad06[2];         // +06
    const RefSkill*   m_pSkill;           // +08 AUTO_CMD_SKILL / AUTO_CMD_CANCEL_BUFF
    DWORD               m_dwBuffArg;        // +0C AUTO_CMD_CANCEL_BUFF: read when the skill +0x370
    DWORD               m_dwStateTime;      // +10 GetTickCount() of the last state change
    float               m_fMinRange;        // +14
    float               m_fMaxRange;        // +18
    int                 m_nState;           // +1C AUTO_CMD_STATE_*
    const RefSkill*   m_pChainSkill;      // +20 the skill whose chain is running
    DWORD               m_dwChainWait;      // +24 the duration left of the chain step
    DWORD               m_dwChainTime;      // +28 500 after a reset
    DWORD               m_dwChainExtra;     // +2C
    Skill::sSkillPreEngageData* m_pTarget;  // +30 the skill target block
    // sub_4AC920's state setter (GetTickCount_wrap_5).
    void SetState(int nState);
    // The pool getter (marked in use) and release (Release of slot 0 inlined without the log: a
    // command that is not in use is left alone; the pointer becomes NULL).
    static sAutoCommand* New();                             // 0x4AC910
    static void Delete(sAutoCommand** ppCmd);               // 0x4AC920
};

C_ASSERT(FIELD_OFFSET(sAutoCommand, m_pSkill) == (sizeof(void*) == 8 ? 16 : 0x08));

C_ASSERT(FIELD_OFFSET(sAutoCommand, m_nState) == (sizeof(void*) == 8 ? 40 : 0x1C));

C_ASSERT(FIELD_OFFSET(sAutoCommand, m_pTarget) == (sizeof(void*) == 8 ? 72 : 0x30));

C_ASSERT(sizeof(sAutoCommand) == (sizeof(void*) == 8 ? 80 : 0x34));

// The pool of the commands (0xCCF0B0; dynamic initializer sub_4AF630, exit destructor
// sub_4AF6F0): no init function, 500 per block, no name ("Unknown").
extern CChunkAllocatorST<sAutoCommand> g_AutoCommandPool;

// ---------------------------------------------------------------------------------------------
// CGCharAutoCommandActor (vftable 0xAECD0C, 0x34 bytes; CGObjChar +0x1BC0)

class CGCharAutoCommandActor
{
    friend bool RunGameServerGameplaySelfTest();
public:
    // The handler of a kind (thiscall; the command and the error out pointer). FALSE ends the
    // command.
    typedef BOOL (CGCharAutoCommandActor::*PFN_HANDLER)(sAutoCommand* pCmd, WORD* pwError);
    typedef std::list<sAutoCommand*> CommandList;

    // sub_4AC9F0 (__stdcall; the CGObjChar constructor)
    CGCharAutoCommandActor();
    // sub_4ACB70 (deleting destructor vf00 0x4ACA90)
    virtual ~CGCharAutoCommandActor();

    // GetTickCount_wrap_6 (owner in eax, actor in esi; CGObjChar::vf212): 1.
    BOOL Init(CGObjChar* pOwner);
    // NoOp_3 (actor in edi; CGObjChar::vf214, the destructor): every command released.
    void Release();
    // sub_4AD7A0 (actor in esi, error out in ebx; CGObjChar::vf211): runs the first command;
    // 0 nothing to do or ended, 1 running, 2 the handler failed.
    int Update(WORD* pwError);
    // sub_4ACC40 (actor in ebx; CGObjChar::vf385, CGObjPC::vf358): the 0x7074 request.
    void OnRequest(CMsg* pMsg, BOOL bReject);
    // sub_4AD320 (actor in eax; CGObjChar::vf348, CGObjPC::vf306 / vf307): ends every command;
    // with bStopMove the navigator stops too.
    void Stop(BOOL bStopMove);
    // sub_4AD300 (actor in eax; sub_4B1480): motion 4 ends the commands.
    void OnMotionChange(BYTE byMotion);
    // j_STL_list_Xran_60 (0x4ACC10; CGObjPC::vf360): the first command runs a skill chain.
    BOOL IsChainRunning();
    // sub_4AEE20 (__stdcall; CGObjPC::RemoveItemParamEntries, sub_4E3760): the ranges of the first
    // command again after a parameter change; a navigator on its target gets them.
    void RefreshRange();

private:
    // sub_4AD270 (actor in edi): the 0xB074 answer (result, count, error for 3).
    void SendResult(BYTE byResult, WORD wError);
    // sub_4AD630 (actor in eax): queues the command; 0 or the error.
    WORD Push(sAutoCommand* pCmd);
    // sub_4AD870 (command in eax, error in ebx, actor in edi): an instant skill runs at once;
    // TRUE when the command is done (with *pwError).
    BOOL RunInstant(sAutoCommand* pCmd, WORD* pwError);
    // sub_4AD390 (actor in eax): ends the first command and stops the navigator.
    void EndFirst();
    // sub_4AD780 (flag in eax, actor in ecx): the navigator of the owner stops.
    void StopNavigator(BOOL bStopMove);
    // sub_4AD030 (command in eax, actor in ebx): the target of the command can be used.
    BOOL CheckTarget(sAutoCommand* pCmd);
    // sub_4AD230 (command in eax, actor pushed): a skill command's skill is still learned.
    BOOL HasSkill(sAutoCommand* pCmd);
    // sub_4AD4A0 (ID in eax; actor, range pushed): the target is at most nRange + 2 away.
    BOOL IsInRange(DWORD dwTargetID, int nRange);
    // sub_4AF3C0 (actor in ecx, command in esi): the fixed ranges of the weapons 6 / 12 and
    // 10 / 11 / 14 / 15.
    void SetWeaponRange(sAutoCommand* pCmd);
    // sub_4AF430 (actor in ecx, command in esi): the ranges scaled for the weapons 6 and 12.
    void ScaleWeaponRange(sAutoCommand* pCmd);
    // sub_4AF4A0 (list in esi): every command released, the list emptied.
    void ClearCommands();
    // sub_4AF510 / sub_4AF560 (list in eax): the first / last command released (asserts an
    // empty list).
    void PopFront();
    void PopBack();
    // The handler slot of a kind: m_apfnHandler[byType - 1] (+0x18 + 4 * byType).
    PFN_HANDLER& HandlerAt(BYTE byType);

    // The handlers (sub_4AD8E0, sub_4AE0C0, sub_4AE3D0, sub_4AE590, sub_4AE520).
    BOOL HandleAttack(sAutoCommand* pCmd, WORD* pwError);
    BOOL HandlePickup(sAutoCommand* pCmd, WORD* pwError);
    BOOL HandleTrace(sAutoCommand* pCmd, WORD* pwError);
    BOOL HandleSkill(sAutoCommand* pCmd, WORD* pwError);
    BOOL HandleCancelBuff(sAutoCommand* pCmd, WORD* pwError);

public:
    CommandList         m_listCmd;          // +04 (head +08, size +0C)
    CGObjChar*          m_pOwner;           // +10
    DWORD               m_dwLastUpdate;     // +14 Update runs every 30 ms
    DWORD               m_dwRequestTime;    // +18 GetTickCount() of the last request
    PFN_HANDLER         m_apfnHandler[6];   // +1C kinds 1 .. 5; [5] stays NULL
    // sub_4AD3E0 (__thiscall on the target; actor pushed): the distance of the owner to the target
    // (0 and an assert without a target).
    float GetDistanceTo(CGObj* pTarget);
};

C_ASSERT(sizeof(CGCharAutoCommandActor::PFN_HANDLER) == sizeof(void*));

C_ASSERT(FIELD_OFFSET(CGCharAutoCommandActor, m_pOwner) == (sizeof(void*) == 8 ? 24 : 0x10));

C_ASSERT(FIELD_OFFSET(CGCharAutoCommandActor, m_apfnHandler) == (sizeof(void*) == 8 ? 40 : 0x1C));

C_ASSERT(sizeof(CGCharAutoCommandActor) == (sizeof(void*) == 8 ? 88 : 0x34));

// ---------------------------------------------------------------------------------------------
// Helpers of this part used by the others

// ---------------------------------------------------------------------------------------------
// Provided by the skill part (GS60 .. GS65): the skill block of a character (CGObjChar +0xA30),
// the target block of a cast (sub_5AA0B0: +08 skill ID, +0C flags, +10 target ID, +3C the
// std::vector of 8-byte targets) and the checks.

// sub_59E710 / sub_59D600 / sub_59D680 / sub_59AD90 / sub_5A0330: CGCharSkillBlock::
// GetBasicAttackSkillID / FindUsableSkill / FindLearnedSkill / SendError / FindParam
// (GCharSkillBlock.h).
// sub_59EF90 CGCharSkillBlock::FindBuff, sub_59EFF0 Skill::sSkillActor::End, sub_5AA0B0 Skill::sSkillPreEngageData::New:
// GSkillObject.h (GS21).

// Slot 402 of a structure: CGObjSiegeStruct::GetRefEventStructID (GObjSiegeStruct.h).
// sub_5F88F0 (manager in ecx, the world / layer pushed): 1 scales the ranges of the weapons 6 / 12
// against monsters (sub_4AE590).
class CGameWorldMgr;
// CGameWorldMgr::IsSiegeWorld: GameWorldMgr.h.
// sub_49A1B0: CGCharSkillBlock::Sub49A1B0 (ZoeZoeRnd.h, defined in GItemExpendable.cpp).

class CGObjChar;

// GCharAutoNavigator.cpp: the auto navigator of a character (CGObjChar +0x1BF4). It walks the
// character to a target until the distance is between the minimum and the maximum range of the
// running automatic command (GCharAutoCommandActor.h); the moves are queued as 0x7021 (0x70C5
// for a player on a vehicle) commands of the character's command source.

// CGCharAutoNavigator (vftable 0xAECD1C, 0x1C bytes)
class CGCharAutoNavigator
{
public:
    // sub_4B02D0 (navigator in eax; the CGObjChar constructor)
    CGCharAutoNavigator();
    // sub_4B0310 (scalar deleting 0x4B02F0): Release.
    virtual ~CGCharAutoNavigator();

    // CGObjChar::SetField_0x4 (0x4B0340; owner in ecx, navigator in eax): 1.
    BOOL SetOwner(CGObjChar* pOwner);
    // sub_4B0320 (navigator in eax; CGObjChar::vf214): every field 0.
    void Release();
    // sub_4B0490 (navigator in ebx; CGObjChar::vf211): one step towards the target every 100 ms.
    void Update();
    // sub_4B03F0 (navigator in eax): a moving owner stops (slot 300 with the move angle), the
    // target is dropped.
    void Stop(BOOL bStopMove);
    // sub_4B0350 (maximum in eax, navigator in ecx; target, minimum pushed): follows the target;
    // FALSE while the owner casts (+0xC44) or without the target.
    BOOL SetTarget(DWORD dwTargetID, WORD wMinRange, WORD wMaxRange);
    // sub_4B0B40 (navigator in eax, minimum in cx, maximum in dx)
    void SetRange(WORD wMinRange, WORD wMaxRange);

private:
    // sub_4B0450 (navigator in edi): the target forgets its chaser, the target ID 0.
    void ClearTarget();
    // sub_4B0B20 (navigator in eax): the target object exists.
    BOOL HasTarget();

public:
    CGObjChar*  m_pOwner;           // +04
    DWORD       m_dwTargetID;       // +08
    WORD        m_wMinRange;        // +0C
    WORD        m_wMaxRange;        // +0E
    BYTE        m_by10;             // +10 only reset
    BYTE        m_pad11[3];         // +11
    DWORD       m_dwLastUpdate;     // +14
    DWORD       m_dwChaserID;       // +18 the game ID of the character that follows this one
};

C_ASSERT(FIELD_OFFSET(CGCharAutoNavigator, m_pOwner) == (sizeof(void*) == 8 ? 8 : 0x04));

C_ASSERT(FIELD_OFFSET(CGCharAutoNavigator, m_wMinRange) == (sizeof(void*) == 8 ? 20 : 0x0C));

C_ASSERT(FIELD_OFFSET(CGCharAutoNavigator, m_dwChaserID) == (sizeof(void*) == 8 ? 32 : 0x18));

C_ASSERT(sizeof(CGCharAutoNavigator) == (sizeof(void*) == 8 ? 40 : 0x1C));
