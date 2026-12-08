// GhostUserSpawn.cpp: the ghost-user cheat of the GM console (in the original NetProcessInObject.cpp,
// D:\vss-od\Silkroad\Client\client\NetProcessInObject.cpp).
#include "Landscape/MapEngine/SWorld.h"   // first: winsock2.h before windows.h (as NetProcessInObject.cpp)
#include "GhostUserSpawn.h"
#include "Client/Item/SGhostEquipment.h"
#include "Client/World/SSpawnPositionBlock.h"
#include "Client/Console/ConsoleLocalMessage.h"          // DispatchConsoleMessage (0x53BBA0)
#include "Client/Net/MsgStreamBuffer.h"
#include "Client/CGlobalDataManager.h"           // g_GlobalDataManager: the usable characters, the object / skill records
#include "Client/Data/SObjectDefinition.h"
#include "Client/Data/CCharacterData.h"          // SCharacterRecord (the gender)
#include "Client/Data/CSkillData.h"
#include "Client/Object/CIGIDObject.h"                  // g_sHashGID
#include "Client/Object/Character/CICPlayer.h"                    // g_pLocalPlayer
#include "Client/Script/CGScript.h"                     // CGScript::PickRandomWalkablePoint (0x5068F0)
#include "Client/Interface/CGInterface.h"                  // g_pCGInterface
#include "Client/Item/EquipGearByLevel.h"             // GetItemDegreeFromLevel (0x9E2260)
#include "Client/World/Navigation/NavPlaceMath.h"                 // AngleMinusHalfPiNormalized (0x9C4060)
#include "Client/Util/StringConvert.h"                // Utf8ToLWString (0x4FCB90)
#include "BSLib/BSDebug.h"                // BSAssertDialog
#include <intrin.h>                       // __debugbreak
#include <stdio.h>                        // swprintf_s / sprintf_s
#include <stdlib.h>                       // rand
#include <wchar.h>
#include <strsafe.h>                      // StringCchPrintfA (last: it deprecates the unsafe CRT names)

namespace
{
    const char kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInObject.cpp";

    const WORD  MSG_SINGLE_SPAWN  = 0x3015;     // one spawn record + its spawn type
    const DWORD kFirstGhostGID    = 1000000;    // the ghosts take the first free GIDs from here

    // 0x00EC3898 (initial 1000000): the running token of the ghosts' buffs.
    DWORD s_dwGhostBuffToken = 1000000;

    // The weapon item code names by weapon kind (2..15; the original's switch also picks the animation
    // set of the weapon kind, see BuildEquipmentData).
    const wchar_t* WeaponCodeName(int nWeaponKind)
    {
        switch ( nWeaponKind )
        {
        case 2:  return L"SWORD";
        case 3:  return L"BLADE";
        case 4:  return L"SPEAR";
        case 5:  return L"TBLADE";
        case 6:  return L"BOW";
        case 7:  return L"SWORD";
        case 8:  return L"TSWORD";
        case 9:  return L"AXE";
        case 10: return L"DARKSTAFF";
        case 11: return L"TSTAFF";
        case 12: return L"CROSSBOW";
        case 13: return L"DAGGER";
        case 14: return L"HARP";
        case 15: return L"STAFF";
        }
        return NULL;
    }
}

// 0x8ABBD0
DWORD SelectRandomCharacterReference(BYTE byCountry)
{
    const LVector<DWORD>::Type* pIds;
    switch ( byCountry )
    {
    case 0:
    case 3:
        pIds = &g_GlobalDataManager.m_vecUsableCharacterObj;          // inline accessor 0x8CB860
        break;
    case 1:
        pIds = &g_GlobalDataManager.m_vecUsableCharacterObjEurope;    // inline accessor 0x8CB880
        break;
    default:
        if ( !BSAssertDialog(467, kSourceFile, "NULL") )
            __debugbreak();
        return 0;
    }
    return (*pIds)[rand() % pIds->size()];
}

// 0x8AC500
BOOL AppendNamedEquipment(SGhostEquipment* pEquip, const wchar_t* pszCodeName)
{
    LWString strCodeName(pszCodeName);
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordByCodeName(strCodeName);
    if ( !pItem )
        return FALSE;
    pEquip->vecEquipRefs.push_back(pItem->dwID);
    pEquip->vecOpLevels.push_back((BYTE)(rand() % 10));
    return TRUE;
}

// 0x8AC610
void BuildEquipmentData(SGhostEquipment* pEquip, BYTE byCountry, DWORD dwGender, int nLevel, int nArmorClass,
                        int nWeaponKind, BOOL bRare)
{
    const int nDegree = GetItemDegreeFromLevel(nLevel);
    wchar_t szCountry[6] = L"";
    switch ( byCountry )
    {
    case 0:
    case 3:
        swprintf_s(szCountry, 5, L"CH");
        break;
    case 1:
        swprintf_s(szCountry, 5, L"EU");
        break;
    default:
        // The original goes on with the country prefix uninitialised.
        if ( !BSAssertDialog(523, kSourceFile, "NULL") )
            __debugbreak();
        break;
    }
    const wchar_t* pszRare = bRare ? L"_RARE" : L"";

    // The weapon: the best degree that exists. (The original also stores the weapon kind's animation set
    // into an object it reaches through a NULL pointer behind CObj::IsKindOf tests, which are always false
    // for NULL: that store never runs and is left out.)
    wchar_t szCodeName[512];
    for ( int nTry = nDegree; nTry > 0; --nTry )
    {
        const wchar_t* pszWeapon = WeaponCodeName(nWeaponKind);
        if ( pszWeapon )
            swprintf_s(szCodeName, 512, L"ITEM_%s_%s_%02d_A%s", szCountry, pszWeapon, nTry, pszRare);
        else
            szCodeName[0] = L'\0';
        if ( AppendNamedEquipment(pEquip, szCodeName) )
            break;
    }

    // The six armor parts (head part "CA", replaced for good by "HA" by a coin flip of each call).
    if ( nArmorClass >= 0 )
    {
        static LWString s_astrArmorParts[6] =                      // 0x00EEDC10 (guard 0x00EEDCB8)
        {
            L"CA", L"SA", L"BA", L"LA", L"AA", L"FA"
        };
        if ( rand() % 2 == 1 )
            s_astrArmorParts[0].assign(L"HA", 2);
        const wchar_t chGender = dwGender ? L'M' : L'W';
        for ( int nPart = 0; nPart < 6; ++nPart )
        {
            for ( int nTry = nDegree; nTry > 0; --nTry )
            {
                const wchar_t* pszPart = s_astrArmorParts[nPart].c_str();
                switch ( nArmorClass )
                {
                case 1:
                    swprintf_s(szCodeName, 512, L"ITEM_%s_%C_CLOTHES_%02d_%s_A", szCountry, chGender, nTry, pszPart);
                    break;
                case 2:
                    swprintf_s(szCodeName, 512, L"ITEM_%s_%C_LIGHT_%02d_%s_A", szCountry, chGender, nTry, pszPart);
                    break;
                case 3:
                    swprintf_s(szCodeName, 512, L"ITEM_%s_%C_HEAVY_%02d_%s_A", szCountry, chGender, nTry, pszPart);
                    break;
                }
                if ( AppendNamedEquipment(pEquip, szCodeName) )
                    break;
            }
        }
    }

    // The shield of the one-handed weapons.
    switch ( nWeaponKind )
    {
    case 2:
    case 3:
    case 7:
    case 15:
        for ( int nTry = nDegree; nTry > 0; --nTry )
        {
            swprintf_s(szCodeName, 512, L"ITEM_%s_SHIELD_%02d_A%s", szCountry, nTry, pszRare);
            if ( AppendNamedEquipment(pEquip, szCodeName) )
                break;
        }
        break;
    }
}

// 0x8ACE90
BOOL BuildRandomCharacterEquipment(DWORD dwRefObjId, SGhostEquipment* pEquip)
{
    SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
    if ( !pRecord )
        return FALSE;
    const BYTE  byCountry = pRecord->byCountry;
    const DWORD dwGender  = static_cast<SCharacterRecord*>(pRecord)->dwExt1C4;

    static const int s_anArmorClass[3] = { 3, 2, 1 };              // heavy, light, clothes
    const int nArmorClass = s_anArmorClass[rand() % 3];

    // For a country other than China / Europe the original passes a stale register (its low byte the
    // country) as both the level and the weapon kind.
    int nLevel      = byCountry;
    int nWeaponKind = byCountry;
    if ( byCountry == 0 )
    {
        static const int s_anChineseWeapons[5] = { 3, 2, 5, 4, 6 };
        nLevel      = rand() % 100 + 1;
        nWeaponKind = s_anChineseWeapons[rand() % 5];
    }
    else if ( byCountry == 1 )
    {
        static const int s_anEuropeanWeapons[8] = { 7, 8, 9, 15, 11, 12, 13, 14 };
        nLevel      = rand() % 14 + 1;
        nWeaponKind = s_anEuropeanWeapons[rand() % 8];
    }
    BuildEquipmentData(pEquip, byCountry, dwGender, nLevel, nArmorClass, nWeaponKind, FALSE);
    return TRUE;
}

// 0x8AD030
void SpawnGhostUsers(int nCount, float fRadius)
{
    const DWORD dwStart = GetTickCount();
    const WORD        wCenterRegion = g_pLocalPlayer->m_wRegionId;
    const D3DXVECTOR3 vCenter       = g_pLocalPlayer->m_vLocalPos;
    // BUG(CL-2308): PickRandomWalkablePoint divides by radius * 10; the original passes on a radius
    // that truncates to 0 (|fRadius| < 1). Only that case is changed: a negative radius of -1 or
    // less works like |r| in the original and stays as it is.
    const int         nRadius       = ((int)fRadius == 0) ? 1 : (int)fRadius;

    DWORD dwGID = kFirstGhostGID;
    for ( int nSpawned = 0; nSpawned < nCount; ++nSpawned )
    {
        while ( g_sHashGID.find(dwGID) != g_sHashGID.end() )
            ++dwGID;

        const BYTE  byCountry  = (rand() % 2 == 1) ? 1 : 0;
        const DWORD dwRefObjId = SelectRandomCharacterReference(byCountry);
        WORD        wRegion;
        D3DXVECTOR3 vPos;
        if ( !CGScript::PickRandomWalkablePoint(wCenterRegion, &vCenter, nRadius, &wRegion, &vPos) )
        {
            wRegion = wCenterRegion;
            vPos    = vCenter;
        }
        const float fHeading = (float)((rand() % 360) * 0.01745329238474369);

        SGhostEquipment equipment;
        if ( !BuildRandomCharacterEquipment(dwRefObjId, &equipment) && !BSAssertDialog(879, kSourceFile, "bOk") )
            __debugbreak();
        if ( equipment.vecEquipRefs.size() != equipment.vecOpLevels.size()
             && !BSAssertDialog(482, kSourceFile, "EuqipRefs.size() == OpLevels.size()") )
            __debugbreak();
        const BYTE byEquipCount = (BYTE)equipment.vecEquipRefs.size();

        SSpawnPositionBlock position;
        position.Set(&vPos, AngleMinusHalfPiNormalized(fHeading));

        // The buffs the stream could carry (the count written is 0).
        LWString astrBuffs[5] =
        {
            L"SKILL_CH_LIGHTNING_GYEONGGONG_C_12",
            L"SKILL_CH_FIRE_GANGGI_C_01",
            L"SKILL_CH_COLD_GANGGI_C_09",
            L"SKILL_EU_BARD_BATTLAA_GUARD_B_10",
            L"SKILL_EU_BARD_FORGETA_ATTACK_A_10",
        };
        char szName[512];
        StringCchPrintfA(szName, 512, "Ghost_%d", dwGID);
        LString strName(szName);
        LString strGuildName;
        LString strGrantName;

        // BUG(CL-2308): the original leaves out byNameFlags and byVisibility, which CICUser::LoadReferenceData
        // and CICharactor::ReadSpawnPosition read; every field after them is read shifted.
        // The reference block and the equipment.
        const BYTE byBodyShape      = 36;
        const BYTE byHwanLevel      = 0;
        const BYTE byPvpCape        = 0;
        const BYTE byNameFlags      = 0;
        const BYTE byInventorySize  = 45;
        // The avatar items and the transform.
        const BYTE byAvatarSlots    = 4;
        const BYTE byAvatarCount    = 0;
        const BYTE byTransformed    = 0;
        // The movement (no destination: the angle) and the state.
        const BYTE  byHasDestination = 0;
        const BYTE  byRunFlag        = 1;
        const BYTE  byAngleFlag      = 0;
        const WORD  wMoveAngle       = 13324;
        const BYTE  byLifeState      = 1;
        const BYTE  byMotionState    = 0;
        const BYTE  byVisibility     = 0;
        const float fWalkSpeed       = 16.0f;
        const float fRunSpeed        = 50.0f;
        const float fHwanSpeed       = 100.0f;
        const BYTE  byBuffCount      = 0;
        const BYTE  byBuffFlag       = 2;
        // The user block.
        const BYTE  byJobType        = 1;
        const BYTE  byJobLevel       = 1;
        const BYTE  byPkState        = 0;
        const BYTE  byRiding         = 0;
        const BYTE  byInCombat       = 0;
        const BYTE  byScrollMode     = 0;
        const BYTE  byStance         = 0;
        const BYTE  byUnknown        = 0;
        const DWORD dwGuildId        = 0;
        const DWORD dwCrestRevision  = 0;
        const DWORD dwUnionId        = 0;
        const DWORD dwUnionCrestRev  = 0;
        const BYTE  byFriendly       = 1;
        const BYTE  bySiegeAuthority = 0;
        const BYTE  byEquipCooldown  = 0;
        const BYTE  byEventTeam      = 0;
        const BYTE  bySpawnType      = 3;

        CMsgStreamBuffer msg(MSG_SINGLE_SPAWN);
        msg.BeginWrite();
        msg << dwRefObjId << byBodyShape << byHwanLevel << byPvpCape << byNameFlags << byInventorySize << byEquipCount;
        for ( int i = 0; i < byEquipCount; ++i )
            msg << equipment.vecEquipRefs[i] << equipment.vecOpLevels[i];
        msg << byAvatarSlots << byAvatarCount << byTransformed;
        msg << dwGID << wRegion;
        msg.WriteBytes(&position, SSpawnPositionBlock::PACKET_SIZE);
        msg << byHasDestination << byRunFlag << byAngleFlag << wMoveAngle;
        msg << byLifeState << byLifeState << byMotionState << byVisibility;     // the life-state byte goes out twice
        msg << fWalkSpeed << fRunSpeed << fHwanSpeed << byBuffCount;
        for ( int nBuff = 0; nBuff < byBuffCount; ++nBuff )
        {
            SSkillRecord* pSkillData = g_GlobalDataManager.FindSkillRecordByCodeName(astrBuffs[nBuff]);
            if ( !pSkillData && !BSAssertDialog(997, kSourceFile, "pSkillData") )
                __debugbreak();
            const DWORD dwSkillId = pSkillData->dwID;
            CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
            if ( !pSkill && !BSAssertDialog(1001, kSourceFile, "pSkill") )
                __debugbreak();
            msg << dwSkillId << s_dwGhostBuffToken;
            ++s_dwGhostBuffToken;
            if ( pSkill->m_params.pEfta )
                msg << byBuffFlag;
        }
        msg << strName;
        msg << byJobType << byJobLevel << byPkState << byRiding << byInCombat << byScrollMode << byStance << byUnknown;
        msg << strGuildName << dwGuildId << strGrantName << dwCrestRevision << dwUnionId << dwUnionCrestRev;
        msg << byFriendly << bySiegeAuthority << byEquipCooldown << byEventTeam << bySpawnType;

        msg.BeginRead();
        DispatchConsoleMessage(&msg);
    }

    const DWORD dwElapsed = GetTickCount() - dwStart;
    char szText[512];
    sprintf_s(szText, 512, "Enter Ghost User : %d -> %.3f", nCount, (double)dwElapsed / 1000.0);
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, Utf8ToLWString(szText).c_str());
}
