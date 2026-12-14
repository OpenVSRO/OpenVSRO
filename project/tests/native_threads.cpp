#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <strsafe.h>
#include <algorithm>
#include "project/server_health.h"
#include "project/server_route_search.h"
#include "BSLib/thread/ThreadManager.h"
#include "BSLib/thread/Task.h"
#include "BSLib/thread/System.h"
#include "BSNet/SockSystem.h"
#include "BSLib/file/FileMem.h"
#include "BSLib/file/FileLegacy.h"
#include "BSLib/file/FileMM.h"
#include "BSLib/file/FileSystem.h"
#include "BSLib/DB/Database.h"
#include "BSLib/Util/Registry.h"
#include "BSLib/Util/StringCheck.h"
#include "BSLib/DB/ArgStack.h"
#include "BSLib/NewSchedule/ScheduleExecutor.h"
#include "BSLib/DB/DBQuery.h"
#include "BSNet/security/MD5.h"
#include "BSNet/security/BlowFish.h"
#include "ServerFramework/CertRecordCodec.h"
#include "ServerFramework/RuntimeReport.h"
#include "BSLib/RuntimeDiagnostics.h"
#include "BSLib/thread/ScriptState.h"
#include "ServerFramework/LocalJobMessage.h"
#include "project/captcha/Render.h"
#include "ThirdParty/zlib-1.1.4/zlib.h"
#include "BSNet/SessionEvent.h"
#include "ServerFramework/ServerProcessMain.h"
#include "BSLib/PointerTokenMap.h"
#include "ServerCommon/PartyInfo.h"
#include "ServerCommon/RefSkill.h"
#include "ServerCommon/GameWorldCommon.h"
#include "BSNet/ScheduledCallbacker.h"
#include "ServerCommon/ScheduleMessage.h"

// Test-only assertion sink. Production code still links BSDebug.cpp.
BOOL g_bBSDebugAsserted = FALSE;
BOOL BSAssertFail() { fputs("BSLib assertion failed\n", stderr); abort(); return FALSE; }
void NetEngineLog(DWORD, const char*, ...) {}

static void Require(bool value, const char* message)
{
    if (!value) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

static RuntimeDiagnostics::CrashFiles s_DiagnosticFiles;
static LONG CaptureDiagnostic(EXCEPTION_POINTERS* exception)
{
    return RuntimeDiagnostics::WriteCrash(exception, GetCurrentThreadId(), &s_DiagnosticFiles)
        ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}
static void RaiseDiagnosticException()
{
    __try { RaiseException(0xE0421880, 0, 0, NULL); }
    __except (CaptureDiagnostic(GetExceptionInformation())) { }
}

struct Payload
{
    HANDLE event;
    void* marker;
    void* received;
};

class Worker : public CSimpleThread
{
public:
    virtual void __stdcall Run(void* argument)
    {
        Payload* payload = static_cast<Payload*>(argument);
        payload->received = payload->marker;
        SetEvent(payload->event);
    }
};

struct TriggerReceiver
{
    DWORD_PTR value;
    int Receive(DWORD_PTR pointer, DWORD_PTR marker)
    {
        value = pointer;
        return marker == 7;
    }
};

struct CallbackBase1 { virtual ~CallbackBase1() {} int first; };
struct CallbackBase2 { virtual ~CallbackBase2() {} int second; };
struct NativeCallback : CallbackBase1, CallbackBase2
{
    NativeCallback() : calls(0) {}
    void Run() { ++calls; }
    int calls;
};

int main()
{
    {
        std::vector<ServerRouteSearch::Edge> edges;
        // Put the dense cross-links before the parent links: DFS can select loops here.
        for (int a = 0; a < 8; ++a)
            for (int g = 0; g < 8; ++g)
                edges.push_back(ServerRouteSearch::Edge((WORD)(100+a), (WORD)(200+g), 1000+a*8+g));
        for (int g = 0; g < 8; ++g)
            for (int other = 0; other < g; ++other)
                edges.push_back(ServerRouteSearch::Edge((WORD)(200+g), (WORD)(200+other), 2000+g*8+other));
        edges.push_back(ServerRouteSearch::Edge(2,6,62));
        edges.push_back(ServerRouteSearch::Edge(4,2,42));
        for (int i = 0; i < 8; ++i) {
            edges.push_back(ServerRouteSearch::Edge((WORD)(100+i),6,3000+i));
            edges.push_back(ServerRouteSearch::Edge((WORD)(200+i),6,4000+i));
        }
        for (int a = 0; a < 8; ++a) {
            std::map<WORD,DWORD> routes=ServerRouteSearch::FirstHops((WORD)(100+a),edges);
            Require(routes[2]==DWORD(3000+a),"every Agent reaches Global through Farm, not a mesh loop");
            Require(routes[4]==DWORD(3000+a),"Gateway return route uses the shortest parent path");
            Require(routes[200+a]==DWORD(1000+a*8+a),"direct GameServer routes remain direct");
            Require(routes.find(999)==routes.end(),"unreachable bodies have no fabricated route");
            Require(routes.find((WORD)(100+a))==routes.end(),"self is never a forwarding route");
        }
        std::reverse(edges.begin(),edges.end());
        for (int a = 0; a < 8; ++a)
            Require(ServerRouteSearch::FirstHops((WORD)(100+a),edges)[2]==DWORD(3000+a),
                    "Agent login route does not depend on certification edge order");
    }
    {
        ServerHealth::Snapshot status;ServerHealth::Read(&status);
        Require(status.status==ServerHealth::Loading&&!status.initialized,"opened process is not automatically ready");
        ServerHealth::Phase("Database","Connecting");ServerHealth::Database(true);
        ServerHealth::Read(&status);Require(status.status==ServerHealth::Loading&&status.database==2,"database connection alone is not full readiness");
        ServerHealth::ObserveLog("GlobalManager is initialized successfully");
        ServerHealth::Read(&status);Require(status.status==ServerHealth::Loading,"legacy success log does not bypass lifecycle completion");
        ServerHealth::Disconnected("Parent unavailable");ServerHealth::Complete();ServerHealth::Read(&status);
        Require(status.status==ServerHealth::Offline,"completed loading does not conceal a disconnected parent");
        ServerHealth::Reconnected();ServerHealth::Read(&status);Require(status.status==ServerHealth::Ready,"parent reconnect restores initialized service");
        ServerHealth::Fail("Database query","SQL query failed",true);ServerHealth::Complete();ServerHealth::Stop();ServerHealth::Read(&status);
        Require(status.status==ServerHealth::Error&&status.database==3&&!strcmp(status.phase,"Database query"),"failure survives completion and shutdown");
        ServerHealth::Fail("Shutdown","secondary failure");ServerHealth::Read(&status);
        Require(!strcmp(status.detail,"SQL query failed")&&status.failures==2,"first failure cause retained");
        printf("PASS: native health loading, database, offline, reconnect and sticky error lifecycle\n");
    }
    {
        for (int i = 0; i < 32; ++i)
        {
            CScriptState state;
            Require(state.m_pMainState != NULL, "Lua main interpreter initialized");
            Require(state.DoString("assert(math.floor(2.9) == 2)"), "Lua standard libraries initialized");
            Require(state.OpenLibState() && state.OpenLibState(), "temporary Lua interpreter can be replaced");
            state.Close(); state.Close();
            Require(state.m_pState == NULL && state.m_pMainState != NULL, "Lua close is idempotent and preserves main owner");
            Require(state.DoString("assert(1 + 1 == 2)"), "main Lua interpreter remains usable");
        }
        Require(&g_EventScriptState == &GetEventScriptState(), "event interpreter initializes on first use");
    }
    {
        RaiseDiagnosticException();
        FILE* file = NULL;
        fopen_s(&file, s_DiagnosticFiles.text, "rb");
        Require(file != NULL, "exception text report exists");
        char text[4096] = {0}; fread(text, 1, sizeof(text) - 1, file); fclose(file);
        Require(strstr(text, "ExceptionCode: 0xE0421880") && strstr(text, "DumpStatus: written"),
                "exception code and actual dump result recorded");
        fopen_s(&file, s_DiagnosticFiles.dump, "rb");
        Require(file != NULL, "exception dump exists");
        char signature[4]; size_t read = fread(signature, 1, sizeof(signature), file); fclose(file);
        Require(read == 4 && memcmp(signature, "MDMP", 4) == 0, "real Windows minidump signature");
        Require(DeleteFileA(s_DiagnosticFiles.text) && DeleteFileA(s_DiagnosticFiles.dump),
                "diagnostic fixture files removed");
    }
    {
        BYTE image[2048], second[2048], bits[1600];
        wchar_t text[] = L"ABC123", other[] = L"XYZ789";
        int size = RenderCaptcha(image, sizeof(image), 200, 64, text, 0, 0, 5, 0, 31, 0, 0);
        Require(size > 8 && size <= sizeof(image), "native captcha fits the existing packet");
        WORD header[4]; memcpy(header, image, sizeof(header));
        Require(header[0] == size - 8 && header[1] == sizeof(bits) && header[2] == 200 && header[3] == 64,
                "captcha header matches the client wire format");
        uLongf length = sizeof(bits);
        Require(uncompress(bits, &length, image + 8, header[0]) == Z_OK && length == sizeof(bits),
                "client zlib decoder accepts native captcha pixels");
        int changed = 0; for (int i = 0; i < sizeof(bits); ++i) if (bits[i] != 255) ++changed;
        Require(changed > 30, "captcha contains visible glyphs and interference lines");
        int secondSize = RenderCaptcha(second, sizeof(second), 200, 64, other, 0, 0, 5, 0, 31, 0, 0);
        Require(secondSize > 8 && (secondSize != size || memcmp(image, second, size)), "captcha depicts the supplied challenge");
        Require(RenderCaptcha(image, 8, 200, 64, text, 0, 0, 0, 0, 0, 0, 0) == 0,
                "captcha refuses an undersized output buffer");
        wchar_t empty[] = L"";
        int blankSize = RenderCaptcha(image, sizeof(image), 200, 64, empty, 0, 0, 0, 0, 0, 0, 0);
        Require(blankSize > 8, "zero-length configured challenge produces a valid image");
        memcpy(header, image, sizeof(header));
        length = sizeof(bits);
        Require(header[0] == blankSize - 8 &&
                uncompress(bits, &length, image + 8, header[0]) == Z_OK && length == sizeof(bits),
                "client decoder accepts the zero-length challenge packet");
        for (int i = 0; i < sizeof(bits); ++i)
            Require(bits[i] == 255, "zero-length challenge contains no glyphs or noise");
    }
    {
        CMsg message; message.Reset();
        void* expected = (void*)(sizeof(void*) == 8 ? UINT_PTR(0x123456789ABCULL) : UINT_PTR(0x12345678));
        WriteLocalJobPointer(&message, expected);
        Require(message.m_wWritePos - message.m_wReadPos == sizeof(void*), "local job pointer uses native width");
        void* actual = NULL; message >> actual;
        Require(actual == expected, "local job queue retains addresses above 4 GB");
    }
    {
        char folder[MAX_PATH], path[MAX_PATH];
        Require(GetTempPathA(MAX_PATH, folder) != 0, "report temporary directory");
        Require(GetTempFileNameA(folder, "ovr", 0, path) != 0, "report temporary file");
        strcpy_s(RuntimeReport::GetState().path, path);
        RuntimeReport::Write("test", "opcode=0x%04X bytes=%u", 0x6003, 12u);
        FILE* file = NULL;
        fopen_s(&file, path, "rb");
        Require(file != NULL, "report written without network or GUI");
        char text[512] = {0}; fread(text, 1, sizeof(text) - 1, file); fclose(file);
        Require(strstr(text, "[test] opcode=0x6003 bytes=12") != NULL,
                "report timestamp and formatted metadata retained");
        HANDLE handle = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        Require(handle != INVALID_HANDLE_VALUE, "report rotation fixture opened");
        SetFilePointer(handle, 16 * 1024 * 1024, NULL, FILE_BEGIN);
        Require(SetEndOfFile(handle) != 0, "report rotation threshold fixture");
        CloseHandle(handle);
        RuntimeReport::Write("test", "after rotation");
        char previous[MAX_PATH]; sprintf_s(previous, "%s.previous", path);
        Require(GetFileAttributesA(previous) != INVALID_FILE_ATTRIBUTES, "bounded report rotated");
        Require(DeleteFileA(path) && DeleteFileA(previous), "report fixture removed");
        RuntimeReport::GetState().path[0] = 0;
    }
    {
        NativeCallback receiver;
        CScheduledCallbacker<NativeCallback, DWORD> scheduler;
        scheduler.Register(10, &receiver, &NativeCallback::Run);
        scheduler.Tick(9);
        Require(receiver.calls == 0, "native member callback waits for its period");
        scheduler.Tick(3);
        scheduler.Tick(18);
        scheduler.Tick(1);
        Require(receiver.calls == 3, "multiple-inheritance member callback retains elapsed remainder");
        scheduler.Clear();
        scheduler.Tick(100);
        Require(receiver.calls == 3, "cleared member callbacks are not invoked");
    }
    {
        GameWorldContext source;
        const DWORD_PTR pointer = reinterpret_cast<DWORD_PTR>(&source);
        source.m_Place.dw00 = pointer;
        source.m_Place.dw04 = pointer;
        Require(source.m_dw08 == pointer && source.m_dw0C == pointer,
                "navigation context aliases preserve full native cell and mesh pointers");
        source.m_wWorldID = 2; source.m_wLayerID = 3; source.m_wRegionID = 0x1234;
        source.m_fX = 1.5f; source.m_fY = 2.5f; source.m_fZ = 3.5f;
        CMsg message;
        message.Reset();
        source.Write(&message);
        Require(message.GetPayloadSize() == 18, "world context wire format excludes navigation pointers");
        GameWorldContext decoded;
        decoded.Read(&message);
        Require(decoded.m_wWorldID == 2 && decoded.m_wLayerID == 3
                && decoded.m_wRegionID == 0x1234 && decoded.m_fX == 1.5f
                && decoded.m_fY == 2.5f && decoded.m_fZ == 3.5f
                && decoded.m_dw08 == 0 && decoded.m_dw0C == 0 && message.GetUnreadSize() == 0,
                "world context fixed-width wire round trip");
    }
    {
        RefSkill skill;
        DWORD value = 0x12345678;
        skill.ParamValueAt(RefSkill::PARAM_VALUE_FIRST) = &value;
        skill.ParamValueAt(RefSkill::PARAM_VALUE_FIRST + 4 * (RefSkill::PARAM_VALUE_COUNT - 1)) = &value;
        Require(skill.m_apParamValue[0] == &value
                && skill.m_apParamValue[RefSkill::PARAM_VALUE_COUNT - 1] == &value,
                "legacy skill parameter indices select full native pointers");
        sPartyMemberInfo source;
        source.m_dwID = 42;
        source.m_strName = "Player";
        source.m_strGuildName = "Guild";
        source.m_dwRefObjID = 100;
        source.m_bLevel = 110;
        source.m_bHPMP = 0x88;
        source.m_bPartyType = 3;
        source.m_dwX = 11; source.m_dwY = 22; source.m_dwZ = 33;
        source.m_dwAngle = 44;
        source.m_dwMastery1 = 55; source.m_dwMastery2 = 66;
        for (int dungeon = 0; dungeon < 2; ++dungeon)
        {
            source.m_wRegion = dungeon ? short(-1) : short(1);
            CMsg message;
            message.Reset();
            source.Write(&message, PARTY_MEMBER_ALL);
            Require(message.GetPayloadSize() == (dungeon ? 53 : 47),
                    "party member wire size remains independent of native string layout");
            sPartyMemberInfo decoded;
            Require(decoded.Read(&message) == PARTY_MEMBER_ALL
                    && decoded.m_strName == source.m_strName
                    && decoded.m_strGuildName == source.m_strGuildName
                    && decoded.m_dwID == 42 && decoded.m_dwX == 11 && decoded.m_dwY == 22
                    && decoded.m_dwZ == 33 && decoded.m_wRegion == source.m_wRegion
                    && decoded.m_dwMastery2 == 66 && message.GetUnreadSize() == 0,
                    "party member protocol round trip for world and dungeon positions");
        }
    }
    {
        CPointerTokenMap<int> contexts;
        int object;
        DWORD token = contexts.Register(&object);
        Require(token && contexts.Find(token) == &object && contexts.Register(&object) == token,
                "32-bit correlation token resolves native pointer");
        contexts.Remove(&object);
        Require(contexts.Find(token) == NULL, "released context rejected");
        DWORD replacement = contexts.Register(&object);
        Require(replacement != token && contexts.Find(token) == NULL
                && contexts.Find(replacement) == &object, "recycled address cannot revive stale token");
        Require(contexts.Take(replacement) == &object && contexts.Take(replacement) == NULL,
                "context consumed exactly once");
    }
    {
        CMsg message;
        message.Reset();
        message.SetOpcode(SESSION_EVENT_FILE_DONE);
        const DWORD_PTR pointer = reinterpret_cast<DWORD_PTR>(&message);
        WriteSessionEvent(&message, 42, pointer);
        DWORD session;
        message >> session;
        Require(session == 42 && ReadSessionEventContext(&message) == pointer,
                "file completion event retained native pointer");
        Require(message.GetPayloadSize() == sizeof(DWORD) + sizeof(DWORD_PTR),
                "file pointer event uses native context width");
        message.Reset();
        message.SetOpcode(SESSION_EVENT_FILE_PROGRESS);
        WriteSessionEvent(&message, 42, 123);
        message >> session;
        Require(ReadSessionEventContext(&message) == 123 && message.GetPayloadSize() == 8,
                "progress event retains fixed 32-bit fields");
        Require(FIELD_OFFSET(ServerFramework::CServerProcessBase, m_hTimer)
                == FIELD_OFFSET(ServerFramework::CServerProcessBase, m_aHandler)
                   + 0xFFFF * sizeof(ServerFramework::PFN_MSG_HANDLER),
                "process timer occupies reserved handler slot");
    }
    {
        CERT_SHARD shard = {0};
        shard.wID = 0x1234;
        shard.w548 = 2000;
        shard.wManagerID = 41;
        shard.pFarm = reinterpret_cast<CERT_FARM*>(&shard);
        shard.b556 = 7;
        shard.w557 = 1023;
        BYTE bytes[559];
        CertRecordCodec<CERT_SHARD>::Encode(bytes, shard);
        Require(bytes[0] == 0x34 && bytes[1] == 0x12 && bytes[556] == 7
                && bytes[557] == 0xFF && bytes[558] == 3, "shard fixed wire offsets retained");
        DWORD reserved;
        memcpy(&reserved, bytes + 552, sizeof(reserved));
        Require(reserved == 0, "shard native pointer excluded from wire");
        CERT_SHARD decoded;
        CertRecordCodec<CERT_SHARD>::Decode(decoded, bytes);
        Require(decoded.wID == shard.wID && decoded.w548 == 2000 && decoded.w557 == 1023
                && decoded.wManagerID == 41 && decoded.pFarm == NULL, "shard wire round trip");
        SERVER_BODY body = {0};
        body.wID = 42;
        body.wPort = 15880;
        body.nState = 6;
        body.pShard = &shard;
        BYTE bodyBytes[40];
        CertRecordCodec<SERVER_BODY>::Encode(bodyBytes, body);
        SERVER_BODY bodyDecoded;
        CertRecordCodec<SERVER_BODY>::Decode(bodyDecoded, bodyBytes);
        Require(bodyDecoded.wID == 42 && bodyDecoded.wPort == 15880 && bodyDecoded.nState == 6
                && !bodyDecoded.pModule && !bodyDecoded.pShard && !bodyDecoded.pMachine,
                "body fixed 40-byte wire round trip");
        CERT_FARM_CONTENT content = {3, 9, reinterpret_cast<CERT_FARM*>(&body)};
        BYTE contentBytes[6];
        CertRecordCodec<CERT_FARM_CONTENT>::Encode(contentBytes, content);
        CertRecordCodec<CERT_FARM_CONTENT>::Decode(content, contentBytes);
        Require(content.byFarmID == 3 && content.byContentID == 9 && !content.pFarm,
                "farm content fixed six-byte wire round trip");
    }
    {
        CMD5 digest;
        Require(digest.Compute("abc") && strcmp(digest.GetHexDigest(),
                "900150983cd24fb0d6963f7d28e17f72") == 0, "MD5 known digest retained");
        CBlowFish cipher;
        BYTE key[8] = {0};
        cipher.Initialize(key);
        DWORD left = 0, right = 0;
        cipher.EncryptBlock(&left, &right);
        Require(left == 0x4EF99745 && right == 0x6198DD78, "Blowfish known block retained");
        cipher.DecryptBlock(&left, &right);
        Require(left == 0 && right == 0, "Blowfish decrypt restored block");
        NewSchedule::sScheduleInfo info;
        info.strDefine.assign(256, 'd');
        info.strName.assign(256, 'n');
        info.dwScheduleID = 42;
        NewSchedule::ZeroScheduleStruct(info);
        Require(info.strDefine.empty() && info.strName.empty() && info.dwScheduleID == 0,
                "schedule reset preserves valid string objects");
        info.strName = "reused";
        Require(info.strName == "reused", "schedule strings reusable after reset");
        for (DWORD mode = 0; mode != 3; ++mode)
        {
            CMsg message;
            message.Reset();
            const DWORD group = 17, schedule = 23, begin = 1234, end = 5678;
            const BOOL operation = BOOL(mode);
            const std::string name(200, char('a' + mode));
            message.Write(group).Write(schedule).Write(begin).Write(end).Write(operation);
            message << name;
            Require(message.GetPayloadSize() == 222, "schedule notification uses fixed-width wire fields");
            Require(ReadScheduleNotification(&message, info) != FALSE,
                    "production schedule notification reader succeeds");
            Require(info.dwGroupID == group && info.dwScheduleID == schedule
                    && info.dwBegin == begin && info.dwEnd == end && info.bBegin == operation
                    && info.strDefine == name && info.strName == "reused",
                    "schedule reader preserves scalar fields and valid string ownership");
        }
        Require(ReadScheduleNotification(NULL, info) == FALSE,
                "missing schedule notification is rejected before dereference");
    }
    {
        CDBArgStack args(16);
        const char* label = "native";
        args.Push(DWORD(-7));
        args.PushDouble(1.25);
        args.PushInt64(0x100000002ULL);
        args.Push((DWORD_PTR)label);
        char formatted[128];
        Require(SUCCEEDED(StringCchVPrintfA(formatted, 128, "%s:%I64u:%g:%d", args.Args())),
                "database native argument formatting succeeded");
        Require(strcmp(formatted, "native:4294967298:1.25:-7") == 0,
                "database pointer, integer, float and signed argument slots retained");
        TriggerReceiver receiver;
        ServerFramework::CClassTrigger<TriggerReceiver> trigger(&receiver);
        trigger.m_pfnTrigger = &TriggerReceiver::Receive;
        trigger.m_pfnTrigger2 = &TriggerReceiver::Receive;
        Require(trigger.OnTrigger((DWORD_PTR)&args, 7) == 1 && receiver.value == (DWORD_PTR)&args,
                "native pointer passed through primary trigger");
        Require(trigger.OnTrigger2((DWORD_PTR)&args, 7) == 1 && receiver.value == (DWORD_PTR)&args,
                "native pointer passed through query trigger");
        Require(sizeof(((DB_PARAM*)0)->cbValue) == sizeof(SQLLEN), "native ODBC indicator storage");
    }
    {
        CIDPool ids;
        ids.m_dwGrowBy = 5;
        Require(ids.Alloc() == 1 && ids.Alloc() == 2, "32-bit IDs allocated in order");
        ids.Free(1);
        Require(ids.Alloc() == 3 && ids.Alloc() == 4 && ids.Alloc() == 5 && ids.Alloc() == 1,
                "released ID retained in FIFO order");
    }
    {
        CFileMem file;
        Require(file.Open("MemoryTest", 8, 1) == 0, "memory file opened");
        Require(file.Write(1, "ABCDEFGHxyz", 11) == 8, "memory write clamped to file size");
        Require(file.GetPosition(1) == 8, "writer context advanced");
        Require(file.AddUser(2) == 0, "independent reader context added");
        char bytes[9] = {0};
        Require(file.Read(2, bytes) == 8, "memory reader transferred full file");
        Require(memcmp(bytes, "ABCDEFGH", 8) == 0, "memory contents retained");
        Require(file.GetPosition(2) == 8 && file.Read(2, bytes) == 0, "reader reaches EOF");
        Require(file.GetMemory() != NULL, "native memory pointer retained");
        file.Close();
        Require(!file.IsOpen() && file.GetUserCount() == 0, "memory and contexts released");
    }
    {
        char directory[MAX_PATH], filename[MAX_PATH];
        Require(GetTempPathA(MAX_PATH, directory) != 0, "temporary directory found");
        Require(GetTempFileNameA(directory, "ovr", 0, filename) != 0, "test file created");
        CFileLegacy writer;
        Require(writer.Open(filename, 8, 1) == 0, "disk file opened");
        Require(writer.Write(1, "12345678", 8) == 8, "disk file written");
        writer.Close();
        CFileMM reader;
        Require(reader.Open(filename, 0, 2) == 0, "mapped file opened");
        char bytes[9] = {0};
        Require(reader.Read(2, bytes) == 8 && memcmp(bytes, "12345678", 8) == 0,
                "mapped file contents read");
        Require(reader.GetMemory() != NULL, "mapped native pointer retained");
        reader.Close();
        Require(DeleteFileA(filename) != FALSE, "temporary test file removed");
    }
    CCriticalSectionBS section;
    {
        CSingleLockBS first(&section, TRUE);
        Require(first.IsLocked() != FALSE, "critical section acquired");
        CSingleLockBS recursive(&section, TRUE);
        Require(recursive.IsLocked() != FALSE, "recursive critical section acquired");
    }
    CServiceObjectSock* unused = NULL;
    (void)unused;
    THREAD_DESC description;
    Require(!description.pOwner && !description.pJob && description.dw0C == DWORD(-1),
            "thread descriptor initialized");
    Payload payload;
    payload.event = CreateEventA(NULL, TRUE, FALSE, NULL);
    Require(payload.event != NULL, "event created");
    payload.marker = &description;
    payload.received = NULL;
    Worker worker;
    Require(worker.Create(&payload, 0, THREAD_PRIORITY_NORMAL) != FALSE, "thread created");
    Require(WaitForSingleObject(payload.event, 30) == WAIT_TIMEOUT, "thread starts suspended");
    Require(worker.Resume() != FALSE, "thread resumed");
    Require(WaitForSingleObject(payload.event, 5000) == WAIT_OBJECT_0, "thread ran");
    Require(worker.Close() != FALSE, "thread joined");
    Require(payload.received == payload.marker, "pointer retained at native width");
    Require(worker.m_hThread == NULL, "thread handle released");
    Require(worker.Close() == FALSE, "second close is harmless");
    CloseHandle(payload.event);
    printf("PASS: native %u-bit file, wire, skill, callback, thread and lock contracts\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
