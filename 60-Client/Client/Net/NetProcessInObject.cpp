// NetProcessInObject.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInObject.cpp): the CNetProcessIn handlers
// of the object spawns and the multi-message transfers collected in the chunk stream.
#include "Landscape/MapEngine/SWorld.h"   // g_World (accessor 0x9EDD60 inlined; first: winsock2.h)
#include "Client/COS/CIFCOSSetup.h"
#include "Client/Interface/Controls/CIFSlotWithHelp.h"            // ResetAllSlotAlpha
#include "CNetProcessIn.h"
#include "Client/Skill/CIFMagicStateBoard.h"
#include "MsgStreamBuffer.h"
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/CIItem.h"
#include "Client/Item/CDropItemManager.h"           // g_DropItemManager
#include "Client/CGlobalDataManager.h"         // g_GlobalDataManager: the object records
#include "Client/Data/SObjectDefinition.h"
#include "Client/Object/Character/CICPlayer.h"                  // g_pLocalPlayer
#include "Client/Object/Character/CICCos.h"                     // g_CICCosRuntimeClass
#include "Client/COS/CCOSDataMgr.h"
#include "Client/COS/CIFCOS.h"
#include "Client/Item/CIFInventory.h"
#include "Client/Interface/CIFMainPopup.h"
#include "Client/Object/CCObjCharacter.h"
#include "Client/Item/CIFEquipment.h"
#include "Client/Effect/CItemEffect.h"
#include "Client/Skill/SAbnormalState.h"
#include "Client/Interface/SGWndRuntimeClass.h"
#include "Client/QuickSlot/CNIFUnderMenuBar.h"
#include "Client/Interface/CIFWnd.h"
#include "Client/Skill/SkillManager.h"                // AttachHandleToActorActions (0xA56230)
#include "Client/Character/CIFPlayerMiniInfo.h"
#include "Client/Character/CIFPetMiniInfo.h"
#include "Client/Effect/GlobalEffectManager.h"         // ResolveNameToId
#include "Client/Object/Character/CICNPC.h"                      // g_CICNPCRuntimeClass
#include "Client/Data/LevelData.h"               // SLevelRecord
#include "Client/Party/SPartyInfo.h"
#include "Client/Community/STrainingCampInfo.h"
#include "Client/COS/CIFCOSInventory.h"
#include <stdio.h>                      // swprintf_s
#include "Client/Sound/CGEffSoundBody.h"             // g_pSoundBody
#include "Client/Object/Character/CICUser.h"                    // g_CICUserRuntimeClass
#include "Client/Data/CCharacterData.h"        // SCharacterRecord
#include "Client/Object/CISkillObj.h"                 // g_CISkillObjRuntimeClass
#include "Client/Object/TypeID.h"
#include "Client/Interface/CGInterface.h"                // g_pCGInterface
#include "Client/Item/AutoPotion.h"                // CAutoPotion (CGInterface +0x6FC)
#include "Client/Item/CIFStorageRoom.h"             // the storage window's gold
#include "Client/Script/CGScript.h"                   // the quest scripts
#include "Client/CGFXMainFrame.h"              // g_pMainFrame: the current process
#include "Client/CProcess.h"
#include "Client/Process/CPSilkroad.h"                 // g_nOuterScreenFlag
#include "Client/Object/CGlobalObj.h"                 // g_GlobalObj (the local-player flag)
#include "Client/CGame.h"                      // g_Game: the media pack
#include "BSLib/BSDebug.h"              // BSDebugOutput / BSAssertDialog
#include "Client/Process/CPSMission.h"                 // g_pGameProcess / the current mission's time and weather
#include "Client/World/Weather/CGWeatherManager.h"            // StartColorFade (0xA42D20)
#include "Client/Data/CCharacterDependentData.h"     // g_guildWarMap
#include "Client/QuickSlot/SPendingQuickSlot.h"           // g_pPendingQuickSlots
#include "Client/Camera/SCameraData.h"
#include "Client/Camera/SGFXCamera.h"
#include "Client/Item/CSOItem.h"
#include "Client/Interface/CNIFWnd.h"
#include "Client/Community/CNIFBlockWnd.h"
#include "Client/Interface/CNInterfaceResource.h"         // g_NInterfaceResource
#include "Client/CTextStringManager.h"          // g_TextStringManager
#include "Client/Util/StringConvert.h"               // MultiToWide
#include "Client/Data/EventData.h"              // SEventData
#include "Client/Util/STimeCheck.h"
#include "Client/Util/SLocalClock.h"
#include "GFXFileManager/FileManager.h"  // IFileManager (config\cameradata.txt)
#include "StringChecker/StringCheck.h"      // CStringLineReader / CStringProcess / STRING_SEPARATORS
#include <stdlib.h>                     // atol / atof / free
#include <time.h>                       // _mktime32
#include <string.h>                     // _strlwr_s
#include "Client/Object/Deco/CIDecoSkill.h"
#include "Client/World/Navigation/NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)
#include "Client/Skill/CIFAction.h"
#include "Client/Skill/CIFDelayGaugeBoard.h"   // the delay gauges (panel 40)
#include "Client/COS/CIFCOSManager.h"
#include "Client/COS/CIFCOSStatus.h"
#include "Client/Fortress/FlagWarStatus.h"       // g_mapEventZoneState (0x00EE75C4)
#include "Client/Interface/Controls/CIFTimeDrivenWnd.h"     // CIFTimeDrivenWnd::s_pInstance (0x00EE75A0)

namespace
{
    const char  kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInObject.cpp";

    const DWORD REFOBJ_SKILL_OBJECT = 0xFFFFFFFF;   // SpawnObject: a skill object (type word follows)
    const DWORD REFOBJ_NONE         = 0xFFFFFFFE;   //              no object of its own (DWORD + type)
    const WORD  MSG_OBJECT_LIST     = 0x3019;       // the message id of a group spawn stream
    const WORD  OBJECT_LIST_SERVER  = 0;            // the one list key the handlers use
    const BYTE  OBJECT_LIST_SPAWN   = 1;            // ProcessObjectList kinds
    const BYTE  OBJECT_LIST_DESPAWN = 2;
    const UINT  CONTROL_STORAGE     = 19;           // CGInterface panel: CIFStorageRoom
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const BYTE  SLOT_COUNT_INVENTORY = 1;           // OnSlotCount kinds
    const BYTE  SLOT_COUNT_STORAGE   = 2;
    const int   EQUIPMENT_SLOT_COUNT = 13;          // the inventory count includes the equipment slots
    const DWORD SKILL_LEVEL_UP_COS  = 0x80000022;   // the level-up effects (system skills)
    const DWORD SKILL_LEVEL_UP      = 0x80000006;
    const DWORD EFFECT_SELECTED_BLESS = 0x80000020;   // OnSelectedObjectEffect
    const BYTE  STATE_TURN          = 10;           // CICharactor::TryEnterState
    const BYTE  STATE_ACTION_USER   = 13;
    const BYTE  STATE_ACTION        = 7;
    const BYTE  RIDE_STATE_OFF      = 0;            // OnRideStateResult
    const BYTE  RIDE_STATE_ON       = 1;
    const WORD  ERROR_RETRY_TARGET  = 0x1C0E;       // OnTargetRequestError: send the request again
    const WORD  MSG_TARGET_REQUEST  = 0x703C;
    const double kByteAngleUnits    = 255.0;        // the 8-bit heading of 0x3036
    const double kDegreesPerCircle  = 360.0;
    const double kDegreesToRadians  = 0.01745329238474369;

    // 0xD879D0 (EUC-KR): "***** Big trouble. Told to destroy My Player."
    const char kDespawnOwnPlayer[] =
        "***** \xC5\xAB\xC0\xCF\xB3\xB5\xB4\xD9. My Player\xB8\xA6 \xBC\xD2\xB8\xEA\xC7\xCF\xB6\xF3\xB0\xED "
        "\xBF\xD4\xB4\xD9.";
}

// --- unported callees of the own character's entry, the local time and the storage list ---

// The quick-bar list's marker (0x8A7C50; CGInterface::InitializeGameWindows 0x786F30 reads it).
BOOL g_bPendingQuickSlotsDiscarded = FALSE;      // 0x00EF1B64

// Module statics of ICPlayer.cpp (ReadCharacterOptionWords writes them; CICPlayer resets them).
extern WORD  g_wPlayerUnknownEF1B70;             // 0x00EF1B70
extern WORD  g_wPlayerUnknownEF1B72;             // 0x00EF1B72
extern WORD  g_wPlayerUnknownEF1B74;             // 0x00EF1B74
extern BYTE  g_byPlayerUnknownEF1B76;            // 0x00EF1B76
// g_mapEventZoneState (FlagWarStatus.h) is the receiver of 0x4F6F40.

namespace
{
    const DWORD LOCAL_TIME_INTERVAL     = 30;       // OnPlayerGidAndLocalTime: the timer interval
    const int   ASSERT_LINE_LOCAL_TIME_GID = 1134;  // the InitTimer asserts of 0x8A6DC0 / 0x8A6E80
    const int   ASSERT_LINE_LOCAL_TIME  = 1147;
    const BYTE  WEATHER_CLEAR           = 1;        // CPSMission::m_byWeatherType
    const BYTE  WEATHER_RAIN            = 2;
    const BYTE  WEATHER_SNOW            = 3;
    const int   SNOW_EVENT_INTENSITY    = 20;
    const UINT  WORLD_OPTION_WEATHER_TYPE      = 3; // SWorld::SetOption
    const UINT  WORLD_OPTION_WEATHER_INTENSITY = 4;
    const DWORD EVENT_SNOW              = 1;        // eventdata.txt: the snow event
    const BYTE  EVENT_STATE_ENDED       = 0;        // OnEventState: SEventData::dwID
    const BYTE  EVENT_STATE_RUNNING     = 1;
    const BYTE  TID1_CHARACTER          = 1;        // OnObjectTransform: a player look (bionic 1 / 1)
    const BYTE  TID2_PLAYER             = 1;
    const WORD  OPTION_DEFAULT_EF1B70   = 0x3211;   // ReadCharacterOptionWords: the defaults
    const WORD  OPTION_DEFAULT_EF1B72   = 0x3212;
    const WORD  OPTION_DEFAULT_EF1B74   = 0x13;
    const BYTE  OPTION_DEFAULT_EF1B76   = 0x8A;
    const BYTE  QUICK_SLOT_LIST_VALID   = 7;        // ReadPendingQuickSlots: other markers discard the list
    const BYTE  CAMERA_DEFAULT_REGION_X = 0xFF;     // cameradata.txt: the default preset
    const UINT  CONTROL_COS             = 120;      // CGInterface panel: CIFCOS (0x799350)
    const BYTE  COS_TAB_SUMMONED        = 3;        // CIFCOS::SetCosId
    const int   COMMUNITY_CONTROL_BLOCK = 0x3B;     // the block window in the community tab window
    const int   STORAGE_SLOTS_PER_PAGE  = 30;
    const DWORD INTERFACE_STATE_STORAGE_OPEN = 2;   // CGInterface::m_dw644 after the storage list
    const WORD  MSG_STORAGE_OPEN_ACK    = 0x7046;   // the answer of HandleStorageItemList
    const BYTE  STORAGE_ACTION_OPENED   = 3;
    const DWORD MSG_CHARACTER_DATA      = 0x3013;   // the own character's data (OnFlagWarMessage)

    const BYTE  PET_STATE_GOLD_PET      = 1;        // OnPetStateUpdate kinds
    const BYTE  PET_STATE_CASH_PET      = 2;
    const BYTE  COS_TYPE_CASH_PET       = 2;        // SCOSInfo::byType
    const BYTE  COS_TYPE_GOLD_PET       = 3;
    const int   ASSERT_LINE_CASH_PET    = 3587;
    const int   ASSERT_LINE_GOLD_PET    = 3606;
    const int   COS_CONTROL_PET_STATE   = 6;        // CIFCOSManager::RelayFlagToActiveCOSControl
    const int   ASSERT_LINE_ITEM_EQUIPPED   = 2142; // the GetGidObjectChecked lines of 0x3038 / 0x3039
    const int   ASSERT_LINE_ITEM_UNEQUIPPED = 2220;
    const BYTE  ITEM_EFFECT_EQUIP       = 0;        // CItemEffect::AttachEffect categories
    const BYTE  ITEM_EFFECT_UNEQUIP     = 1;

    const int   ABNORMAL_STATE_BITS     = 32;       // OnOwnAbnormalStates
    const DWORD ABNORMAL_STATES_WITH_VALUE = 0x3F;  // states whose WORD is their value
    const DWORD ABNORMAL_STATES_WITH_LEVEL = 0x17FEFC0;   // states whose WORD is their level
    const DWORD DURABILITY_DANGER       = 6;        // OnItemDurability: the warning sound
    const BYTE  INVENTORY_SLOT_END      = 0x70;     // OnItemDurability: slots 13 .. 111 are the inventory
    const BYTE  STATE_REFRESH_LIFE      = 0;        // OnCharacterStateRefresh kinds
    const BYTE  STATE_REFRESH_MOTION    = 1;
    const BYTE  STATE_REFRESH_VISIBILITY = 4;
    const BYTE  STATE_REFRESH_PK        = 7;
    const BYTE  STATE_REFRESH_COMBAT    = 8;
    const BYTE  STATE_REFRESH_SCROLL    = 11;
    const BYTE  LIFE_STATE_ALIVE        = 1;        // SICharInfo::lifeState
    const BYTE  LIFE_STATE_DEAD         = 2;
    const BYTE  STATE_ALIVE_IDLE        = 3;        // CICharactor::TryEnterState after a revival
    const DWORD TIMER_DEAD_BODY         = 14;       // CObjChild timer of a dead character
    const DWORD DEAD_BODY_MS            = 5000;
    const DWORD NIF_UNDER_MENU_BAR      = 175;      // CNInterfaceResource::GetInterface
    const int   CONTROL_DELAY_GAUGE_BOARD = 40;     // CGInterface panel: CIFDelayGaugeBoard (0x7994D0)
    const int   ASSERT_LINE_STATE_LIFE  = 2704;     // the GetGidObjectChecked lines of 0x30BF
    const int   ASSERT_LINE_STATE_MOTION = 2773;
    const int   ASSERT_LINE_STATE_VISIBILITY = 2789;
    const int   ASSERT_LINE_STATE_PK    = 2827;
    const int   ASSERT_LINE_STATE_SCROLL = 2856;
    const int   ASSERT_LINE_STATE_COMBAT = 2880;


    const BYTE  POINTS_GOLD             = 1;        // OnCharacterPoints kinds
    const BYTE  POINTS_SKILL            = 2;
    const BYTE  POINTS_STAT             = 3;
    const BYTE  POINTS_HWAN             = 4;
    const BYTE  POINTS_EGYPT_AP         = 16;
    const __int64 kMaxShownGoldGain     = 0x7FFFFFFF;
    const int   NOTIFY_SKILL_POINTS_GAINED = 4;     // CGlobalDataManager::RequestStatusGuide
    const BYTE  HWAN_COUNT_MAX          = 5;

    // The CICharactor of a CClassLink<CICharactor> entry.
    CICharactor* CharactorFromLink(CClassLink<CICharactor>* pLink)
    {
        return reinterpret_cast<CICharactor*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CICharactor, m_charLink));
    }

    const BYTE  HPMP_FIELD_HEALTH       = 1;        // OnHealthManaUpdate field bits
    const BYTE  HPMP_FIELD_MANA         = 2;
    const BYTE  HPMP_FIELD_STATES       = 4;
    const BYTE  HPMP_FIELD_HUNGER       = 8;
    const WORD  HPMP_CAUSES_WITHOUT_NUMBER = 0xFFCD;   // causes other than these show the health number
    const WORD  HPMP_CAUSE_DAMAGE       = 0x400;
    const WORD  HPMP_CAUSES_KNOCK_DOWN  = 0x402;
    const BYTE  STATE_KNOCKED_DOWN      = 1;        // CICharactor::TryEnterState
    const int   TARGETING_FORTRESS_ITEM = 11;       // CGInterface::m_nTargetingMode
    const BYTE  DELAY_KIND_FORTRESS_ITEM = 3;       // CIFDelayGaugeBoard::RemoveDelay
    const DWORD ABNORMAL_STATE_TARGET_LOST = 0x200;
    const WORD  COS_HUNGRY_LIMIT        = 3000;     // SCOSInfo::wHunger at or below: hungry

    const BYTE  EXP_FLAG_CAMP_VALUE     = 1;        // OnExperienceGain flag nibbles
    const BYTE  EXP_FLAG_CAMP_MEMBER    = 0x10;
    const int   INTERFACE_MESSAGE_CAMP  = 8;        // CGInterface::SendMessageByType / HasState kind
    const int   CONTROL_MAGIC_STATE_BOARD = 22;     // CGInterface panel: CIFMagicStateBoard (0x799860)
    const BYTE  LEVEL_MAX               = 110;
    const BYTE  LEVEL_GUIDE_ICON_LIMIT  = 40;       // below it a level-up shows the guide icon
    const DWORD SKILL_EXP_PER_POINT     = 400;

    // 0x8A65B0 (cdecl): the number of orbs (1 .. 10) for a gain of fScale times the reference.
    int QuantizeOrbCount(float fScale)
    {
        int nCount;
        if ( fScale >= 1.0 )
        {
            nCount = 10;
            double dLimit = 64.0;
            do
            {
                if ( dLimit <= fScale )
                    break;
                --nCount;
                dLimit *= 0.5;
            }
            while ( nCount > 3 );
        }
        else
        {
            nCount = 3 - static_cast<int>((1.0 - fScale) * 5.0);
        }
        if ( nCount < 1 )
            return 1;
        return nCount < 10 ? nCount : 10;
    }

    // A QWORD kept as two DWORD fields of a record.
    __int64 MakeQword(DWORD dwLow, DWORD dwHigh)
    {
        return static_cast<__int64>((static_cast<unsigned __int64>(dwHigh) << 32) | dwLow);
    }

    // The COS window (120) when it shows the COS dwCosId, else NULL.
    CIFCOS* GetCosWndShowing(DWORD dwCosId)
    {
        CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
        if ( !pCosWnd )
            return NULL;
        DWORD dwShownCosId = 0;
        return *pCosWnd->GetCosId(&dwShownCosId) == dwCosId ? pCosWnd : NULL;
    }

    const int   CONTROL_PLAYER_MINI_INFO = 11;      // CGInterface child: CIFPlayerMiniInfo

    // The pet mini information of the player window (11) shows the pet dwCosId.
    void BindPetMiniInfo(DWORD dwCosId)
    {
        if ( CIFWnd* pMiniInfo = static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO))->GetVisiblePetMiniInfo() )
            static_cast<CIFPetMiniInfo*>(pMiniInfo)->BindPet(dwCosId);
    }

    const BYTE  COS_UPDATE_REMOVED      = 1;        // OnCosUpdate kinds
    const BYTE  COS_UPDATE_ITEMS        = 2;
    const BYTE  COS_UPDATE_EXPERIENCE   = 3;
    const BYTE  COS_UPDATE_HUNGER       = 4;
    const BYTE  COS_UPDATE_NAME         = 5;
    const BYTE  COS_UPDATE_UNUSED       = 6;
    const BYTE  COS_UPDATE_REFERENCE    = 7;


    // An avatar / time-limited equipment (TypeID 3-1-13 / 3-1-14): it only changes the item visuals.
    bool IsAvatarItem(const SObjectDefinition* pItem)
    {
        STypeID typeId(pItem->wTypeBits);
        return typeId.IsTypeId_3_1_13() || typeId.IsTypeId_3_1_14();
    }

    // The set-item effect on pUser (system skill pszEffect) with its interface sound.
    void PlaySetItemEffect(CICUser* pUser, const wchar_t* pszEffect, const wchar_t* pszSound)
    {
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        pDeco->StartSkillActionById(0, pUser, ResolveNameToId(pszEffect, NULL), 0, 1, 0);
        pUser->AddAttachedEntity(pDeco);
        g_pSoundBody->PlayUiSound(pszSound);
    }

    // The process the local-time / weather handlers write (the current one: the CPSMission).
    CPSMission* GetCurrentMission()
    {
        return static_cast<CPSMission*>(g_pMainFrame->m_pProcess);
    }

    // Restart the local-time clock with the mission's time (asserts on failure).
    void StartLocalTimer(const CPSMission* pMission, int nAssertLine)
    {
        if ( !g_Game.m_settings.timeCheck.InitTimer(pMission->m_dwLocalRealTime, pMission->m_wLocalDay,
                                   pMission->m_byLocalHour, pMission->m_byLocalMinute, 0)
             && !BSAssertDialog(nAssertLine, kSourceFile,
                                "Fun_GetCfgGame()->m_LocalTime.InitTimer(pM->dwRealTime,pM->m_wDay,pM->m_byHour,pM->m_byMin,0)") )
            __debugbreak();
    }

    // 0x8A6560 (cdecl): degrees to radians.
    float DegreesToRadians(int nDegrees)
    {
        return static_cast<float>(static_cast<double>(nDegrees) * kDegreesToRadians);
    }

    // The next token of pLine (ReadToken 0x4018D0) as an integer / a real number.
    long ReadTokenLong(CStringProcess* pLine, LString* pstrToken, STRING_SEPARATORS* pSeparators)
    {
        pLine->ReadToken(pstrToken, pSeparators, true, false);
        return atol(pstrToken->c_str());
    }
    double ReadTokenDouble(CStringProcess* pLine, LString* pstrToken, STRING_SEPARATORS* pSeparators)
    {
        pLine->ReadToken(pstrToken, pSeparators, true, false);
        return atof(pstrToken->c_str());
    }

    // The last three columns of a cameradata.txt line: pitch and yaw in degrees, the distance.
    void ReadCameraColumns(CStringProcess* pLine, LString* pstrToken, STRING_SEPARATORS* pSeparators,
                           SCameraData* pCamera)
    {
        pCamera->fPitch    = DegreesToRadians(ReadTokenLong(pLine, pstrToken, pSeparators));
        pCamera->fYaw      = DegreesToRadians(ReadTokenLong(pLine, pstrToken, pSeparators));
        pCamera->fDistance = static_cast<float>(ReadTokenDouble(pLine, pstrToken, pSeparators));
    }
}

// 0x8ABF60
CMsgStreamBuffer* CNetProcessIn::FindObjList(WORD wServer)
{
    for ( LList<SNetObjectList>::Type::iterator it = m_lstObjectLists.begin(); it != m_lstObjectLists.end(); ++it )
    {
        if ( it->wServer == wServer )
            return it->pStream;
    }
    return NULL;
}

// 0x8ABFA0
CMsgStreamBuffer* CNetProcessIn::CreateObjList(WORD wServer)
{
    if ( FindObjList(wServer) && !BSAssertDialog(1895, kSourceFile, "FindObjList(wSvr) == NULL (%d)", wServer) )
        __debugbreak();
    SNetObjectList list;
    list.wServer = wServer;
    list.wPad02 = 0;
    list.pStream = new CMsgStreamBuffer(MSG_OBJECT_LIST);
    m_lstObjectLists.push_back(list);
    return list.pStream;
}

// 0x8AC340
void CNetProcessIn::RemoveObjList(WORD wServer)
{
    for ( LList<SNetObjectList>::Type::iterator it = m_lstObjectLists.begin(); it != m_lstObjectLists.end(); ++it )
    {
        if ( it->wServer == wServer )
        {
            delete it->pStream;
            m_lstObjectLists.erase(it);
            return;
        }
    }
    if ( !BSAssertDialog(1917, kSourceFile, "0") )
        __debugbreak();
}

// 0x8AC070
void CNetProcessIn::ClearObjectLists()
{
    for ( LList<SNetObjectList>::Type::iterator it = m_lstObjectLists.begin(); it != m_lstObjectLists.end(); ++it )
    {
        CMsgStreamBuffer* pStream = it->pStream;
        pStream->m_nRead = pStream->m_nWritten;     // no "not fully read" assert from the destructor
        delete pStream;
    }
    m_lstObjectLists.clear();
}

// 0x8A6D20
void CNetProcessIn::ProcessObjectList(CMsgStreamBuffer* pList)
{
    BYTE byKind = 0;
    *pList >> byKind;
    switch ( byKind )
    {
    case OBJECT_LIST_SPAWN:
    {
        WORD wCount = 0;
        *pList >> wCount;
        for ( ; wCount; --wCount )
            SpawnObject(pList, FALSE);
        break;
    }
    case OBJECT_LIST_DESPAWN:
    {
        WORD wCount = 0;
        *pList >> wCount;
        for ( ; wCount; --wCount )
            OnObjectDespawn(pList);
        break;
    }
    case 0:
        if ( !BSAssertDialog(1116, kSourceFile, "byListSub") )
            __debugbreak();
        break;
    }
}

// 0x8A6BD0
void CNetProcessIn::SpawnObject(CMsgStreamBuffer* pMsg, int bSingle)
{
    DWORD dwRefObjId = 0;
    *pMsg >> dwRefObjId;
    CIGIDObject* pObject;
    if ( dwRefObjId == REFOBJ_SKILL_OBJECT )
    {
        WORD wType = 0;
        *pMsg >> wType;
        const STypeID type(wType);
        if ( type.GetTID1() != 5 || type.GetTID2() != 2 )
        {
            // BUG(CL-1926): the original goes on with the bSingle flag as the object pointer.
            return;
        }
        pObject = CIGIDObject::CreateGidObjectOfClass(&g_CISkillObjRuntimeClass, REFOBJ_SKILL_OBJECT);
    }
    else if ( dwRefObjId == REFOBJ_NONE )
    {
        DWORD dwUnused = 0;
        WORD wType = 0;
        *pMsg >> dwUnused;
        *pMsg >> wType;
        // BUG(CL-1926): as above, the original goes on with the bSingle flag as the object pointer.
        return;
    }
    else
    {
        pObject = CIGIDObject::CreateIGIDObjectByType(dwRefObjId);
    }
    if ( !bSingle )
        pObject->m_bSpawnedNew = 1;
    pObject->ReadSpawnData(pMsg);
    if ( bSingle )
        pObject->ReadSpawnType(pMsg);
}

// 0x8AB590
BOOL CNetProcessIn::LoadQuestScript(const LString& strName)
{
    if ( strName.empty() )
        return FALSE;
    CGScript::DestroyAllScripts();
    const RECT rcEmpty = { 0, 0, 0, 0 };
    CGScript* pScript = static_cast<CGScript*>(
        CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CGScriptRuntimeClass, &rcEmpty, 0, 0));
    LString strPath = LString("script\\q_script\\") + strName + ".txt";
    _strlwr_s(&strPath[0], strPath.size() + 1);
    return pScript->ExecuteScriptFile(strPath, g_Game.m_pMediaFM) ? TRUE : FALSE;
}

// 0x87FCD0
void CNetProcessIn::OnGuildInfoBegin(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
}

// 0x887300
void CNetProcessIn::OnGuildInfoEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    ApplyGuildInfoBlock(m_pChunkStream);
}

// 0x8A6580
void CNetProcessIn::OnCharacterDataBegin(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
}

// 0x8A6CA0
void CNetProcessIn::OnObjectSpawn(CMsgStreamBuffer* pMsg)
{
    SpawnObject(pMsg, TRUE);
}

// 0x8A6CC0
void CNetProcessIn::OnObjectDespawn(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    if ( g_pLocalPlayer && g_pLocalPlayer->m_dwGID == dwGID )
        BSDebugOutput(kDespawnOwnPlayer);
    CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 1087)->Despawn(0);
}

// 0x8A74F0
void CNetProcessIn::OnStorageBegin(CMsgStreamBuffer* pMsg)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
    __int64 nGold = 0;
    *pMsg >> nGold;
    static_cast<CIFStorageRoom*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STORAGE, true))->SetGold(nGold);
}

// 0x8A7870
void CNetProcessIn::OnNpcRecordsEnd(CMsgStreamBuffer* /*pMsg*/)
{
    BYTE byCount = 0;
    *m_pChunkStream >> byCount;
    for ( ; byCount; --byCount )
    {
        // 0x8A7820 (inline): a record of three DWORDs and a byte (all dropped); each one sends the NPC
        // close request.
        DWORD dwValue = 0;
        BYTE  byValue = 0;
        *m_pChunkStream >> dwValue;
        *m_pChunkStream >> dwValue;
        *m_pChunkStream >> dwValue;
        *m_pChunkStream >> byValue;
        g_pCGInterface->SendNpcCloseRequest();
    }
}

// 0x8A8C00 / 0x8A8C10 / 0x8A9000 / 0x883060
void CNetProcessIn::OnAppendChunk(CMsgStreamBuffer* pMsg)
{
    m_pChunkStream->AppendRemaining(pMsg);
}

// 0x8A8FC0
void CNetProcessIn::OnNpcRecordsBegin(CMsgStreamBuffer* pMsg)
{
    BYTE byFlag = 0;
    *pMsg >> byFlag;
    if ( byFlag )
    {
        m_pChunkStream->ResetCursors();
        m_pChunkStream->WriteBytes(&byFlag, sizeof(byFlag));
    }
}

// 0x8A9100
void CNetProcessIn::OnStorageEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    HandleStorageItemList(m_pChunkStream);
}

// 0x8ABBA0
void CNetProcessIn::OnCharacterDataEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    OnMyCharacterEntered(m_pChunkStream);
}

// 0x8ABCC0
void CNetProcessIn::OnQuestScript(CMsgStreamBuffer* pMsg)
{
    LString strName;
    DWORD dwValue = 0;
    *pMsg >> strName;
    *pMsg >> dwValue;
    LoadQuestScript(strName);
}

// 0x8AC0E0
void CNetProcessIn::OnGroupSpawnBegin(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    WORD wCount = 0;
    *pMsg >> byKind;
    *pMsg >> wCount;
    if ( !byKind && !BSAssertDialog(1969, kSourceFile, "byListSub") )
        __debugbreak();
    CMsgStreamBuffer* pList = CreateObjList(OBJECT_LIST_SERVER);
    pList->BeginWrite();
    pList->WriteBytes(&byKind, sizeof(byKind));
    pList->WriteBytes(&wCount, sizeof(wCount));
}

// 0x8AC170
void CNetProcessIn::OnGroupSpawnData(CMsgStreamBuffer* pMsg)
{
    FindObjList(OBJECT_LIST_SERVER)->AppendRemaining(pMsg);
}

// 0x8AC3D0
void CNetProcessIn::OnGroupSpawnEnd(CMsgStreamBuffer* /*pMsg*/)
{
    CMsgStreamBuffer* pList = FindObjList(OBJECT_LIST_SERVER);
    pList->BeginRead();
    pList->m_wMsgID = MSG_OBJECT_LIST;
    ProcessObjectList(pList);
    RemoveObjList(OBJECT_LIST_SERVER);
}

// 0x8A75C0 [0x304D]
void CNetProcessIn::OnItemOwnerReleased(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    CIItem* pItem = static_cast<CIItem*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 2649));
    pItem->m_dwOwnerId = 0;
    pItem->m_bHasOwner = 0;
    // The drop is listed again without an owner, with the decay time of its record.
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(pItem->m_dwRefObjId);
    SDropSpawnPos place;
    place.reserved00 = pItem->m_dwUnknown74;
    place.reserved04 = pItem->m_dwUnknown78;
    place.wRegionID  = pItem->m_wRegionId;
    place.reserved0A = pItem->m_wPad7E;
    place.fPosX      = pItem->m_vLocalPos.x;
    place.fPosY      = pItem->m_vLocalPos.y;
    place.fPosZ      = pItem->m_vLocalPos.z;
    g_DropItemManager.AddItem(dwGID, (int)pRecord->dwDecayTime, &place, pRecord->wTypeBits, 0);
}

// 0x8A7630 [0x30DF]
void CNetProcessIn::OnHwanMode(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byMode = 0;
    *pMsg >> dwGID;
    *pMsg >> byMode;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 2685));
    if ( pCharactor )
        pCharactor->SetHwanMode(byMode);
}

// 0x8A7A20 [0xB0A7]
void CNetProcessIn::OnResultError26(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 26);
}

// 0x8A7A70 [0xB0C6]
void CNetProcessIn::OnResultError12(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 12);
}

// 0x8A7AC0 [0xB0C7]
void CNetProcessIn::OnSlotAlphaResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CIFSlotWithHelp::ResetAllSlotAlpha();
    if ( byResult == 1 )
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(12, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8A7B30 [0xB116]
void CNetProcessIn::OnResultError12Only2(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(12, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8A7020 [0x3054]
void CNetProcessIn::OnLevelUpEffect(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor )
        return;
    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    bool bOwn;
    if ( pCharactor->IsExactKindOf(&g_CICCosRuntimeClass) )
    {
        pDeco->StartSkillActionById(0, pCharactor, SKILL_LEVEL_UP_COS, 0, 1, 0);
        bOwn = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwGID) != NULL;
    }
    else
    {
        pDeco->StartSkillActionById(0, pCharactor, SKILL_LEVEL_UP, 0, 1, 0);
        bOwn = CICPlayer::IsLocalPlayer(pCharactor);
    }
    if ( bOwn )
        g_pSoundBody->PlayDispatchedSound(L"snd_levup", pCharactor, 0);
    pCharactor->AddAttachedEntity(pDeco);
}

// 0x8A7690 [0x30CA]
void CNetProcessIn::OnObjectKindAndPk(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byFlags = 0;
    *pMsg >> dwGID;
    *pMsg >> byFlags;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( byFlags & 1 )
    {
        BYTE byKind = 0;
        *pMsg >> byKind;
        pCharactor->SetObjectKind(byKind);
    }
    if ( byFlags & 2 )
    {
        BYTE byPkState = 0;
        *pMsg >> byPkState;
        pCharactor->SetPkState(byPkState);
    }
}

// 0x8A7720 [0xB0CB]
void CNetProcessIn::OnRideStateResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwGID = 0;
        BYTE  byState = 0;
        DWORD dwValue = 0;
        *pMsg >> dwGID;
        *pMsg >> byState;
        *pMsg >> dwValue;
        CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
        pCharactor->SetRideState(byState);
        if ( byState == RIDE_STATE_OFF )
        {
            pCharactor->DetachRide();
        }
        else if ( byState == RIDE_STATE_ON )
        {
            pCharactor->m_dwUnknown2A4 = dwValue;
            pCharactor->PlayAnimation(0, 0, 0, 0, 1.0f, 1.0f);
        }
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayFlagToActiveCOSControl(1);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(14, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8A78B0 [0x3036]
void CNetProcessIn::OnObjectHeadingByte(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byAngle = 0;
    *pMsg >> dwGID;
    *pMsg >> byAngle;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor || pCharactor->GetRideObject() )
        return;
    const float fRadians = (float)((double)byAngle / kByteAngleUnits * kDegreesPerCircle * kDegreesToRadians);
    pCharactor->SetAngle(CIGIDObject::NormalizeAnglePlusHalfPi(fRadians));
    pCharactor->TryEnterState(STATE_TURN, 0);
}

// 0x8A7950 [0x3091]
void CNetProcessIn::OnObjectActionState(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byParam = 0;
    *pMsg >> dwGID;
    *pMsg >> byParam;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 3058));
    if ( pCharactor->IsKindOf(&g_CICUserRuntimeClass) )
    {
        pCharactor->TryEnterState(STATE_ACTION_USER, byParam);
        return;
    }
    if ( !pCharactor->IsKindOf(&g_CICCosRuntimeClass) )
    {
        pCharactor->TryEnterState(STATE_ACTION, byParam);
        return;
    }
    // A COS of TypeID4 3 / 4 takes the user state for parameter 1.
    const SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pCharactor->m_dwRefObjId);
    if ( byParam == 1 && STypeID(pRecord->wTypeBits).IsTypeId_1_2_3_Tier34() )
        pCharactor->TryEnterState(STATE_ACTION_USER, 0);
    else
        pCharactor->TryEnterState(STATE_ACTION, byParam);
}

// 0x8A7EE0 [0x30DC]
void CNetProcessIn::OnSelectedObjectEffect(CMsgStreamBuffer* pMsg)
{
    DWORD dwValue = 0;
    BYTE  byFlag = 0;
    *pMsg >> dwValue;
    *pMsg >> byFlag;
    if ( byFlag != 1 )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());
    if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
        static_cast<CICharactor*>(pObject)->SetAttachedEffect(EFFECT_SELECTED_BLESS);
}

// 0x8A8EA0 [0xB03C]
void CNetProcessIn::OnTargetRequestError(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    WORD wError = 0;
    *pMsg >> wError;
    if ( wError != ERROR_RETRY_TARGET || !BeginNetRequest(MSG_TARGET_REQUEST, FALSE) )
        return;
    CMsgStreamBuffer msgRequest(MSG_TARGET_REQUEST);
    msgRequest.BeginWrite();
    const DWORD dwTarget = g_pCGInterface->GetSelectedObjectId();
    const BYTE  byOne = 1;
    msgRequest.WriteBytes(&dwTarget, sizeof(dwTarget));
    msgRequest.WriteBytes(&byOne, sizeof(byOne));
    msgRequest.BeginRead();
    SendNetMessage(&msgRequest);
}

// 0x8A7550 [0x3092]
void CNetProcessIn::OnSlotCount(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    BYTE byCount = 0;
    *pMsg >> byKind;
    *pMsg >> byCount;
    if ( byKind == SLOT_COUNT_INVENTORY )
        g_pCGInterface->GetMainPopup()->GetInventory()->SetSlotCount(
            static_cast<BYTE>(byCount - EQUIPMENT_SLOT_COUNT));
    else if ( byKind == SLOT_COUNT_STORAGE )
        static_cast<CIFStorageRoom*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STORAGE, true))->SetSlotCount(byCount);
}

// 0x8A6DC0 [0x3020]
void CNetProcessIn::OnPlayerGidAndLocalTime(CMsgStreamBuffer* pMsg)
{
    CPSMission* pMission = GetCurrentMission();
    DWORD dwNewGID = 0;
    *pMsg >> dwNewGID;
    *pMsg >> pMission->m_wLocalDay;
    *pMsg >> pMission->m_byLocalHour;
    *pMsg >> pMission->m_byLocalMinute;
    pMission->m_dwLocalRealTime = LOCAL_TIME_INTERVAL;
    g_pLocalPlayer->ChangeGID(dwNewGID);
    StartLocalTimer(pMission, ASSERT_LINE_LOCAL_TIME_GID);
}

// 0x8A6E80 [0x3027]
void CNetProcessIn::OnLocalTime(CMsgStreamBuffer* pMsg)
{
    CPSMission* pMission = GetCurrentMission();
    *pMsg >> pMission->m_wLocalDay;
    *pMsg >> pMission->m_byLocalHour;
    *pMsg >> pMission->m_byLocalMinute;
    if ( g_pCGInterface->m_by7CD )               // the interface holds the local time
        return;
    SLocalClock clock;
    clock.wDay = 0;
    clock.byHour = 0;
    clock.byMinute = 0;
    g_Game.m_settings.timeCheck.GetCurrentTime(&clock);   // (the result is not used)
    StartLocalTimer(pMission, ASSERT_LINE_LOCAL_TIME);
}

// 0x8A6F50 [0x3809]
void CNetProcessIn::OnWeather(CMsgStreamBuffer* pMsg)
{
    if ( g_pCGInterface->m_by7CC )               // the interface holds the weather: skip the message
    {
        pMsg->m_nRead = pMsg->m_nWritten;
        return;
    }
    CPSMission* pMission = GetCurrentMission();
    *pMsg >> pMission->m_byWeatherType;
    *pMsg >> pMission->m_byWeatherIntensity;
    BYTE byType = pMission->m_byWeatherType;
    if ( byType != WEATHER_SNOW && byType != WEATHER_RAIN && byType != WEATHER_CLEAR )
        pMission->m_byWeatherType = WEATHER_CLEAR;
    if ( g_GlobalDataManager.IsEventActive(EVENT_SNOW) )
    {
        g_World.SetOption(WORLD_OPTION_WEATHER_TYPE, WEATHER_SNOW);
        g_World.SetOption(WORLD_OPTION_WEATHER_INTENSITY, SNOW_EVENT_INTENSITY);
    }
    else
    {
        g_World.SetOption(WORLD_OPTION_WEATHER_TYPE, pMission->m_byWeatherType);
        g_World.SetOption(WORLD_OPTION_WEATHER_INTENSITY, pMission->m_byWeatherIntensity);
    }
}

// 0x8867A0 [0x34BA]
void CNetProcessIn::OnEventState(CMsgStreamBuffer* pMsg)
{
    LWString strText;
    DWORD dwEventId = 0;
    BYTE byState = 0;
    *pMsg >> dwEventId;
    *pMsg >> byState;
    // BUG(CL-1937): an event id without an eventdata.txt record is a NULL dereference.
    g_GlobalDataManager.FindEventData(dwEventId)->dwID = byState;   // the running state
    if ( byState == EVENT_STATE_ENDED )
    {
        if ( dwEventId == EVENT_SNOW )
        {
            // The weather of the mission again.
            CPSMission* pMission = GetCurrentMission();
            g_World.SetOption(WORLD_OPTION_WEATHER_TYPE, pMission->m_byWeatherType);
            g_World.SetOption(WORLD_OPTION_WEATHER_INTENSITY, pMission->m_byWeatherIntensity);
            strText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_EVENT_END"), 0, LWString::npos);      // 0xDDBFEC
        }
    }
    else if ( byState == EVENT_STATE_RUNNING && dwEventId == EVENT_SNOW )
    {
        g_World.SetOption(WORLD_OPTION_WEATHER_TYPE, WEATHER_SNOW);
        g_World.SetOption(WORLD_OPTION_WEATHER_INTENSITY, SNOW_EVENT_INTENSITY);
        strText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_EVENT_START"), 0, LWString::npos);        // 0xDDC014
    }
    g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
    g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
}

// 0x8A7BD0
void CNetProcessIn::ReadCharacterOptionWords(CMsgStreamBuffer* pMsg)
{
    *pMsg >> g_wPlayerUnknownEF1B70;
    *pMsg >> g_wPlayerUnknownEF1B72;
    *pMsg >> g_wPlayerUnknownEF1B74;
    *pMsg >> g_byPlayerUnknownEF1B76;
    if ( !g_byPlayerUnknownEF1B76 )
    {
        g_wPlayerUnknownEF1B70 = OPTION_DEFAULT_EF1B70;
        g_wPlayerUnknownEF1B72 = OPTION_DEFAULT_EF1B72;
        g_wPlayerUnknownEF1B74 = OPTION_DEFAULT_EF1B74;
        g_byPlayerUnknownEF1B76 = OPTION_DEFAULT_EF1B76;
    }
    if ( !LOBYTE(g_wPlayerUnknownEF1B70) )
        g_wPlayerUnknownEF1B70 = OPTION_DEFAULT_EF1B70;
}

// 0x8A7C50
void CNetProcessIn::ReadPendingQuickSlots(CMsgStreamBuffer* pMsg)
{
    BYTE byMarker = 0;
    *pMsg >> byMarker;
    g_bPendingQuickSlotsDiscarded = (byMarker != QUICK_SLOT_LIST_VALID);
    BYTE byCount = 0;
    *pMsg >> byCount;
    g_nPendingQuickSlotCount = byCount;
    if ( g_pPendingQuickSlots )
    {
        free(g_pPendingQuickSlots);
        g_pPendingQuickSlots = NULL;
    }
    if ( g_nPendingQuickSlotCount > 0 )
    {
        // operator new maps to malloc in this CRT; CNIFUnderMenuBar / CICPlayer free the list with free().
        g_pPendingQuickSlots = static_cast<SPendingQuickSlot*>(::operator new(sizeof(SPendingQuickSlot) * g_nPendingQuickSlotCount));
        pMsg->ReadBytes(g_pPendingQuickSlots, sizeof(SPendingQuickSlot) * g_nPendingQuickSlotCount);
    }
    if ( g_bPendingQuickSlotsDiscarded )
    {
        g_nPendingQuickSlotCount = 0;
        if ( g_pPendingQuickSlots )
        {
            free(g_pPendingQuickSlots);
            g_pPendingQuickSlots = NULL;
        }
    }
}

// 0x8A85B0
SCameraData* CNetProcessIn::LoadCameraData(NavPlace place)
{
    IFileManager* pFM = g_Game.m_pMediaFM;                                 // 0x4F9C70
    HANDLE hFile = pFM->Open("config\\cameradata.txt", GENERIC_READ, 0);   // slot 11
    if ( hFile == INVALID_HANDLE_VALUE )
        return NULL;
    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                         // slot 35
    // operator new maps to the CRT malloc in this build: the buffer is released with free().
    char* pszText = static_cast<char*>(::operator new(dwSize + 1));
    pszText[dwSize] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pszText, dwSize, &dwRead);                           // slot 18
    pFM->Close(hFile);                                                    // slot 17

    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, dwSize);
    LString strToken;
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    separators.Add(' ', 0);

    // A line: region x, region z, x, y, z, radius, pitch, yaw (degrees), distance. Region x 0xFF is the
    // default preset (any place); another line applies when the place is in its region within its radius.
    NavPlace linePlace;
    linePlace.dw00 = 0;
    linePlace.dw04 = 0;
    linePlace.wRegionID = 0;
    linePlace.x = 0.0f;
    linePlace.y = 0.0f;
    linePlace.z = 0.0f;
    SCameraData* pCamera = NULL;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        BYTE byRegionX = static_cast<BYTE>(ReadTokenLong(pLine, &strToken, &separators));
        if ( byRegionX == CAMERA_DEFAULT_REGION_X )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( strToken.empty() )
                continue;
            linePlace.wRegionID = MAKEWORD(byRegionX, static_cast<BYTE>(atol(strToken.c_str())));
            linePlace.x = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
            linePlace.y = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
            linePlace.z = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
            ReadTokenDouble(pLine, &strToken, &separators);                  // the radius (not used)
            // BUG(CL-1927): a second default line, or a matching line after it, leaks the earlier preset.
            pCamera = new SCameraData();
            ReadCameraColumns(pLine, &strToken, &separators, pCamera);
            continue;
        }
        BYTE byRegionZ = static_cast<BYTE>(ReadTokenLong(pLine, &strToken, &separators));
        linePlace.wRegionID = MAKEWORD(byRegionX, byRegionZ);
        if ( linePlace.wRegionID != place.wRegionID )
            continue;
        linePlace.x = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
        linePlace.y = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
        linePlace.z = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
        float fRadius = static_cast<float>(ReadTokenDouble(pLine, &strToken, &separators));
        if ( fRadius < ComputeRegionDistance3D(&place, &linePlace, NULL) )
            continue;
        pCamera = new SCameraData();
        ReadCameraColumns(pLine, &strToken, &separators, pCamera);
        break;
    }
    free(pszText);
    return pCamera;
}

// 0x8A8C20
void CNetProcessIn::HandleStorageItemList(CMsgStreamBuffer* pMsg)
{
    CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STORAGE, true));   // 0x7994C0
    pStorage->ClearAllSlots();
    BYTE bySlotCount = 0;
    *pMsg >> bySlotCount;
    pStorage->SetSlotCount(bySlotCount);
    BYTE byItemCount = 0;
    *pMsg >> byItemCount;
    for ( int nLeft = byItemCount; nLeft > 0; --nLeft )
    {
        BYTE bySlot = 0;
        *pMsg >> bySlot;
        CSOItem item;
        item.m_bValid = 1;
        item.Read(pMsg, 1);
        pStorage->SetItem(bySlot / STORAGE_SLOTS_PER_PAGE, bySlot % STORAGE_SLOTS_PER_PAGE, &item);
    }
    pStorage->m_bActive = 1;                                            // inline setter 0x6CC050
    g_pCGInterface->m_dw644 = INTERFACE_STATE_STORAGE_OPEN;               // inline setter 0x778C10
    if ( BeginNetRequest(MSG_STORAGE_OPEN_ACK, FALSE) )
    {
        CMsgStreamBuffer msgAck(MSG_STORAGE_OPEN_ACK);
        msgAck.BeginWrite();
        DWORD dwNpcGID = g_pCGInterface->GetSelectedObjectId();
        BYTE  byAction = STORAGE_ACTION_OPENED;
        msgAck << dwNpcGID;
        msgAck << byAction;
        msgAck.BeginRead();
        SendNetMessage(&msgAck);
    }
}

// 0x8AAAF0
void CNetProcessIn::ReadBlockedNames(CMsgStreamBuffer* pMsg)
{
    LString  strName;
    LWString strWideName;
    BYTE byCount = 0;
    *pMsg >> byCount;
    for ( int nLeft = byCount; nLeft > 0; --nLeft )
    {
        *pMsg >> strName;
        MultiToWide(strName.c_str(), &strWideName);
        if ( !g_pCGInterface->GetCommunityWnd() )
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\guild.2dt", g_pCGInterface, false);
        // 0x58EEB0: the block window, child 0x3B of the community tab window.
        CNIFWnd* pCommunityTab = static_cast<CNIFWnd*>(g_pCGInterface->GetCommunityTabWnd());
        CNIFBlockWnd* pBlockWnd = static_cast<CNIFBlockWnd*>(pCommunityTab->FindChildById(COMMUNITY_CONTROL_BLOCK));
        pBlockWnd->AddSessionName(strWideName);
    }
}

// 0x8AB0E0
void CNetProcessIn::OnMyCharacterEntered(CMsgStreamBuffer* pMsg)
{
    BSDebugOutput("OnMyCharacterEntered - Start");

    // The server date: year (6 bits, from 2000), month (4), day (5), hour (5), minute (6), second (6).
    DWORD dwServerDate = 0;
    *pMsg >> dwServerDate;
    if ( !g_Game.m_by931 )                       // inline getter 0x834DE0
    {
        struct tm tmServer;
        memset(&tmServer, 0, sizeof(tmServer));
        tmServer.tm_year = (dwServerDate & 0x3F) + 100;
        tmServer.tm_mon  = ((dwServerDate >> 6) & 0xF) - 1;
        tmServer.tm_mday = (dwServerDate >> 10) & 0x1F;
        tmServer.tm_hour = (dwServerDate >> 15) & 0x1F;
        tmServer.tm_min  = (dwServerDate >> 20) & 0x3F;
        tmServer.tm_sec  = dwServerDate >> 26;
        _mktime32(&tmServer);
        if ( g_Game.m_bServerTimeValid )         // inline getter 0x834DB0
        {
            g_Game.SetServerTimeBase(&tmServer);
            g_Game.UpdateServerTimeDrift();
        }
        else
        {
            g_Game.SetServerTimeBase(&tmServer);
            g_Game.ResetServerTimeBase();
            g_Game.m_bServerTimeValid = 1;       // inline setter 0x834DC0
        }
    }

    // The local player object and its spawn data.
    g_nOuterScreenFlag = 0;                      // setter 0x849C50
    g_GlobalObj.SetOption1B4(1);                 // 0xBBDA70
    g_World.SetObjectContext(1);
    DWORD dwRefObjId = 0;
    *pMsg >> dwRefObjId;
    CIGIDObject* pPlayer = CIGIDObject::CreateGidObjectOfClass(&g_CICPlayerRuntimeClass, dwRefObjId);
    pPlayer->ReadSpawnData(pMsg);
    g_pGameProcess->ResetSoundAndMarkLoaded();
    g_World.SetObjectContext(0);
    g_GlobalObj.SetOption1B4(0);
    g_nOuterScreenFlag = 1;

    ReadPendingQuickSlots(pMsg);
    ReadCharacterOptionWords(pMsg);
    ReadBlockedNames(pMsg);
    DWORD dwAreaId = 0;
    *pMsg >> dwAreaId;
    static_cast<CICPlayer*>(pPlayer)->m_dwAreaId = dwAreaId;   // inline setter 0x9D4D80

    // The running events; event 1 (snow) also sets the weather and announces itself.
    BYTE byEventCount = 0;
    *pMsg >> byEventCount;
    LWString strEventText;
    for ( ; byEventCount; --byEventCount )
    {
        DWORD dwEventId = 0;
        *pMsg >> dwEventId;
        SEventData* pEvent = g_GlobalDataManager.FindEventData(dwEventId);
        if ( !pEvent )
            continue;
        pEvent->dwID = 1;                        // the event is running
        if ( dwEventId == EVENT_SNOW )
        {
            g_World.SetOption(WORLD_OPTION_WEATHER_TYPE, WEATHER_SNOW);
            g_World.SetOption(WORLD_OPTION_WEATHER_INTENSITY, SNOW_EVENT_INTENSITY);
            strEventText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_EVENT_START"), 0, LWString::npos);
            g_pCGInterface->ShowSystemMessageByType(0, strEventText.c_str());
        }
    }
    pPlayer->RefreshModel();

    // The camera preset of the place.
    NavPlace place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = pPlayer->m_wRegionId;
    place.x = pPlayer->m_vWorldPos.x;
    place.y = pPlayer->m_vWorldPos.y;
    place.z = pPlayer->m_vWorldPos.z;
    if ( SCameraData* pCamera = LoadCameraData(place) )
    {
        SGFXCamera& camera = g_pMainFrame->m_Camera;
        camera.fPitch    = pCamera->fPitch;
        camera.fYaw      = pCamera->fYaw;
        camera.fRoll     = 0.0f;
        camera.fDistance = pCamera->fDistance;
        g_pCGInterface->SetCameraDistanceBoth(pCamera->fDistance);
        delete pCamera;
    }

    // The fortress war music while the war of the own fortress runs.
    BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
    if ( byFortress && g_GlobalDataManager.IsFortressWarActive(byFortress) )
    {
        LString strMusic("fortress_war.ogg");
        CGInterface::PlayEventMusic(1, &strMusic);
    }
    else
    {
        CGInterface::PlayEventMusic(-1, NULL);
    }

    OnFlagWarMessage(MSG_CHARACTER_DATA, 0);
    g_guildWarMap.clear();
    BSDebugOutput("OnMyCharacterEntered - End");
}

// 0x8A6650 [0x30C8]
void CNetProcessIn::OnCosAdded(CMsgStreamBuffer* pMsg)
{
    static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->AddCOS(pMsg);
    if ( CIFCOS* pCos = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true)) )
        pCos->SetCosId(g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId, COS_TAB_SUMMONED);   // 0x99DE40
}

// 0x8A7D20 [0xB420]
void CNetProcessIn::OnPetStateUpdate(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(12, wError, kSystemMessageColor, 0, 1);
        return;
    }
    if ( byResult != 1 )
        return;
    DWORD dwCosId = 0;
    BYTE  byKind = 0;
    DWORD dwState = 0;
    *pMsg >> dwCosId;
    *pMsg >> byKind;
    *pMsg >> dwState;
    if ( !dwCosId )
        return;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( !pCos )
        return;
    if ( byKind == PET_STATE_CASH_PET )
    {
        if ( pCos->byType != COS_TYPE_CASH_PET                                    // inline 0x99DD80
             && !BSAssertDialog(ASSERT_LINE_CASH_PET, kSourceFile, "pCOSInfo->IsCashPet()") )
            __debugbreak();
        DWORD dwOldState = pCos->dwField163A8;
        if ( static_cast<char>(dwOldState) >= 0 && static_cast<char>(dwState) < 0 )
            pCos->dwField163B4 = 0;
        if ( dwOldState == dwState )
            return;
        pCos->dwField163A8 = dwState;
        CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
        if ( !pCosWnd )
            return;
        DWORD dwShownCosId = 0;
        if ( *pCosWnd->GetCosId(&dwShownCosId) != dwCosId || !pCosWnd->IsSetupWindowVisible() )
            return;
        CIFWnd* pSetup = pCosWnd->GetSetupWnd();
        if ( static_cast<CIFCOSSetup*>(pSetup)->GetCosId() == dwCosId )
            static_cast<CIFCOSSetup*>(pSetup)->SetPet(dwCosId);
    }
    else if ( byKind == PET_STATE_GOLD_PET )
    {
        if ( pCos->byType != COS_TYPE_GOLD_PET                                    // inline 0x99DD70
             && !BSAssertDialog(ASSERT_LINE_GOLD_PET, kSourceFile, "pCOSInfo->IsGoldPet()") )
            __debugbreak();
        if ( pCos->dwField163A8 != dwState )
        {
            pCos->dwField163A8 = dwState;
            static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayFlagToActiveCOSControl(COS_CONTROL_PET_STATE);
        }
    }
}

// 0x8A9260 [0x3038]
void CNetProcessIn::OnItemEquipped(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  bySlot = 0;
    DWORD dwItemId = 0;
    BYTE  byPlus = 0;
    *pMsg >> dwGID;
    *pMsg >> bySlot;                             // (not used: the slot comes from the item's type)
    *pMsg >> dwItemId;
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordById(dwItemId);
    STypeID typeId(pItem->wTypeBits);
    if ( typeId.IsItem() && typeId.GetTID2() == 1 )   // equipment carries its plus value
        *pMsg >> byPlus;
    CICUser* pUser = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_ITEM_EQUIPPED));
    int nEquipSlot = GetEquipSlotFromTypeId(pItem->wTypeBits);
    bool bAvatarItem = typeId.IsTypeId_3_1_13() || typeId.IsTypeId_3_1_14();
    if ( bAvatarItem )
        pUser->ApplyItemVisualChange(dwItemId);
    else
        pUser->SetEquipVisual(nEquipSlot, dwItemId, byPlus);
    pUser->RefreshModel();
    if ( CItemEffect::GetInstance()->AttachEffect(ITEM_EFFECT_EQUIP, pItem->strCodeName, pItem->wTypeBits, pUser) )
        return;

    CCObjCharacter* pModel = static_cast<CCObjCharacter*>(pUser->m_pAnimation);
    if ( pModel->m_bSetModelsApplied == 1 )
    {
        PlaySetItemEffect(pUser, L"ITEM_SETITEM_ACTIVE", L"snd_setitem_active");
        pModel->m_bSetModelsApplied = 0;
    }
    else if ( pModel->m_bSetModelsRestored == 1 )
    {
        PlaySetItemEffect(pUser, L"ITEM_SETITEM_DEACTIVE", L"snd_setitem_deactive");
        pModel->m_bSetModelsRestored = 0;
    }
    if ( dwGID != g_dwLocalPlayerGID )
        return;

    // The preview model of the equipment window follows.
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    CCObjCharacter& preview = pEquipment->m_preview;
    preview.m_pAnim->QueueFilteredStopCommand(-1, 1);
    if ( bAvatarItem )
        preview.AddItemVisuals(dwItemId);
    else
        preview.SetEquipVisual(nEquipSlot, dwItemId, byPlus, 0);
    preview.RefreshAnimation();
    preview.PlayNamedAnimationWithFallback(const_cast<LString*>(preview.GetAnimationSetName()), 0, 0, 0, 0, 1.0f, 1.0f);
}

// 0x8A9560 [0x3039]
void CNetProcessIn::OnItemUnequipped(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  bySlot = 0;
    DWORD dwItemId = 0;
    *pMsg >> dwGID;
    *pMsg >> bySlot;
    *pMsg >> dwItemId;
    CICUser* pUser = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_ITEM_UNEQUIPPED));
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordById(dwItemId);
    if ( pItem && IsAvatarItem(pItem) )
        pUser->RemoveItemVisuals(dwItemId);
    else
        pUser->SetEquipVisual(bySlot, 0, 0);
    pUser->RefreshModel();
    // BUG(CL-1930): pItem is used here without the NULL test above (an unknown item id crashes).
    if ( CItemEffect::GetInstance()->AttachEffect(ITEM_EFFECT_UNEQUIP, pItem->strCodeName, pItem->wTypeBits, pUser) )
        return;

    CCObjCharacter* pModel = static_cast<CCObjCharacter*>(pUser->m_pAnimation);
    if ( pModel->m_bSetModelsRestored == 1 )
    {
        PlaySetItemEffect(pUser, L"ITEM_SETITEM_DEACTIVE", L"snd_setitem_deactive");
        pModel->m_bSetModelsRestored = 0;
    }
    if ( dwGID != g_dwLocalPlayerGID )
        return;

    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    CCObjCharacter& preview = pEquipment->m_preview;
    SObjectDefinition* pPreviewItem = g_GlobalDataManager.FindObjectRecordById(dwItemId);
    if ( pPreviewItem && IsAvatarItem(pPreviewItem) )
        preview.RemoveItemVisuals(dwItemId);
    else
        preview.SetEquipVisual(bySlot, 0, 0, 0);
    preview.RefreshAnimation();
    preview.PlayNamedAnimationWithFallback(const_cast<LString*>(preview.GetAnimationSetName()), 0, 0, 0, 0, 1.0f, 1.0f);
}

// 0x8ADD60 [0x30D2]
void CNetProcessIn::OnOwnAbnormalStates(CMsgStreamBuffer* pMsg)
{
    DWORD dwMask = 0;
    *pMsg >> dwMask;
    // (The original also builds an unused 32-entry vector of empty states here.)
    g_pLocalPlayer->m_abnormalStates.clear();                                   // 0x9CA8F0
    DWORD dwBit = 1;
    for ( int i = 0; i < ABNORMAL_STATE_BITS; ++i, dwBit <<= 1 )
    {
        if ( !(dwBit & dwMask) )
            continue;
        DWORD dwDuration = 0;
        WORD  wTotal = 0;
        WORD  wValue = 0;
        *pMsg >> dwDuration;
        *pMsg >> wTotal;
        *pMsg >> wValue;
        SAbnormalState state;
        state.byFlag00 = static_cast<BYTE>(dwBit);
        state.byPad01 = 0;
        state.wValue02 = 0;
        state.byLevel = 0;
        if ( dwBit & ABNORMAL_STATES_WITH_VALUE )
            state.wValue02 = wValue;
        else if ( dwBit & ABNORMAL_STATES_WITH_LEVEL )
            state.byLevel = static_cast<BYTE>(wValue);
        state.dwValue08 = 100 * dwDuration;
        state.dwValue0C = 100 * wTotal;
        g_pLocalPlayer->SetAbnormalState(dwBit, &state);
    }
    g_pLocalPlayer->RefreshAbnormalStates(dwMask);
    g_pCGInterface->ApplyOptionMask(dwMask, 1, &g_pLocalPlayer->m_abnormalSlots);   // 0x9C7820 (GetAbnormalStates: the +0x2D4 slots)
    g_GlobalDataManager.RequestStatusGuide(0);
    if ( pMsg->m_nRead != pMsg->m_nWritten )
    {
        // The inlined "not fully read" check of MsgStreamBuffer.h.
        pMsg->DumpContents();
        const SGWndRuntimeClass* pClass =
            static_cast<const SGWndRuntimeClass*>(g_pMainFrame->m_pProcess->GetClassMetadataAddress());
        if ( !BSAssertDialog(186, "d:\\vss-od\\silkroad\\client\\client\\MsgStreamBuffer.h",
                             "(%s) MSGID:0x%X,R(%d),W(%d),(\xb4\xfa\xbb\xaf\xc0\xbd)", pClass->pszName,
                             pMsg->m_wMsgID, pMsg->m_nRead, pMsg->m_nWritten) )
            __debugbreak();
        pMsg->m_nRead = pMsg->m_nWritten;
    }
}

// 0x8ADF50 [0x3052]
void CNetProcessIn::OnItemDurability(CMsgStreamBuffer* pMsg)
{
    BYTE  bySlot = 0;
    DWORD dwDurability = 0;
    *pMsg >> bySlot;
    *pMsg >> dwDurability;
    if ( bySlot < EQUIPMENT_SLOT_COUNT )
    {
        CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
        CSOItem item(*pEquipment->GetEquipSlotObject(bySlot));
        if ( dwDurability > item.GetDurability() )
        {
            g_pSoundBody->PlayUiSound(item.GetDurability() ? L"snd_repair" : L"snd_revive");
            pEquipment->StartSlotFlash1(bySlot);
        }
        else if ( !dwDurability )
        {
            g_pSoundBody->PlayUiSound(L"snd_eqbreak");
        }
        else if ( dwDurability == DURABILITY_DANGER )
        {
            g_pSoundBody->PlayUiSound(L"snd_eqdanger");
        }
        item.SetDurability(dwDurability);
        pEquipment->UpdateEquipSlot(bySlot, &item);
        g_pCGInterface->HideWnd34AndRefreshEquipState();
    }
    else if ( bySlot < INVENTORY_SLOT_END )
    {
        int nSlot = bySlot - EQUIPMENT_SLOT_COUNT;
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        CSOItem item(*pInventory->GetItemAt(nSlot));
        if ( dwDurability > item.GetDurability() )
        {
            g_pSoundBody->PlayUiSound(item.GetDurability() ? L"snd_repair" : L"snd_revive");
            pInventory->FlashSlot1(nSlot);
        }
        item.SetDurability(dwDurability);
        pInventory->RefreshSlot(nSlot, &item);
    }
}

// 0x8A80A0 [0x30BF]
void CNetProcessIn::OnCharacterStateRefresh(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byKind = 0;
    BYTE  byValue = 0;
    *pMsg >> dwGID;
    *pMsg >> byKind;
    *pMsg >> byValue;
    const bool bOwn = (dwGID == g_dwLocalPlayerGID);
    switch ( byKind )
    {
    case STATE_REFRESH_LIFE:
    {
        CICharactor* pCharactor = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_STATE_LIFE));
        pCharactor->lifeState = byValue;
        if ( byValue == LIFE_STATE_ALIVE )
        {
            pCharactor->m_byUnknown2A8 = 0;
            pCharactor->KillTimer(TIMER_DEAD_BODY);
            pCharactor->TryEnterState(0, 0);
            pCharactor->TryEnterState(STATE_ALIVE_IDLE, 0);
            if ( bOwn )
            {
                if ( CIFTimeDrivenWnd::s_pInstance )
                    static_cast<CIFWnd*>(CIFTimeDrivenWnd::s_pInstance)->CloseWindow();   // slot 43
                static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayFlagToActiveCOSControl(0);
                g_pCGInterface->CloseInteractionWindows();
            }
        }
        else if ( byValue == LIFE_STATE_DEAD )
        {
            if ( bOwn )
            {
                g_pGameProcess->SetState(1);                                  // inline setter 0x84AB10
                g_pCGInterface->ResetInteractionWindows();
            }
            pCharactor->AddTimer(TIMER_DEAD_BODY, DEAD_BODY_MS);
        }
        break;
    }
    case STATE_REFRESH_MOTION:
    {
        CICharactor* pCharactor = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_STATE_MOTION));
        pCharactor->GetDisplayCharacter()->SetMotionMode(byValue);
        g_pCGInterface->GetMainPopup()->GetActionWnd()->SetActionIcon(byValue);
        static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))
            ->UpdateActionShortcutIcons(byValue);
        break;
    }
    case STATE_REFRESH_VISIBILITY:
    {
        CICharactor* pCharactor = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_STATE_VISIBILITY));
        if ( pCharactor )
        {
            BYTE byStealthKind = 0;
            if ( byValue == 1 )
                *pMsg >> byStealthKind;
            pCharactor->SetVisibilityMode(byValue, 0, byStealthKind);
            if ( byValue && bOwn )
            {
                const D3DXVECTOR4 vColor(255.0f, 255.0f, 255.0f, 128.0f);
                g_pGameProcess->m_pWeather->StartColorFade(&vColor, 0.2f, 0.5f);
            }
        }
        if ( bOwn && byValue == 1 )
            g_pCGInterface->SetAutoFlagNotifyWnd11(0, 1);
        break;
    }
    case STATE_REFRESH_PK:
    {
        CICharactor* pCharactor = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_STATE_PK));
        pCharactor->SetPkState(byValue);
        // 0x4E9530: the name the local player last attacked is this character's.
        if ( *g_charDependentData.GetLocalName() == pCharactor->m_strName && !byValue )
            g_charDependentData.SetLocalName(L"");
        break;
    }
    case STATE_REFRESH_COMBAT:
    {
        CICUser* pUser = static_cast<CICUser*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_STATE_COMBAT));
        pUser->SetInCombat(byValue);
        break;
    }
    case STATE_REFRESH_SCROLL:
    {
        CICUser* pUser = static_cast<CICUser*>(
            CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, ASSERT_LINE_STATE_SCROLL));
        pUser->SetScrollMode(byValue);
        if ( !bOwn )
            break;
        BSDebugOutput("OnRefreshCharacterState : Teleport (%d)", byValue);
        if ( byValue )
            break;
        // The teleport (scroll) was cancelled: its delay gauges go away.
        CIFDelayGaugeBoard* pBoard = static_cast<CIFDelayGaugeBoard*>(
            g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true));
        if ( !pBoard->m_delays.empty() )       // the gauge list's size (+0x378)
            g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_TRANSITION_CANCEL_RESULT")->c_str());
        static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true))->RemoveDelay(0);
        static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true))->RemoveDelay(2);
        break;
    }
    default:
        break;
    }
}

// 0x8A70D0 [0x304E]
void CNetProcessIn::OnCharacterPoints(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    switch ( byKind )
    {
    case POINTS_GOLD:
    {
        __int64 n64Gold = 0;
        BYTE    bShowGain = 0;
        *pMsg >> n64Gold;
        *pMsg >> bShowGain;
        if ( bShowGain )
        {
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            __int64 n64Gain = n64Gold - pInventory->m_n64Gold;
            if ( n64Gain >= kMaxShownGoldGain )
            {
                // BUG(CL-1931): the original clamps the shown gain by clearing the high dword of the new
                // gold itself, so the inventory gets the truncated amount.
                n64Gain = kMaxShownGoldGain;
                n64Gold &= 0xFFFFFFFF;
            }
            if ( n64Gain > 0 )
                g_pCGInterface->ShowSystemMessageFormat(1, g_TextStringManager.GetText(L"UIIT_MSG_STATE_GAIN_GOLD")->c_str(),
                                                        static_cast<int>(n64Gain));
        }
        g_pCGInterface->GetMainPopup()->GetInventory()->SetGold(n64Gold);
        break;
    }
    case POINTS_SKILL:
    {
        DWORD dwSkillPoints = 0;
        BYTE  bShowChange = 0;
        *pMsg >> dwSkillPoints;
        *pMsg >> bShowChange;
        if ( bShowChange )
        {
            int nLoss = static_cast<int>(g_pLocalPlayer->m_dwSkillPoints - dwSkillPoints);
            wchar_t szText[256];
            if ( nLoss <= 0 )
                swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_STT_SKILL_POINT_RECOVER_RESULT")->c_str(), -nLoss);
            else
                swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_JSERR_SINCE_YOU_DIE_IN_MURDERER_SP_DEPRIVED_BY_SERVER")->c_str(),
                           nLoss);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        if ( g_pLocalPlayer->m_dwSkillPoints < dwSkillPoints )
            g_GlobalDataManager.RequestStatusGuide(NOTIFY_SKILL_POINTS_GAINED);
        g_pLocalPlayer->m_dwSkillPoints = dwSkillPoints;
        g_pCGInterface->RefreshHudAfterAction();
        break;
    }
    case POINTS_STAT:
        *pMsg >> g_pLocalPlayer->m_wStatPoints;
        break;
    case POINTS_HWAN:
        ReadHwanCount(pMsg);
        break;
    case POINTS_EGYPT_AP:
    {
        DWORD dwPoints = 0;
        *pMsg >> dwPoints;
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_STT_EGYPT_AP_POINT_RECOVER_RESULT")->c_str(), dwPoints);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        break;
    }
    default:
        break;
    }
    g_GlobalDataManager.RequestStatusGuide(0);
}

// (part of 0x8A70D0, kind 4): the Hwan count; orbs fly from the source object to the local player.
void CNetProcessIn::ReadHwanCount(CMsgStreamBuffer* pMsg)
{
    BYTE  byCount = 0;
    DWORD dwSourceGID = 0;
    *pMsg >> byCount;
    *pMsg >> dwSourceGID;
    BYTE byCurrent = g_pLocalPlayer->m_byHwanCountTarget;
    bool bDone = false;
    if ( byCount > byCurrent )
    {
        BYTE byGain = static_cast<BYTE>(byCount - byCurrent);
        CICharactor* pSource = dwSourceGID ? static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwSourceGID)) : NULL;
        if ( pSource && pSource->IsKindOf(&g_CICharactorRuntimeClass) )
        {
            pSource->m_abyPendingHit[2] += byGain;                                  // inline 0x9C7550
            g_pLocalPlayer->m_byHwanOrbsInFlight += byGain;
            if ( pSource->IsKindOf(&g_CICNPCRuntimeClass) )
                pSource->SpawnPendingHitEffects();
            bDone = true;
        }
    }
    else if ( !byCount && byCurrent == HWAN_COUNT_MAX && g_pLocalPlayer->m_byHwanCount == HWAN_COUNT_MAX )
    {
        g_pCGInterface->SetAutoFlagNotifyWnd11(0, 0);
        bDone = true;
    }
    if ( !bDone )
    {
        // No orbs fly: drop the flying ones and show the count at once.
        g_pLocalPlayer->RemoveVioletParticles();
        g_pLocalPlayer->m_byHwanOrbsInFlight = 0;
        for ( CClassLink<CICharactor>* pLink = CClassLink<CICharactor>::IterFirst(); pLink;
              pLink = CClassLink<CICharactor>::IterNext() )
            CharactorFromLink(pLink)->m_abyPendingHit[2] = 0;                       // inline 0x9C7560
        g_pCGInterface->SetAutoFlagNotifyWnd11(byCount, 0);
    }
    g_pLocalPlayer->m_byHwanCountTarget = byCount;
    if ( g_Game.m_settings.bLodDebug )
    {
        // "\uD658\uAD6C\uC2AC\uC744 \uC5BB\uC5C8\uC2B5\uB2C8\uB2E4. [%d]": "got Hwan orbs [%d]".
        wchar_t szText[256];
        swprintf_s(szText, 256, L"\uD658\uAD6C\uC2AC\uC744 \uC5BB\uC5C8\uC2B5\uB2C8\uB2E4. [%d]", byCount);
        g_pCGInterface->ShowSystemMessageByType(1, szText);
    }
}

// 0x8A9E30 [0x3057]
void CNetProcessIn::OnHealthManaUpdate(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    WORD  wCause = 0;
    *pMsg >> dwGID;
    *pMsg >> wCause;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor )
    {
        // Not in sight: only an own COS keeps the values.
        if ( SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwGID) )
        {
            BYTE byFields = 0;
            *pMsg >> byFields;
            if ( byFields & HPMP_FIELD_HEALTH )
                *pMsg >> pCos->dwField08;
            if ( byFields & HPMP_FIELD_MANA )
                *pMsg >> pCos->dwField0C;
            if ( byFields & HPMP_FIELD_HUNGER )
                ReadCosHunger(pMsg, pCos, dwGID);
        }
        pMsg->m_nRead = pMsg->m_nWritten;          // skip the rest of the message
        return;
    }

    BYTE byFields = 0;
    *pMsg >> byFields;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwGID);
    const bool bOwn = (dwGID == g_pLocalPlayer->m_dwGID);
    DWORD dwHealth = 0;
    if ( byFields & HPMP_FIELD_HEALTH )
    {
        *pMsg >> dwHealth;
        if ( !(wCause & HPMP_CAUSES_WITHOUT_NUMBER) )
            pCharactor->AddHealth(dwHealth - pCharactor->m_dwUnknown450);
        DWORD dwOldHealth = pCharactor->m_dwUnknown450;
        DWORD dwDamage = 0;
        if ( dwOldHealth > dwHealth )
        {
            if ( wCause & HPMP_CAUSE_DAMAGE )
                dwDamage = dwOldHealth - dwHealth;
            // A hit during the fortress war interrupts the use of a fortress item.
            BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
            if ( byFortress && g_GlobalDataManager.IsFortressWarActive(byFortress) )
            {
                CIFWnd* pBoard = g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true);
                if ( g_pCGInterface->m_nTargetingMode == TARGETING_FORTRESS_ITEM && dwGID == g_dwLocalPlayerGID && pBoard )
                {
                    static_cast<CIFDelayGaugeBoard*>(pBoard)->RemoveDelay(DELAY_KIND_FORTRESS_ITEM);
                    g_pCGInterface->ClearTargetHighlights();
                    g_pCGInterface->SetTargetingMode(0);
                    LWString strText(g_TextStringManager.GetText(L"UIIT_STT_FORT_ITEMUSE_INTERRUPT")->c_str());
                    g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
                }
            }
        }
        if ( (wCause & HPMP_CAUSES_KNOCK_DOWN) && !dwHealth && !pCharactor->m_byUnknown2A8 )
        {
            pCharactor->TryEnterState(STATE_KNOCKED_DOWN, 0);
            pCharactor->m_movement.ClearMovementState();
        }
        pCharactor->m_dwUnknown450 = dwHealth;                                    // inline setter 0x9C7870
        AttachHandleToActorActions(pCharactor, dwHealth, dwDamage);
        if ( bOwn )
        {
            CAutoPotion* pAutoPotion = g_pCGInterface->m_pAutoPotion;
            if ( pAutoPotion->IsPotionEnabled(AUTO_POTION_HEALTH) && !pAutoPotion->IsPotionTimerRunning(AUTO_POTION_HEALTH) )
                pAutoPotion->UpdateHealthPotion();
        }
        else if ( pCos )
        {
            pCos->dwField08 = dwHealth;
        }
    }
    if ( byFields & HPMP_FIELD_MANA )
    {
        DWORD dwMana = 0;
        *pMsg >> dwMana;
        pCharactor->m_dwMana = dwMana;
        if ( bOwn )
        {
            CAutoPotion* pAutoPotion = g_pCGInterface->m_pAutoPotion;
            if ( pAutoPotion->IsPotionEnabled(AUTO_POTION_MANA) && !pAutoPotion->IsPotionTimerRunning(AUTO_POTION_MANA) )
                pAutoPotion->UpdateManaPotion();
        }
        else if ( pCos )
        {
            // BUG(CL-1932): the COS gets the health value of this message (0 without one), not the mana.
            pCos->dwField0C = dwHealth;
        }
    }
    if ( byFields & HPMP_FIELD_HUNGER )
    {
        ReadCosHunger(pMsg, pCos, dwGID);
    }
    if ( byFields & HPMP_FIELD_STATES )
    {
        DWORD dwStateMask = 0;
        *pMsg >> dwStateMask;
        pCharactor->SetAbnormalStateMask(dwStateMask);
        pCharactor->ReadAbnormalStates(dwStateMask, pMsg);
        if ( CICPlayer::IsLocalPlayer(pCharactor) )
            g_pCGInterface->ApplyOptionMask(dwStateMask, 1, &pCharactor->m_abnormalSlots);   // 0x9C7820
        if ( (dwStateMask & ABNORMAL_STATE_TARGET_LOST) && CICPlayer::IsLocalPlayer(pCharactor) && g_pCGInterface )
            g_pCGInterface->OnTargetChanged(0);
        if ( bOwn )
        {
            CAutoPotion* pAutoPotion = g_pCGInterface->m_pAutoPotion;
            if ( pAutoPotion->IsPotionEnabled(AUTO_POTION_CURE) && !pAutoPotion->IsPotionTimerRunning(AUTO_POTION_CURE) )
                pAutoPotion->UpdateCurePotion();
        }
    }
    if ( pCharactor->IsKindOf(&g_CICPlayerRuntimeClass) == 1 )
        g_GlobalDataManager.RequestStatusGuide(0);
}

// (inline in 0x8A9E30): the hunger of the COS dwCosGID (pCos NULL: read and dropped); a COS that stops
// being hungry is reported to the COS manager.
void CNetProcessIn::ReadCosHunger(CMsgStreamBuffer* pMsg, SCOSInfo* pCos, DWORD dwCosGID)
{
    WORD wHunger = 0;
    *pMsg >> wHunger;
    if ( !pCos )
        return;
    bool bWasHungry = pCos->wHunger <= COS_HUNGRY_LIMIT;                       // inline 0x99DD40
    pCos->wHunger = wHunger;
    bool bHungry = pCos->wHunger <= COS_HUNGRY_LIMIT;
    if ( bWasHungry && !bHungry )
        g_pLocalPlayer->GetCosDataMgr()->OnCosHungerChanged(dwCosGID, bHungry);
}

// 0x8A97C0 [0x3056]
void CNetProcessIn::OnExperienceGain(CMsgStreamBuffer* pMsg)
{
    DWORD   dwSourceGID = 0;
    __int64 n64Exp = 0;
    __int64 n64SkillExp = 0;
    BYTE    byFlags = 0;
    *pMsg >> dwSourceGID;
    *pMsg >> n64Exp;
    *pMsg >> n64SkillExp;
    *pMsg >> byFlags;
    if ( (byFlags & 0x0F) == EXP_FLAG_CAMP_VALUE )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
        g_charDependentData.m_dw300 = dwValue;                                   // inline setter 0x987160
    }
    if ( (byFlags & 0xF0) == EXP_FLAG_CAMP_MEMBER )
    {
        DWORD dwMemberId = 0;
        DWORD dwValue = 0;
        *pMsg >> dwMemberId;
        *pMsg >> dwValue;
        if ( dwValue )
        {
            if ( !g_charDependentData.SetTrainingCampMemberValue(dwMemberId, dwValue) )
            {
                g_charDependentData.AddTrainingCampMemberValue(dwMemberId, dwValue);
                g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CAMP, dwMemberId, 1, 0, 0, 1, 0);
            }
        }
        else if ( static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true))->HasState(
                                              INTERFACE_MESSAGE_CAMP, dwMemberId) )
        {
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CAMP, dwMemberId, 0, 0, 0, 1, 0);
            g_charDependentData.EraseTrainingCampValue(dwMemberId);
        }
    }

    CICPlayer* pPlayer = g_pLocalPlayer;
    bool bLevelUp = false;
    if ( n64Exp < 0 )
    {
        // Experience lost: down the levels while the offset is negative.
        __int64 n64Offset = static_cast<__int64>(pPlayer->m_qwExpOffset) + n64Exp;
        if ( n64Offset < 0 )
        {
            BYTE byLevel = pPlayer->m_byLevel;
            do
            {
                --byLevel;
                n64Offset += g_GlobalDataManager.GetLevelData(byLevel)->nExp_C;
            }
            while ( n64Offset < 0 );
            pPlayer->m_byLevel = byLevel;
            pPlayer->m_qwExpOffset = n64Offset;
            if ( g_charDependentData.IsPartyActive() )
                g_charDependentData.SetPartyMemberLevel(g_charDependentData.GetParty()->dw18, pPlayer->m_byLevel);
        }
        else
        {
            pPlayer->m_qwExpOffset = n64Offset;
        }
        g_pCGInterface->ShowSystemMessageFormat(1, g_TextStringManager.GetText(L"UIIT_MSG_STATE_LOSE_EXP")->c_str(), -n64Exp);
    }
    else if ( n64Exp > 0 )
    {
        SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(pPlayer->m_byLevel);
        __int64 n64Offset = static_cast<__int64>(pPlayer->m_qwExpOffset) + n64Exp;
        if ( pLevel->nExp_C > n64Offset )
        {
            pPlayer->m_qwExpOffset = n64Offset;
        }
        else
        {
            // Level up: the new stat points come with the message.
            *pMsg >> pPlayer->m_wStatPoints;
            BYTE byLevel = pPlayer->m_byLevel;
            bLevelUp = true;
            while ( pLevel->nExp_C <= n64Offset )
            {
                if ( byLevel == LEVEL_MAX )
                {
                    n64Offset = pLevel->nExp_C - 1;
                    break;
                }
                n64Offset -= pLevel->nExp_C;
                pLevel = g_GlobalDataManager.GetLevelData(++byLevel);
            }
            pPlayer->m_byLevel = byLevel;
            pPlayer->UpdateMaxLevel();
            pPlayer->m_qwExpOffset = n64Offset;
            if ( g_charDependentData.IsPartyActive() )
                g_charDependentData.SetPartyMemberLevel(g_charDependentData.GetParty()->dw18, pPlayer->m_byLevel);
        }
        g_pCGInterface->ShowSystemMessageFormat(1, g_TextStringManager.GetText(L"UIIT_MSG_STATE_GAIN_EXP")->c_str(), n64Exp);
        if ( bLevelUp )
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_STRGERR_LEVEL")->c_str(), pPlayer->m_byLevel);
            LWString strNotice(szText, wcslen(szText));
            g_pCGInterface->ShowNotificationIfNonEmpty(&strNotice);
            g_pCGInterface->RefreshHudAfterAction();
            g_GlobalDataManager.RequestLevelGuide(pPlayer->m_byLevel);
            g_pCGInterface->UpdateQuestAlarmIcon(1);
        }
    }

    // The skill experience (400 per skill point).
    pPlayer->m_dwSkillExpOffset += static_cast<DWORD>(n64SkillExp);
    if ( pPlayer->m_dwSkillExpOffset >= SKILL_EXP_PER_POINT )
        pPlayer->m_dwSkillExpOffset %= SKILL_EXP_PER_POINT;
    if ( n64SkillExp > 0 )
        g_pCGInterface->ShowSystemMessageFormat(1, g_TextStringManager.GetText(L"UIIT_MSG_STATE_GET_SKILL_EXP")->c_str(),
                                                n64SkillExp);

    // The experience orbs fly from the killed object.
    if ( dwSourceGID )
    {
        CICharactor* pSource = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwSourceGID));
        if ( pSource && pSource->IsKindOf(&g_CICharactorRuntimeClass) )
        {
            if ( n64Exp > 0 )
            {
                float fScale = static_cast<float>(static_cast<double>(n64Exp)
                                                  / static_cast<double>(static_cast<DWORD>(
                                                        g_GlobalDataManager.GetLevelData(pPlayer->m_byLevel)->nGUST_Mob_Exp)));
                pSource->m_abyPendingHit[0] += static_cast<BYTE>(QuantizeOrbCount(fScale));   // inline 0x9C7510
            }
            if ( n64SkillExp > 0 )
            {
                float fScale = static_cast<float>(static_cast<double>(n64SkillExp) / 100.0);
                pSource->m_abyPendingHit[1] += static_cast<BYTE>(QuantizeOrbCount(fScale));   // inline 0x9C7540
            }
            if ( pSource->IsKindOf(&g_CICNPCRuntimeClass) )
                pSource->SpawnPendingHitEffects();
        }
    }
    if ( bLevelUp && pPlayer->m_byLevel < LEVEL_GUIDE_ICON_LIMIT && !g_charDependentData.m_camp.byValue20 )
        g_pCGInterface->ShowBeginnerGuideIcon();
}

// 0x8AA340 [0x30C9]
void CNetProcessIn::OnCosUpdate(CMsgStreamBuffer* pMsg)
{
    DWORD dwCosId = 0;
    BYTE  byKind = 0;
    *pMsg >> dwCosId;
    *pMsg >> byKind;
    CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
    switch ( byKind )
    {
    case COS_UPDATE_REMOVED:
        if ( pCosMgr->FindCos(dwCosId) )
        {
            if ( GetCosWndShowing(dwCosId) )
                g_pCGInterface->ToggleCOSWnd(0, 0, 0);
            static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RemoveCOS(dwCosId);
        }
        break;
    case COS_UPDATE_ITEMS:
    {
        BYTE bySlotCount = 0;
        *pMsg >> bySlotCount;
        SCOSInfo* pCos = pCosMgr->FindCos(dwCosId);
        if ( !pCos )
            break;
        pCos->dwItemCount = bySlotCount;
        BYTE byItemCount = 0;
        *pMsg >> byItemCount;
        for ( int nLeft = byItemCount; nLeft > 0; --nLeft )
        {
            BYTE bySlot = 0;
            *pMsg >> bySlot;
            pCos->GetInventorySlotByIndex(bySlot)->Read(pMsg, 1);
        }
        if ( CIFCOS* pCosWnd = GetCosWndShowing(dwCosId) )
        {
            if ( pCosWnd->GetInventoryWnd() )
                pCosWnd->GetInventoryWnd()->SetSlotCount(bySlotCount);
        }
        break;
    }
    case COS_UPDATE_EXPERIENCE:
    {
        __int64 n64Exp = 0;
        DWORD   dwSourceGID = 0;
        *pMsg >> n64Exp;
        *pMsg >> dwSourceGID;
        SCOSInfo* pCos = pCosMgr->FindCos(dwCosId);
        if ( !pCos )
            break;
        BYTE bLevelUp = 0;
        __int64 n64CosExp = MakeQword(pCos->dwField50, pCos->dwField54);     // +0x50 the experience (QWORD)
        if ( n64Exp < 0 )
        {
            g_GlobalDataManager.GetLevelData(pCos->byField12);                    // (the result is not used)
            n64CosExp += n64Exp;
            if ( n64CosExp < 0 )
                n64CosExp = 0;
            pCos->dwField50 = static_cast<DWORD>(n64CosExp);
            pCos->dwField54 = static_cast<DWORD>(n64CosExp >> 32);
            g_pCGInterface->ShowSystemMessageFormat(1, g_TextStringManager.GetText(L"UIIT_MSG_COSPET_LOST_EXP")->c_str(),
                                                    -n64Exp);
        }
        else if ( n64Exp > 0 )
        {
            SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(pCos->byField12);
            __int64 n64Offset = n64CosExp + n64Exp;
            if ( pLevel->nExp_C > n64Offset )
            {
                n64CosExp = n64Offset;
            }
            else
            {
                BYTE byLevel = pCos->byField12;
                do
                {
                    n64Offset -= pLevel->nExp_C;
                    pLevel = g_GlobalDataManager.GetLevelData(++byLevel);
                }
                while ( pLevel->nExp_C <= n64Offset );
                pCos->byField12 = byLevel;
                n64CosExp = n64Offset;
                // +0x58 the experience of the next level (QWORD)
                __int64 n64NextExp = g_GlobalDataManager.GetLevelData(byLevel)->nExp_C;
                pCos->dwField58 = static_cast<DWORD>(n64NextExp);
                pCos->dwField5C = static_cast<DWORD>(n64NextExp >> 32);
                bLevelUp = 1;
            }
            pCos->dwField50 = static_cast<DWORD>(n64CosExp);
            pCos->dwField54 = static_cast<DWORD>(n64CosExp >> 32);
            g_pCGInterface->ShowSystemMessageFormat(1, g_TextStringManager.GetText(L"UIIT_MSG_COSPET_GAIN_EXP")->c_str(),
                                                    n64Exp);
            if ( dwSourceGID )
            {
                CICharactor* pSource = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwSourceGID));
                if ( pSource && pSource->IsKindOf(&g_CICharactorRuntimeClass) )
                {
                    DWORD dwMobExp = static_cast<DWORD>(g_GlobalDataManager.GetLevelData(pCos->byField12)->nGUST_Mob_Exp);
                    __int64 n64Orbs = n64Exp / dwMobExp;
                    pSource->m_byUnknown75C += static_cast<BYTE>(QuantizeOrbCount(static_cast<float>(n64Orbs)));   // inline 0x9C7520
                    pSource->m_dwUnknown760 = dwCosId;
                    if ( pSource->IsKindOf(&g_CICNPCRuntimeClass) )
                        pSource->SpawnPendingHitEffects();
                }
            }
        }
        if ( CIFCOS* pCosWnd = GetCosWndShowing(dwCosId) )
        {
            if ( pCosWnd->GetInfoWnd() )
                pCosWnd->GetInfoWnd()->UpdateHpAndLevelDisplay(bLevelUp != 0);
        }
        if ( pCos->byType == COS_TYPE_GOLD_PET && bLevelUp )
            BindPetMiniInfo(dwCosId);
        break;
    }
    case COS_UPDATE_HUNGER:
        ReadCosHunger(pMsg, pCosMgr->FindCos(dwCosId), dwCosId);
        break;
    case COS_UPDATE_NAME:
    {
        LString  strName;
        LWString strWideName;
        *pMsg >> strName;
        MultiToWide(strName.c_str(), &strWideName);
        if ( SCOSInfo* pCos = pCosMgr->FindCos(dwCosId) )
        {
            pCos->strName.assign(strWideName, 0, LWString::npos);
            if ( CIFCOS* pCosWnd = GetCosWndShowing(dwCosId) )
            {
                if ( pCosWnd->GetInfoWnd() )
                    pCosWnd->GetInfoWnd()->RefreshPetName();
            }
            if ( CSOItem* pItem = g_pCGInterface->GetMainPopup()->GetInventory()->FindItemByCosUniqueId(dwCosId) )
                pItem->m_strName = LWString(strWideName);                       // 0x8BC050 (by value)
            if ( pCos->byType == COS_TYPE_GOLD_PET )
                BindPetMiniInfo(dwCosId);
        }
        CICharactor* pCosObject = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwCosId));
        if ( pCosObject && pCosObject->GetObjectKind() == CICharactor::KIND_DEFAULT )
        {
            if ( !strName.empty() )
                pCosObject->SetName(&strWideName, 1);
            else
                pCosObject->SetName(g_TextStringManager.GetText(L"UIIT_STT_COSNEWUI_TITLE"), 1);
        }
        break;
    }
    case COS_UPDATE_UNUSED:
    {
        DWORD dwUnused = 0;
        *pMsg >> dwUnused;
        break;
    }
    case COS_UPDATE_REFERENCE:
    {
        DWORD dwRefObjId = 0;
        *pMsg >> dwRefObjId;
        if ( CIGIDObject* pCosObject = CIGIDObject::GetGidObject(dwCosId) )
            pCosObject->ChangeReferenceObject(dwRefObjId);
        SCOSInfo* pCos = pCosMgr->FindCos(dwCosId);
        if ( !pCos )
            break;
        g_pLocalPlayer->GetCosDataMgr()->SetCosRefId(dwCosId, dwRefObjId);
        g_pLocalPlayer->GetCosDataMgr()->ResetCosFromCharData(dwCosId);
        if ( CIFCOS* pCosWnd = GetCosWndShowing(dwCosId) )
        {
            if ( pCosWnd->GetInfoWnd() )
                pCosWnd->GetInfoWnd()->RefreshPetInfo();
        }
        if ( CIFCOSStatus* pStatus = static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->FindCOSWindowByCOSId(dwCosId) )
            pStatus->SetPet(dwCosId);
        if ( CSOItem* pItem = g_pCGInterface->GetMainPopup()->GetInventory()->FindItemByCosUniqueId(dwCosId) )
            pItem->SetCosRefObjId(dwRefObjId);
        if ( pCos->byType == COS_TYPE_GOLD_PET )
            BindPetMiniInfo(dwCosId);
        break;
    }
    default:
        break;
    }
}

// 0x88A820 [0x3207]
void CNetProcessIn::OnObjectTransform(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    DWORD dwRefObjId = 0;
    BYTE byUnused = 0;
    BYTE byItemCount = 0;
    *pMsg >> dwGID;
    *pMsg >> dwRefObjId;
    // A player look carries the equipment items it shows.
    LList<DWORD>::Type listEquipItems;
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
    if ( pRecord->Bionic() && pRecord->GetTID1() == TID1_CHARACTER && pRecord->GetTID2() == TID2_PLAYER )
    {
        *pMsg >> byUnused;
        *pMsg >> byItemCount;
        for ( int nItem = 0; nItem < byItemCount; ++nItem )
        {
            DWORD dwRefItemId = 0;
            *pMsg >> dwRefItemId;
            listEquipItems.push_back(dwRefItemId);
        }
    }
    // (The original casts any object found to CICharactor.)
    if ( CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID) )
        static_cast<CICharactor*>(pObject)->SetTransformObject(dwRefObjId, &listEquipItems);
    if ( dwGID == g_dwLocalPlayerGID )
        g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(L"UIIT_MSG_CHAR_SKIN_CHANGE_SUCCESS")->c_str());   // 0xDDC600
}
