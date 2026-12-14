#include "ServerCommon/RefDataTeleport.h"

#include "ServerCommon/RefDataObj.h"

#include <stdio.h>
#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/StringCheck.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefInstanceGenerator.h"

static const char s_szReferenceDataFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\ReferenceData.cpp";
static const char s_szRefInstanceGeneratorFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\RefInstanceGenerator.cpp";

// ---------------------------------------------------------------------------------------------
// Helpers

// The value of a key, NULL when the key is not there.
template <class TMap, class TKey>
static typename TMap::mapped_type RefTeleport_FindValue(TMap& map, const TKey& key)
{
    typename TMap::iterator it = map.find(key);
    if (it == map.end())
        return NULL;
    return it->second;
}


// The row loop of the RefData_BuildRef<Table> builders: 0 for an empty table, a row the loader
// fails asserts and stops the loop (0).
int CRefInstanceGenerator::BuildTeleportRows(RefTableEntry* pTable, PFN_REF_TELEPORT_LOAD pfnLoad)
{
    if (pTable->m_listRows.size() == 0)
        return 0;
    for (CDBRecordList::iterator it = pTable->m_listRows.begin(); it != pTable->m_listRows.end();
         ++it)
    {
        if (!(this->*pfnLoad)(*it))
        {
            BSAssertFail();
            return 0;
        }
    }
    return 1;
}

// RefData_AddRow<Table>: a row the reader rejects is freed; a key that is already in the map
// frees the row and fails the build.
template <class T, class TMap>
static int RefTeleport_AddRowUnique(TMap& map, CDBRecord* pRecord)
{
    CRefRow row(static_cast<CDBRecStream*>(pRecord));
    T* pRow = new T;
    DWORD dwKey = (DWORD)row.Read(*pRow);
    if (!dwKey)
    {
        delete pRow;
        return 1;
    }
    if (RefTeleport_FindValue(map, dwKey))
    {
        delete pRow;
        BSAssertFail();
        return 0;
    }
    map.insert(typename TMap::value_type(dwKey, pRow));
    return 1;
}

// ---------------------------------------------------------------------------------------------
// _RefRegionBindAssocServer (slot 2)

// CRefInstanceGenerator::LoadStringList (0x4a54a0): a copy of every row with an AssocServer.
int CRefInstanceGenerator::LoadRegionBindAssocServer(CDBRecord* pRecord)
{
    CReferenceData* pData = this;
    RefRegionBindAssocServerData* pRow = new RefRegionBindAssocServerData;
    *pRow = static_cast<CRefRegionBindAssocServer*>(pRecord)->Columns();
    if (pRow->AssocServer)
        pData->m_vecRegionBindAssocServer.push_back(pRow);
    else
        delete pRow;
    return 1;
}

int CRefInstanceGenerator::BuildRegionBindAssocServer(RefTableEntry* pTable, unsigned int)
{
    int nResult = BuildTeleportRows(pTable, &CRefInstanceGenerator::LoadRegionBindAssocServer);
    if (nResult != 1)
        return nResult;
    return CheckRegionAssocServerSetting();
}

int CReferenceData::FindAssocServerByAreaName(const std::string& strName)
{
    CReferenceData::RefRegionBindAssocServerVector& vec = m_vecRegionBindAssocServer;
    for (CReferenceData::RefRegionBindAssocServerVector::iterator it = vec.begin();
         it != vec.end(); ++it)
    {
        const char* pszEntry = (*it)->AreaName.c_str();
        const char* pszName = strName.c_str();
        if (CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszEntry,
                           lstrlenA(pszEntry), pszName, lstrlenA(pszName)) == CSTR_EQUAL)
        {
            return (*it)->AssocServer;
        }
    }
    return 0;
}

// The fortress areas and the region each one belongs to.
static const char* const s_apszFortressRegion[][2] =
{
    { "FORT_JA_AREA", "CHINA" },
    { "FORT_BJ_AREA", "CHINA" },
    { "FORT_DW_AREA", "West_China" },
    { "FORT_HM_AREA", "West_China" },
    { "FORT_HT_AREA", "Oasis_Kingdom" },
    { "FORT_CT_AREA", "Eu" },
    { "FORT_ER_AREA", "Am" },
    { "FORT_SK_AREA", "Ca" },
};

int CRefInstanceGenerator::CheckRegionAssocServerSetting()
{
    CReferenceData* pData = this;
    // AreaName -> AssocServer, the first row of a name wins.
    std::map<std::string, int> mapAssoc;
    CReferenceData::RefRegionBindAssocServerVector& vec = pData->m_vecRegionBindAssocServer;
    for (CReferenceData::RefRegionBindAssocServerVector::iterator it = vec.begin();
         it != vec.end(); ++it)
    {
        if (*it)
            mapAssoc.insert(std::make_pair((*it)->AreaName, (*it)->AssocServer));
    }

    // A fortress area is only checked (and then left out of the scan below) when its region is
    // there as well.
    for (size_t i = 0; i < sizeof(s_apszFortressRegion) / sizeof(s_apszFortressRegion[0]); ++i)
    {
        std::string strFortress(s_apszFortressRegion[i][0]);
        std::string strRegion(s_apszFortressRegion[i][1]);
        if (mapAssoc.find(strFortress) == mapAssoc.end() ||
            mapAssoc.find(strRegion) == mapAssoc.end())
        {
            continue;
        }
        if (mapAssoc[strFortress] != mapAssoc[strRegion])
        {
            char szBuffer[0xA00];
            sprintf_s(szBuffer, sizeof(szBuffer),
                      "!!!! WARNING !!!!\n"
                      "Please double check the region setting in table "
                      "[_RefRegionBindAssocServer]\n"
                      "The un-matched values between '%s' (%d) and '%s' (%d) makes server "
                      "unstable\n"
                      "Make sure these two 'AssocServer' values are equal",
                      s_apszFortressRegion[i][0], mapAssoc[strFortress],
                      s_apszFortressRegion[i][1], mapAssoc[strRegion]);
            BSMessageBoxPrintf(szBuffer);
            return 0;
        }
        mapAssoc.erase(mapAssoc.find(strFortress));
    }

    for (std::map<std::string, int>::iterator it = mapAssoc.begin(); it != mapAssoc.end(); ++it)
    {
        std::string strName(it->first);
        if (strName.size() != 0 && strncmp(strName.c_str(), "FORT", 4) == 0)
        {
            // A known fortress area whose region row is missing names that region (the
            // original reports it as a fortress without hard-coded entry).
            for (size_t i = 0; i < sizeof(s_apszFortressRegion) / sizeof(s_apszFortressRegion[0]);
                 ++i)
            {
                if (strName.compare(s_apszFortressRegion[i][0]) == 0)
                {
                    BSMessageBoxPrintf("The region '%s' of the fortress area '%s' has no row in "
                                       "[_RefRegionBindAssocServer]!!",
                                       s_apszFortressRegion[i][1], s_apszFortressRegion[i][0]);
                    return 0;
                }
            }
            BSMessageBoxPrintf("There's no hardcoded entry for Sirge Fortress!! Please update "
                               "source code for entry!!\nor ask your development company for "
                               "update!!");
            return 0;
        }
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// _RefRegion (slot 3)

RefRegionRow::RefRegionRow()
    : wRegionID(0), IsBattleField(0), pClimate(NULL), MaxCapacity(0), AssocObjID(0),
      AssocServer(0)
{
    for (int i = 0; i < 10; ++i)
        apLinkedRegion[i] = NULL;
}

int CRefRow::Read(RefRegionRow& r)
{
    BYTE bX, bZ;
    DWORD dwClimate;
    *this >> r.wRegionID >> bX >> bZ >> r.ContinentName >> r.AreaName >> r.IsBattleField >>
        dwClimate >> r.MaxCapacity >> r.AssocObjID >> r.AssocServer >> r.AssocFile256;
    CReferenceData* pData = CReferenceData::GetInstance();
    r.AssocServer = pData->FindAssocServerByAreaName(r.ContinentName);
    if (!r.AssocServer)
        return 0;
    if (dwClimate)
        r.pClimate = RefTeleport_FindValue(CReferenceData::GetInstance()->m_mapClimate, dwClimate);
    else
        r.pClimate = NULL;
    static_cast<CRefRegion*>(Stream())->m_adw30[0] = r.wRegionID;
    return r.wRegionID;
}

int CRefRow::ReadLinkedRegions(RefRegionRow& r)
{
    if (!r.wRegionID)
        return 0;
    for (int i = 0; i < 10; ++i)
    {
        DWORD dwID;
        *this >> dwID;
        // An unknown region goes to a log call that does nothing; the link is NULL.
        r.apLinkedRegion[i] = dwID ? CReferenceData::GetInstance()->FindRegion(dwID) : NULL;
    }
    return 1;
}

int CRefInstanceGenerator::AddRowRegion(CDBRecord* pRecord)
{
    CReferenceData* pData = this;
    return RefTeleport_AddRowUnique<RefRegionRow>(pData->m_mapRegion, pRecord);
}

// CRefInstanceGenerator::FindRowInTable (0x4a9830) for slot 3: the _RefRegion record whose
// region ID (+0x30) is wID.
CDBRecord* CRefInstanceGenerator::FindRegionRecord(WORD wID)
{
    return FindRowInTable(3, wID);
}

int CRefInstanceGenerator::LinkRegions()
{
    CReferenceData* pData = this;
    for (CReferenceData::RefRegionMap::iterator it = pData->m_mapRegion.begin();
         it != pData->m_mapRegion.end(); ++it)
    {
        RefRegionRow* pRegion = it->second;
        if (!pRegion->wRegionID)
            BSAssertFail();
        CDBRecord* pRecord = FindRegionRecord(pRegion->wRegionID);
        if (!pRecord)
        {
            BSAssertFail();
            return 0;
        }
        CRefRow row(static_cast<CDBRecStream*>(pRecord));
        if (!row.ReadLinkedRegions(*pRegion))
            return 0;
    }
    return 1;
}

int CRefInstanceGenerator::BuildRegion(RefTableEntry* pTable, unsigned int)
{
    if (BuildTeleportRows(pTable, &CRefInstanceGenerator::AddRowRegion) != 1)
        return 0;
    return LinkRegions();
}

// ---------------------------------------------------------------------------------------------
// _RefTeleport (slot 0x12)

RefTeleportRow::RefTeleportRow()
    : ID(0), pGenRegion(NULL), w24(0), GenPos_X(0), GenPos_Y(0), GenPos_Z(0), GenAreaRadius(0),
      pAssocRefObj(NULL), CanBringCOS(0), GenWorldID(0)
{
}

RefTeleportRow::~RefTeleportRow()
{
    for (size_t i = 0; i < vecLink.size(); ++i)
        delete vecLink[i];
}

int CRefRow::Read(RefTeleportRow& r)
{
    r.pAssocRefObj = NULL;
    if (!Service())
        return 0;
    DWORD dwAssocRefObjID;
    Id(r.ID) >> r.CodeName128;
    Skip() >> dwAssocRefObjID;
    Skip();
    if (dwAssocRefObjID)
    {
        RefObjCommonRow* pRefObj =
            CReferenceData::GetInstance()->FindRefObj((int)dwAssocRefObjID);
        r.pAssocRefObj = pRefObj;
        if (pRefObj)
        {
            if (pRefObj->pTeleport)
                ::BSAssertFail();
            pRefObj->pTeleport = &r;
            pRefObj->TeleportFlags.clear();
        }
        else
        {
            LogPrintf(0x2000000, "can't find associated ref obj with this teleport[tel id: %s]",
                      r.CodeName128.c_str());
        }
    }
    WORD wGenRegionID;
    *this >> wGenRegionID;
    r.pGenRegion = CReferenceData::GetInstance()->FindRegion(wGenRegionID);
    r.w24 = 0;
    BYTE bCanBeResurrectPos, bCanGotoResurrectPos;
    *this >> r.GenPos_X >> r.GenPos_Y >> r.GenPos_Z >> r.GenAreaRadius >> bCanBeResurrectPos >>
        bCanGotoResurrectPos;
    if (r.pAssocRefObj)
    {
        if (bCanBeResurrectPos)
            r.pAssocRefObj->TeleportFlags.insert(7);
        if (bCanGotoResurrectPos)
            r.pAssocRefObj->TeleportFlags.insert(9);
    }
    *this >> r.GenWorldID >> r.CanBringCOS;
    Skip();
    return (int)r.ID;
}

int CRefInstanceGenerator::AddRowTeleport(CDBRecord* pRecord)
{
    CReferenceData* pData = this;
    return RefTeleport_AddRowUnique<RefTeleportRow>(pData->m_mapTeleport, pRecord);
}

void CRefInstanceGenerator::IndexTeleportByCodeName()
{
    CReferenceData* pData = this;
    CReferenceData::RefTeleportByCodeNameMap& mapByCodeName = pData->m_mapTeleportByCodeName;
    for (CReferenceData::RefTeleportMap::iterator it = pData->m_mapTeleport.begin();
         it != pData->m_mapTeleport.end(); ++it)
    {
        RefTeleportRow* pRefTeleport = it->second;
        if (mapByCodeName.find(pRefTeleport->CodeName128) != mapByCodeName.end() &&
            !BSAssertDialog(2526, s_szRefInstanceGeneratorFile,
                            "m_RefTeleportByCodeName.end() == "
                            "m_RefTeleportByCodeName.find(pRefTeleport->m_strCodeName)"))
        {
            DebugBreak();
        }
        mapByCodeName.insert(std::make_pair(pRefTeleport->CodeName128, pRefTeleport));
    }
}

int CRefInstanceGenerator::BuildTeleport(RefTableEntry* pTable, unsigned int)
{
    if (BuildTeleportRows(pTable, &CRefInstanceGenerator::AddRowTeleport) != 1)
        return 0;
    IndexTeleportByCodeName();
    return 1;
}

// ---------------------------------------------------------------------------------------------
// _RefTeleLink (slot 0x13)

RefTeleLink::RefTeleLink()
    : pTargetTeleport(NULL), Fee(0), RestrictBindMethod(0), RunTimeTeleportMethod(0),
      CheckResult(0)
{
    vecRestrict.reserve(5);
}

int CRefRow::Read(RefTeleLink& r)
{
    DWORD dwService, dwOwnerTeleport, dwTargetTeleport;
    *this >> dwService;
    if (!dwService)
        return 0;
    *this >> dwOwnerTeleport >> dwTargetTeleport;
    if (!dwOwnerTeleport || !dwTargetTeleport)
        ::BSAssertFail();
    r.pTargetTeleport =
        RefTeleport_FindValue(CReferenceData::GetInstance()->m_mapTeleport, dwTargetTeleport);
    if (!r.pTargetTeleport)
    {
        ::BSAssertFail();
        // LoadTeleLink deletes skipped rows. FindLink requires a resolved target.
        return 0;
    }
    *this >> r.Fee >> r.RestrictBindMethod >> r.RunTimeTeleportMethod >> r.CheckResult;
    for (int i = 0; i < 5; ++i)
    {
        RefTeleLinkRestrict restrict;
        *this >> restrict.Restrict >> restrict.Data1 >> restrict.Data2;
        if (restrict.Restrict)
            r.vecRestrict.push_back(restrict);
    }
    return (int)dwOwnerTeleport;
}

// RefTeleport::AddLink (0x493c00): a teleport that allows pets marks its object with flag 8.
void RefTeleportRow::AddLink(RefTeleLink* pLink)
{
    RefTeleportRow& teleport = *this;
    teleport.vecLink.push_back(pLink);
    if (teleport.pAssocRefObj && teleport.CanBringCOS == 1)
        teleport.pAssocRefObj->TeleportFlags.insert(8);
}

int CRefInstanceGenerator::LoadTeleLink(CDBRecord* pRecord)
{
    CReferenceData* pData = this;
    CRefRow row(static_cast<CDBRecStream*>(pRecord));
    RefTeleLink* pLink = new RefTeleLink;
    DWORD dwOwnerTeleport = (DWORD)row.Read(*pLink);
    // A link out of service is freed (the original leaks it).
    if (!dwOwnerTeleport)
        delete pLink;
    else
    {
        RefTeleportRow* pTeleport = RefTeleport_FindValue(pData->m_mapTeleport, dwOwnerTeleport);
        // An unknown owner teleport asserts and the link is dropped (the original added it
        // through the NULL teleport).
        if (!pTeleport)
        {
            BSAssertFail();
            LogPrintf(0x2000000, "TeleLink of an unknown owner teleport [%d]", dwOwnerTeleport);
            delete pLink;
            return 1;
        }
        pTeleport->AddLink(pLink);
    }
    return 1;
}

// The switch also constructs and destroys an unused RefTeleLink around the build.
int CRefInstanceGenerator::BuildTeleLink(RefTableEntry* pTable, unsigned int)
{
    return BuildTeleportRows(pTable, &CRefInstanceGenerator::LoadTeleLink);
}

// ---------------------------------------------------------------------------------------------
// _RefAlchemyMerit (slot 0x5F)

void CRefRow::Read(RefGameWorldPositionRow& r)
{
    *this >> r.bIndex >> r.str04 >> r.bKey;
    for (int i = 0; i < 4; ++i)
        *this >> r.af20[i];
    for (int i = 0; i < 3; ++i)
        *this >> r.an30[i] >> r.astr48[i];
}

// CRefInstanceGenerator::LoadGameWorldPositions (0x4adb60): seven maps, the rows in service by
// their index and key. Invalid indices are skipped.
void CRefInstanceGenerator::LoadGameWorldPositions(RefTableEntry* pTable)
{
    CReferenceData* pData = this;
    CReferenceData::RefGameWorldPositionVector& vec = pData->m_vecGameWorldPosition;
    ClearAlchemyMerit();
    vec.resize(7);
    for (CDBRecordList::iterator it = pTable->m_listRows.begin(); it != pTable->m_listRows.end();
         ++it)
    {
        CRefRow row(static_cast<CDBRecStream*>(*it));
        DWORD dwService;
        row >> dwService;
        if (!dwService)
            continue;
        RefGameWorldPositionRow* pRow = new RefGameWorldPositionRow;
        row.Read(*pRow);
        // A row whose index and key are already there is not inserted and is freed (the
        // original leaks it).
        if (pRow->bIndex >= vec.size())
        {
            BSAssertFail();
            delete pRow;
            continue;
        }
        if (!vec.at(pRow->bIndex).insert(std::make_pair(pRow->bKey, pRow)).second)
            delete pRow;
    }
}

int CRefInstanceGenerator::BuildAlchemyMerit(RefTableEntry* pTable, unsigned int)
{
    if (pTable->m_listRows.size() == 0)
        BSMessageBoxPrintf("!!warning!! _RefAlchemyMerit Empty!! 'EquipReslove' will be fail!!");
    LoadGameWorldPositions(pTable);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// _RefEventZone rows

int CRefRow::Read(RefTeleportLinkedEvent& r)
{
    DWORD dwService;
    *this >> dwService;
    if (!dwService)
        return 0;
    *this >> r.ID;
    if (!r.ID && !BSAssertDialog(2129, s_szReferenceDataFile, "dwID != 0"))
        DebugBreak();
    *this >> r.CodeName128 >> r.str20;
    char szCodeName[256];
    if (FAILED(StringCchCopyA(szCodeName, sizeof(szCodeName), r.CodeName128.c_str())))
    {
        ::BSAssertFail();
        return 0;
    }
    String_ToLowerMbcs(szCodeName, &r.CodeName128);
    for (int i = 0; i < 5; ++i)
        *this >> r.adwParam[i];
    for (int i = 0; i < 5; ++i)
        *this >> r.astrParam[i];
    if (_stricmp(r.str20.c_str(), "TELEPORT") == 0)
    {
        std::string strTeleport(r.astrParam[0]);
        if (_stricmp(strTeleport.c_str(), "xxx") == 0)
            ::BSAssertFail();
        CReferenceData::RefTeleportMap& mapTeleport = CReferenceData::GetInstance()->m_mapTeleport;
        for (CReferenceData::RefTeleportMap::iterator it = mapTeleport.begin();
             it != mapTeleport.end(); ++it)
        {
            if (_stricmp(it->second->CodeName128.c_str(), strTeleport.c_str()) == 0)
            {
                if (r.adwParam[4])
                    ::BSAssertFail();
                r.adwParam[4] = it->first;
                break;
            }
        }
    }
    r.dwDC = 0;
    return (int)r.ID;
}
