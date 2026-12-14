#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/NewSchedule/ScheduleExecutor.h"

// GameScheduleExecutor.cpp: CGame_ScheduleExecutor (vftable 0xB07340, 1 slot, 0x18 bytes), the
// game server's schedule executor, the static object g_GameScheduleExecutor (0xD161F4). Its
// dynamic initializer is sub_674D70 (the base constructor sub_674CB0 with the object as a
// constant); the atexit destructor sub_975750 is ~CScheduleExecutor (DeleteAllJobs sub_975890).
// The slot and the job dispatch (0x676C90 .. 0x676E30) come with chunk 87.

class CMsg;

class CGame_ScheduleExecutor : public NewSchedule::CScheduleExecutor
{
public:
    // sub_674D70: the base, then the DWORD +0x14 is cleared.
    CGame_ScheduleExecutor() { m_dw14 = 0; }
    ~CGame_ScheduleExecutor();

    // CGame_ScheduleExecutor::vf00 (0x676C90): by info.bBegin 0 EndScheduleJob, 1
    // BeginScheduleJob, 2 UpdateScheduleJob (no message; another value asserts). The binary
    // returns the handler's eax (1 after the assert).
    virtual void Dispatch(NewSchedule::sScheduleInfo& info);                    // 0

    // sub_676CF0 (info in eax, executor in ebx, message pushed): a running copy of the
    // registered job of info.strDefine (slot 2) gets the info (slot 1) and the message (slot
    // 8), then AddJob (sub_975B10 = CScheduleExecutor::AddJob); a failed insert is only
    // logged. 0 (logged) without the registered job or the copy, else 1.
    BOOL BeginScheduleJob(NewSchedule::sScheduleInfo& info, CMsg* pMsg);        // 0x676CF0
    // sub_676DB0 (executor in ebx, info in edi, message pushed): the running job of the
    // schedule ID gets the message (slot 10), ends (EndJob) and is deleted by the executor.
    // 0 (logged) without the job, else 1.
    BOOL EndScheduleJob(NewSchedule::sScheduleInfo& info, CMsg* pMsg);          // 0x676DB0
    // sub_676E30 (info in esi; executor, message pushed): slot 9 of the running job with the
    // message and 0. 0 (logged) without the job, else 1.
    BOOL UpdateScheduleJob(NewSchedule::sScheduleInfo& info, CMsg* pMsg);       // 0x676E30

    // sub_676AA0 (__thiscall on the packet; the shard manager's 0x34FE, the jump sub_41B320):
    // the info is initialized with valid strings, then filled from the
    // packet: the DWORDs dwGroupID, dwScheduleID, dwBegin, dwEnd, bBegin (CMsg::Read, which
    // pops them from the end when the message reads backwards) and the string strDefine.
    // bBegin 0 EndScheduleJob, 1 BeginScheduleJob, 2 UpdateScheduleJob of
    // g_GameScheduleExecutor with the packet: their result; another value asserts: 1.
    static int OnMsg34FE(CMsg* pMsg);
    // sub_676490 (executor in esi; InitializeGame, after CreateJobList 0x9757C0): new
    // prototypes of the twenty game jobs (CGameSJ_SpecialGoodsSelling .. the eight battle arena
    // jobs .. CGmaeSJ_EUBusinessEventUpdate) go to RegisterJob; a failure is logged.
    void RegisterDefaultJobs();                                                 // 0x676490


public:
    DWORD   m_dw14;         // +14 0xD16208: EnableScheduleJobLogFatal (InitializeGame)
};

C_ASSERT(sizeof(CGame_ScheduleExecutor) == (sizeof(void*) == 8 ? 40 : 0x18));

extern CGame_ScheduleExecutor g_GameScheduleExecutor;

class CMsg;

// The level of the schedule log lines of the CGameSJ_* jobs: fatal (0x2000001) while the
// executor's m_dw14 (0xD16208) is 1, else 0 (inlined in every slot 5 / 7).
DWORD GameSJ_ScheduleLogLevel();
// The _LogSchedule of a job (inlined in the slots 5 / 7 of the CGameSJ_* jobs): "SR_GameServer",
// the server ID (-1 without the server body), the define, the schedule ID and "Start" / "End" by
// bBegin. The strings are built in the binary's order (state, define, module).
void GameSJ_LogSchedule(const NewSchedule::IScheduleJob* pJob);

// ---------------------------------------------------------------------------------------------
// IGame_ScheduleJob (vftable 0xB07310, 11 slots; ctor 0x674ED0, chunk 95): the base of the game
// server's schedule jobs. Slots 0 / 1 are IScheduleJob's, 2 .. 7 pure; 8 .. 10 are empty
// (nullsub_2 0x9371F0, ret 8). Slot 8 gets the start message of the shard manager.

class IGame_ScheduleJob : public NewSchedule::IScheduleJob
{
public:
    IGame_ScheduleJob();                                                        // 0x674ED0

    // 8: the start message of the job (NULL when there is none) and a second value. The base
    // does not set eax; 0 here.
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2)                           // 8
    {
        return 0;
    }
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2) {}                      // 9
    // 10: the end message of the job (the temple gates read their state from it). The base
    // does not set eax; 0 here.
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2)                             // 10
    {
        return 0;
    }

    // Append after slot 10 so game copies can be destroyed through their common type.
    virtual ~IGame_ScheduleJob() {}
};

// ---------------------------------------------------------------------------------------------
// CGameSJ_ChinsTomb (vftable 0xB07438, 11 slots, 0x74 bytes; ctor 0x675430, chunk 95): the
// schedule job of Chin's tomb. The start message carries its two WORDs.

class CGameSJ_ChinsTomb : public IGame_ScheduleJob
{
public:
    CGameSJ_ChinsTomb();                                                        // 0x675430

    // CGameSJ_ChinsTomb::vf02 (0x6754C0): a new job (operator new 0x74), kept in m_pInstance
    // (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance): the running
    // copy is deleted.
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x677CF0)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678210)
    // CGameSJ_ChinsTomb::vf08 (0x678590): the two WORDs of the message (CMsg::Read, which pops
    // them from the end when the message reads backwards); without a message the log
    // "ScheduleJob : Msg is NULL - Start(State) %s(Define)" with the code name of the info.
    // Returns the second read's / the log's al.
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8

public:
    WORD    m_w70;      // +70
    WORD    m_w72;      // +72
};

C_ASSERT(sizeof(CGameSJ_ChinsTomb) == (sizeof(void*) == 8 ? 144 : 0x74));

// ---------------------------------------------------------------------------------------------
// The two temple instances a gate job opens (+0x74 of the Selkis / Anubis jobs; the update
// message of state 2 reads them in the order world A, layer A, world B, layer B).
class CGameSJ_TempleOfAnubisAndIsisGate;

struct TEMPLE_GATE_WORLDS
{
    DWORD   dwWorldA;       // +00 (only the WORD is used)
    DWORD   dwWorldB;       // +04
    WORD    wLayerA;        // +08
    WORD    wLayerB;        // +0A

    // The body of sub_67A820 / sub_67B7E0 (one source, the slots 9 of state 2 of both jobs): the
    // notice 0x300C {WORD 0x0C18, BYTE byNotifyKind, BYTE byGateKind, the gate bytes of pStates
    // when given} is allocated first. Without the game world INS_TEMPLE_DEFAULT or its reference
    // nothing else happens (the notice is not released). Four gates: the enter / leave gates of
    // world A and of world B (GAME_POINT::ReadEnterGate / ReadLeaveGate of their world references)
    // between the template (layer 1) and the instance; the condition of every gate by byGateKind
    // (1 trader or thief, 2 hunter, 3 everybody; 0 asserts and ends). A missing gate parameter
    // asserts and ends. Then per instance (A, then B): its public instance must exist (asserted,
    // the end) and is bound to its layer (another result asserted); its world object (a
    // CDataDrivenGameWorld) gets the teleports "INS_TEMPLE_TELEPORT" of its two gates whose place
    // has a cell (the enter gate's one also joins the layer objects, AddLayerObject), then its
    // slot 47 (CheckWorldLayer) with the key when it runs on this server. For A this is skipped
    // when byGateKind is 0 (it cannot be here). Then "[%s] And [%s] Temple gate is now Opened!!"
    // with the code names of both world references at dwLogLevel and the notice to every game
    // world. The notice is released on every early return.
    void OpenGates(BYTE byGateKind, BYTE byNotifyKind, CGameSJ_TempleOfAnubisAndIsisGate* pStates,
                   DWORD dwLogLevel) const;
};

C_ASSERT(sizeof(TEMPLE_GATE_WORLDS) == 0x0C);

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfSelkisAndNeithGate (vftable 0xB07468, 11 slots, 0x88 bytes; ctor 0x675530
// __stdcall, chunk 95, with the define SCHEDULE_DEF_EGYPT_TEMPLE_OF_SELKIS_AND_NEITH): the
// schedule job of the gate of the temple of Selkis and Neith. The end message carries the two
// (world, layer) pairs of the temple instances, which are unbound when the job ends.

class CGameSJ_TempleOfSelkisAndNeithGate : public IGame_ScheduleJob
{
public:
    CGameSJ_TempleOfSelkisAndNeithGate();                                       // 0x675530 (chunk 95)

    // CGameSJ_TempleOfSelkisAndNeithGate::vf01 (0x67A580): the base's info, then the three
    // state bytes 0; TRUE.
    virtual BOOL SetScheduleInfo(const NewSchedule::sScheduleInfo& info);       // 1
    // CGameSJ_TempleOfSelkisAndNeithGate::vf02 (0x6755C0): a new job (operator new 0x88), kept
    // in m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_TempleOfSelkisAndNeithGate::vf05 (0x67A2F0): the start log line and the schedule
    // log (LogScheduleJob); TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_TempleOfSelkisAndNeithGate::vf07 (0x67A430): CloseGates, the end log line and the
    // schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // CGameSJ_TempleOfSelkisAndNeithGate::vf09 (0x67A5B0, chunk 96): the state BYTE m_by70
    // (CMsg::Read, which pops from the end when the message reads backwards); state 1 the bytes
    // m_by71 / m_by72 and NotifyTempleWorld, state 2 the worlds m_Gate and m_by73 and
    // OpenGates. Without a message "ScheduleJob : Msg is NULL - Update(State) %s(Define)".
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                        // 9
    // 0x67B5B0 (one folded body with CGameSJ_TempleOfAnubisAndIsisGate slot 10): a BYTE (not
    // kept), the worlds m_awWorld[0], m_awLayer[0], m_awWorld[1], m_awLayer[1] and the bytes
    // m_by71 and m_by73 (CMsg::Read, which pops them from the end when the message reads
    // backwards); without a message the log "ScheduleJob : Msg is NULL - End(State)
    // %s(Define)" with the define of the info. Returns the last read's / the log's al (1 here
    // after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

    // sub_67A700 (__stdcall job; vf09): when the game world INS_TEMPLE_DEFAULT exists and has
    // its reference, 0x300C {WORD 0x0C17, m_by71, m_by72} goes to its layer 1 (slot 25).
    void NotifyTempleWorld();
    // sub_67AFB0 (__thiscall; vf07): both (world, layer) pairs are unbound from the public
    // instance manager (the world reference is looked up first and not used), then "[%s]
    // Temple gate is now closed!!" with "Selkis And Neith".
    void CloseGates();
    // sub_67A820 (__thiscall; vf09 state 2, chunk 96): m_Gate.OpenGates with the notice
    // kind 2, no gate bytes, log level 0.
    void OpenGates();

public:
    BYTE    m_by70;         // +70 (0 by SetScheduleInfo; the update state)
    BYTE    m_by71;         // +71 (0 by SetScheduleInfo, from the end message)
    BYTE    m_by72;         // +72 (0 by SetScheduleInfo)
    BYTE    m_by73;         // +73 (from the end / update message: the gate condition kind)
    TEMPLE_GATE_WORLDS m_Gate;  // +74 the instances the update opens
    WORD    m_awWorld[2];   // +80 the temple instance worlds
    WORD    m_awLayer[2];   // +84 their layers
};

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfSelkisAndNeithGate, m_by70) == (sizeof(void*) == 8 ? 136 : 0x70));

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfSelkisAndNeithGate, m_awWorld) == (sizeof(void*) == 8 ? 152 : 0x80));

C_ASSERT(sizeof(CGameSJ_TempleOfSelkisAndNeithGate) == (sizeof(void*) == 8 ? 160 : 0x88));

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfAnubisAndIsisGate (vftable 0xB07498, 11 slots, 0x90 bytes; ctor 0x675630,
// chunk 95, define SCHEDULE_DEF_EGYPT_TEMPLE_OF_ANUBIS_AND_ISIS): the gate of the temple of
// Anubis and Isis. Its slot 10 is the folded body of CGameSJ_TempleOfSelkisAndNeithGate::
// OnEndMsg (0x67B5B0), so +0x70 .. +0x87 are laid out like there. Slots 2 / 5 and sub_67B6C0:
// chunk 87 (GameSJ_TempleOfAnubisAndIsisGate.cpp; slot 2 in GameSJ_TempleOfSelkisAndNeithGate.cpp
// by the address); the ctor and slots 7 / 9: chunk 95.

class CGameSJ_TempleOfAnubisAndIsisGate : public IGame_ScheduleJob
{
public:
    CGameSJ_TempleOfAnubisAndIsisGate();                                        // 0x675630 (chunk 95)

    // CGameSJ_TempleOfAnubisAndIsisGate::vf02 (0x6756C0): a new job (operator new 0x90), kept
    // in m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_TempleOfAnubisAndIsisGate::vf05 (0x67B140): the start log line and the schedule
    // log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x67B280, chunk 95)
    // CGameSJ_TempleOfAnubisAndIsisGate::vf09 (0x67B3D0, chunk 96): as the Selkis slot 9; state
    // 2 also reads the two rows of four gate bytes before OpenGates.
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                        // 9
    // 0x67B5B0: the body of CGameSJ_TempleOfSelkisAndNeithGate::OnEndMsg (one folded code).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

    // sub_67B6C0 (__stdcall job; the twin of CGameSJ_TempleOfSelkisAndNeithGate::
    // NotifyTempleWorld): when the game world INS_TEMPLE_DEFAULT exists and has its reference,
    // 0x300C {WORD 0x0C17, m_by71, m_by72} goes to its layer 1 (slot 25).
    void NotifyTempleWorld();                                                   // 0x67B6C0
    // sub_67BF90 (__thiscall; vf07, chunk 95): both (world, layer) pairs are unbound from the
    // public instance manager (the world reference is looked up first and not used), "[%s]
    // Temple gate is now closed!!" with "Anubis And Isis", then 0x300C {WORD 0x0C19, m_by71,
    // m_by73} to every game world. 0.
    int CloseGates();                                                           // 0x67BF90
    // 0x67C1A0 (IDA's CMsg::WriteBytes_wrap; job in eax, packet in ebx; sub_67B7E0): the two
    // rows of four gate bytes, byte by byte; nothing without a packet.
    void WriteGateStates(CMsg* pMsg);
    // sub_67B7E0 (__thiscall; vf09 state 2, chunk 96): m_Gate.OpenGates with the notice
    // kind 0, the gate bytes, the schedule log level.
    void OpenGates();

public:
    BYTE    m_by70;             // +70 the update state
    BYTE    m_by71;             // +71
    BYTE    m_by72;             // +72
    BYTE    m_by73;             // +73 the gate condition kind
    TEMPLE_GATE_WORLDS m_Gate;  // +74
    WORD    m_awWorld[2];       // +80
    WORD    m_awLayer[2];       // +84
    BYTE    m_abGate[2][4];     // +88
};

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfAnubisAndIsisGate, m_abGate) == (sizeof(void*) == 8 ? 160 : 0x88));

C_ASSERT(sizeof(CGameSJ_TempleOfAnubisAndIsisGate) == (sizeof(void*) == 8 ? 168 : 0x90));

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfHaroerisGate (vftable 0xB074C8, 11 slots, 0x88 bytes; ctor 0x675730, chunk
// 95, define SCHEDULE_DEF_EGYPT_TEMPLE_HAROERIS_AND_SETH): the gate of the temple of Haroeris and
// Seth. Slots 2 / 5 / 10 and sub_67C6E0: chunk 81 (GameSJ_TempleOfHaroerisGate.cpp, slot 2 in
// GameSJ_TempleOfSelkisAndNeithGate.cpp by the address); slots 7 / 9 chunks 95 / 111.

class CGameSJ_TempleOfHaroerisGate : public IGame_ScheduleJob
{
public:
    CGameSJ_TempleOfHaroerisGate();                                             // 0x675730 (chunk 95)

    // CGameSJ_TempleOfHaroerisGate::vf02 (0x6757C0): a new job (operator new 0x88), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_TempleOfHaroerisGate::vf05 (0x67C1E0): the start log line and the schedule log;
    // TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x67C320, chunk 95)
    // CGameSJ_TempleOfHaroerisGate::vf09 (0x67C470, chunk 111): the state BYTE m_by70
    // (CMsg::Read, which pops from the end when the message reads backwards); state 1 the bytes
    // m_by71 / m_by72 and NotifyTempleWorld, state 2 the world m_dwGateWorld, the layer
    // m_wGateLayer, the gate kind m_by73 and the two rows of four gate bytes m_abGate, then
    // OpenGates. Without a message "ScheduleJob : Msg is NULL - Update(State) %s(Define)".
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                        // 9

    // CGameSJ_TempleOfHaroerisGate::vf10 (0x67C610): a BYTE (not kept), the world m_wWorld,
    // the layer m_wLayer and the bytes m_by71 / m_by73 (CMsg::Read, which pops them from the end
    // when the message reads backwards); without a message the log "ScheduleJob : Msg is NULL -
    // End(State) %s(Define)" with the define of the info. Returns the last read's / the log's
    // al (1 here after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

    // sub_67C6E0 (__stdcall job): when the game world INS_TEMPLE_DEFAULT exists and has its
    // reference, 0x300C {WORD 0x0C17, m_by71, m_by72} goes to its layer 1 (slot 25).
    void NotifyTempleWorld();                                                   // 0x67C6E0
    // sub_67CF10 (__thiscall; vf07, chunk 95): the (world, layer) pair is unbound as in
    // CGameSJ_TempleOfAnubisAndIsisGate::CloseGates ("Haroeris"), then 0x300C {WORD 0x0C19,
    // m_by71, m_by73} to every game world. 0.
    int CloseGates();                                                           // 0x67CF10
    // 0x67D0C0 (IDA's CMsg::WriteBytes_wrap_2; job in eax, packet in ebx; sub_67C800): the two
    // rows of four gate bytes, byte by byte; nothing without a packet.
    void WriteGateStates(CMsg* pMsg);
    // sub_67C800 (__stdcall job; vf09 state 2, chunk 111): the one-instance twin of
    // TEMPLE_GATE_WORLDS::OpenGates. The notice 0x300C {WORD 0x0C18} is allocated first; without
    // the game world INS_TEMPLE_DEFAULT or its reference nothing else happens (the notice is
    // released here and on every early end below). The gate kind m_by73 sets the
    // condition of both gates: 1 trader or thief, 2 hunter, 3 everybody, but only when the
    // shard is a teenage one (sShardInfo::bTeenage 1; else asserted, the end); another kind
    // keeps the default. Kind 0 reads no gates; else the enter / leave gate of the world
    // reference of m_dwGateWorld between the template (layer 1) and the instance (a missing
    // parameter asserts, the end). The notice gets {BYTE 1, the kind, the gate bytes}. The
    // public instance (m_dwGateWorld, m_wGateLayer) must exist (asserted, the end) and is bound
    // to its layer (another result asserted); its world object (a CDataDrivenGameWorld) gets
    // the teleports "INS_TEMPLE_TELEPORT" of the gates whose place has a cell (kind 0: none;
    // the enter gate's one joins the layer objects), then its slot 47 with the key when it runs
    // on this server. On the layer of the world (none: straight to the log) the actors
    // "Temple_Of_Haroeris" (a WaveSpawner: one MOB_SD_HAROERIS at region -32754 (9919, 100,
    // 24), trigger "Temple_Of_Seth_Create_Msg") and "Temple_Of_Seth_Create_Msg" (a MsgSender:
    // 0x7CE6 {BYTE 1, WORD world, WORD layer} to the shard manager) are made (a missing one is
    // asserted, the end) and "Initialize" of "Temple_Of_Haroeris" is queued. Then "[%s]
    // Temple gate is now Opened!!" with the code name of the world reference at the schedule
    // log level and the notice to every game world.
    void OpenGates();                                                           // 0x67C800

public:
    BYTE    m_by70;             // +70 the update state
    BYTE    m_by71;             // +71 from the end / update message
    BYTE    m_by72;             // +72 from the update message
    BYTE    m_by73;             // +73 from the end / update message: the gate condition kind
    DWORD   m_dwGateWorld;      // +74 the instance the update opens (update message)
    WORD    m_wGateLayer;       // +78
    WORD    m_wWorld;           // +7A the temple instance (end message)

    WORD    m_wLayer;           // +7C
    BYTE    m_abGate[2][4];     // +7E
    BYTE    ab86[2];            // +86
};

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfHaroerisGate, m_dwGateWorld) == (sizeof(void*) == 8 ? 140 : 0x74));

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfHaroerisGate, m_wWorld) == (sizeof(void*) == 8 ? 146 : 0x7A));


C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfHaroerisGate, m_abGate) == (sizeof(void*) == 8 ? 150 : 0x7E));

C_ASSERT(sizeof(CGameSJ_TempleOfHaroerisGate) == (sizeof(void*) == 8 ? 160 : 0x88));

// ---------------------------------------------------------------------------------------------
// CGameSJ_Roc (vftable 0xB07408, 11 slots, 0x74 bytes; ctor 0x675300, chunk 110): the schedule
// job of the Roc top world. The start message carries the layer of the world.

class CGameSJ_Roc : public IGame_ScheduleJob
{
public:
    // CGameSJ_Roc::ctor (0x675300, __stdcall): the base, the vftable, the define
    // SCHEDULE_DEF_MEET_ROC.
    CGameSJ_Roc();                                                              // 0x675300

    // CGameSJ_Roc::vf02 (0x675390): a new job (operator new 0x74), kept in m_pInstance (NULL
    // when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_Roc::vf05 (0x679010): the Roc top world opens with the layer m_wLayer
    // (CManager_D6A9F8::Open; g_pRocTopManager asserted), then the start log line and the
    // schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_Roc::vf07 (0x679170): the Roc top world closes with the layer m_wLayer
    // (CManager_D6A9F8::Close; g_pRocTopManager asserted), then the end log line and the
    // schedule log.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // CGameSJ_Roc::vf08 (0x6792D0): the WORD m_wLayer of the message (CMsg::Read, which pops
    // it from the end when the message reads backwards); without a message the log
    // "ScheduleJob : Msg is NULL - Start(State) %s(Define)" with the define of the info.
    // Returns the read's / the log's al (1 here after the read).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8

public:
    WORD    m_wLayer;       // +70
};

C_ASSERT(sizeof(CGameSJ_Roc) == (sizeof(void*) == 8 ? 144 : 0x74));

// ---------------------------------------------------------------------------------------------
// CGameSJ_SiegeRequestPeriod (vftable 0xB07378, 11 slots, 0x90 bytes; ctor 0x675000 __stdcall,
// chunk 111, define SCHEDULE_DEF_SIEGE_REQUEST_PERIOD): the period in which guilds request a
// fortress siege. Slots 2 / 5 / 7 / 10: chunk 80. Slot 10 (0x6796A0) is one folded body with
// CGameSJ_SiegePeriod's slot 10, which lays out +0x70 .. +0x8F the same way.

class CGameSJ_SiegeRequestPeriod : public IGame_ScheduleJob
{
public:
    CGameSJ_SiegeRequestPeriod();                                   // 0x675000 (chunk 111)

    // CGameSJ_SiegeRequestPeriod::vf02 (0x675090): a new job (operator new 0x90), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_SiegeRequestPeriod::vf05 (0x679320): the shard info's bRequestPeriod set, 0x385F
    // {0x33} to every player of the game worlds (CSiegeFortressMgr::Broadcast), the start log
    // line and the schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_SiegeRequestPeriod::vf07 (0x6794C0): bRequestPeriod cleared, the two times of the
    // end message become the shard info's stPeriodBegin / stPeriodEnd, 0x385F {0x34} to every
    // player, the end log line and the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // 0x6796A0: the two SYSTEMTIMEs of the end message (CMsg::Read, which pops them from the end
    // when the message reads backwards: sub_5E2C20 / sub_403FB0); without a message the log
    // "ScheduleJob : Msg is NULL - End(State) %s(Define)" with the define of the info. Returns
    // the last read's / the log's al (1 here after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    SYSTEMTIME  m_stPeriodBegin;    // +70 from the end message
    SYSTEMTIME  m_stPeriodEnd;      // +80
};

C_ASSERT(FIELD_OFFSET(CGameSJ_SiegeRequestPeriod, m_stPeriodBegin) == (sizeof(void*) == 8 ? 136 : 0x70));

C_ASSERT(sizeof(CGameSJ_SiegeRequestPeriod) == (sizeof(void*) == 8 ? 168 : 0x90));

// ---------------------------------------------------------------------------------------------
// CGameSJ_SiegePeriod (vftable 0xB073A8, 11 slots, 0x90 bytes; ctor 0x675100 __stdcall, define
// SCHEDULE_DEF_SIEGE_PERIOD): the fortress war period. Slots 2 / 5 / 10: chunk 95 (10 is the
// folded body 0x6796A0 of CGameSJ_SiegeRequestPeriod::OnEndMsg); 7 / 9: chunk 109 (done).

class CGameSJ_SiegePeriod : public IGame_ScheduleJob
{
public:
    CGameSJ_SiegePeriod();                                                      // 0x675100

    // CGameSJ_SiegePeriod::vf02 (0x675190): a new job (operator new 0x90), kept in m_pInstance
    // (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_SiegePeriod::vf05 (0x679720): 0x385F {1} to every player of the game worlds
    // (CSiegeFortressMgr::Broadcast), the fortress manager's m_dw3C 0, the start log line and
    // the schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_SiegePeriod::vf07 (0x6798B0): 0x385F {6} to every player, CSiegeFortressMgr::
    // OnSiegeEnded with the times of the end message, the end log line and the schedule log.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // CGameSJ_SiegePeriod::vf09 (0x679A50): the kind byte of the message to every player;
    // kind 2 CSiegeFortressMgr::OnSiegeStarted.
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                        // 9
    // 0x6796A0: as CGameSJ_SiegeRequestPeriod::OnEndMsg.
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    SYSTEMTIME  m_stPeriodBegin;    // +70 from the end message
    SYSTEMTIME  m_stPeriodEnd;      // +80
};

C_ASSERT(FIELD_OFFSET(CGameSJ_SiegePeriod, m_stPeriodBegin) == (sizeof(void*) == 8 ? 136 : 0x70));

C_ASSERT(sizeof(CGameSJ_SiegePeriod) == (sizeof(void*) == 8 ? 168 : 0x90));

// ---------------------------------------------------------------------------------------------
// CGame_SiegeTaxPeriod (vftable 0xB073D8, 11 slots, 0x70 bytes; ctor 0x675200, chunk 111): the
// period in which the fortress owners collect taxes. Slots 2 / 5 / 7: chunk 87; 8 .. 10 are the
// base's.

class CGame_SiegeTaxPeriod : public IGame_ScheduleJob
{
public:
    CGame_SiegeTaxPeriod();                                                     // 0x675200 (chunk 111)

    // CGame_SiegeTaxPeriod::vf02 (0x675290): a new job (operator new 0x70), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGame_SiegeTaxPeriod::vf05 (0x679B00): the shard info's bTaxPeriod set, 0x385F {0x31}
    // to every player (CSiegeFortressMgr::Broadcast), the start log line and the schedule log;
    // TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGame_SiegeTaxPeriod::vf07 (0x679CA0): bTaxPeriod cleared, 0x385F {0x32} to every
    // player, the end log line and the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
};

C_ASSERT(sizeof(CGame_SiegeTaxPeriod) == (sizeof(void*) == 8 ? 136 : 0x70));

// ---------------------------------------------------------------------------------------------
// CGameSJ_FlagWorldParticipation (vftable 0xB074F8, 11 slots, 0x78 bytes; ctor 0x675830,
// chunk 95): the participation period of the flag world. Slots 2 / 8 / 10: chunk 87; 5 / 7:
// chunk 95.

class CGameSJ_FlagWorldParticipation : public IGame_ScheduleJob
{
public:
    CGameSJ_FlagWorldParticipation();                                           // 0x675830 (chunk 95)

    // CGameSJ_FlagWorldParticipation::vf02 (0x6758C0): a new job (operator new 0x78), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x678960, chunk 95)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678AC0, chunk 95)
    // CGameSJ_FlagWorldParticipation::vf08 (0x678C20): the BYTE m_by70 and the DWORD m_dw74 of
    // the message (CMsg::Read, which pops them from the end when the message reads backwards).
    // The message is not checked for NULL. Returns the second read's ax (1 here).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8
    // CGameSJ_FlagWorldParticipation::vf10 (0x678C70): the BYTE m_by70 of the message (not
    // checked for NULL). Returns the read's ax (1 here).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    BYTE    m_by70;         // +70 from the messages
    BYTE    ab71[3];        // +71
    DWORD   m_dw74;         // +74 from the start message
};

C_ASSERT(FIELD_OFFSET(CGameSJ_FlagWorldParticipation, m_dw74) == (sizeof(void*) == 8 ? 140 : 0x74));

C_ASSERT(sizeof(CGameSJ_FlagWorldParticipation) == (sizeof(void*) == 8 ? 144 : 0x78));

// ---------------------------------------------------------------------------------------------
// CGameSJ_FlagWorld (vftable 0xB07528, 11 slots, 0x74 bytes; ctor 0x675930, chunk 95): the
// flag world event itself. Slots 2 / 8 / 10 (one body): chunk 87; 5 / 7 / 9: chunk 95.

class CGameSJ_FlagWorld : public IGame_ScheduleJob
{
public:
    CGameSJ_FlagWorld();                                                        // 0x675930 (chunk 95)

    // CGameSJ_FlagWorld::vf02 (0x6759C0): a new job (operator new 0x74), kept in m_pInstance
    // (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x678CA0, chunk 95)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678DF0, chunk 95)
    // CGameSJ_FlagWorld::vf08 (0x678FC0, slots 8 and 10): the BYTE m_by70 of the message
    // (CMsg::Read, which pops it from the end when the message reads backwards); without a
    // message the log "ScheduleJob : Msg is NULL - Update(State) %s(Define)" with the define
    // of the info. Returns the read's / the log's al (1 here after the read).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                        // 9 (0x678F50, chunk 95)
    // 0x678FC0: the body of slot 8 (one code in the binary).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    BYTE    m_by70;         // +70 from the messages
};

C_ASSERT(sizeof(CGameSJ_FlagWorld) == (sizeof(void*) == 8 ? 144 : 0x74));

// ---------------------------------------------------------------------------------------------
// CGameSJ_SpecialGoodsSelling (vftable 0xB07348, 11 slots, 0x9C bytes; ctor 0x674DD0, chunk
// 111, define SCHEDULE_DEF_SPECIAL_GOODS_SELL): the sale of the special goods (the item mall
// goods that need the shard's sale flag, sShardInfo::b05). The sale starts 30 minutes after the
// begin of the period (slot 6) and ends with it. Slots 8 .. 10 are the base's.

class CGameSJ_SpecialGoodsSelling : public IGame_ScheduleJob
{
public:
    CGameSJ_SpecialGoodsSelling();                                              // 0x674DD0 (chunk 111)

    // CGameSJ_SpecialGoodsSelling::vf01 (0x67A260): the base's info, then m_dtSellBegin = the
    // local time of the begin of the period with 30 added to the minute (mktime normalises it),
    // m_bSelling 0; TRUE.
    virtual BOOL SetScheduleInfo(const NewSchedule::sScheduleInfo& info);       // 1
    // CGameSJ_SpecialGoodsSelling::vf02 (0x674E60): a new job (operator new 0x9C), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_SpecialGoodsSelling::vf05 (0x679E40): 0x300C {WORD 0x0C08} to every player of
    // the game worlds (CGameWorldMgr::Broadcast), the start log line and the schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    // CGameSJ_SpecialGoodsSelling::vf06 (0x679FD0): once now is past m_dtSellBegin (signed
    // compare of the times): m_bSelling 1, the shard's sale flag b05 1, 0x300C {WORD 0x0C09} to
    // every player and "Started Selling Special Goods". TRUE.
    virtual BOOL OnTick(CDateTime& now);                                        // 6
    // CGameSJ_SpecialGoodsSelling::vf07 (0x67A0A0): the sale flag 0 and "Finished Selling
    // Special Goods" (0x1000000), 0x300C {WORD 0x0C0A} to every player, the end log line and
    // the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7

public:
    CDateTime   m_dtSellBegin;  // +70
    BOOL        m_bSelling;     // +98
};

C_ASSERT(FIELD_OFFSET(CGameSJ_SpecialGoodsSelling, m_dtSellBegin) == (sizeof(void*) == 8 ? 136 : 0x70));
C_ASSERT(sizeof(CGameSJ_SpecialGoodsSelling) == (sizeof(void*) == 8 ? 184 : 0x9C));

// ---------------------------------------------------------------------------------------------
// CGameSJ_BattleArenaScheduleParticipation (vftable 0xB07558, 11 slots, 0x7C bytes; ctor
// 0x675B30 __stdcall, chunk 111): the participation period of a battle arena kind. Slots 2 / 3
// are pure; the concrete jobs CGame_BattleArenaRandom / Party / Guild / JobParticipation
// (chunk 111) only add slot 2 and their define. The shard manager's start message carries
// the kind and the values of the participation.

class CGameSJ_BattleArenaScheduleParticipation : public IGame_ScheduleJob
{
public:
    CGameSJ_BattleArenaScheduleParticipation();                                 // 0x675B30 (chunk 111)

    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_BattleArenaScheduleParticipation::vf05 (0x6774D0): the battle arena manager
    // (asserted) begins the participation of the kind m_byKind with m_dwValue / m_wValue
    // (CBattleArenaManager::BeginParticipation), the start log line and the schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_BattleArenaScheduleParticipation::vf07 (0x677640): the manager ends the
    // participation of the kind (OnParticipationEnded), the end log line and the schedule log.
    // The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // CGameSJ_BattleArenaScheduleParticipation::vf08 (0x6777B0): the BYTEs m_byType /
    // m_byKind, the DWORD m_dwValue and the WORD m_wValue of the message (CMsg::Read, which
    // pops them from the end when the message reads backwards). The message is not checked
    // for NULL. Returns the last read's ax (1 here).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8
    // CGameSJ_BattleArenaScheduleParticipation::vf09 (0x677830): the BYTEs m_byType / m_byKind
    // of the message (not checked for NULL), then the manager's "Let's participate" notice of
    // the kind (CBattleArenaManager::NotifyParticipate).
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                         // 9
    // 0x677B80 (one folded body with CGame_BattleArenaSchedule's slot 8): the BYTEs m_byType /
    // m_byKind of the message (not checked for NULL). Returns the read's al (1 here).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    BYTE    m_byType;       // +70 from the messages
    BYTE    m_byKind;       // +71 the arena kind (0 .. 3)
    BYTE    ab72[2];        // +72
    DWORD   m_dwValue;      // +74 from the start message (the manager's m_dw108)
    WORD    m_wValue;       // +78 (the manager's m_w10C)
    BYTE    ab7A[2];        // +7A
};

C_ASSERT(FIELD_OFFSET(CGameSJ_BattleArenaScheduleParticipation, m_byKind) == (sizeof(void*) == 8 ? 137 : 0x71));
C_ASSERT(FIELD_OFFSET(CGameSJ_BattleArenaScheduleParticipation, m_dwValue) == (sizeof(void*) == 8 ? 140 : 0x74));
C_ASSERT(sizeof(CGameSJ_BattleArenaScheduleParticipation) == (sizeof(void*) == 8 ? 152 : 0x7C));

// ---------------------------------------------------------------------------------------------
// The concrete battle arena jobs (chunk 111). Each one adds only its constructor (the base, the
// vftable, the define), slot 2 (a new job of its class, kept in m_pInstance, NULL when new
// fails; returns it) and slot 3 (0x675400, folded with SR_ShardManager's
// IShard_ScheduleJob::DeleteInstance). The members are the base's.

#define GAME_BATTLE_ARENA_JOB(Class, Base)                                                     \
class Class : public Base                                                                      \
{                                                                                              \
public:                                                                                        \
    Class();                                                                                   \
                                                                                               \
    virtual IScheduleJob* CreateInstance();                                     /* 2 */        \
    virtual void DeleteInstance()                                               /* 3 */        \
    {                                                                                          \
        NewSchedule::IScheduleJob* pInstance = m_pInstance;                                    \
        if (pInstance)                                                                         \
        {                                                                                      \
            delete static_cast<IGame_ScheduleJob*>(pInstance);                                 \
            m_pInstance = NULL;                                                                \
        }                                                                                      \
    }                                                                                          \
};                                                                                             \
C_ASSERT(sizeof(Class) == sizeof(Base))

// CGame_BattleArenaRandomParticipation (vftable 0xB075B8, 0x7C bytes; ctor 0x675A30, slot 2
// 0x675AC0, define SCHEDULE_DEF_BATTLE_ARENA_RANDOM_PARTICIPATION).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaRandomParticipation, CGameSJ_BattleArenaScheduleParticipation);
// CGame_BattleArenaPartyParticipation (vftable 0xB07618; ctor 0x675D90, slot 2 0x675E20,
// define SCHEDULE_DEF_BATTLE_ARENA_PARTY_PARTICIPATION).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaPartyParticipation, CGameSJ_BattleArenaScheduleParticipation);
// CGame_BattleArenaGuildParticipation (vftable 0xB07678; ctor 0x675F90, slot 2 0x676020,
// define SCHEDULE_DEF_BATTLE_ARENA_GUILD_PARTICIPATION).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaGuildParticipation, CGameSJ_BattleArenaScheduleParticipation);
// CGame_BattleArenaJobParticipation (vftable 0xB076D8; ctor 0x676190, slot 2 0x676220, define
// SCHEDULE_DEF_BATTLE_ARENA_JOB_PARTICIPATION).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaJobParticipation, CGameSJ_BattleArenaScheduleParticipation);

// ---------------------------------------------------------------------------------------------
// CGame_BattleArenaSchedule (vftable 0xB07588, 11 slots, 0x74 bytes; ctor 0x675CE0 __stdcall,
// chunk 111): the play period of a battle arena kind. Slots 2 / 3 are pure; CGame_BattleArena
// Random / Party / Guild / Job (chunk 111) add slot 2 and their define.

class CGame_BattleArenaSchedule : public IGame_ScheduleJob
{
public:
    CGame_BattleArenaSchedule();                                                // 0x675CE0 (chunk 111)

    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGame_BattleArenaSchedule::vf05 (0x6778A0): the manager's 5 minutes notice of the kind
    // m_byKind (CBattleArenaManager::Notify5MinutesLeft), the start log line and the schedule
    // log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGame_BattleArenaSchedule::vf07 (0x677A10): the manager closes the arenas of the kind
    // (CloseArenas), the end log line and the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // 0x677B80 (CGameSJ_BattleArenaScheduleParticipation::OnEndMsg's body): the BYTEs m_byType
    // / m_byKind of the message (not checked for NULL). Returns the read's al (1 here).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8
    // CGame_BattleArenaSchedule::vf09 (0x677BD0): the BYTEs m_byType / m_byKind of the message
    // (not checked for NULL); type 14: Notify1MinuteLeft of the kind, type 9: FinishArenas of
    // the kind, type 18: the manager's m_dw110 1 (each asserts the manager).
    virtual void OnUpdateMsg(CMsg* pMsg, DWORD dwArg2);                         // 9
    // CGame_BattleArenaSchedule::vf10 (0x677C80): the BYTEs m_byType / m_byKind of the message;
    // without a message the log "ScheduleJob : Msg is NULL - Update(State) %s(Define)" with
    // the define of the info. Returns the last read's / the log's al (1 here after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    BYTE    m_byType;       // +70 from the messages
    BYTE    m_byKind;       // +71 the arena kind (0 .. 3)
    BYTE    ab72[2];        // +72
};

C_ASSERT(FIELD_OFFSET(CGame_BattleArenaSchedule, m_byKind) == (sizeof(void*) == 8 ? 137 : 0x71));
C_ASSERT(sizeof(CGame_BattleArenaSchedule) == (sizeof(void*) == 8 ? 144 : 0x74));

// CGame_BattleArenaRandom (vftable 0xB075E8, 0x74 bytes; ctor 0x675BE0, slot 2 0x675C70, define
// SCHEDULE_DEF_BATTLE_ARENA_RANDOM).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaRandom, CGame_BattleArenaSchedule);
// CGame_BattleArenaParty (vftable 0xB07648; ctor 0x675E90, slot 2 0x675F20, define
// SCHEDULE_DEF_BATTLE_ARENA_PARTY).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaParty, CGame_BattleArenaSchedule);
// CGame_BattleArenaGuild (vftable 0xB076A8; ctor 0x676090, slot 2 0x676120, define
// SCHEDULE_DEF_BATTLE_ARENA_GUILD).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaGuild, CGame_BattleArenaSchedule);
// CGame_BattleArenaJob (vftable 0xB07708; ctor 0x676290, slot 2 0x676320, define
// SCHEDULE_DEF_BATTLE_ARENA_JOB).
GAME_BATTLE_ARENA_JOB(CGame_BattleArenaJob, CGame_BattleArenaSchedule);

// ---------------------------------------------------------------------------------------------
// CGmaeSJ_EUBusinessEventUpdate (the binary's spelling; vftable 0xB07738, 11 slots, 0x70
// bytes; ctor 0x676390, chunk 111, define SCHEDULE_DEF_EVENT_EUBUSINESS): the European
// business event. It sets the exp ratios g_fExpRatio / g_fExpRatio2 to 1.2 while it runs.
// Slots 8 .. 10 are the base's.

class CGmaeSJ_EUBusinessEventUpdate : public IGame_ScheduleJob
{
public:
    CGmaeSJ_EUBusinessEventUpdate();                                            // 0x676390 (chunk 111)

    // CGmaeSJ_EUBusinessEventUpdate::vf02 (0x676420): a new job (operator new 0x70), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete static_cast<IGame_ScheduleJob*>(pInstance);
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGmaeSJ_EUBusinessEventUpdate::vf05 (0x678600): both exp ratios 1.2, 0x300C {WORD
    // 0x0C0E} to every player of the game worlds, the start log line with the ratio and the
    // schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGmaeSJ_EUBusinessEventUpdate::vf07 (0x6787C0): both exp ratios 1.0, 0x300C {WORD
    // 0x0C0F} to every player, the end log line and the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
};

C_ASSERT(sizeof(CGmaeSJ_EUBusinessEventUpdate) == (sizeof(void*) == 8 ? 136 : 0x70));
