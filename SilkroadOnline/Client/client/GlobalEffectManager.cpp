#include "client/GlobalEffectManager.h"

#include <stdio.h>      // sprintf_s, swprintf_s, swscanf_s
#include <stdlib.h>     // atol, free
#include <string.h>     // _wcslwr_s, wcscat_s, wcscpy_s
#include <d3d9.h>       // IDirect3DBaseTexture9

#include "BSLib/BSDebug.h"                         // BSAssertDialog (0x49E490)
#include "BSLib/Util/StringCheck.h"                // CStringLineReader, CStringProcess, STRING_SEPARATORS
#include "GFXFileManager/FileManager.h"            // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h"    // CStringLineReaderW, CStringProcessW
#include "client/CGame.h"                          // g_Game (Media.pk2, the data root)
#include "client/CICPlayer.h"                      // g_pLocalPlayer (account flag 0: developer lines)
#include "client/CommaFloatParse.h"                // ParseFloatPair, ParseFloatTriple
#include "client/CTextureCache.h"                  // AcquireParticleTexture, ReleaseParticleTextureNow
#include "client/EffectEnumTables.h"
#include "client/SCharLodData.h"
#include "client/SEnvironmentEffect.h"
#include "client/SHitDigitTextures.h"
#include "client/SHitMarkTextures.h"
#include "client/SItemOptionVariantRecord.h"
#include "client/SItemTypeNumberRecord.h"
#include "client/SSkillEffectDef.h"
#include "client/SSkillEffectPhaseGroup.h"
#include "client/SSkillEffectPhaseTable.h"
#include "client/SSiegeFortressRecord.h"
#include "client/SSkillLight.h"
#include "client/StringConvert.h"                  // MultiToLWString
#include "client/Data/CItemData.h"                 // CItemData::GetRecord
#include "CGInterface.h"                         // g_pCGInterface
#include "client/Data/CSkillData.h"                // CSkillData::GetRecord, SSkillRecord
#include "client/Data/RefShopLookups.h"            // g_GlobalDataManager (the item records)

// ---------------------------------------------------------------------------------------------
// The effect tables (file-scope objects of GlobalEffectManager.cpp, in address order; the enum
// name maps 0x0110ACB0..0x0110AF6F are in EffectEnumTables.cpp).

typedef LVector<SItemTypeNumberRecord>::Type     ItemTypeNumberRecords;
typedef LVector<SItemOptionVariantRecord>::Type  ItemOptionVariantRecords;

typedef LHashMap<LWString, DWORD>::Type          SkillIdByName;

// 0x0110AB28 / 0x0110AB2C: the skill ids by Basic_Code and the first skill id of each skill line by
// Basic_Group (InitializeSkillNameRegistries; heap objects, DestroyGlobalNameHashMaps).
static SkillIdByName* s_pSkillIdByCodeName;
static SkillIdByName* s_pSkillIdByGroupName;
// 0x0110AB30: the line of skilleffect.txt being read (-1 outside LoadSkillEffectTables); the
// assert message shows it.
static int s_nSkillEffectLine;
// 0x0110AB34: the character effect record used when neither the object nor its original object
// has one (FindCharLodData); 0 = none. The first id RegisterCharacterEffect files.
static DWORD s_dwDefaultCharLodId;
// 0x0110AB38 / 0x0110AB3C / 0x0110AB40: LoadHitCountResources.
IDirect3DBaseTexture9** g_ppCommonIconTextures;
SHitMarkTextures*       g_pHitMarkTextures;
SHitDigitTextures*      g_paHitDigitTextures;
// 0x0110AB44 / 0x0110AB6C: the interned file and name strings of the effect records (each text once;
// never freed): text -> its heap copy.
static LHashMap<LString, LString*>::Type   s_mapInternedNames;
static LHashMap<LWString, LWString*>::Type s_mapInternedWideNames;
// 0x0110AB94: the character effect records ("#section characterInfo") by ref object id.
static LHashMap<DWORD, SCharLodData*>::Type s_mapCharLodData;
// 0x0110ABBC: the same records in reading order; this list owns them.
static LList<SCharLodData*>::Type s_listCharLodData;
// 0x0110ABC8: the ids RegisterSkillEffectName gave to effect names nothing else resolves.
static LMap<LWString, DWORD>::Type s_mapSkillEffectIdByName;
// 0x0110ABD4: the "#section env" rows by name.
static LMap<LWString, SEnvironmentEffect>::Type s_mapEnvironmentEffect;
// 0x0110ABE0: the skill effect definitions by name (the original's name, from its assert text).
static LHashMap<LWString, SSkillEffectDef*>::Type g_sSkillEffMapStr;
// 0x0110AC08: the skill effect definitions by skill id (FindSkillEffectDef).
static LHashMap<DWORD, SSkillEffectDef*>::Type s_mapSkillEffectBySkill;
// 0x0110AC30: the skill effect definitions by effect id; this table owns them.
static LHashMap<DWORD, SSkillEffectDef*>::Type s_mapSkillEffectDef;
// 0x0110AC58: the skill lights by name (the original's name, from its assert text).
static LHashMap<LWString, SSkillLight*>::Type g_sSkillLightMap;
// 0x0110AC80: the option number of each weapon / shield (resinfo\itemoption.txt).
static LMap<DWORD, DWORD>::Type s_mapItemOption;
// 0x0110AC8C: the rows of each type number (resinfo\itemtypenumber.txt); owns the vectors.
static LMap<DWORD, ItemTypeNumberRecords*>::Type s_mapItemTypeNumber;
// 0x0110AC98: the option variant rows of each weapon / shield, the items sharing an
// OrgObjCodeName pointing at the same vector.
static LMap<DWORD, ItemOptionVariantRecords*>::Type s_mapItemOptionVariant;
// 0x0110ACA4: the same vectors once each, under the item of their row; owns the vectors.
static LMap<DWORD, ItemOptionVariantRecords*>::Type s_mapItemOptionVariantOwned;

// 0x0110AF70
LMap<DWORD, IDirect3DBaseTexture9*>::Type g_fortressIconTextures;

// 0x00EC7550: the name of the effect being read (written by the readers; the assert message
// shows it).
static LWString s_strCurrentEffectName;

CGlobalEffectManager g_GlobalEffectManager;   // 0x0110AF80

// The file-scope functions of GlobalEffectManager.cpp defined below.
static void ReadCharacterEffectRecord(CStringProcessW** ppLine);     // 0xA9AE80
static void ReadSkillEffectRecord(CStringProcessW** ppLine);         // 0xA9C470
static void ReadSkillObjectEffectRecord(CStringProcessW** ppLine);   // 0xA9D0F0
static void ReadSkillLightRecord(CStringProcessW** ppLine);          // 0xA9BA20
static void ReadEnvironmentEffectRecord(CStringProcessW** ppLine);   // 0xA98F90
static void InitializeSkillNameRegistries();                         // 0xA9BDF0
static void DestroyGlobalNameHashMaps();                             // 0xA990F0
static void FinalizeSkillEffectTables();                             // 0xA95310
static void LoadHitCountResources();                                 // 0xA92F70
static void ReleaseHitCountResources();                              // 0xA934A0

// ---------------------------------------------------------------------------------------------
// Helpers (inline in the original's loaders).

namespace
{
    typedef LMap<LWString, DWORD>::Type                 ItemIdByName;
    typedef LMap<LWString, LVector<DWORD>::Type>::Type  ItemIdsByOrgName;

    enum ESkillEffectSection
    {
        SECTION_NONE             = 0,
        SECTION_CHARACTER_INFO   = 1,
        SECTION_LIGHT            = 2,
        SECTION_SKILL_ANI_SET    = 3,   // skillaniset / skillaniset2
        SECTION_SKILL_EFFECT_SET = 4,
        SECTION_ENV              = 6
    };

    // A weapon (equipment TypeID3 6) or a shield (equipment TypeID3 4, TypeID4 1 or 2).
    bool IsWeaponOrShield(const SObjectDefinition* pRecord)
    {
        if ( pRecord->IsWeapon() )
            return true;
        return pRecord->IsEquipment() && pRecord->GetTID3() == 4
            && (pRecord->GetTID4() == 1 || pRecord->GetTID4() == 2);
    }

    // Every item by code name; every weapon / shield with an OrgObjCodeName under that name.
    void BuildItemNameIndexes(ItemIdByName& mapIdByName, ItemIdsByOrgName& mapIdsByOrgName)
    {
        LMap<DWORD, CItemData*>::Type* pItems = g_GlobalDataManager.GetItemDataMap();
        for ( LMap<DWORD, CItemData*>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it )
        {
            DWORD dwItemId = it->first;
            CItemData* pItem = it->second;
            mapIdByName.insert(ItemIdByName::value_type(pItem->GetRecord()->strCodeName, dwItemId));
            if ( IsWeaponOrShield(pItem->GetRecord()) && pItem->GetRecord()->strOrgObjCodeName.size() )
                mapIdsByOrgName[pItem->GetRecord()->strOrgObjCodeName].push_back(dwItemId);
        }
    }

    // The value of the item named like each OrgObjCodeName group also goes to the members of the
    // group that have none yet.
    template <class TMap>
    void ShareWithOrgNameGroups(TMap& map, const ItemIdByName& mapIdByName, const ItemIdsByOrgName& mapIdsByOrgName)
    {
        for ( ItemIdsByOrgName::const_iterator itGroup = mapIdsByOrgName.begin(); itGroup != mapIdsByOrgName.end();
              ++itGroup )
        {
            ItemIdByName::const_iterator itName = mapIdByName.find(itGroup->first);
            if ( itName == mapIdByName.end() )
                continue;
            typename TMap::iterator itValue = map.find(itName->second);
            if ( itValue == map.end() )
                continue;
            typename TMap::mapped_type value = itValue->second;
            const LVector<DWORD>::Type& vecMember = itGroup->second;
            for ( LVector<DWORD>::Type::const_iterator itMember = vecMember.begin(); itMember != vecMember.end();
                  ++itMember )
            {
                if ( map.find(*itMember) == map.end() )
                    map.insert(typename TMap::value_type(*itMember, value));
            }
        }
    }

    // The two indexes are emptied (the groups first) before the loader goes on.
    void ClearItemNameIndexes(ItemIdByName& mapIdByName, ItemIdsByOrgName& mapIdsByOrgName)
    {
        for ( ItemIdsByOrgName::iterator itGroup = mapIdsByOrgName.begin(); itGroup != mapIdsByOrgName.end(); ++itGroup )
            itGroup->second.clear();
        mapIdsByOrgName.clear();
        mapIdByName.clear();
    }

    // The text file pszPath of Media.pk2 into a new buffer (nul-terminated); *pnSize = its size.
    // A missing file only asserts (the read then fails on the invalid handle).
    char* ReadMediaTextFile(const char* pszPath, int* pnSize)
    {
        IFileManager* pFM = g_Game.m_pMediaFM;
        HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);
        if ( hFile == INVALID_HANDLE_VALUE )
            GlobalEffectAssert("hf != INVALID_HANDLE_VALUE");
        int nSize = (int)pFM->GetFileSize(hFile, NULL);
        char* pszText = new char[nSize + 1];
        pszText[nSize] = 0;
        DWORD dwRead;
        pFM->Read(hFile, pszText, nSize, &dwRead);
        pFM->Close(hFile);
        *pnSize = nSize;
        return pszText;
    }
}

// ---------------------------------------------------------------------------------------------

// 0xA76DD0
IDirect3DTexture9* CGlobalEffectManager::GetHitMarkTextures(BYTE byKind, IDirect3DTexture9** ppMark)
{
    // The block is four {shadow, mark} pairs indexed by the kind (pair 0 is never loaded).
    switch ( byKind )
    {
    case 1:
        *ppMark = g_pHitMarkTextures->pCritical;
        return g_pHitMarkTextures->pCriticalShadow;
    case 2:
        *ppMark = g_pHitMarkTextures->pBlocking;
        return g_pHitMarkTextures->pBlockingShadow;
    case 3:
        *ppMark = g_pHitMarkTextures->pResist;
        return g_pHitMarkTextures->pResistShadow;
    default:
        *ppMark = g_pHitMarkTextures->apReserved[1];
        return g_pHitMarkTextures->apReserved[0];
    }
}

// 0xA76E00
IDirect3DTexture9* CGlobalEffectManager::GetHitDigitTextures(BYTE byDigit, IDirect3DTexture9** ppDigit)
{
    *ppDigit = g_paHitDigitTextures[byDigit].pDigit;
    return g_paHitDigitTextures[byDigit].pShadow;
}

// 0xA7B2F0
void GlobalEffectAssert(const char* pszExpression)
{
    // The effect name is a wide string printed with %s (only its first character shows).
    if ( !BSAssertDialog(58, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalEffectManager.cpp", "LINE:%d <%s> <%s>",
                         s_nSkillEffectLine, pszExpression, s_strCurrentEffectName.c_str()) )
        __debugbreak();
}

// 0xA7B330 (the light / skill effect readers): "a,r,g,b" as one ARGB value (the first number in
// the high byte; the other three are cut to a byte each).
DWORD ReadPackedEffectColor(CStringProcessW* pStr)
{
    pStr->SkipBlanks();
    int nFirst = pStr->ReadInt(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    BYTE bySecond = (BYTE)pStr->ReadInt(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    BYTE byThird = (BYTE)pStr->ReadInt(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    BYTE byFourth = (BYTE)pStr->ReadInt(NULL, true);
    return (((((DWORD)nFirst << 8) | bySecond) << 8 | byThird) << 8) | byFourth;
}

// 0xA7F5A0 (the environment / character / skill object effect readers): "none" (vOut zeroed,
// FALSE) or "x,y,z" (TRUE).
BOOL ReadOptionalEffectVector(CStringProcessW* pStr, D3DXVECTOR3* pvOut)
{
    pStr->SkipBlanks();
    if ( pStr->m_nPos < pStr->m_nLen && pStr->m_pszLine[pStr->m_nPos] == L'n' )
    {
        STRING_SEPARATORS_W separators;
        separators.Add(L'\t', 0);
        LWString str;
        pStr->ReadToken(&str, &separators, true, false);
        if ( str.compare(0, str.size(), L"none", 4) != 0
          && !BSAssertDialog(602, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalEffectManager.cpp", "str == L\"none\"") )
            __debugbreak();
        pvOut->x = 0.0f;
        pvOut->y = 0.0f;
        pvOut->z = 0.0f;
        return FALSE;
    }
    pvOut->x = pStr->ReadFloat(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    pvOut->y = pStr->ReadFloat(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    pvOut->z = pStr->ReadFloat(NULL, true);
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// The interned strings (0x0110AB44 / 0x0110AB6C) and the name lookups.

namespace
{
    // 0xA9A6F0: the heap copy of psz, made on first use.
    LString* InternName(const char* psz)
    {
        LHashMap<LString, LString*>::Type::iterator it = s_mapInternedNames.find(LString(psz));
        if ( it != s_mapInternedNames.end() )
            return it->second;
        LString* pName = new LString(psz);
        s_mapInternedNames[*pName] = pName;
        return pName;
    }

    // 0xA9A830: the wide twin.
    LWString* InternWideName(const wchar_t* psz)
    {
        LHashMap<LWString, LWString*>::Type::iterator it = s_mapInternedWideNames.find(LWString(psz));
        if ( it != s_mapInternedWideNames.end() )
            return it->second;
        LWString* pName = new LWString(psz);
        s_mapInternedWideNames[*pName] = pName;
        return pName;
    }

    // In place, like the original's _wcslwr_s on the token buffer.
    void LowercaseToken(LWString& str)
    {
        if ( str.size() )
            _wcslwr_s(&str[0], str.size() + 1);
    }

    // 0xA94FE0: the skill record whose Basic_Code is strName; NULL if none.
    SSkillRecord* FindSkillByCodeName(const LWString& strName)
    {
        SkillIdByName::iterator it = s_pSkillIdByCodeName->find(strName);
        if ( it == s_pSkillIdByCodeName->end() )
            return NULL;
        return g_GlobalDataManager.FindSkillDataOnDemand(it->second)->GetRecord();
    }

    // 0xA95040: the record of the first skill of the skill line strName (Basic_Group); NULL if none.
    SSkillRecord* FindSkillByGroupName(const LWString& strName)
    {
        SkillIdByName::iterator it = s_pSkillIdByGroupName->find(strName);
        if ( it == s_pSkillIdByGroupName->end() )
            return NULL;
        return g_GlobalDataManager.FindSkillDataOnDemand(it->second)->GetRecord();
    }

    // 0xA9AE30: pData becomes the record of the character named strCodeName (the first one filed is
    // the default record). FALSE when there is no such character.
    BOOL RegisterCharacterEffect(const LWString& strCodeName, SCharLodData* pData)
    {
        SObjectDefinition* pObject = g_GlobalDataManager.FindObjectRecordByCodeName(strCodeName);
        if ( !pObject )
            return FALSE;
        DWORD dwRefObjId = pObject->dwID;
        s_mapCharLodData[dwRefObjId] = pData;
        if ( !s_dwDefaultCharLodId )
            s_dwDefaultCharLodId = dwRefObjId;
        return TRUE;
    }
}

// The twelve common icons (0x00EC7570..0x00EC76BF): the job marks, the rudiment / party monster
// icons and the fortress / aggressive / defensive marks (two sizes each).
static LString s_astrCommonIconNames[] =
{
    LString("interface\\ifcommon\\com_job_merchant.ddj"),
    LString("interface\\ifcommon\\com_job_thief.ddj"),
    LString("interface\\ifcommon\\com_job_hunter.ddj"),
    LString("interface\\ifcommon\\com_job_wanted_rank.ddj"),
    LString("icon\\etc\\icon_rudiment.ddj"),
    LString("icon\\item\\etc\\europe_partymob.ddj"),
    LString("icon\\etc\\mark_fortress2.ddj"),
    LString("icon\\etc\\mark_fortress3.ddj"),
    LString("icon\\etc\\mark_aggressive2.ddj"),
    LString("icon\\etc\\mark_aggressive3.ddj"),
    LString("icon\\etc\\mark_defensive2.ddj"),
    LString("icon\\etc\\mark_defensive3.ddj")
};
static const int kCommonIconCount = sizeof(s_astrCommonIconNames) / sizeof(s_astrCommonIconNames[0]);
static_assert(sizeof(s_astrCommonIconNames) / sizeof(s_astrCommonIconNames[0]) == 12, "entries of the original table");
static const int kHitDigitCount = 10;
static const char kHitCountPrefix[] = "interface\\hitcount\\hitcount_";

// 0x00EC76C0: the next id RegisterSkillEffectName hands out.
static DWORD s_dwNextSkillEffectId = 0xC1000000;

// 0xA92F70
static void LoadHitCountResources()
{
    g_ppCommonIconTextures = new IDirect3DBaseTexture9*[kCommonIconCount];
    g_pHitMarkTextures = new SHitMarkTextures;
    g_paHitDigitTextures = new SHitDigitTextures[kHitDigitCount];

    for ( int i = 0; i < kCommonIconCount; ++i )
        g_ppCommonIconTextures[i] = AcquireCachedTextureByName(s_astrCommonIconNames[i]);

    LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
    for ( LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = pFortresses->begin(); it != pFortresses->end(); ++it )
    {
        SSiegeFortressRecord* pFortress = it->second;
        if ( !pFortress )
            continue;
        // strText9C: the flag icon of the fortress.
        g_fortressIconTextures.insert(LMap<DWORD, IDirect3DBaseTexture9*>::Type::value_type(
            pFortress->dwID, AcquireCachedTextureByName(pFortress->strText9C)));
    }

    g_pHitMarkTextures->apReserved[1] = NULL;
    g_pHitMarkTextures->apReserved[0] = NULL;
    g_pHitMarkTextures->pCriticalShadow = AcquireCachedTextureByName(LString("interface\\hitcount\\critical_shadow.ddj"));
    g_pHitMarkTextures->pCritical = AcquireCachedTextureByName(LString("interface\\hitcount\\critical.ddj"));
    g_pHitMarkTextures->pBlockingShadow = AcquireCachedTextureByName(LString("interface\\hitcount\\blocking_shadow.ddj"));
    g_pHitMarkTextures->pBlocking = AcquireCachedTextureByName(LString("interface\\hitcount\\blocking.ddj"));
    g_pHitMarkTextures->pResistShadow = AcquireCachedTextureByName(LString("interface\\hitcount\\resist_shadow.ddj"));
    g_pHitMarkTextures->pResist = AcquireCachedTextureByName(LString("interface\\hitcount\\resist.ddj"));

    char szPath[256];
    for ( int nDigit = 0; nDigit < kHitDigitCount; ++nDigit )
    {
        sprintf_s(szPath, sizeof(szPath), "%s%1d_shadow.ddj", kHitCountPrefix, nDigit);
        g_paHitDigitTextures[nDigit].pShadow = AcquireCachedTextureByName(LString(szPath));
        sprintf_s(szPath, sizeof(szPath), "%s%1d.ddj", kHitCountPrefix, nDigit);
        g_paHitDigitTextures[nDigit].pDigit = AcquireCachedTextureByName(LString(szPath));
    }
}

// 0xA934A0
static void ReleaseHitCountResources()
{
    if ( !g_ppCommonIconTextures )
        return;
    // The blocks came from operator new, which is malloc in this CRT; the original frees them with
    // free (and leaves the three pointers set).
    free(g_pHitMarkTextures);
    free(g_paHitDigitTextures);
    free(g_ppCommonIconTextures);
    g_pHitMarkTextures = NULL;
    g_paHitDigitTextures = NULL;
    g_ppCommonIconTextures = NULL;

    for ( int i = 0; i < kCommonIconCount; ++i )
        ReleaseCachedTextureByName(s_astrCommonIconNames[i]);

    LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
    for ( LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = pFortresses->begin(); it != pFortresses->end(); ++it )
    {
        if ( it->second )
            ReleaseCachedTextureByName(it->second->strText9C);
    }

    ReleaseCachedTextureByName(LString("interface\\hitcount\\blocking_shadow.ddj"));
    ReleaseCachedTextureByName(LString("interface\\hitcount\\blocking.ddj"));
    ReleaseCachedTextureByName(LString("interface\\hitcount\\critical_shadow.ddj"));
    ReleaseCachedTextureByName(LString("interface\\hitcount\\critical.ddj"));
    ReleaseCachedTextureByName(LString("interface\\hitcount\\resist_shadow.ddj"));
    ReleaseCachedTextureByName(LString("interface\\hitcount\\resist.ddj"));

    char szPath[256];
    for ( int nDigit = 0; nDigit < kHitDigitCount; ++nDigit )
    {
        sprintf_s(szPath, sizeof(szPath), "%s%1d_shadow.ddj", kHitCountPrefix, nDigit);
        ReleaseCachedTextureByName(LString(szPath));
        sprintf_s(szPath, sizeof(szPath), "%s%1d.ddj", kHitCountPrefix, nDigit);
        ReleaseCachedTextureByName(LString(szPath));
    }
}

// (Rewrite accessor)
LHashMap<LWString, DWORD>::Type* GetSkillIdByCodeNameMap()
{
    return s_pSkillIdByCodeName;
}

// 0xA950A0
int ResolveNameToId(const wchar_t* pszName, int* pbGroup)
{
    LWString strName(pszName);
    SSkillRecord* pSkill = FindSkillByGroupName(strName);
    if ( pbGroup )
        *pbGroup = 0;
    if ( pSkill )
    {
        if ( pbGroup )
            *pbGroup = 1;
        return (int)pSkill->dwID;
    }
    pSkill = FindSkillByCodeName(strName);
    if ( pSkill )
        return (int)pSkill->dwID;

    int nId = (int)FindEffectEnumValue(g_mapSystemEffect, LWString(pszName));
    if ( nId == -1 )
    {
        LMap<LWString, DWORD>::Type::iterator it = s_mapSkillEffectIdByName.find(LWString(pszName));
        if ( it == s_mapSkillEffectIdByName.end() )
            return 0;
        nId = (int)it->second;
        if ( nId == -1 )
            return 0;
    }
    return nId;
}

// 0xA95240
int RegisterSkillEffectName(const wchar_t* pszName, int* pbGroup)
{
    int nId = ResolveNameToId(pszName, pbGroup);
    if ( !nId )
    {
        nId = (int)s_dwNextSkillEffectId++;
        s_mapSkillEffectIdByName[LWString(pszName)] = (DWORD)nId;
    }
    return nId;
}

// 0xA95310: per definition, the key / typed / last entries get their marks, the zero offsets lose
// their pointers and the light entry is noted; then each character record gets its spawn effect.
static void FinalizeSkillEffectTables()
{
    s_strCurrentEffectName.erase();
    for ( LHashMap<DWORD, SSkillEffectDef*>::Type::iterator it = s_mapSkillEffectDef.begin();
          it != s_mapSkillEffectDef.end(); ++it )
    {
        SSkillEffectDef* pDef = it->second;
        SSkillEffectPhase* pLastKey = NULL;
        SSkillEffectPhase* pLastTyped = NULL;
        SSkillEffectPhase* pLast = NULL;
        int nKeyEntries = 0;
        for ( int nPhase = 0; nPhase < SSkillEffectDef::PHASE_COUNT; ++nPhase )
        {
            SSkillEffectPhaseTable* pTable = pDef->apPhaseTables[nPhase];
            if ( !pTable )
                continue;
            // The default group (pTable->pDefaultGroup) is not visited: nothing reads it, and its entries
            // would take the last-entry marks from the indexed groups.
            for ( LVector<SSkillEffectPhaseGroup*>::Type::iterator itGroup = pTable->vecGroups.begin();
                  itGroup != pTable->vecGroups.end(); ++itGroup )
            {
                SSkillEffectPhaseGroup* pGroup = *itGroup;
                if ( !pGroup )
                    continue;
                int nGroupKeys = 0;
                for ( LVector<SSkillEffectPhase>::Type::iterator itEntry = pGroup->vecPhase.begin();
                      itEntry != pGroup->vecPhase.end(); ++itEntry )
                {
                    SSkillEffectPhase& entry = *itEntry;
                    pLast = &entry;
                    if ( entry.byFlags & SSkillEffectPhase::FLAG_KEY )
                    {
                        ++nGroupKeys;
                        pLastKey = &entry;
                    }
                    if ( (BYTE)(entry.byType - 3) <= 8 )
                        pLastTyped = &entry;
                    if ( (BYTE)(entry.byType - 7) <= 4 )
                        pDef->pLightPhase = &entry;
                    entry.pOffsetA = (entry.vOffsetA.x == 0.0f && entry.vOffsetA.y == 0.0f && entry.vOffsetA.z == 0.0f)
                                     ? NULL : &entry.vOffsetA;
                    entry.pOffsetB = (entry.vOffsetB.x == 0.0f && entry.vOffsetB.y == 0.0f && entry.vOffsetB.z == 0.0f)
                                     ? NULL : &entry.vOffsetB;
                }
                nKeyEntries += nGroupKeys;
                if ( nGroupKeys )
                {
                    pGroup->bHasKeyEntry = true;
                    if ( nPhase >= 3 && nPhase != 9 )
                        GlobalEffectAssert("i < 3 || i == 9");
                }
                else
                {
                    pGroup->bHasKeyEntry = false;
                }
            }
        }
        pDef->byKeyEntryCount = (BYTE)nKeyEntries;
        if ( pLastKey )
            pLastKey->byFlags |= SSkillEffectPhase::FLAG_LAST_KEY;
        if ( pLastTyped )
            pLastTyped->byFlags |= SSkillEffectPhase::FLAG_LAST_TYPED;
        if ( pLast )
            pLast->byFlags |= SSkillEffectPhase::FLAG_LAST;
    }

    for ( LHashMap<DWORD, SCharLodData*>::Type::iterator it = s_mapCharLodData.begin(); it != s_mapCharLodData.end(); ++it )
    {
        SCharLodData* pData = it->second;
        LWString strEffect = LWString(L"EFFECT_AM_") + *pData->pName;
        pData->dwSpawnEffectId = (DWORD)ResolveNameToId(strEffect.c_str(), NULL);
    }
}

// 0xA98F90
static void ReadEnvironmentEffectRecord(CStringProcessW** ppLine)
{
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);
    LWString strName;
    (*ppLine)->ReadToken(&strName, &separators, true, false);

    SEnvironmentEffect effect;
    for ( int i = 0; i < SEnvironmentEffect::VECTOR_COUNT; ++i )
    {
        if ( !ReadOptionalEffectVector(*ppLine, &effect.avVector[i]) )
            effect.avVector[i] = D3DXVECTOR3(-1.0f, -1.0f, -1.0f);
    }
    for ( int i = 0; i < SEnvironmentEffect::VALUE_COUNT; ++i )
        effect.afValue[i] = (*ppLine)->ReadFloat(NULL, true);
    s_mapEnvironmentEffect[strName] = effect;
}

// 0xA990F0
static void DestroyGlobalNameHashMaps()
{
    delete s_pSkillIdByCodeName;
    s_pSkillIdByCodeName = NULL;
    delete s_pSkillIdByGroupName;
    s_pSkillIdByGroupName = NULL;
}

// 0xA9AE80: one "#section characterInfo" row: <name> <sound class> <height> <ride type> <ride model>
// <model> <name> <bone> <x,y,z> <hit effect> <display effect> <flags>[,<sound>] <height>. A name
// "NAME001~005" files the record under NAME001 .. NAME005. A record no character takes is freed.
static void ReadCharacterEffectRecord(CStringProcessW** ppLine)
{
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);
    SCharLodData* pData = new SCharLodData;

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    LWString strName(strToken);
    pData->pName = InternWideName(strToken.c_str());
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pData->pSoundClass = InternWideName(strToken.c_str());
    pData->fHeight = (*ppLine)->ReadFloat(NULL, true) * 0.5f;
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pData->byRideMode = (BYTE)FindEffectEnumValue(g_mapEffectRideType, strToken);

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        pData->pRideModelFile = NULL;
    }
    else
    {
        LowercaseToken(strToken);
        pData->pRideModelFile = InternName(WideToLString(strToken).c_str());
        CheckFileExistsOrReportError(pData->pRideModelFile->c_str(), 1, NULL);
    }

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        pData->pModelFile28 = NULL;
    }
    else
    {
        LowercaseToken(strToken);
        pData->pModelFile28 = InternName(WideToLString(strToken.c_str()).c_str());
        CheckFileExistsOrReportError(pData->pModelFile28->c_str(), 1, NULL);
    }

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
        pData->pName2C = NULL;
    else
        pData->pName2C = InternWideName(strToken.c_str());

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
        pData->pEffectBoneName = NULL;
    else
        pData->pEffectBoneName = InternName(WideToLString(strToken).c_str());

    ReadOptionalEffectVector(*ppLine, &pData->vEffectOffset);
    (*ppLine)->SkipTo(L'\t', true);

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        // (The original leaves pHitEffectFile2 as operator new returned it.)
        pData->pHitEffectFile = NULL;
        pData->pHitEffectFile2 = NULL;
    }
    else
    {
        wchar_t szPath[512];
        swprintf_s(szPath, 512, L"hiteffect\\");
        LowercaseToken(strToken);
        wcscat_s(szPath, 512, strToken.c_str());
        wcscat_s(szPath, 512, L".efp");
        pData->pHitEffectFile = InternName(WideToLString(szPath).c_str());
        CheckFileExistsOrReportError(pData->pHitEffectFile->c_str(), 2, NULL);

        wcscpy_s(szPath, 512, L"hiteffect\\");
        strToken.assign(L"hit_2_greenblood", 16);
        LowercaseToken(strToken);
        wcscat_s(szPath, 512, strToken.c_str());
        wcscat_s(szPath, 512, L".efp");
        pData->pHitEffectFile2 = InternName(WideToLString(szPath).c_str());
        CheckFileExistsOrReportError(pData->pHitEffectFile2->c_str(), 2, NULL);
    }

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pData->byDisplayEffect = (BYTE)FindEffectEnumValue(g_mapEffectDisplay, strToken);
    int nFlags = (*ppLine)->ReadInt(NULL, true);
    pData->pSoundName = NULL;
    pData->byFlags = 0;
    if ( nFlags & 1 )
        pData->byFlags = 1;
    if ( nFlags & 2 )
    {
        if ( (*ppLine)->GetData() != L',' )
            GlobalEffectAssert("pStr->GetData() == L','");
        (*ppLine)->ReadToken(&strToken, &separators, true, false);
        pData->pSoundName = InternName(WideToLString(strToken).c_str());
    }
    if ( nFlags & 4 )
        pData->byFlags |= 4;
    pData->nConfiguredHeight = (short)(*ppLine)->ReadInt(NULL, true);

    int nLength = (int)strName.size();
    BOOL bRegistered = FALSE;
    if ( nLength >= 7 && strName[nLength - 4] == L'~' )
    {
        LWString strBase = strName.substr(0, nLength - 7);
        LWString strFirst = strName.substr(nLength - 7, 3);
        LWString strLast = strName.substr(nLength - 3, 3);
        int nFirst;
        int nLast;
        swscanf_s(strFirst.c_str(), L"%d", &nFirst);
        swscanf_s(strLast.c_str(), L"%d", &nLast);
        for ( int nNumber = nFirst; nNumber <= nLast; ++nNumber )
        {
            wchar_t szNumber[256];
            swprintf_s(szNumber, 256, L"%03d", nNumber);
            LWString strCodeName = strBase + szNumber;
            if ( RegisterCharacterEffect(strCodeName, pData) )
                bRegistered = TRUE;
        }
    }
    else
    {
        bRegistered = RegisterCharacterEffect(strName, pData);
    }
    if ( bRegistered )
        s_listCharLodData.push_back(pData);
    else
        delete pData;
}

// 0xA9BA20: one "#section light" row: <name> <type> <a,r,g,b> <duration ms> <range> <attenuation1>.
static void ReadSkillLightRecord(CStringProcessW** ppLine)
{
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);
    SSkillLight* pLight = new SSkillLight;

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( g_sSkillLightMap.find(strToken) != g_sSkillLightMap.end() )
        GlobalEffectAssert("it == g_sSkillLightMap.end()");
    g_sSkillLightMap[strToken] = pLight;
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pLight->byType = (BYTE)FindEffectEnumValue(g_mapEffectLightType, strToken);
    pLight->dwColor = ReadPackedEffectColor(*ppLine);
    pLight->fDuration = (float)((double)(*ppLine)->ReadInt(NULL, true) / 1000.0);
    pLight->fRange = (float)(*ppLine)->ReadInt(NULL, true);
    pLight->fAttenuation1 = (*ppLine)->ReadFloat(NULL, true);
}

// 0xA9BDF0 (LoadSkillEffectTables, once): the skill ids by Basic_Code, then the first skill of
// each skill line by Basic_Group.
static void InitializeSkillNameRegistries()
{
    if ( s_pSkillIdByCodeName )
        return;

    s_pSkillIdByCodeName = new SkillIdByName;
    LMap<DWORD, CSkillData*>::Type& mapSkill = g_GlobalDataManager.m_mapSkill;   // inline accessor 0x8CB830
    for ( LMap<DWORD, CSkillData*>::Type::iterator it = mapSkill.begin(); it != mapSkill.end(); ++it )
    {
        SSkillRecord* pRecord = it->second->GetRecord();
        (*s_pSkillIdByCodeName)[pRecord->strBasicCode] = pRecord->dwID;
    }

    s_pSkillIdByGroupName = new SkillIdByName;
    LMap<DWORD, LVector<DWORD>::Type*>::Type& mapGroups = g_GlobalDataManager.m_mapSkillIdsByGroup;   // 0x8CB840
    for ( LMap<DWORD, LVector<DWORD>::Type*>::Type::iterator it = mapGroups.begin(); it != mapGroups.end(); ++it )
    {
        LVector<DWORD>::Type& vecSkillIds = *it->second;
        SSkillRecord* pRecord = g_GlobalDataManager.FindSkillDataOnDemand(vecSkillIds[0])->GetRecord();
        (*s_pSkillIdByGroupName)[pRecord->strBasicGroup] = pRecord->dwID;
    }
}

// 0xA9C090: a new zeroed skill effect definition filed under pszName (asserts the name is new).
// For the skill effect readers (ReadSkillEffectRecord 0xA9C470 / ReadSkillObjectEffectRecord 0xA9D0F0).
SSkillEffectDef* CreateSkillEffectRecord(const wchar_t* pszName)
{
    if ( g_sSkillEffMapStr.find(LWString(pszName)) != g_sSkillEffMapStr.end() )
        GlobalEffectAssert("g_sSkillEffMapStr.find(pStr) == g_sSkillEffMapStr.end()");
    SSkillEffectDef* pDef = new SSkillEffectDef();
    g_sSkillEffMapStr[LWString(pszName)] = pDef;
    return pDef;
}

// 0xA9BBD0: the texture column of a skill effect row: "none" (pTextureName NULL, pTexture kept) or
// a texture of Particles.pk2 under textures\ (checked, then taken from the particle cache).
static void ReadOptionalEffectTexture(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators,
                                      SSkillAfterimage* pAfterimage)
{
    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    if ( strToken == L"none" )
    {
        pAfterimage->pTextureName = NULL;
        return;
    }
    LowercaseToken(strToken);
    wchar_t szPath[512];
    wcscpy_s(szPath, 512, L"textures\\");
    wcscat_s(szPath, 512, strToken.c_str());
    pAfterimage->pTextureName = InternName(WideToLString(szPath).c_str());
    CheckFileExistsOrReportError(pAfterimage->pTextureName->c_str(), 2, NULL);
    pAfterimage->pTexture = AcquireParticleTexture(*pAfterimage->pTextureName);
}

// Inline in ReadSkillEffectRecord: the interned file name of the token (lower-cased first with
// bLowercase); NULL for "none".
namespace
{
    LString* ReadEffectFileToken(LWString& strToken, bool bLowercase)
    {
        if ( strToken == L"none" )
            return NULL;
        if ( bLowercase )
            LowercaseToken(strToken);
        return InternName(WideToLString(strToken).c_str());
    }
}

// 0xA9C470: one "#section skillaniset" / "skillaniset2" row (tab / comma / quote separated). A
// skillaniset2 row starts with an on / off number; an "off" row only files its name in
// m_setDisabledName. The definition is filed under the row name's id (a skill line name files it
// under every skill of the line); a name already filed overwrites that definition's columns.
static void ReadSkillEffectRecord(CStringProcessW** ppLine)
{
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);
    separators.Add(L',', 0);
    separators.Add(L'"', 0);

    int bEnabled = 1;
    if ( g_GlobalEffectManager.m_bAniSet2 )
        bEnabled = (*ppLine)->ReadInt(NULL, true);
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( !bEnabled )
    {
        g_GlobalEffectManager.m_setDisabledName.insert(strToken);
        return;
    }

    s_strCurrentEffectName.assign(strToken, 0, LWString::npos);
    int bGroup;
    int nId = RegisterSkillEffectName(strToken.c_str(), &bGroup);
    SSkillEffectDef* pDef;
    LHashMap<DWORD, SSkillEffectDef*>::Type::iterator itDef = s_mapSkillEffectBySkill.find((DWORD)nId);
    if ( itDef == s_mapSkillEffectBySkill.end() )
    {
        pDef = CreateSkillEffectRecord(strToken.c_str());
        if ( !nId )
            nId = (int)g_GlobalEffectManager.m_dwNextEffectId++;
        s_mapSkillEffectDef[(DWORD)nId] = pDef;
        if ( nId != -1 )
        {
            if ( nId < 0 )
            {
                s_mapSkillEffectBySkill[(DWORD)nId] = pDef;
            }
            else
            {
                CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand((DWORD)nId);
                if ( bGroup && pSkill->GetRecord()->dwGroupID )
                {
                    LVector<DWORD>::Type* pSkillIds = g_GlobalDataManager.FindSkillGroup(pSkill->GetRecord()->dwGroupID);
                    for ( size_t i = 0; i < pSkillIds->size(); ++i )
                        s_mapSkillEffectBySkill[(*pSkillIds)[i]] = pDef;
                }
                else
                {
                    s_mapSkillEffectBySkill[(DWORD)nId] = pDef;
                }
            }
        }
    }
    else
    {
        pDef = itDef->second;
    }

    pDef->byLevel = (BYTE)(*ppLine)->ReadInt(NULL, true);
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->bColumn01 = FindEffectEnumValue(g_mapEffectBool, strToken) != 0;
    pDef->byColumn02 = (BYTE)(*ppLine)->ReadInt(NULL, true);
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    LowercaseToken(strToken);
    pDef->pFile04 = InternName(WideToLString(strToken).c_str());

    // Six animation columns, each a comma-separated list of g_mapEffectAnimation names.
    for ( int nGroup = 0; nGroup < SSkillEffectDef::ANIMATION_GROUP_COUNT; ++nGroup )
    {
        do
        {
            (*ppLine)->ReadToken(&strToken, &separators, true, false);
            DWORD dwAnimation = FindEffectEnumValue(g_mapEffectAnimation, strToken);
            if ( dwAnimation != (DWORD)-1 )
                pDef->aawAnimation[nGroup][pDef->abAnimationCount[nGroup]++] = (WORD)dwAnimation;
        }
        while ( (*ppLine)->GetData() == L',' );
    }

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->pName80 = ReadEffectFileToken(strToken, false);
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->afterimage.pFile = ReadEffectFileToken(strToken, true);
    pDef->afterimage.byKey = (BYTE)(*ppLine)->ReadInt(NULL, true);
    pDef->afterimage.dwColor = ReadPackedEffectColor(*ppLine);
    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->afterimage.dwBlend = FindEffectEnumValue(g_mapEffectBlend, strToken);
    ReadOptionalEffectTexture(*ppLine, &separators, &pDef->afterimage);

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->afterimage2.pFile = ReadEffectFileToken(strToken, true);
    pDef->afterimage2.byKey = pDef->afterimage.byKey;
    pDef->afterimage2.dwColor = pDef->afterimage.dwColor;
    pDef->afterimage2.dwBlend = pDef->afterimage.dwBlend;
    pDef->afterimage2.pTextureName = pDef->afterimage.pTextureName;
    pDef->afterimage2.pTexture = pDef->afterimage.pTexture;

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->pFileE4 = ReadEffectFileToken(strToken, true);
    if ( pDef->pFileE4 )
        CheckFileExistsOrReportError(WideToLString(strToken).c_str(), 2, NULL);

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        pDef->pFileE8 = NULL;
    }
    else
    {
        LowercaseToken(strToken);
        CheckFileExistsOrReportError(WideToLString(strToken).c_str(), 2, NULL);
        pDef->pFileE8 = InternName(WideToLString(strToken).c_str());
    }

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->pLight = NULL;
    if ( strToken != L"none" )
    {
        LHashMap<LWString, SSkillLight*>::Type::iterator itLight = g_sSkillLightMap.find(strToken);
        // A missing light only goes to the original's disabled debug log ("Skill Light Set(%s)").
        if ( itLight != g_sSkillLightMap.end() )
            pDef->pLight = itLight->second;
    }
    pDef->dwB8 = 0;

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        pDef->byVisualKind = 0;
        pDef->pVisualFile = NULL;
    }
    else
    {
        // The type comes from the last three characters (the extension).
        LWString strExtension(strToken.c_str() + strToken.size() - 3);
        pDef->byVisualKind = (BYTE)FindEffectEnumValue(g_mapEffectResourceType, strExtension);
        pDef->pVisualFile = InternName(WideToLString(strToken).c_str());
    }

    (*ppLine)->ReadToken(&strToken, &separators, true, false);
    pDef->byRotation = (BYTE)FindEffectEnumValue(g_mapEffectRotation, strToken);
    pDef->bColumnF9 = (*ppLine)->ReadInt(NULL, true) != 0;
    pDef->bColumnFA = (*ppLine)->ReadInt(NULL, true) != 0;
}

// Inline in ReadSkillObjectEffectRecord.
namespace
{
    // g_mapEffectResourceType of a sound file: its path gets the sound folder in front.
    const BYTE kResourceKindSound = 3;
    const wchar_t kSoundFolder[] = L"prim\\snd\\";   // 0x00DE7B24

    float DegreesToRadians(double fDegrees)
    {
        return (float)(fDegrees / 360.0 * 6.2831854820251465);
    }

    // The comma between two numbers of a column (asserted; the original has both spellings of the
    // assert text).
    void ExpectComma(CStringProcessW* pLine, const char* pszExpression)
    {
        if ( pLine->GetData() != L',' )
            GlobalEffectAssert(pszExpression);
    }

    // "r,g,b" as an opaque ARGB colour.
    DWORD ReadOpaqueColor(CStringProcessW* pLine)
    {
        BYTE byRed = (BYTE)pLine->ReadInt(NULL, true);
        ExpectComma(pLine, "pStr->GetData() == L','");
        BYTE byGreen = (BYTE)pLine->ReadInt(NULL, true);
        ExpectComma(pLine, "pStr->GetData() == L','");
        BYTE byBlue = (BYTE)pLine->ReadInt(NULL, true);
        return 0xFF000000 | ((DWORD)byRed << 16) | ((DWORD)byGreen << 8) | byBlue;
    }

    // The interned name copy is lower-cased in place (its map key keeps the original case).
    void LowercaseInternedName(LString* pName)
    {
        if ( pName->size() )
            _strlwr_s(&(*pName)[0], pName->size() + 1);
    }

    // g_mapEffectResourceType of the file extension (the last three characters of strFile).
    BYTE FindResourceKind(const LWString& strFile)
    {
        return (BYTE)FindEffectEnumValue(g_mapEffectResourceType, LWString(strFile.c_str() + strFile.size() - 3));
    }

    // A target column other than "none" / '*': '@' + name (*pwKind kept), '#' + name (TARGET_HASH)
    // or a plain name (TARGET_NAME); the interned name without its marker.
    LString* ReadTargetName(const LWString& strToken, WORD* pwKind)
    {
        int nSkip = 0;
        if ( strToken[0] == L'@' )
        {
            nSkip = 1;
        }
        else if ( strToken[0] == L'#' )
        {
            *pwKind = SSkillEffectPhase::TARGET_HASH;
            nSkip = 1;
        }
        else
        {
            *pwKind = SSkillEffectPhase::TARGET_NAME;
        }
        return InternName(WideToLString(strToken).c_str() + nSkip);
    }

    // A sound column: NULL for "none", else the interned lower-case path under the sound folder.
    LString* ReadSoundPath(LWString& strToken)
    {
        if ( strToken == L"none" )
            return NULL;
        LowercaseToken(strToken);
        wchar_t szPath[512];
        wcscpy_s(szPath, 512, kSoundFolder);
        wcscat_s(szPath, 512, strToken.c_str());
        return InternName(WideToLString(szPath).c_str());
    }
}

// 0xA9D0F0: one "#section skilleffectset" row (tab / '|' / comma / quote separated): an effect entry
// (SSkillEffectPhase) of a skill effect definition, appended to the group of its phase. The
// definition is the one filed under the row name's id, else the one of that name, else a new one
// filed under the next free effect id. A name switched off by skillaniset2 (m_setDisabledName) is
// only read when its id already has a definition.
static void ReadSkillObjectEffectRecord(CStringProcessW** ppLine)
{
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);
    separators.Add(L'|', 0);
    separators.Add(L',', 0);
    separators.Add(L'"', 0);
    CStringProcessW* pLine = *ppLine;

    pLine->ReadToken(&strToken, &separators, true, false);
    pLine->ReadToken(&strToken, &separators, true, false);
    if ( g_GlobalEffectManager.m_setDisabledName.find(strToken) != g_GlobalEffectManager.m_setDisabledName.end() )
    {
        int nId = ResolveNameToId(strToken.c_str(), NULL);
        if ( !nId || s_mapSkillEffectBySkill.find((DWORD)nId) == s_mapSkillEffectBySkill.end() )
            return;
    }

    s_strCurrentEffectName.assign(strToken, 0, LWString::npos);
    DWORD dwId = (DWORD)RegisterSkillEffectName(strToken.c_str(), NULL);
    SSkillEffectDef* pDef;
    LHashMap<DWORD, SSkillEffectDef*>::Type::iterator itDef = s_mapSkillEffectBySkill.find(dwId);
    if ( itDef == s_mapSkillEffectBySkill.end() )
    {
        pDef = g_GlobalEffectManager.FindSkillEffectDefByName(strToken);
        if ( !pDef )
        {
            pDef = CreateSkillEffectRecord(strToken.c_str());
            s_mapSkillEffectDef[g_GlobalEffectManager.m_dwNextEffectId++] = pDef;
        }
    }
    else
    {
        pDef = itDef->second;
    }

    SSkillEffectPhase entry;
    memset(&entry, 0, sizeof(entry));
    pLine->ReadToken(&strToken, &separators, true, false);
    entry.byAniType = (BYTE)FindEffectEnumValue(g_mapEffectSkillPhase, strToken);
    int nGroup = pLine->ReadInt(NULL, true);
    entry.byGroupIndex = (BYTE)nGroup;
    pLine->ReadToken(&strToken, &separators, true, false);
    entry.byFlags = FindEffectEnumValue(g_mapEffectBool, strToken) != 0 ? SSkillEffectPhase::FLAG_KEY : 0;
    do
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        entry.byHitTypeMask |= (BYTE)FindEffectEnumValue(g_mapEffectHitType, strToken);
    }
    while ( pLine->GetData() == L'|' );

    pLine->ReadToken(&strToken, &separators, true, false);
    entry.byBaseType = (BYTE)FindEffectEnumValue(g_mapEffectBaseType, strToken);
    entry.byColumn05 = (BYTE)pLine->ReadInt(NULL, true);
    entry.byColumn06 = (BYTE)pLine->ReadInt(NULL, true);
    entry.byColumn07 = (BYTE)pLine->ReadInt(NULL, true);
    entry.byColumn08 = (BYTE)pLine->ReadInt(NULL, true);
    pLine->SkipBlanks();
    entry.byRepeatCount = (BYTE)pLine->ReadInt(NULL, true);
    pLine->SkipBlanks();
    entry.wColumn0A = (WORD)pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == ','");
    entry.wColumn0C = (WORD)pLine->ReadInt(NULL, true);
    pLine->SkipBlanks();
    pLine->ReadToken(&strToken, &separators, true, false);
    entry.byType = (BYTE)FindEffectEnumValue(g_mapEffectAttachType, strToken);
    pLine->ReadToken(&strToken, &separators, true, false);
    entry.byMoveType = (BYTE)FindEffectEnumValue(g_mapEffectMoveType, strToken);
    ExpectComma(pLine, "pStr->GetData() == ','");
    entry.wColumn10 = (WORD)pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == ','");
    entry.wColumn12 = (WORD)pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == ','");
    entry.wColumn14 = (WORD)pLine->ReadInt(NULL, true);
    entry.nColumn18 = pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == ','");
    entry.nColumn1C = pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == ','");
    entry.nColumn20 = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, &separators, true, false);
    entry.bColumn24 = FindEffectEnumValue(g_mapEffectBool, strToken) != 0;
    ExpectComma(pLine, "pStr->GetData() == L','");
    entry.fAngle28 = DegreesToRadians(pLine->ReadInt(NULL, true));
    ExpectComma(pLine, "pStr->GetData() == L','");
    entry.fColumn2C = (float)pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == L','");
    entry.fColumn30 = (float)pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == L','");
    entry.wColumn34 = (WORD)pLine->ReadInt(NULL, true);
    ExpectComma(pLine, "pStr->GetData() == L','");
    pLine->ReadToken(&strToken, &separators, true, false);
    entry.bColumn36 = FindEffectEnumValue(g_mapEffectBool, strToken) != 0;

    // The folder of the resource file ("none": none), then the file ("WEAPON": the weapon itself).
    wchar_t szFolder[512];
    pLine->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
        szFolder[0] = 0;
    else
        wcscpy_s(szFolder, 512, strToken.c_str());
    pLine->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        entry.byResourceKind = 0;
        entry.pResourceFile = NULL;
    }
    else if ( strToken == L"WEAPON" )
    {
        entry.byResourceKind = 5;
        entry.pResourceFile = NULL;
    }
    else
    {
        LowercaseToken(strToken);
        BYTE byKind = FindResourceKind(strToken);
        entry.byResourceKind = byKind;
        LString* pFile;
        if ( byKind == kResourceKindSound )
        {
            wchar_t szPath[512];
            wcscpy_s(szPath, 512, kSoundFolder);
            wcscat_s(szPath, 512, szFolder);
            wcscat_s(szPath, 512, strToken.c_str());
            pFile = InternName(WideToLString(szPath).c_str());
        }
        else
        {
            wcscat_s(szFolder, 512, strToken.c_str());
            pFile = InternName(WideToLString(szFolder).c_str());
        }
        entry.pResourceFile = pFile;
        LowercaseInternedName(pFile);
        CheckFileExistsOrReportError(pFile->c_str(), byKind, NULL);
    }

    // The two target columns, each followed by its offset vector.
    entry.wTargetKindA = SSkillEffectPhase::TARGET_NONE_OR_AT;
    pLine->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        entry.pTargetA = NULL;
    }
    else if ( strToken[0] == L'*' )
    {
        entry.wTargetKindA = SSkillEffectPhase::TARGET_STAR;
        entry.pTargetA = NULL;
    }
    else
    {
        entry.pTargetA = ReadTargetName(strToken, &entry.wTargetKindA);
    }
    ReadOptionalEffectVector(pLine, &entry.vOffsetA);

    entry.wTargetKindB = SSkillEffectPhase::TARGET_NONE_OR_AT;
    pLine->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        entry.pTargetB = NULL;
    }
    else if ( strToken[0] == L'*' )
    {
        // Not in the original (fix): '*' in the second column sets the second column's fields only; the
        // original changes wTargetKindA and pTargetA.
        entry.wTargetKindB = SSkillEffectPhase::TARGET_STAR_B;
        entry.pTargetB = NULL;
    }
    else
    {
        entry.pTargetB = ReadTargetName(strToken, &entry.wTargetKindB);
    }
    ReadOptionalEffectVector(pLine, &entry.vOffsetB);

    pLine->ReadToken(&strToken, &separators, true, false);
    if ( strToken == L"none" )
    {
        entry.pFile74 = NULL;
    }
    else
    {
        LowercaseToken(strToken);
        LString* pFile = InternName(WideToLString(strToken).c_str());
        entry.pFile74 = pFile;
        CheckFileExistsOrReportError(pFile->c_str(), FindResourceKind(strToken), NULL);
    }

    // The angle: up to 360 as it is, up to 720 and above as whole turns plus the rest.
    int nDegrees = pLine->ReadInt(NULL, true);
    if ( !nDegrees )
    {
        entry.fRotation = 0.0f;
    }
    else if ( nDegrees <= 360 )
    {
        entry.byRotationTurns = 0;
        entry.fRotation = DegreesToRadians(nDegrees);
    }
    else if ( nDegrees <= 720 )
    {
        entry.byRotationTurns = 1;
        entry.fRotation = DegreesToRadians(nDegrees - 360);
    }
    else
    {
        entry.byRotationTurns = 2;
        entry.fRotation = DegreesToRadians(nDegrees - 720);
    }

    pLine->ReadToken(&strToken, &separators, true, false);
    entry.dwScriptFlags = FindEffectEnumValue(g_mapEffectScriptFlag, strToken);
    switch ( entry.dwScriptFlags )
    {
    case SSkillEffectPhase::SCRIPT_ROTATE:
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.fScriptAngle = DegreesToRadians(pLine->ReadFloat(NULL, true));
        break;
    case SSkillEffectPhase::SCRIPT_COLOR:
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.dwColorFrom = ReadOpaqueColor(pLine);
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.dwColorTo = ReadOpaqueColor(pLine);
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.nColorTime = pLine->ReadInt(NULL, true);
        break;
    case SSkillEffectPhase::SCRIPT_0x1000:
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.fScript8C = pLine->ReadFloat(NULL, true);
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.fScriptSeconds90 = (float)(pLine->ReadInt(NULL, true) * (double)0.001f);
        break;
    case SSkillEffectPhase::SCRIPT_0x2000:
        ExpectComma(pLine, "pStr->GetData() == L','");
        entry.fScript94 = pLine->ReadFloat(NULL, true);
        break;
    }

    pLine->ReadToken(&strToken, &separators, true, false);
    entry.pSound98 = ReadSoundPath(strToken);
    pLine->ReadToken(&strToken, &separators, true, false);
    entry.pSound9C = ReadSoundPath(strToken);

    if ( entry.byAniType >= SSkillEffectDef::PHASE_COUNT
      && !BSAssertDialog(1569, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalEffectManager.cpp",
                         "SETOE.m_byAniType < MAX_SKILL_EFF_TABLE") )
        __debugbreak();

    // The entry goes to its group of its phase (group -1: the default group).
    SSkillEffectPhaseTable*& pTable = pDef->apPhaseTables[entry.byAniType];
    if ( !pTable )
        pTable = new SSkillEffectPhaseTable();
    // Only a group of its own grows the group vector (the original grows it to 256 entries for group
    // -1, byte 0xFF).
    while ( nGroup >= 0 && pTable->vecGroups.size() <= entry.byGroupIndex )
        pTable->vecGroups.push_back(NULL);
    SSkillEffectPhaseGroup* pGroup;
    if ( nGroup < 0 )
    {
        if ( !pTable->pDefaultGroup )
            pTable->pDefaultGroup = new SSkillEffectPhaseGroup();
        pGroup = pTable->pDefaultGroup;
    }
    else
    {
        SSkillEffectPhaseGroup*& pSlot = pTable->vecGroups[entry.byGroupIndex];
        if ( !pSlot )
            pSlot = new SSkillEffectPhaseGroup();
        pGroup = pSlot;
    }
    pGroup->vecPhase.push_back(entry);
}

// 0xA9F220. The two values are stored after the containers are built (in the body).
CGlobalEffectManager::CGlobalEffectManager()
{
    m_bAniSet2 = false;
    m_dwNextEffectId = 0xC0000000;
}

// 0xA9EA70
CGlobalEffectManager::~CGlobalEffectManager()
{
    m_setID.clear();
}

// 0xA9EB60
void CGlobalEffectManager::LoadSkillEffectTables()
{
    InitializeSkillNameRegistries();

    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), "%stextdata\\skilleffect.txt", g_Game.m_settings.strMediaPath.c_str());
    IFileManager* pFM = g_Game.m_pMediaFM;
    HANDLE hFile = pFM->Open(szPath, GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        GlobalEffectAssert("hf != INVALID_HANDLE_VALUE");
    int nChars = (int)(pFM->GetFileSize(hFile, NULL) >> 1);
    wchar_t* pwszText = new wchar_t[nChars + 1];
    pwszText[nChars] = 0;
    DWORD dwRead;
    pFM->Read(hFile, pwszText, nChars * sizeof(wchar_t), &dwRead);
    pFM->Close(hFile);
    pwszText[nChars] = 0;

    // UTF-16 after the byte order mark; tab-separated columns.
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pwszText + 1, nChars - 1);
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);

    int nSection = SECTION_NONE;
    CStringProcessW* pLine = reader.NextNonEmptyLine();
    while ( pLine )
    {
        s_nSkillEffectLine = reader.m_nLine;
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken == L"#section" )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( strToken == L"characterInfo" )
                nSection = SECTION_CHARACTER_INFO;
            else if ( strToken == L"light" )
                nSection = SECTION_LIGHT;
            else if ( strToken == L"skillaniset" )
            {
                m_bAniSet2 = false;
                nSection = SECTION_SKILL_ANI_SET;
            }
            else if ( strToken == L"skillaniset2" )
            {
                m_bAniSet2 = true;
                nSection = SECTION_SKILL_ANI_SET;
            }
            else if ( strToken == L"skilleffectset" )
                nSection = SECTION_SKILL_EFFECT_SET;
            else if ( strToken == L"env" )
                nSection = SECTION_ENV;
        }
        else
        {
            // A row of the current section: the reader starts at the first column again.
            pLine->m_nPos = 0;
            switch ( nSection )
            {
            case SECTION_CHARACTER_INFO:
                ReadCharacterEffectRecord(&pLine);
                break;
            case SECTION_LIGHT:
                ReadSkillLightRecord(&pLine);
                break;
            case SECTION_SKILL_ANI_SET:
                ReadSkillEffectRecord(&pLine);
                break;
            case SECTION_SKILL_EFFECT_SET:
                ReadSkillObjectEffectRecord(&pLine);
                break;
            case SECTION_ENV:
                ReadEnvironmentEffectRecord(&pLine);
                break;
            }
        }
        pLine = reader.NextNonEmptyLine();
    }
    delete[] pwszText;

    FinalizeSkillEffectTables();
    LoadHitCountResources();
    s_strCurrentEffectName.erase();
    s_nSkillEffectLine = -1;
}

// 0xA9F2E0
void CGlobalEffectManager::LoadItemOptionAndTypeNumberTables()
{
    ItemIdByName mapIdByName;
    ItemIdsByOrgName mapIdsByOrgName;
    BuildItemNameIndexes(mapIdByName, mapIdsByOrgName);

    // itemoption.txt: <item code name> <option number>.
    int nSize;
    char* pszText = ReadMediaTextFile("resinfo\\itemoption.txt", &nSize);
    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, nSize);
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    LString strToken;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        ItemIdByName::iterator itName = mapIdByName.find(MultiToLWString(strToken));
        pLine->ReadToken(&strToken, &separators, true, false);
        DWORD dwOption = (DWORD)atol(strToken.c_str());
        if ( itName != mapIdByName.end() )
            s_mapItemOption.insert(LMap<DWORD, DWORD>::Type::value_type(itName->second, dwOption));
    }
    ShareWithOrgNameGroups(s_mapItemOption, mapIdByName, mapIdsByOrgName);
    ClearItemNameIndexes(mapIdByName, mapIdsByOrgName);
    delete[] pszText;

    // itemtypenumber.txt: <type number> and the record columns; the rows of a number are appended
    // to its vector. The record is not reset between rows (a float column without its commas keeps
    // the previous row's values).
    pszText = ReadMediaTextFile("resinfo\\itemtypenumber.txt", &nSize);
    CStringLineReader typeReader(TRUE, TRUE);
    typeReader.Attach(pszText, nSize);
    SItemTypeNumberRecord record;
    while ( CStringProcess* pLine = typeReader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        DWORD dwTypeNumber = (DWORD)atol(strToken.c_str());
        ItemTypeNumberRecords* pRecords;
        LMap<DWORD, ItemTypeNumberRecords*>::Type::iterator it = s_mapItemTypeNumber.find(dwTypeNumber);
        if ( it == s_mapItemTypeNumber.end() )
        {
            pRecords = new ItemTypeNumberRecords;
            s_mapItemTypeNumber.insert(LMap<DWORD, ItemTypeNumberRecords*>::Type::value_type(dwTypeNumber, pRecords));
        }
        else
        {
            pRecords = it->second;
        }

        pLine->ReadToken(&strToken, &separators, true, false);
        record.byColumn2 = (BYTE)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatPair(strToken.c_str(), record.afColumn3);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.strColumn4.assign(strToken, 0, LString::npos);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.byColumn5 = (BYTE)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        record.byColumn6 = (BYTE)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatTriple(strToken.c_str(), record.afColumn7);
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatTriple(strToken.c_str(), record.afColumn8);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.dwColumn9 = (DWORD)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        record.bColumn10 = atol(strToken.c_str()) != 0;
        pRecords->push_back(record);
    }
    delete[] pszText;
}

// 0xAA0270
void CGlobalEffectManager::LoadItemOptionVariantTable(const char* pszPath)
{
    typedef LMap<DWORD, ItemOptionVariantRecords*>::Type VariantMap;

    ItemIdByName mapIdByName;
    ItemIdsByOrgName mapIdsByOrgName;
    BuildItemNameIndexes(mapIdByName, mapIdsByOrgName);

    // <item code name> <column 2> <percent> <column 4> <x,y,z> [<column 6> [<column 7>]]; a row of
    // an unknown item is skipped.
    int nSize;
    char* pszText = ReadMediaTextFile(pszPath, &nSize);
    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, nSize);
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    LString strToken;
    SItemOptionVariantRecord record;
    record.fColumn3Percent = 1.0f;
    record.byMinPlus = 0;
    record.byMaxPlus = 0xFF;   // (char)-1
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        ItemIdByName::iterator itName = mapIdByName.find(MultiToLWString(strToken));
        if ( itName == mapIdByName.end() )
            continue;

        DWORD dwItemId = itName->second;
        ItemOptionVariantRecords* pRecords;
        VariantMap::iterator it = s_mapItemOptionVariant.find(dwItemId);
        if ( it == s_mapItemOptionVariant.end() )
        {
            pRecords = new ItemOptionVariantRecords;
            s_mapItemOptionVariant.insert(VariantMap::value_type(dwItemId, pRecords));
            s_mapItemOptionVariantOwned.insert(VariantMap::value_type(dwItemId, pRecords));
        }
        else
        {
            pRecords = it->second;
        }

        pLine->ReadToken(&strToken, &separators, true, false);
        record.strColumn2.assign(strToken, 0, LString::npos);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.fColumn3Percent = (float)((double)atol(strToken.c_str()) / 100.0);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.strColumn4.assign(strToken, 0, LString::npos);
        record.afColumn5[0] = 0.0f;
        record.afColumn5[1] = 0.0f;
        record.afColumn5[2] = 0.0f;
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatTriple(strToken.c_str(), record.afColumn5);
        if ( pLine->ReadToken(&strToken, &separators, true, false) && strToken.size() )
            record.byMinPlus = (BYTE)atol(strToken.c_str());
        else
            record.byMinPlus = 0;
        if ( pLine->ReadToken(&strToken, &separators, true, false) && strToken.size() )
            record.byMaxPlus = (BYTE)atol(strToken.c_str());
        else
            record.byMaxPlus = 0xFF;   // (char)-1
        pRecords->push_back(record);
    }
    ShareWithOrgNameGroups(s_mapItemOptionVariant, mapIdByName, mapIdsByOrgName);
    ClearItemNameIndexes(mapIdByName, mapIdsByOrgName);
    delete[] pszText;
}

// 0xA95D30
SCharLodData* CGlobalEffectManager::FindCharLodData(DWORD dwRefObjId, const SObjectDefinition* pFallback)
{
    DWORD dwKey = dwRefObjId;
    for ( ;; )
    {
        LHashMap<DWORD, SCharLodData*>::Type::iterator it = s_mapCharLodData.find(dwKey);
        if ( it != s_mapCharLodData.end() )
            return it->second;
        if ( pFallback )
        {
            dwKey = pFallback->dwOrgObjID;
            pFallback = NULL;
        }
        else
        {
            // NULL once the default id missed too (the original looks it up again forever).
            if ( !s_dwDefaultCharLodId || dwKey == s_dwDefaultCharLodId )
                return NULL;
            dwKey = s_dwDefaultCharLodId;
        }
    }
}

// 0xA93900
SItemTypeNumberRecord* CGlobalEffectManager::FindItemTypeNumberRecord(DWORD dwItemId, DWORD dwLevel)
{
    LMap<DWORD, DWORD>::Type::iterator itOption = s_mapItemOption.find(dwItemId);
    if ( itOption == s_mapItemOption.end() )
        return NULL;
    LMap<DWORD, ItemTypeNumberRecords*>::Type::iterator itRows = s_mapItemTypeNumber.find(itOption->second);
    if ( itRows == s_mapItemTypeNumber.end() )
        return NULL;

    SItemTypeNumberRecord* pBest = NULL;
    int nBestLevel = -1;
    ItemTypeNumberRecords& vecRows = *itRows->second;
    for ( ItemTypeNumberRecords::iterator it = vecRows.begin(); it != vecRows.end(); ++it )
    {
        int nLevel = it->byColumn2;
        if ( dwLevel >= (DWORD)nLevel && nBestLevel < nLevel )
        {
            nBestLevel = nLevel;
            pBest = &*it;
        }
    }
    return pBest;
}

// 0xA93A80
LVector<SItemOptionVariantRecord>::Type* CGlobalEffectManager::FindItemOptionVariants(DWORD dwItemId)
{
    LMap<DWORD, ItemOptionVariantRecords*>::Type::iterator it = s_mapItemOptionVariant.find(dwItemId);
    if ( it == s_mapItemOptionVariant.end() )
        return NULL;
    return it->second;
}

// 0xA95DC0
SSkillEffectDef* CGlobalEffectManager::FindSkillEffectDef(int nSkillId)
{
    int nKey = nSkillId;
    CSkillData* pSkill = NULL;
    if ( nSkillId >= 0 )
    {
        pSkill = g_GlobalDataManager.FindSkillDataOnDemand((DWORD)nSkillId);
        DWORD dwOriginal = pSkill->GetRecord()->dwBasicOriginal;
        if ( dwOriginal )
            nKey = (int)dwOriginal;
    }

    LHashMap<DWORD, SSkillEffectDef*>::Type::iterator it = s_mapSkillEffectBySkill.find((DWORD)nKey);
    if ( it != s_mapSkillEffectBySkill.end() )
        return it->second;

    // A developer line: "<group>(<name>)(<id>) skill was not staged" (Hangul).
    const DWORD kMissingEffectColor = 0xFFFF1E00;
    const int   kMissingEffectChannel = 255;
    if ( g_pCGInterface && g_pLocalPlayer->GetAccountFlag0() )
    {
        if ( pSkill )
        {
            SSkillRecord* pRecord = pSkill->GetRecord();
            g_pCGInterface->ShowSystemMessageColorFormat(kMissingEffectChannel, kMissingEffectColor, 1,
                                         L"%s(%s)(%d) \xC2A4\xD0AC\xC774 \xC5F0\xCD9C \xB418\xC9C0 \xC54A\xC558\xB2E4",
                                         pRecord->strBasicGroup.c_str(), pRecord->strBasicName.c_str(), nKey);
        }
        else
        {
            g_pCGInterface->ShowSystemMessageColorFormat(kMissingEffectChannel, kMissingEffectColor, 1,
                                         L"%d \xC2A4\xD0AC\xC774 \xC5F0\xCD9C \xB418\xC9C0 \xC54A\xC558\xB2E4", nKey);
        }
    }
    return NULL;
}

// 0xA95F10
SSkillEffectDef* CGlobalEffectManager::FindSkillEffectDefByName(const LWString& strName)
{
    LHashMap<LWString, SSkillEffectDef*>::Type::iterator it = g_sSkillEffMapStr.find(strName);
    if ( it == g_sSkillEffMapStr.end() )
        return NULL;
    return it->second;
}

// 0xA95A70
void CGlobalEffectManager::ClearItemOptionTables()
{
    s_mapItemOption.clear();
    for ( LMap<DWORD, ItemTypeNumberRecords*>::Type::iterator it = s_mapItemTypeNumber.begin();
          it != s_mapItemTypeNumber.end(); ++it )
    {
        delete it->second;
    }
    s_mapItemTypeNumber.clear();
}

// 0xA95BB0
void CGlobalEffectManager::ClearItemOptionVariantTables()
{
    for ( LMap<DWORD, ItemOptionVariantRecords*>::Type::iterator it = s_mapItemOptionVariantOwned.begin();
          it != s_mapItemOptionVariantOwned.end(); ++it )
    {
        it->second->clear();
        delete it->second;
    }
    // The owning map keeps its (now dangling) entries; only the lookup map is emptied.
    s_mapItemOptionVariant.clear();
}

// 0xA991C0
void CGlobalEffectManager::ClearSkillEffectTables()
{
    for ( LHashMap<DWORD, SSkillEffectDef*>::Type::iterator it = s_mapSkillEffectDef.begin();
          it != s_mapSkillEffectDef.end(); ++it )
    {
        SSkillEffectDef* pDef = it->second;
        if ( pDef->afterimage.pTextureName && pDef->afterimage.pTexture )
            ReleaseParticleTextureNow(*pDef->afterimage.pTextureName);
        for ( int nPhase = 0; nPhase < SSkillEffectDef::PHASE_COUNT; ++nPhase )
        {
            SSkillEffectPhaseTable* pTable = pDef->apPhaseTables[nPhase];
            if ( !pTable )
                continue;
            for ( LVector<SSkillEffectPhaseGroup*>::Type::iterator itGroup = pTable->vecGroups.begin();
                  itGroup != pTable->vecGroups.end(); ++itGroup )
            {
                delete *itGroup;
            }
            delete pTable->pDefaultGroup;
            delete pTable;
            pDef->apPhaseTables[nPhase] = NULL;
        }
        delete pDef;
    }
    s_mapSkillEffectDef.clear();
    s_mapSkillEffectBySkill.clear();
    g_sSkillEffMapStr.clear();

    for ( LList<SCharLodData*>::Type::iterator it = s_listCharLodData.begin(); it != s_listCharLodData.end(); ++it )
        delete *it;
    s_listCharLodData.clear();
    s_mapCharLodData.clear();

    for ( LHashMap<LWString, SSkillLight*>::Type::iterator it = g_sSkillLightMap.begin(); it != g_sSkillLightMap.end();
          ++it )
    {
        delete it->second;
    }
    g_sSkillLightMap.clear();

    ReleaseHitCountResources();
    DestroyGlobalNameHashMaps();
}
