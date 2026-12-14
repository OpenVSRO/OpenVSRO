#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <set>
#include "SR_GameServer/sSpot.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GParamKeeper.h"
#include "NavMesh_new/CNavTextReader.h"

// Test-only sinks; production builds retain their original assertion implementation.
BOOL BSAssertFail() { fputs("FAIL: production assertion\n", stderr); abort(); return FALSE; }
__declspec(noreturn) void BSAssertFailAndThrow() { fputs("FAIL: stream bounds assertion\n", stderr); abort(); }
void NetEngineLog(DWORD, const char*, ...) {}
void PoolObject_LogDoubleRelease(const char*) { fputs("FAIL: double spot release\n", stderr); abort(); }

static void Require(bool value, const char* message)
{
    if (!value) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

void TestNativeGameplay();

int main()
{
    TestNativeGameplay();
    {
        char text[] = "00000 0x00000000 \"CJ field\" \"c_dust_fld_01.ddj\" \"\"";
        CStringProcess line;
        line.m_pszLine = text;
        line.m_nLen = static_cast<int>(strlen(text));
        std::string token;
        Require(NavLine_ReadQuoted(&line, &token, NULL) && token == "CJ field", "navigation first quoted field");
        Require(NavLine_ReadQuoted(&line, &token, NULL) && token == "c_dust_fld_01.ddj", "navigation consecutive quoted field");
        Require(NavLine_ReadQuoted(&line, &token, NULL) && token.empty(), "navigation empty quoted field");
        Require(!NavLine_ReadQuoted(&line, &token, NULL), "navigation absent field rejected");
        char truncated[] = "\"unfinished";
        line.m_pszLine = truncated; line.m_nPos = 0; line.m_nLen = static_cast<int>(strlen(truncated));
        Require(!NavLine_ReadQuoted(&line, &token, NULL), "navigation missing closing quote rejected");
    }
    {
        DWORD_PTR first = 0x12345678, second = 0x12345679;
#ifdef _WIN64
        first = DWORD_PTR(0x100000000ui64 | 0x12345678);
        second = DWORD_PTR(0x200000000ui64 | 0x12345678);
#endif
        CParam* source = CParam::Create();
        CParam* linked = CParam::Create();
        source->Init(1, 0, 1000, 0, -1);
        linked->Init(2, 0, 1000, 0, -1);
        source->AddLink(linked, PARAM_CATEGORY_BASE);
        source->SetModifier(PARAM_CATEGORY_BASE, first, 10);
        source->SetModifier(PARAM_CATEGORY_BASE, second, 20);
        Require(source->GetValue() == 30 && linked->GetValue() == 30,
                "distinct native modifier keys retain both values and update links");
        Require(linked->GetBaseModifier(reinterpret_cast<DWORD_PTR>(source)) == 30,
                "linked modifier retains its full-width source pointer as a key");
        source->Remove(first);
        Require(source->GetValue() == 20 && linked->GetValue() == 20,
                "removing one native modifier leaves the other intact");
        source->Reset();
        linked->Reset();
        CParam::Destroy(&source);
        CParam::Destroy(&linked);
        Require(!source && !linked && CParam::s_Pool.m_nInUse == 0
                && CParamElementCategory::s_Pool.m_nInUse == 0,
                "character parameters and modifier categories return to their pools");
    }
    {
        STORAGE_UPDATE update;
        int item = 1, owner = 2;
        update.m_adwParam[0] = 0x11223344;
        update.m_adwParam[3] = 0x55667788;
        update.m_adwParam[4] = 0xABCDEF01;
        update.m_adwParam[5] = 0x23456789;
        update.SetLocalPointer(1, &item);
        update.SetLocalPointer(2, &owner);
        Require(update.GetLocalValue(1) == reinterpret_cast<DWORD_PTR>(&item)
                && update.GetLocalValue(2) == reinterpret_cast<DWORD_PTR>(&owner),
                "storage operation retains native item and owner context");
        Require(sizeof(update.m_adwParam) == 24 && update.m_adwParam[0] == 0x11223344
                && update.m_adwParam[3] == 0x55667788 && update.m_adwParam[4] == 0xABCDEF01
                && update.m_adwParam[5] == 0x23456789,
                "storage context does not widen or overwrite operation values");
        STORAGE_UPDATE copy(update);
        Require(copy.GetLocalValue(1) == reinterpret_cast<DWORD_PTR>(&item),
                "copied database job retains native storage context");
        copy.Reset();
        Require(copy.GetLocalValue(1) == 0 && copy.GetLocalValue(2) == 0,
                "reused storage operation clears native context");
        copy.m_adwParam[1] = 123;
        Require(copy.GetLocalValue(1) == 123, "scalar operation context remains available");
    }
    {
        CGameEventArg event;
        int first = 1, second = 2;
        event.WritePointer(&first);
        event.WriteDWORD(0x12345678);
        event.WriteBYTE(7);
        event.WritePointer(&second);
        int* decodedFirst = NULL;
        int* decodedSecond = NULL;
        DWORD number = 0;
        BYTE flag = 0;
        event.ReadPointer(decodedFirst);
        event.Read(&number, sizeof(number));
        event.Read(&flag, sizeof(flag));
        event.ReadPointer(decodedSecond);
        Require(decodedFirst == &first && decodedSecond == &second,
                "local event retains full-width pointers at unaligned positions");
        Require(number == 0x12345678 && flag == 7
                && event.m_dwSize == 2 * sizeof(void*) + 5,
                "local event scalar fields retain their fixed widths");
    }
    std::set<DWORD> seen;
    for (int i = 0; i < 1200; ++i)
    {
        sSpot* spot = sSpot::New();
        const DWORD token = spot->GetID();
        Require(token != 0 && seen.insert(token).second, "spot tokens never repeat after pool reuse");
        Require(spot->GetID() == token, "live spot token remains stable");
        spot->m_byKind = (i & 1) ? 2 : 1;
        spot->m_by28 = 7;
        spot->m_Place.wRegionID = 0x1234;
        spot->m_Place.x = 11.0f;
        spot->m_Place.y = -22.0f;
        spot->m_Place.z = 33.0f;
        spot->m_dwObjID = 0xABCDEF01;
        BYTE buffer[32] = {};
        CByteStream stream;
        stream.m_pBuffer = buffer;
        stream.m_nCapacity = sizeof(buffer);
        stream.m_nWritePos = stream.m_nReadPos = 0;
        stream.m_dw08 = 0;
        spot->WriteToStream(&stream);
        CMsg message;
        message.Reset();
        spot->WriteToMsg(&message);
        const int size = (i & 1) ? 24 : 20;
        Require(stream.m_nWritePos == size && message.GetPayloadSize() == size,
                "spot wire size remains fixed on both architectures");
        Require(memcmp(buffer, message.m_pData + MSG_HEADER_SIZE, size) == 0, "message and stream encoders agree");
        DWORD encodedToken;
        memcpy(&encodedToken, buffer, sizeof(encodedToken));
        Require(encodedToken == token, "wire carries the stable 32-bit token");
        int coordinates[3];
        memcpy(coordinates, buffer + 8, sizeof(coordinates));
        Require(coordinates[0] == 11 && coordinates[1] == -22 && coordinates[2] == 33,
                "native place encodes fixed-width coordinates");
        if (i & 1) spot->Release();
        else { sSpot::Delete(&spot); Require(spot == NULL, "delete clears the caller pointer"); }
    }
    Require(sSpot::s_Pool.m_nInUse == 0, "all spot instances return to the pool");
    printf("PASS: native %u-bit local events, storage context, spot tokens and fixed-width serialization\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
