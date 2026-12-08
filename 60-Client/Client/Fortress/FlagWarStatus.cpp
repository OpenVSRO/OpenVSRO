#include "FlagWarStatus.h"
#include "Client/Net/MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "Client/Interface/CGInterface.h"                        // g_pCGInterface
#include "Client/Interface/Controls/CIFTimerWnd.h"                        // the arena timer window
#include "Client/Interface/Controls/CIFMessageBox.h"                      // the join box, g_CIFMessageBoxRuntimeClass
#include "Client/Object/Character/CICPlayer.h"                          // g_pLocalPlayer: the area, the event team
#include "Client/Object/Character/CICUser.h"                            // g_CICUserRuntimeClass, StartEquipCooldown
#include "Client/Object/CIGIDObject.h"                        // GetGidObject
#include "Client/CGame.h"                              // GetCurrentDisplayConfig
#include "Client/Option/SDisplayConfig.h"
#include "Client/CGFXMainFrame.h"                      // g_pMainFrame->m_pProcess: the join box's parent
#include "Client/CProcess.h"
#include "Client/CTextStringManager.h"                 // g_TextStringManager
#include "Client/Util/StringConvert.h"                      // MultiToLWString
#include "Client/Util/TextUtil.h"                           // WStringReplaceAll
#include <stdio.h>                              // swprintf_s

// 0x00EE75C4
LMap<DWORD, DWORD>::Type g_mapEventZoneState;

// 0x00EE75D0 (the +0x0C member of the flag war object; defined in CIF_NPCTalk.cpp).
extern DWORD g_dwFlagWarJoinOffered;

namespace
{
    // The status kinds of the packet (the first byte).
    enum
    {
        STATUS_STANDBY_10       = 2,
        STATUS_GAME_START       = 4,
        STATUS_HIDE_TIMER       = 5,
        STATUS_START_MISSION    = 8,
        STATUS_GAME_END         = 9,
        STATUS_EQUIP_COOLDOWN   = 10,
        STATUS_STANDBY_5        = 13,
        STATUS_STANDBY_1        = 14,
        STATUS_EVENT            = 0xFF,   // a sub kind follows
    };
    // The sub kinds of STATUS_EVENT.
    enum
    {
        EVENT_JOIN_RESULT           = 0,
        EVENT_START_NOT_ENTER       = 4,
        EVENT_JOIN_LEVEL_ERROR      = 5,
        EVENT_GAME_CANCEL           = 6,
        EVENT_FLAGZONE_CANNOT_ENTER = 8,
        EVENT_PICKUP_FLAG_OURTEAM   = 9,
        EVENT_PICKUP_FLAG_OTHERTEAM = 10,
        EVENT_PICKUP_MASTERKEY      = 11,
        EVENT_JOIN_BOX              = 12,
        EVENT_RESUME_TIMER          = 14,
        EVENT_FLAG_DROP             = 15,
        EVENT_FLAG_MISSION          = 16,
        EVENT_GAME_WIN              = 17,
        EVENT_PLAYER_FLAG_PICKUP_A  = 18,
        EVENT_PLAYER_FLAG_PICKUP_B  = 19,
        EVENT_ENTER_ERROR_A         = 20,
        EVENT_ENTER_ERROR_B         = 21,
        EVENT_GAME_LOSE             = 22,
        EVENT_GAME_DRAW             = 23,
    };

    const DWORD GAME_DURATION_MS = 1200000;   // 20 minutes on the arena timer

    // The text of key formatted with the character name strName (narrow, from the packet).
    void FormatWithName(LWString* pText, const wchar_t* pszKey, const LString& strName)
    {
        const LWString strWideName = MultiToLWString(strName);
        wchar_t szBuffer[128];
        swprintf_s(szBuffer, 128, g_TextStringManager.GetText(pszKey)->c_str(), strWideName.c_str());
        *pText = szBuffer;
    }

    // The arena window (the flag war timer) shown and started over nDuration ms.
    void StartArenaTimer(CIFTimerWnd* pTimer, DWORD dwDuration)
    {
        pTimer->SetTimeRange(dwDuration, 0);
        pTimer->Start();
    }
}

// 0x4F6F40
int OnFlagWarMessage(DWORD dwMsgId, int /*nParam*/)
{
    const DWORD MSG_CHARACTER_DATA = 0x3013;
    const BYTE  EVENT_TEAM_NONE    = 0xFF;
    if ( dwMsgId == MSG_CHARACTER_DATA && g_pLocalPlayer && g_pLocalPlayer->m_byEventTeam == EVENT_TEAM_NONE
         && g_pCGInterface )
    {
        if ( CGWnd* pTimer = g_pCGInterface->GetArenaWnd() )
            pTimer->SetVisible(0);
    }
    return 1;
}

// 0x4F8890
int HandleFlagWarStatusPacket(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    pMsg->ReadBytes(&byKind, sizeof(byKind));
    LWString strText;

    CGInterface* pInterface = g_pCGInterface;
    if ( !pInterface )
    {
        // Rewound: the packet is handled again once the interface exists.
        pMsg->ResetCursors();
        return 0;
    }

    switch ( byKind )
    {
    case STATUS_STANDBY_10:
        strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_STANDBY_10");
        break;
    case STATUS_GAME_START:
        g_mapEventZoneState.clear();
        strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_START");
        break;
    case STATUS_HIDE_TIMER:
        if ( CGWnd* pTimer = pInterface->GetArenaWnd() )
            pTimer->SetVisible(0);
        return 1;
    case STATUS_START_MISSION:
    {
        WORD wAreaId = 0;
        pMsg->ReadBytes(&wAreaId, sizeof(wAreaId));
        if ( static_cast<WORD>(g_pLocalPlayer->GetAreaId()) != wAreaId )
            return 1;
        CIFTimerWnd* pTimer = static_cast<CIFTimerWnd*>(pInterface->GetArenaWnd());
        strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_START_MISSION");
        if ( pTimer )
        {
            pTimer->SetVisible(1);
            StartArenaTimer(pTimer, GAME_DURATION_MS);
        }
        break;
    }
    case STATUS_GAME_END:
        strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_END");
        if ( CGWnd* pTimer = pInterface->GetArenaWnd() )
            pTimer->SetVisible(0);
        break;
    case STATUS_EQUIP_COOLDOWN:
    {
        DWORD dwGID = 0;
        pMsg->ReadBytes(&dwGID, sizeof(dwGID));
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID);
        if ( pObject && pObject->IsKindOf(&g_CICUserRuntimeClass) )
            static_cast<CICUser*>(pObject)->StartEquipCooldown(5);
        break;
    }
    case STATUS_STANDBY_5:
        strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_STANDBY_5");
        break;
    case STATUS_STANDBY_1:
        strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_STANDBY_1");
        break;
    case STATUS_EVENT:
    {
        BYTE byEvent = 0;
        pMsg->ReadBytes(&byEvent, sizeof(byEvent));
        switch ( byEvent )
        {
        case EVENT_JOIN_RESULT:
            strText = *g_TextStringManager.GetText(g_dwFlagWarJoinOffered ? L"UIIT_MSG_FLAGWAR_GAME_JOIN_SUCCES"
                                                                          : L"UIIT_MSG_FLAGWAR_GAME_JOIN_CANCEL");
            break;
        case EVENT_START_NOT_ENTER:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_START_NOT_ENTER");
            break;
        case EVENT_JOIN_LEVEL_ERROR:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_JOIN_LEVEL_ERORR");
            break;
        case EVENT_GAME_CANCEL:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_CANCEL");
            break;
        case EVENT_FLAGZONE_CANNOT_ENTER:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_FLAGZONE_CANNOT_ENTER");
            break;
        case EVENT_PICKUP_FLAG_OURTEAM:
        {
            LString strName;
            *pMsg >> strName;
            FormatWithName(&strText, L"UIIT_MSG_FLAGWAR_PICKUP_FLAG_OURTEAM", strName);
            break;
        }
        case EVENT_PICKUP_FLAG_OTHERTEAM:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_PICKUP_FLAG_OTHERTEAM");
            break;
        case EVENT_PICKUP_MASTERKEY:
        {
            DWORD dwZoneId = 0;
            BYTE byTeam = 0;
            LString strName;
            pMsg->ReadBytes(&dwZoneId, sizeof(dwZoneId));
            pMsg->ReadBytes(&byTeam, sizeof(byTeam));
            *pMsg >> strName;
            g_mapEventZoneState[dwZoneId] = 1;
            if ( byTeam == g_pLocalPlayer->m_byEventTeam )
                FormatWithName(&strText, L"UIIT_MSG_FLAGWAR_PICKUP_MASTERKEY", strName);
            break;
        }
        case EVENT_JOIN_BOX:
        {
            // The join question, centred: a 308 x 144 box under the current process.
            const SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
            RECT rcBox = { pDisplay->nScreenWidth / 2 - 150, pDisplay->nScreenHeight / 2 - 72, 308, 144 };
            CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
                CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
            pBox->SwitchBoxType(1);
            pBox->SetupMessageBox(CIFMessageBox::MSGBOX_FLAGWAR_JOIN, 0);
            return 1;
        }
        case EVENT_RESUME_TIMER:
        {
            DWORD dwElapsed = 0;
            pMsg->ReadBytes(&dwElapsed, sizeof(dwElapsed));
            // BUG(CL-2306): the arena window is used without the null check the other kinds make.
            CIFTimerWnd* pTimer = static_cast<CIFTimerWnd*>(pInterface->GetArenaWnd());
            if ( !pTimer->IsVisible() )
                pTimer->SetVisible(1);
            StartArenaTimer(pTimer, GAME_DURATION_MS - dwElapsed);
            break;
        }
        case EVENT_FLAG_DROP:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_FLAG_DROP");
            break;
        case EVENT_FLAG_MISSION:
        {
            BYTE byTeam = 0;
            LString strName;
            pMsg->ReadBytes(&byTeam, sizeof(byTeam));
            *pMsg >> strName;
            if ( byTeam == g_pLocalPlayer->m_byEventTeam )
                FormatWithName(&strText, L"UIIT_MSG_FLAGWAR_FLAG_MISSION_CLEAR", strName);
            else
                strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_FLAG_MISSION_FAIL");
            break;
        }
        case EVENT_GAME_WIN:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_WIN");
            break;
        case EVENT_PLAYER_FLAG_PICKUP_A:
        case EVENT_PLAYER_FLAG_PICKUP_B:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_PLAYER_FLAG_PICKUP");
            break;
        case EVENT_ENTER_ERROR_A:
        case EVENT_ENTER_ERROR_B:
            // Only the system message, no notification.
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_ENTERD_ERORR");
            pInterface->ShowSystemMessageByType(0, strText.c_str());
            return 1;
        case EVENT_GAME_LOSE:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_LOSE");
            break;
        case EVENT_GAME_DRAW:
            strText = *g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_DRAW");
            break;
        default:
            return 1;
        }
        break;
    }
    default:
        return 1;
    }

    // The notification line shows the text on one line (the "\n" markers become blanks); the system
    // messages get it as it is.
    const LWString strOneLine = WStringReplaceAll(strText, LWString(L"\\n"), LWString(L" "));
    pInterface->ShowNotificationIfNonEmpty42(&strOneLine);
    pInterface->ShowSystemMessageByType(0, strText.c_str());
    return 1;
}
