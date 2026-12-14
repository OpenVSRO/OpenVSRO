#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BSNet/Msg.h"
#include "SR_GameServer/EDA_ShowMsg.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/GObjPC_QuestManager.h"
#include "SR_GameServer/Quest/MenuContext.h"
#include "SR_GameServer/Quest/BasicQuest.h"

static void CheckGameplay(bool condition, const char* message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", message);
        exit(1);
    }
}

void TestNativeGameplay()
{
    DWORD_PTR handler = 0x56789ABC;
#ifdef _WIN64
    handler |= 0x1234000000000000ui64;
#endif
    PC_MENU_CONTEXT menu = {};
    menu.m_abState[8] = 7;
    menu.m_dwQuestID = 0xAABBCCDD;
    menu.m_dwHandler = handler;
    menu.m_dwCountdown = 120;
    PC_MENU_CONTEXT copied = menu;
    CheckGameplay(copied.m_dwHandler == handler && copied.m_abState[8] == 7
                  && copied.m_dwQuestID == 0xAABBCCDD && copied.m_dwCountdown == 120,
                  "menu copies retain native handlers and independent fixed-width state");
    sBasicQuestHandlers handlers = {};
    handlers.m_dwEvent61 = handler;
    BYTE volatileData[sizeof(((sQuestManagerData*)0)->m_ab21)] = {};
    CheckGameplay(sizeof(handlers) == sizeof(volatileData),
                  "volatile quest data holds every native handler slot");
    memcpy(volatileData, &handlers, sizeof(handlers));
    sBasicQuestHandlers restored = {};
    memcpy(&restored, volatileData, sizeof(restored));
    CheckGameplay(restored.m_dwEvent61 == handler && restored.m_dwEvent04 == 0,
                  "last native handler survives volatile quest storage");
    sQuestMissionHead mission;
    mission.m_dwQuest = handler;
    CheckGameplay(reinterpret_cast<DWORD_PTR>(mission.GetServer()) == handler,
                  "mission server context retains its complete native address");
    CGameEventArg event;
    IGObj* player = reinterpret_cast<IGObj*>(handler);
    event.WriteBYTE(3);
    event.WritePointer(player);
    event.WriteDWORD(0xAABBCCDD);
    BYTE kind = 0;
    IGObj* decodedPlayer = NULL;
    DWORD questID = 0;
    event.Read(&kind, sizeof(kind));
    event.ReadPointer(decodedPlayer);
    event.Read(&questID, sizeof(questID));
    CheckGameplay(kind == 3 && decodedPlayer == player && questID == 0xAABBCCDD
                  && event.m_dwSize == sizeof(BYTE) + sizeof(player) + sizeof(DWORD),
                  "local event readers preserve native pointers alongside fixed-width IDs");

    EDA_SpawnGObj action;
    action.m_nType = ED_ACTION_SPAWN_GOBJ;
    action.m_Pos.wRegion = 0x1234;
    action.m_Pos.x = 1.0f;
    action.m_Pos.y = 2.0f;
    action.m_Pos.z = 3.0f;
    action.m_byKind = 0;
    action.m_by19 = 4;
    action.m_dwMode = 0;
    action.m_byCount = 1;
    action.m_by25 = 2;
    action.m_by20 = 3;
    action.m_byPosMode = 1;
    action.m_by26C = 5;
    action.m_w26E = 0x1122;
    action.m_dw270 = 0x33;
    action.m_by274 = 0x44;
    action.m_dw278 = 0x55667788;
#ifdef _WIN64
    CGObjMob* object = reinterpret_cast<CGObjMob*>(0x1234000056789ABCui64);
    action.SetSpawnedObject(object);
    CheckGameplay(action.GetSpawnedObject() == object,
                  "event daemon retains a native runtime object address");
#endif
    CMsg packet;
    packet.Reset();
    CheckGameplay(action.Write(&packet) != FALSE, "spawn action encodes successfully");
    CheckGameplay(packet.GetPayloadSize() == 33,
                  "native ownership does not change the legacy spawn action wire size");
    DWORD wireValue = 0;
    memcpy(&wireValue, packet.m_pData + MSG_HEADER_SIZE + 29, sizeof(wireValue));
    CheckGameplay(wireValue == 0x55667788,
                  "spawn action retains its independent fixed-width wire field");

    action.m_byKind = 1;
    action.m_dw27C = 0xAABBCCDD;
    action.m_by280 = 7;
    action.m_w282 = 0xABCD;
    action.m_by284 = 9;
    packet.Reset();
    CheckGameplay(action.Write(&packet) != FALSE && packet.GetPayloadSize() == 24,
                  "alternate spawn action retains its 24-byte wire format");
    EDA_SpawnGObj decoded;
    CheckGameplay(decoded.Read(&packet) != FALSE
                  && decoded.m_byKind == 1 && decoded.m_dw27C == 0xAABBCCDD
                  && decoded.m_w282 == 0xABCD && decoded.m_by284 == 9,
                  "spawn action reads the fixed-width fields back correctly");
#ifdef _WIN64
    CheckGameplay(decoded.GetSpawnedObject() == NULL,
                  "reading a packet does not create a runtime object pointer");
#endif
}
