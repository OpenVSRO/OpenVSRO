#pragma once

#include "ServerCommon/ReferenceData.h"

// RefInstanceGenerator.h: CRefInstanceGenerator, the builder of the reference data (original
// source ServerCommon\RefInstanceGenerator.cpp / .h; the GS asserts name the header). The
// reference data object is one static CRefInstanceGenerator (SR_ShardManager 0x89B020, static
// ctor 0x50A9B0): CReferenceData holds the tables, CRefInstanceGenerator adds the table loaders
// and builders that BuildAllTables / BuildFromTable run once at start-up. No vftable (none is
// seen in SR_ShardManager or SR_GameServer) and no data members of its own.
//
// The binary's BuildFromTable is a switch over the table slot (GS 0x6BD920, SM 0x4AC550); the
// rewrite keeps it as a table of member function pointers (s_apfnBuild, ReferenceData.cpp). The
// per-row builders of the binary are one instance per loader (GS 0x6DFAC0 ..): BuildLoaded takes
// its loader as a template argument (a direct call), BuildQuestRows / BuildShopTable /
// BuildTeleportRows take it as a member function pointer argument (the rewrite's shape).
class CRefInstanceGenerator : public CReferenceData
{
public:
    // The builder of one table slot (s_apfnBuild, ReferenceData.cpp) and the per-row loaders the
    // row builders call (BuildLoaded, BuildQuestRows, BuildShopTable, BuildTeleportRows).
    typedef int (CRefInstanceGenerator::*PFN_REF_BUILD)(RefTableEntry* pTable, unsigned int nSlot);
    typedef int (CRefInstanceGenerator::*PFN_REF_LOAD)(CDBRecord* pRecord);
    typedef int (CRefInstanceGenerator::*PFN_QUEST_LOAD)(CDBRecStream* pRecord);
    // The loaders get the row and the table number LoadShopGroup gives the table.
    typedef int (CRefInstanceGenerator::*PFN_SHOP_LOAD)(CDBRecStream* pRecord, int nTable);
    typedef int (CRefInstanceGenerator::*PFN_REF_TELEPORT_LOAD)(CDBRecord* pRecord);

    // CRefInstanceGenerator::BuildAllTables (0x4ad5a0): builds every registered table in slot
    // order. An empty table is logged ("there is no record") and skipped; the first table that
    // fails stops the build with a message box. FALSE then, TRUE otherwise.
    BOOL BuildAllTables();
    // CRefInstanceGenerator::BuildFromTable (0x4ac550): the builder of one slot.
    int BuildFromTable(RefTableEntry* pTable, unsigned int nSlot);

    // Former free functions (R4b3): the GS address of the body when it has one copy,
    // else see the comment at the definition (SR_ShardManager address).
    int LoadRegionBindAssocServer(CDBRecord* pRecord);      // GS 0x6B64B0
    int ReadServerEventRewardDetail(CDBRecord* pRecord);    // GS 0x6B7CB0
    // CRefInstanceGenerator::LinkCharGenRegions (0x4a9930): reads the ten LinkedRegion columns of
    // every region from its _RefRegion row (RefData_ReadRegionIdArray10 0x48ed10). 0 when a region
    // has no row.
    int LinkRegions();                                      // GS 0x6BA950
    void ValidatePackageItemPrices();                       // GS 0x6BAA00
    // CRefInstanceGenerator::LoadShopGroup (0x4a9a50), the builder of slot 0x27: the package item,
    // tab group, tab, shop and shop group tables, the scrap item rules and the stock periods, then
    // ValidatePackageItemPrices. The first table that is empty or fails stops it (FALSE).
    int BuildShopTables(RefTableEntry*, unsigned int);      // GS 0x6BAA70
    // Slot 0x3B (CRefInstanceGenerator::LoadNest 0x4a9e80): the nests by NestID, each appended to
    // the nests of its hive.
    int LoadNest(RefTableEntry*, unsigned int);             // GS 0x6BAEA0
    // Slots 0x40 / 0x42 / 0x44 (CRefInstanceGenerator::LoadRankingActivity 0x4a9f80) and 0x41 /
    // 0x43 / 0x45 (LoadRankingContribution 0x4aa010): the rows of the trader, robber and hunter
    // tables are written into the ranking packet of their type (CReferenceData+0x990).
    int LoadRankingActivity(RefTableEntry*, unsigned int nSlot); // GS 0x6BAFA0
    int LoadRankingContribution(RefTableEntry*, unsigned int nSlot); // GS 0x6BB030
    int BuildGameWorld(RefTableEntry* pTable, unsigned int nSlot); // GS 0x6BB570
    // CRefInstanceGenerator::IndexTeleportByCodeName (0x4ada10).
    void IndexTeleportByCodeName();                         // GS 0x6BEF30
    // CRefInstanceGenerator::ValidateCollectionBook (0x4add80): puts every item into the slot of its
    // theme and indexes the themes by ID. Every problem is logged and makes the result FALSE; the
    // checks go on.
    BOOL ValidateCollectionBook();                          // GS 0x6BF700
    // RefData_BuildRefDropClassSel (0x4cf6b0), slots 0x2A..0x33.
    int BuildDropClassSel(RefTableEntry* pTable, unsigned int nSlot); // GS 0x6E0930
    // Slot 5: CRefInstanceGenerator::BuildRefSkill (0x4cf7a0, CRefInstanceGenerator::LoadSkill 0x4a42a0 / AddSkill
    // 0x4afdb0) + CReferenceData::BuildRefSkillByCodename (0x4e9820).
    int BuildRefSkill(RefTableEntry* pTable, unsigned int); // GS 0x6E0A20
    int BuildServerEventReward(RefTableEntry* pTable, unsigned int nSlot); // GS 0x6E18D0
    int LoadRentItem(CDBRecord* pRecord);                   // GS 0x6E1980
    // CRefInstanceGenerator::CheckRegionAssocServerSetting (0x4e6c20): every fortress area must have the
    // AssocServer of its region (FORT_JA/BJ_AREA - CHINA, FORT_DW/HM_AREA - West_China, FORT_HT_AREA
    // - Oasis_Kingdom, FORT_CT_AREA - Eu, FORT_ER_AREA - Am, FORT_SK_AREA - Ca); another FORT* area
    // is unknown. A mismatch or an unknown area shows a message box and returns 0.
    int CheckRegionAssocServerSetting();                    // GS 0x6F4B50
    void BuildRefSkillByCodename();                         // GS 0x6F68F0
    int AddRowRegion(CDBRecord* pRecord);                   // SM address at the definition
    int AddRowTeleport(CDBRecord* pRecord);                 // SM address at the definition
    template <class TRec, class T, class TMap, TMap CReferenceData::*pMap>
    int AddRowUnique(CDBRecord* pRecord);                   // SM address at the definition
    template <class T, class TMap, TMap CReferenceData::*pMap>
    int AddRowUniqueStream(CDBRecord* pRecord);             // SM address at the definition
    // Slot 0x5F: the "_RefAlchemyMerit Empty" warning of the switch, then
    // CRefInstanceGenerator::LoadGameWorldPositions (0x4adb60). Always 1.
    int BuildAlchemyMerit(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0x69 (RefData_BuildRefCollectionBook_Item 0x4d09b0): the items, then
    // ValidateCollectionBook.
    // SM address at the definition
    int BuildCollectionBookItem(RefTableEntry* pTable, unsigned int);
    template <class TRec, class T, std::vector<T*> CReferenceData::*pVector>
    int BuildCopyVector(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // RefData_BuildRefCustomizingReservedItemDropForMonster (0x4d01c0), slot 0x57.
    // SM address at the definition
    int BuildCustomizingReservedItemDrop(RefTableEntry* pTable, unsigned int nSlot);
    // CRefInstanceGenerator::BuildDropClassTables (0x51a050), slot 0x34 (_RefDropItemAssign).
    int BuildDropClassTables(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // RefData_BuildRefDropGold (0x4cf5d0), slot 0x28.
    int BuildDropGold(RefTableEntry* pTable, unsigned int nSlot); // SM address at the definition
    // RefData_BuildRefDropItemGroup (0x4d0290), slot 0x35.
    // SM address at the definition
    int BuildDropItemGroup(RefTableEntry* pTable, unsigned int nSlot);
    // RefData_BuildRefDropOptLevelSel (0x4cf640), slot 0x29.
    // SM address at the definition
    int BuildDropOptLevelSel(RefTableEntry* pTable, unsigned int nSlot);
    // CRefInstanceGenerator::BuildEventItemList (0x4ab0a0, part of PostProcessObjCommon): the event
    // equipment of the objects by item class band, country 0 into +0x9CC, country 2 into +0x9D8 /
    // +0x9E4 / +0x9F0 by the item class within its band.
    void BuildEventItemList();                              // SM address at the definition
    // Slot 0x66 (RefData_BuildRefEventReward 0x4d0860): the event rewards by ID.
    int BuildEventReward(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0x67 (RefData_BuildRefEventRewardItems 0x4d08d0): event reward ID -> item -> row.
    int BuildEventRewardItems(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0x47 (RefData_BuildRefGachaItemSet 0x4cfb90): the rows, then BuildWinLoseRewardTable.
    int BuildGachaItemSet(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0x38 (RefData_BuildRefHive 0x4cf4f0): the hives by HiveID.
    int BuildHive(RefTableEntry* pTable, unsigned int);     // SM address at the definition
    // BuildHunterMonsterList (0x4ab320) / BuildThiefMonsterList (0x4aa8e0): the hunter (TypeID
    // 1/2/1/3) / thief (1/2/1/2) monsters into 3 kinds x 140 levels: MOB_HUNTER / MOB_THIEF 0,
    // MOB_EU_HUNTER / MOB_EU_THIEF 1, any other 2. A level above 140 asserts.
    void BuildHunterMonsterList();                          // SM address at the definition
    int BuildItemOptLevel(RefTableEntry*, unsigned int);    // SM address at the definition
    template <class T, class TMap, TMap CReferenceData::*pMap, class TKey, TKey T::*pKey>
    int BuildKeyed(RefTableEntry* pTable, unsigned int);    // SM address at the definition
    template <PFN_REF_LOAD pfnLoad>
    int BuildLoaded(RefTableEntry* pTable, unsigned int);   // SM address at the definition
    int BuildMagicOpt(RefTableEntry* pTable, unsigned int); // SM address at the definition
    int BuildMagicOptAssign(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // RefData_BuildRefMonster_AssignedItemDrop (0x4d0160), slot 0x56.
    // SM address at the definition
    int BuildMonsterAssignedItemDrop(RefTableEntry* pTable, unsigned int nSlot);
    // RefData_BuildRefMonster_AssignedItemRndDrop (0x4d0300), slot 0x36.
    // SM address at the definition
    int BuildMonsterAssignedItemRndDrop(RefTableEntry* pTable, unsigned int nSlot);
    // SM address at the definition
    void BuildMonsterKindList(CReferenceData::RefObjBandVector& vecKind, WORD wTID4,
                              const char* psz1, const char* psz2);
    int BuildPending(RefTableEntry*, unsigned int);         // SM address at the definition
    // Slot 0x65 (RefData_BuildRefQuestRewardItems 0x4d07f0): quest ID -> group BYTE -> the items.
    int BuildQuestRewardItems(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0x37: CRefInstanceGenerator::BuildRefCharGenData (0x4cf0f0).
    int BuildRefCharGenData(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0xB: CRefInstanceGenerator::BuildRefObjCommon (0x4cf170) + CRefInstanceGenerator::PostProcessObjCommon
    // (0x4aa0a0).
    int BuildRefObjCommon(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 4: CRefInstanceGenerator::BuildRefSkillMastery (0x4cf730).
    int BuildRefSkillMastery(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 3: RefData_BuildRefRegion (0x4cef80, RefData_AddRowRefRegion 0x4d20e0), then
    // CRefInstanceGenerator::LinkCharGenRegions (0x4a9930).
    int BuildRegion(RefTableEntry* pTable, unsigned int);   // SM address at the definition
    // Slot 2: RefData_BuildRefRegionBindAssocServer (0x4cfa20, CRefInstanceGenerator::LoadStringList
    // 0x4a54a0 per row), then CRefInstanceGenerator::CheckRegionAssocServerSetting (0x4e6c20).
    // SM address at the definition
    int BuildRegionBindAssocServer(RefTableEntry* pTable, unsigned int);
    // Slot 0x3A (RefData_BuildRefTactics 0x4cf480): the tactics by TacticsID.
    int BuildTactics(RefTableEntry* pTable, unsigned int);  // SM address at the definition
    // Slot 0x13: RefData_BuildRefTeleLink (0x4cf260, CRefInstanceGenerator::LoadTeleLink 0x4a41f0).
    int BuildTeleLink(RefTableEntry* pTable, unsigned int); // SM address at the definition
    // Slot 0x12: RefData_BuildRefTeleport (0x4cf1f0, RefData_AddRowRefTeleport 0x4d22a0), then
    // CRefInstanceGenerator::IndexTeleportByCodeName (0x4ada10).
    int BuildTeleport(RefTableEntry* pTable, unsigned int); // SM address at the definition
    void BuildThiefMonsterList();                           // SM address at the definition
    // BuildTrapMonsterList (0x4aae20, called with "TQ"): the monsters (TypeID 1/2/1, not thieves or
    // hunters, Rarity not 3 or 8) whose code name starts with "MOB_" + strKind, except
    // MOB_TQ_QINSHITRAP* and MOB_TQ_SNAKETRAP*, into m_mapTrapMonster[strKind].
    void BuildTrapMonsterList(const std::string& strKind);  // SM address at the definition
    template <class TRec, class T, class TMap, TMap CReferenceData::*pMap>
    int BuildUnique(RefTableEntry* pTable);                 // SM address at the definition
    // CRefInstanceGenerator::BuildWinLoseRewardTable (0x4ab710): m_mapWinLoseReward from the gacha
    // item sets. WIN sets: rows by their second ID (+0x10); LOSE sets: rows by the running total of
    // their share of 10000 points. m_vecGachaItemSet is emptied afterwards.
    void BuildWinLoseRewardTable();                         // SM address at the definition
    // The builder of slots 0x15..0x26 and 0x5B: nothing (LoadShopGroup reads them).
    int BuildWithShopTables(RefTableEntry*, unsigned int);  // SM address at the definition
    CDBRecord* FindRegionRecord(WORD wID);                  // SM address at the definition
    // CRefInstanceGenerator::FindRowInTable (0x4a9830): the row of a registered table whose key is
    // nID (slots 3 / 0x11: the record's +0x30; slots 0xC..0xE: the first column), NULL when there is
    // none.
    CDBRecStream* FindRowInTableByID(unsigned int nSlot, int nID); // SM address at the definition
    template <class T, class TMap, TMap CReferenceData::*pMap>
    int InsertUnique(T* pRow, typename TMap::key_type key); // SM address at the definition
    // CRefInstanceGenerator::LoadCollectionBookItem (0x4a7700, slot 0x69): the same by ItemCodeName.
    int LoadCollectionBookItem(CDBRecord* pRecord);         // SM address at the definition
    // CRefInstanceGenerator::LoadCollectionBookTheme (0x4a7520, slot 0x68 through
    // RefData_BuildRefCollectionBook_Theme 0x4d0940): a row out of service is freed; a CodeName that
    // is already there is logged, freed and fails the build.
    int LoadCollectionBookTheme(CDBRecord* pRecord);        // SM address at the definition
    // CRefInstanceGenerator::LoadGachaItemSet (0x4a44b0): a row in service is appended to
    // m_vecGachaItemSet, any other freed.
    int LoadGachaItemSet(CDBRecord* pRecord);               // SM address at the definition
    int LoadGameWorldNPC(CDBRecord* pRecord);               // SM address at the definition
    void LoadGameWorldPositions(RefTableEntry* pTable);     // SM address at the definition
    // CRefInstanceGenerator::LoadIdBytePairsTable (0x4a5600, slot 0x53 through
    // RefData_BuildRefHWANLevel 0x4cfa90): every row is appended.
    int LoadIdBytePairsTable(CDBRecord* pRecord);           // SM address at the definition
    int LoadMagicOptGroup(CDBRecord* pRecord);              // SM address at the definition
    int LoadQuestReward(CDBRecord* pRecord);                // SM address at the definition
    int LoadServerEvent(CDBRecord* pRecord);                // SM address at the definition
    int LoadServerEventReward(CDBRecord* pRecord);          // SM address at the definition
    template <class TRec, class T, std::multimap<DWORD, T*> CReferenceData::*pMap>
    int LoadSiegeByFortress(CDBRecord* pRecord);            // SM address at the definition
    int LoadSiegeFortressRewards(CDBRecord* pRecord);       // SM address at the definition
    int LoadSiegeLvlSummonMonster(CDBRecord* pRecord);      // SM address at the definition
    int LoadSiegeQuest(CDBRecord* pRecord);                 // SM address at the definition
    int LoadSiegeQuestReward(CDBRecord* pRecord);           // SM address at the definition
    template <class TRec, class T, int T::*pKey, std::map<DWORD, T*> CReferenceData::*pMap>
    int LoadSiegeUnique(CDBRecord* pRecord);                // SM address at the definition
    template <class TRec, class T, std::vector<T*> CReferenceData::*pVector>
    int LoadSiegeVector(CDBRecord* pRecord);                // SM address at the definition
    int LoadTeleLink(CDBRecord* pRecord);                   // SM address at the definition
    void PostProcessObjCommon();                            // SM address at the definition
    // SM address at the definition
    int BuildQuestRows(RefTableEntry* pTable, PFN_QUEST_LOAD pfnLoad);
    BOOL IsKnownRentCode(const std::string& strCodeName);   // SM address at the definition
    int LoadEventReward(CDBRecStream* pRecord);             // SM address at the definition
    int LoadEventRewardItems(CDBRecStream* pRecord);        // SM address at the definition
    int LoadQuestRewardItems(CDBRecStream* pRecord);        // SM address at the definition
    template <class T, class TMap, TMap CReferenceData::*pMap>
    int AddShopRowUnique(CDBRecStream* pRecord, int);       // SM address at the definition
    // SM address at the definition
    int BuildShopTable(RefTableEntry* pTable, PFN_SHOP_LOAD pfnLoad, int nTable);
    int LoadPackageItemTables(CDBRecStream* pRecord, int nTable); // SM address at the definition
    template <CReferenceData::RefScrapItemRuleMap CReferenceData::*pMap>
    int LoadScrapItemRule(CDBRecStream* pRecord, int);      // SM address at the definition
    int LoadShopGroupTables(CDBRecStream* pRecord, int nTable); // SM address at the definition
    int LoadShopTabAndGoods(CDBRecStream* pRecord, int nTable); // SM address at the definition
    int LoadShopTabGroup(CDBRecStream* pRecord, int);       // SM address at the definition
    int LoadShopTables(CDBRecStream* pRecord, int nTable);  // SM address at the definition
    // SM address at the definition
    int BuildTeleportRows(RefTableEntry* pTable, PFN_REF_TELEPORT_LOAD pfnLoad);
};
