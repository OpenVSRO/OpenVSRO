#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory>
#ifndef BSLIB_POOLED_ALLOCATOR_DEFINED
#error Client records must use the production pooled allocator.
#endif
#include "SilkroadOnline/Client/client/ObjGeneralInfo.h"
#include "SilkroadOnline/Client/client/SLight.h"
#include "SilkroadOnline/Client/client/CRTDunBlock.h"
#include "GFXFileManager/JArchiveFm.h"
#include "project/compat/prim_file_header.h"
#include "project/compat/quest_counter_format.h"
#include "project/compat/client_message_dispatch.h"
#include "Common/Framework/LauncherHandle.h"
#include "SilkroadOnline/Client/client/CEERefObject.h"
#include "SilkroadOnline/Client/client/CEELinkedList.h"
#include "SilkroadOnline/Client/client/SIFTVariable.h"
#include "SilkroadOnline/Client/client/CEFRenderSystem.h"
#include "SilkroadOnline/Client/client/CEFElement.h"
#include "SilkroadOnline/Client/client/MsgStreamBuffer.h"
#include "SilkroadOnline/Client/client/SItemOperation.h"
#include "SilkroadOnline/Client/client/CEFEffect.h"
#include "SilkroadOnline/Client/client/CRStateMgr.h"
#include "SilkroadOnline/Client/client/IVertexBuffer.h"
#include "SilkroadOnline/Client/client/CDungeonObj.h"
#include "SilkroadOnline/Client/client/CRTMesh.h"
#include "SilkroadOnline/Client/client/CRTGeometry.h"
#include "SilkroadOnline/Client/client/SIFListItem.h"
#include "SilkroadOnline/Client/client/SGInterfaceValuePair.h"
#include "SilkroadOnline/Client/client/SStateHandlerSlot.h"
#include "SilkroadOnline/Client/client/SIFTextBoxLine.h"

#include "SilkroadOnline/Client/client/SMsgMap.h"
#include "SilkroadOnline/Client/client/SGWndRuntimeClass.h"
#include "SilkroadOnline/Client/client/CRuntimeClassRegistry.h"
#include "SilkroadOnline/Client/client/CGFXMainFrame.h"
#include "SilkroadOnline/Client/client/CIFTSection.h"
#include "SilkroadOnline/Client/client/IIndexBuffer.h"
#include "SilkroadOnline/Client/client/IVBDynamic.h"
#include "SilkroadOnline/Client/client/CVBDynamic.h"
#include "SilkroadOnline/Client/client/CIBDynamic.h"
#include "SilkroadOnline/Client/client/STextureCacheEntry.h"
#include "SilkroadOnline/Client/client/CTextureCache.h"
#include "SilkroadOnline/Client/client/CTextureLoadingManager.h"
#include "SilkroadOnline/Client/client/SEFResourceCaches.h"
#include "SilkroadOnline/Client/client/SEFControllerRegistry.h"
#include "SilkroadOnline/Client/client/ClientMsg.h"
#include "SilkroadOnline/Client/client/CGlobalDataManager.h"
#include "SilkroadOnline/Client/client/CGlobalObj.h"
#include "SilkroadOnline/Client/client/CIEntity.h"
#include "SilkroadOnline/Client/client/CharacterVisualChange.h"
#include "SilkroadOnline/Client/client/CRTBranch.h"
#include "SilkroadOnline/Client/client/CPrimBranch.h"
#include "SilkroadOnline/Client/client/SSiegeItemForgeRecord.h"
#include "SilkroadOnline/Client/client/IInterfaceControl.h"
#include "SilkroadOnline/Client/client/CObjChild.h"
#include "gfx/gfxmainframe/ETime.h"

#include "SilkroadOnline/Client/client/CGFontTexture.h"
#include "SilkroadOnline/Client/client/CNGFontTexture.h"
#include "SilkroadOnline/Client/client/CTextBoard.h"
#include "SilkroadOnline/Client/client/CNIFTextBoard.h"
#include "SilkroadOnline/Client/client/CNGFontCharManager.h"
#include "SilkroadOnline/Client/client/CGFontCharManager.h"
#include "SilkroadOnline/Client/client/STextureLoadRequest.h"

#include "SilkroadOnline/Client/client/IModData.h"
#include "SilkroadOnline/Client/client/CRTMod.h"
#include "SilkroadOnline/Client/client/CRTSocket.h"
#include "SilkroadOnline/Client/client/CTextureRuntime.h"
#include "SilkroadOnline/Client/client/SEESourceRecord.h"
#include "SilkroadOnline/Client/client/SHostileGuildInfo.h"
#include "SilkroadOnline/Client/client/SHostileGuildWar.h"
#include "SilkroadOnline/Client/client/SPartyMember.h"
#include "SilkroadOnline/Client/client/SPartyInfo.h"
#include "SilkroadOnline/Client/client/CPartyRegData.h"
#include "SilkroadOnline/Client/client/CPartyRegDataMgr.h"
#include "SilkroadOnline/Client/client/SMentorRegPacket.h"
#include "SilkroadOnline/Client/client/SMentorRegEntry.h"
#include "SilkroadOnline/Client/client/CIFTDocument.h"
#include "SilkroadOnline/Client/client/SClientSettings.h"
#include "SilkroadOnline/Client/client/CFTPRuntimeTexture.h"
#include "SilkroadOnline/Client/client/SGuildRecord.h"
#include "SilkroadOnline/Client/client/CGuildManager.h"
#include "SilkroadOnline/Client/client/AsyncRequestQueue.h"

#include "SilkroadOnline/Client/client/CProcess.h"
#include "SilkroadOnline/Client/client/CMsgHooker.h"
#include "SilkroadOnline/Client/client/CControler.h"
#include "SilkroadOnline/Client/client/CRTSkeleton.h"
#include "SilkroadOnline/Client/client/CModDataSet.h"
#include "SilkroadOnline/Client/client/CModPalette.h"
#include "SilkroadOnline/Client/client/CRTModPalette.h"
#include "SilkroadOnline/Client/client/D3DDeviceCombo.h"
#include "SilkroadOnline/Client/client/D3DDeviceInfo.h"
#include "SilkroadOnline/Client/client/D3DAdapterInfo.h"

const char* MsgStreamCurrentProcessName() { return "client_record_tests"; }
void BSDebugOutput(const char*, ...) {}

bool BSAssertDialog(int, const char*, const char*, ...)
{
    fputs("FAIL: production engine-pool assertion\n", stderr);
    abort();
    return false; // VC2005 does not infer the CRT abort path as non-returning here.
}

static void Require(bool condition, const char* message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

static void CheckRecord(size_t length)
{
    ObjGeneralInfo source;
    source.packedType = 0x00031234;
    source.name.assign(length, 'R');
    source.fieldA = -17;
    source.fieldB = 0x12345678;

    // Exercise the real archive's buffer without opening a game resource file.
    CJArchiveFm archive;
    archive.m_bWrite = true;
    archive.m_pCur = archive.m_abBuffer;
    Require(source.Write(&archive) == 1, "production record writer");
    const size_t bytes = archive.m_pCur - archive.m_abBuffer;
    Require(bytes == 16 + length, "record file size is independent of native pointers");

    unsigned type = 0, storedLength = 0;
    int fieldA = 0, fieldB = 0;
    memcpy(&type, archive.m_abBuffer, 4);
    memcpy(&storedLength, archive.m_abBuffer + 4, 4);
    memcpy(&fieldA, archive.m_abBuffer + 8 + length, 4);
    memcpy(&fieldB, archive.m_abBuffer + 12 + length, 4);
    Require(type == source.packedType && storedLength == length &&
            fieldA == source.fieldA && fieldB == source.fieldB,
            "resource scalar fields keep their original four-byte encoding");
    Require(memcmp(archive.m_abBuffer + 8, source.name.c_str(), length) == 0,
            "resource name has no serialized native allocator or pointer");

    archive.m_bWrite = false;
    archive.m_pEnd = archive.m_pCur;
    archive.m_pCur = archive.m_abBuffer;
    ObjGeneralInfo restored;
    Require(restored.Read(&archive) == 1, "production record reader");
    Require(restored.name == source.name && restored.packedType == source.packedType &&
            restored.fieldA == source.fieldA && restored.fieldB == source.fieldB,
            "resource record round trip");
    Require(archive.m_pCur == archive.m_pEnd, "reader consumes exactly one record");
}

struct EffectReference : public CEERefObject
{
    EffectReference() : calls(0) {}
    virtual void OnRetirementReady() { ++calls; }
    unsigned calls;
};

struct EffectNode
{
    EffectNode* previous;
    EffectNode* next;
};

static void CheckEffectState()
{
    EffectReference ready;
    Require(ready.m_referenceCount == 0 && !ready.m_retirementRequested &&
            !ready.m_retirementDispatched, "effect reference initializes native state");
    Require(ready.RequestRetirement() == 1 && ready.calls == 1 &&
            ready.m_retirementRequested && ready.m_retirementDispatched,
            "unreferenced effect dispatches the production retirement hook");
    EffectReference held;
    held.m_referenceCount = 2;
    held.RequestRetirement();
    Require(held.calls == 0 && held.m_retirementRequested && !held.m_retirementDispatched,
            "referenced effect defers retirement");
    held.m_referenceCount = 0;
    held.RequestRetirement();
    Require(held.calls == 1 && held.m_retirementDispatched, "effect dispatches after references are released");

    CEELinkedList<EffectNode> list(&EffectNode::previous, &EffectNode::next);
    EffectNode first = {}, second = {}, middle = {};
    list.Append(&first);
    list.Append(&second);
    list.InsertBefore(&middle, &second);
    Require(list.GetCount() == 3 && list.GetHead() == &first && list.GetTail() == &second &&
            list.GetNext(&first) == &middle && list.GetPrev(&second) == &middle,
            "effect list retains native links and pointer-to-member selectors");
    Require(list.Remove(&middle) == &second && list.GetCount() == 2 &&
            list.GetNext(&first) == &second && list.GetPrev(&second) == &first,
            "effect list removes an interior node without corrupting its neighbors");
    Require(list.PopFront() == &first && !first.previous && !first.next &&
            list.GetHead() == &second && !second.previous,
            "effect list pops and clears native node links");
    Require(list.PopFront() == &second && !list.GetTail() && !list.PopFront(),
            "effect list handles the last node and empty state");
    list.Clear();
    Require(list.GetCount() == 0 && !list.GetHead() && !list.GetTail(), "effect list clears its native endpoints");
}

struct MessageLeft { virtual ~MessageLeft() {} int left; };
struct MessageRight {
    virtual ~MessageRight() {}
    int right;
    int ReadValue() { return right; }
    UINT_PTR firstArgument;
    UINT_PTR secondArgument;
    int CaptureArguments(UINT_PTR first, UINT_PTR second)
    {
        firstArgument = first;
        secondArgument = second;
        return 1;
    }
};
struct MessageDerived : MessageLeft, MessageRight {};

static void CheckMessageHandler()
{
    MessageDerived object;
    object.right = 0x12345678;
    typedef int (MessageDerived::*Member)();
    Member member = static_cast<Member>(&MessageRight::ReadValue);
    SMsgMapHandler handler = MsgMapHandlerFromPointer(member);
    Require(handler.nThisAdjust == reinterpret_cast<BYTE*>(static_cast<MessageRight*>(&object)) -
            reinterpret_cast<BYTE*>(&object), "message handler retains the multiple-inheritance this adjustment");
    typedef int (__thiscall *Invoke)(void*);
    Require(reinterpret_cast<Invoke>(handler.pfn)(reinterpret_cast<BYTE*>(&object) + handler.nThisAdjust)
            == object.right, "production message encoder preserves the complete native callback address");
    SMsgMapHandler direct = MsgMapHandlerFromPointer(&MessageRight::ReadValue);
    Require(direct.nThisAdjust == 0 && reinterpret_cast<Invoke>(direct.pfn)(static_cast<MessageRight*>(&object))
            == object.right, "single-inheritance callbacks retain a zero adjustment");
    UINT_PTR address = 0x56789ABC;
#ifdef _WIN64
    address |= 0x1234000000000000ui64;
#endif
    typedef int (MessageDerived::*ArgumentMember)(UINT_PTR, UINT_PTR);
    ArgumentMember capture = static_cast<ArgumentMember>(&MessageRight::CaptureArguments);
    SMsgMapEntry entry = {};
    entry.nSig = MSGSIG_V_WPARAM_LPARAM;
    entry.handler = MsgMapHandlerFromPointer(capture);
    MSG message = {};
    message.wParam = address;
    message.lParam = static_cast<LPARAM>(address + 8);
    Require(DispatchNativeClientMessage(&object, 0, &entry, &message) == 1
            && object.firstArgument == address && object.secondArgument == address + 8,
            "production dispatcher retains native WPARAM/LPARAM and the this adjustment");
    entry.nSig = MSGSIG_I_MESSAGE_HWND;
    message.message = 0x1234;
    message.hwnd = reinterpret_cast<HWND>(address);
    Require(DispatchNativeClientMessage(&object, 0, &entry, &message) == 1
            && object.firstArgument == 0x1234 && object.secondArgument == address,
            "production dispatcher retains native window handles");
    const UINT_PTR notification[] = { address, address + 16 };
    entry.nCode = 2;
    entry.nCommand = 1;
    Require(DispatchNativeClientMessage(&object, 0, &entry,
                reinterpret_cast<const MSG*>(notification)) == 1
            && object.firstArgument == address + 16 && object.secondArgument == address,
            "scrollbar notifications preserve both native pointers");
}

extern "C" int TestVorbisRounding(void);

int main()
{
    const DWORD counters[] = {12, 345, 0xFFFFFFFF};
    wchar_t objective[64] = {};
    Require(FormatQuestCounters(objective, 64, L"%u/%u (%d)", counters, 3) > 0
            && wcscmp(objective, L"12/345 (-1)") == 0,
            "quest text expands consecutive DWORD counters using native varargs slots");
    DWORD_PTR address = 0x56789ABC;
#ifdef _WIN64
    address |= 0x1234000000000000ui64;
#endif
    SGInterfaceValuePair queued = {123, static_cast<INT_PTR>(address)};
    Require(queued.nFirst == 123 && static_cast<DWORD_PTR>(queued.nSecond) == address,
            "queued UI actions retain native item addresses and fixed-width action IDs");
    SStateHandlerSlot state = {};
    state.byState = 10;
    state.nParam = static_cast<INT_PTR>(address);
    state.dwData0C = 200;
    state.nTimer = -1;
    SStateHandlerSlot copiedState = state;
    Require(copiedState.byState == 10 && copiedState.nParam == static_cast<INT_PTR>(address)
            && copiedState.dwData0C == 200 && copiedState.nTimer == -1,
            "character state slots retain native animation handles beside scalar state and timers");
    SIFListItem row;
    row.dwData = address;
    row.dwColor = 0xAABBCCDD;
    SIFListItem copiedRow = row;
    Require(copiedRow.dwData == address && copiedRow.dwColor == 0xAABBCCDD,
            "list rows copy native data addresses without changing color fields");
    SIFTextBoxLine dialogLine;
    dialogLine.strText.assign(L"Quest option");
    dialogLine.dwData = address;
    dialogLine.dwColor = 0xAABBCCDD;
    dialogLine.dw30 = address + 8;
    SIFTextBoxLine copiedDialog = dialogLine;
    Require(copiedDialog.dwData == address && copiedDialog.dw30 == address + 8
            && copiedDialog.dwColor == 0xAABBCCDD && copiedDialog.strText == L"Quest option",
            "NPC dialog lines retain native option and font addresses with their text and color");
    SCRTGeometryCacheElem cache;
    cache.valuesA[7] = address;
    cache.valuesB[7] = address + 8;
    Require(cache.valuesA.find(7)->second == address
            && cache.valuesB.find(7)->second == address + 8,
            "geometry caches retain independent native animation and modifier addresses");
    CheckMessageHandler();
    Require(TestVorbisRounding() != 0, "Vorbis conversion preserves nearest-even rounding for positive and negative samples");
    {
        const char* headers[] = { "JMXVBMT 0102", "JMXVBMS 0110", "JMXVBSK 0101", "JMXVBAN 0102" };
        for (DWORD format = 0; format < 4; ++format)
        {
            CJArchiveFm archive;
            memcpy(archive.m_abBuffer, headers[format], 12);
            archive.m_pCur = archive.m_abBuffer;
            archive.m_pEnd = archive.m_abBuffer + 12;
            Require(ReadPrimFileHeader(&archive, format) && archive.m_pCur == archive.m_pEnd,
                    "primitive header reads exactly 12 bytes through the real native archive");
            archive.m_abBuffer[11] ^= 1;
            archive.m_pCur = archive.m_abBuffer;
            Require(!ReadPrimFileHeader(&archive, format), "primitive header rejects an incompatible resource version");
        }
    }
    {
        IModData source, restored;
        source.m_header = 0x12345678;
        source.m_value = 1.5f;
        source.m_word1 = 1; source.m_word2 = 2; source.m_word3 = 3;
        source.m_word4 = 4; source.m_word5 = 0x88776655;
        source.m_byte1 = 0x11; source.m_byte2 = 0x22;
        source.m_byte3 = 0x33; source.m_byte4 = 0x44;
        CJArchiveFm archive;
        archive.m_bWrite = true;
        archive.m_pCur = archive.m_abBuffer;
        source.Serialize(&archive);
        const BYTE expected[] = {
            0x78,0x56,0x34,0x12, 0,0,0xC0,0x3F,
            1,0,0,0, 2,0,0,0, 3,0,0,0, 4,0,0,0,
            0x55,0x66,0x77,0x88, 0x11,0x22,0x33,0x44
        };
        Require(archive.m_pCur - archive.m_abBuffer == sizeof(expected) &&
                memcmp(archive.m_abBuffer, expected, sizeof(expected)) == 0,
                "modifier uses the real native archive and retains its exact 32-byte file encoding");
        archive.m_bWrite = false;
        archive.m_pEnd = archive.m_pCur;
        archive.m_pCur = archive.m_abBuffer;
        archive.ReadValue(restored.m_header);
        restored.DeserializePayload(&archive);
        Require(restored.m_header == source.m_header && restored.m_value == 1.5f &&
                restored.m_word1 == 1 && restored.m_word5 == source.m_word5 &&
                restored.m_byte1 == 0x11 && restored.m_byte4 == 0x44 &&
                archive.m_pCur == archive.m_pEnd, "modifier production reader consumes exactly one resource record");
    }

    {
        CObj object;
        Require(object.GetClassMetadataValue() == NULL && object.IsExactKindOf(&g_CObjRuntimeClass),
                "production metadata accessor returns the native root link");
        SGWndRuntimeClass derived("NativeMetadataTest", &g_CObjRuntimeClass, sizeof(CObj), 0);
        Require(derived.pParent == &g_CObjRuntimeClass &&
                SGWndRuntimeClass::IsDerivedFrom(&derived, &g_CObjRuntimeClass) &&
                g_RuntimeClassRegistry.FindClass(LString("NativeMetadataTest")) == &derived,
                "production registry preserves complete native parent and lookup pointers");
    }
    {
        BYTE payload[9001], restored[9001];
        for (unsigned i = 0; i < sizeof(payload); ++i) payload[i] = BYTE(i * 37);
        CMsgStreamBuffer stream;
        stream.BeginWrite();
        stream.WriteBytes(payload, sizeof(payload));
        Require(stream.m_nWritten == sizeof(payload), "message stream grows across three native nodes");
        stream.BeginRead();
        Require(stream.ReadBytes(restored, sizeof(restored)) == sizeof(restored) &&
                memcmp(payload, restored, sizeof(payload)) == 0, "message stream preserves cross-node bytes");
        CMsgStreamBuffer borrowed(0x7034, payload, sizeof(payload), 0);
        CMsgStreamBuffer copied(0x7034, payload, sizeof(payload), 1);
        payload[0] ^= 0xFF;
        borrowed.ReadBytes(restored, sizeof(restored));
        Require(restored[0] == payload[0], "borrowed message nodes retain the native source pointer");
        copied.ReadBytes(restored, sizeof(restored));
        Require(restored[0] == BYTE(payload[0] ^ 0xFF), "copied message nodes own independent bytes");
    }
    {
        SItemOperation operation;
        operation.byOperation = 0x10;
        operation.dwCosId = 0x78563412;
        operation.bySlotFrom = 13;
        operation.bySlotTo = 14;
        operation.wQuantity = 0x1234;
        CMsgStreamBuffer stream;
        stream.BeginWrite();
        operation.Serialize(&stream, 0);
        const BYTE expected[] = {0x10,0x12,0x34,0x56,0x78,13,14,0x34,0x12};
        Require(stream.m_nWritten == sizeof(expected) &&
                memcmp(stream.m_pHead->pData, expected, sizeof(expected)) == 0,
                "COS item move retains its exact nine-byte network representation");
        stream.BeginRead();
        SItemOperation decoded;
        decoded.Read(&stream, 1);
        Require(decoded.byOperation == operation.byOperation && decoded.dwCosId == operation.dwCosId &&
                decoded.bySlotFrom == 13 && decoded.bySlotTo == 14 && decoded.wQuantity == 0x1234 &&
                stream.m_nRead == stream.m_nWritten, "production item-move serializer and reader agree");
    }
    CheckEffectState();
    const UINT_PTR handleValue = sizeof(void*) == 8
        ? static_cast<UINT_PTR>(0x1234567887654321ui64) : static_cast<UINT_PTR>(0x87654321u);
    HWND window = reinterpret_cast<HWND>(handleValue);
    char handleText[LAUNCHER_HANDLE_TEXT_CAPACITY];
    LauncherWindowToText(window, handleText);
    Require(LauncherWindowFromText(handleText) == window,
            "launcher/client handshake retains all native handle bits");
    Require(LauncherWindowFromText("123 /1 2 3") == reinterpret_cast<HWND>(UINT_PTR(123)),
            "handshake accepts the remaining launcher command-line arguments");
    CheckRecord(0);
    CheckRecord(7);
    CheckRecord(15);
    CheckRecord(16);
    CheckRecord(513);
    SLight light;
    Require(light.pLight == NULL, "native light has no runtime allocation on construction");
    printf("PASS: client resource layouts and production archive round trips (%u-bit)\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
