#pragma once

// RefShopLookups.h: the global data manager (CGlobalDataManager, the single instance lives at
// 0xEEDF08) together with the record classes its finders return, for the users that resolve ids
// and code names through it (the shop ref-data family Data/CRef*.cpp, Data/CShopItemStock*.cpp and
// many entity / interface files). Every class here is the real ported one.

#include <windows.h>                // BYTE, WORD, DWORD

#include "BSLib/PoolStl.h"          // LWString

class CQuestData;                   // client/Quest/CQuestData.h
class CWorldMapGuideDataManager;    // client/WorldMap/CWorldMapGuideDataManager.h
struct STeleportBuildingRecord;     // Data/CTeleportBuilding.h
struct STypeID;                     // TypeID.h
struct SEventZoneRecord;            // SEventZoneRecord.h
struct SStructNameRecord;           // SStructNameRecord.h

#include "Client/CGlobalDataManager.h"
#include "SObjectDefinition.h"      // FindObjectRecordByCodeName / FindObjectRecordById results
#include "CItemData.h"              // SItemRecord (GetItemData results)
#include "CRefShopdata.h"           // FindShopByName
#include "CRefPackageItemData.h"    // FindPackageByName
#include "CRefShopGroupData.h"      // FindShopGroupByName / FindShopGroupByNpcId
#include "CRefShopTabGroupData.h"   // FindShopTabGroupByName
#include "CRefShopTabData.h"        // FindShopTabByName (SRefShopTabData)
