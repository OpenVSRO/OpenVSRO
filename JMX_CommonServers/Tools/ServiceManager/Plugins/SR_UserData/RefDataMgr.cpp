#include "RefDataMgr.h"
#include "CRefDataParser.h"
#include "CRefDataParser2.h"

#include "BSLib/BSDebug.h"
#include "Tools/ServiceManager/Framework/SMLog.h"

// The source file of the loaders' assertion (SR_GameRefData.h, line 894).
#define SR_GAMEREFDATA_H \
    "d:\\work2005\\source\\jmx_commonservers\\tools\\servicemanager\\framework\\SR_GameRefData.h"

CRefDataMgr* g_pRefDataMgr = NULL;  // 0x100BF39C

// One reference file into the map, row by row (SR_GameRefData.h). The instances:
// 0x10029200 RefSkillMastery, 0x10029340 RefQuest, 0x10029480 RefMagicOption,
// 0x100295C0 RefMagicOptAssign, 0x10029730 RefLevelExpOffset, 0x10029860 RefSiegeFortress,
// 0x10029AE0 RefServerEventID, 0x100322A0 RefObjItem, 0x100323E0 RefObjChar, 0x10032540 RefSkill.
// The record of a row that cannot be read, and the record of an ID already in the map, are
// deleted (the binary keeps them).
template <class T>
bool LoadRefData(const char* pszFile, CRefDataMap<T>& mapData)
{
    CRefDataParser parser;
    if (!parser.Open(pszFile))
    {
        SMLog(SM_LOG_WARNING, "RefData file : %s missing!", pszFile);
        return false;
    }
    while (parser.IsValid())
    {
        T* pData = new T;
        if (!pData->Parse(parser))
        {
            delete pData;
            if (!BSAssertDialog(894, SR_GAMEREFDATA_H, "false"))
                DebugBreak();
            return false;
        }
        if (!mapData.insert(typename CRefDataMap<T>::value_type(pData->GetRefDataKey(),
                                                                 pData)).second)
            delete pData;
    }
    return true;
}

// An index file (ItemData.txt, CharacterData.txt, SkillData.txt) whose rows are the names of the
// part files, in the index's folder. The instances: 0x100310D0 RefObjItem, 0x100313A0 RefObjChar,
// 0x10031670 RefSkill.
// The parser is deleted when the index cannot be read (the binary keeps it).
template <class T>
bool LoadRefDataIndex(std::string strFile, CRefDataMap<T>& mapData)
{
    CRefDataParser* pParser = new CRefDataParser;
    if (!pParser)
    {
        SMLog(SM_LOG_FATAL, "^2pParser is NULL");
        return false;
    }
    if (!pParser->Open(strFile.c_str()))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load %s", strFile.c_str());
        delete pParser;
        return false;
    }
    bool bFound = true;
    size_t nPos = strFile.rfind("\\");
    std::string strFolder = strFile.substr(0, nPos + 1);
    if (nPos == std::string::npos)
    {
        SMLog(SM_LOG_FATAL, "2failed to load %s", strFile.c_str());
        delete pParser;
        return false;
    }
    while (pParser->IsValid())
    {
        const char* pszPart = pParser->ReadString(bFound);
        if (!bFound)
        {
            delete pParser;
            return false;
        }
        strFile = strFolder;
        strFile += pszPart;
        if (!LoadRefData(strFile.c_str(), mapData))
        {
            SMLog(SM_LOG_FATAL, "^2failed to load %s", strFile.c_str());
            delete pParser;
            return false;
        }
    }
    delete pParser;
    return true;
}

// 0x1000A4C0
CRefDataMgr* GetRefDataMgr()
{
    if (!g_pRefDataMgr)
    {
        g_pRefDataMgr = new CRefDataMgr;
        if (!g_pRefDataMgr->Load())
        {
            SMLog(SM_LOG_FATAL, "failed to initialize reference data !!!");
            if (g_pRefDataMgr)
                delete g_pRefDataMgr;
            g_pRefDataMgr = NULL;
            return NULL;
        }
    }
    return g_pRefDataMgr;
}

// 0x10028070
bool CRefDataMgr::Load()
{
    bool bResult = true;
    if (!LoadRefData("SR_GameRefData\\QuestData.txt", m_mapQuest))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\QuestData.txt");
        bResult = false;
    }
    if (!LoadRefDataIndex("SR_GameRefData\\ItemData.txt", m_mapItem))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\ItemData.txt");
        bResult = false;
    }
    if (!LoadRefDataIndex("SR_GameRefData\\CharacterData.txt", m_mapChar))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\CharacterData.txt");
        bResult = false;
    }
    if (!LoadRefDataIndex("SR_GameRefData\\SkillData.txt", m_mapSkill))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SkillData.txt");
        bResult = false;
    }
    if (!LoadRefData("SR_GameRefData\\SkillMasteryData.txt", m_mapSkillMastery))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SkillMasteryData.txt");
        bResult = false;
    }
    if (!LoadRefData("SR_GameRefData\\MagicOption.txt", m_mapMagicOption))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\MagicOption.txt");
        bResult = false;
    }
    if (!LoadRefData("SR_GameRefData\\MagicOptionAssign.txt", m_mapMagicOptAssign))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\MagicOptionAssign.txt");
        bResult = false;
    }
    if (!LoadRefData("SR_GameRefData\\LevelData.txt", m_mapLevelExpOffset))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\LevelData.txt");
        bResult = false;
    }
    if (!LoadRefData("SR_GameRefData\\SiegeFortress.txt", m_mapSiegeFortress))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SiegeFortress.txt");
        bResult = false;
    }
    if (!LoadTextData("SR_GameRefData\\TextDataName.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\TextDataName.txt");
        bResult = false;
    }
    if (!LoadTextData("SR_GameRefData\\TextUISystem.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\TextUISystem.txt");
        bResult = false;
    }
    if (!LoadTextData("SR_GameRefData\\TextQuest.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\TextQuest.txt");
        bResult = false;
    }
    if (!LoadRefData("SR_GameRefData\\RefServerEventID.txt", m_mapServerEventID))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\RefServerEventID.txt");
        bResult = false;
    }
    MakeMagicOptionGroup();
    return bResult;
}

// 0x100282F0 (no reference)
bool CRefDataMgr::LoadTextData(const char* pszFile, int nColumns)
{
    CRefDataParser parser;
    if (!parser.Open(pszFile))
        return false;
    bool bFound = false;
    std::string astrColumn[10];
    while (parser.IsValid())
    {
        for (int i = 0; i < nColumns; ++i)
        {
            astrColumn[i] = parser.ReadString(bFound);
            if (!bFound)
                return false;
        }
        m_mapText.insert(TextMap::value_type(astrColumn[0], astrColumn[8]));
    }
    return true;
}

// 0x100284C0
bool CRefDataMgr::LoadTextData(const char* pszFile)
{
    int nTextColumn = 8;
    int nCodeColumn = 1;
    CRefDataParser2 parser;
    if (!parser.Open(pszFile))
    {
        SMLog(SM_LOG_WARNING, "Text RefData file %s missing!", pszFile);
        return false;
    }
    std::string astrColumn[2];
    for (CLineParser::FieldMap* pFields = parser.ReadLine(); pFields; pFields = parser.ReadLine())
    {
        CLineParser::FieldMap::iterator it = pFields->find(nCodeColumn);
        if (it != pFields->end())
            astrColumn[0] = it->second;
        it = pFields->find(nTextColumn);
        if (it != pFields->end())
            astrColumn[1] = it->second;
        m_mapText.insert(TextMap::value_type(astrColumn[0], astrColumn[1]));
        parser.ClearFields();
    }
    return true;
}

// 0x10028720
bool CRefDataMgr::ReleaseTextData()
{
    m_mapText.clear();
    return true;
}

// 0x10028770 (no reference)
bool CRefDataMgr::GetMagicOptionGroup(BYTE byRace, std::set<WORD>& setOption)
{
    MagicOptionGroupMap::iterator it = m_mapMagicOptionGroup.find(byRace);
    if (it == m_mapMagicOptionGroup.end())
        return false;
    setOption = it->second;
    return true;
}

// 0x10028820
void CRefDataMgr::MakeMagicOptionGroup()
{
    for (CRefDataMap<RefMagicOptAssign>::iterator itAssign = m_mapMagicOptAssign.begin();
         itAssign != m_mapMagicOptAssign.end(); ++itAssign)
    {
        RefMagicOptAssign* pAssign = itAssign->second;
        MagicOptionGroupMap::iterator itGroup = m_mapMagicOptionGroup.find(pAssign->m_byRace);
        if (itGroup == m_mapMagicOptionGroup.end())
        {
            std::set<WORD> setOption;
            m_mapMagicOptionGroup.insert(MagicOptionGroupMap::value_type(pAssign->m_byRace,
                                                                         setOption));
            itGroup = m_mapMagicOptionGroup.find(pAssign->m_byRace);
        }
        std::set<WORD>& setOption = itGroup->second;
        for (int i = 0; i < 25; ++i)
        {
            const std::string& strOption = pAssign->m_astrAvailMOpt[i];
            // The names end at the first "xxx"; only the options of the name go into the race's
            // set (the original's end test can only match an empty name and it never compares the
            // name: every option in service went into every set).
            if (strOption == "xxx")
                break;
            for (CRefDataMap<RefMagicOption>::iterator itOption = m_mapMagicOption.begin();
                 itOption != m_mapMagicOption.end(); ++itOption)
            {
                if (itOption->second->m_byService == 1
                    && itOption->second->m_strMOptName128 == strOption)
                    setOption.insert((WORD)itOption->second->m_dwID);
            }
        }
    }
}

// 0x10028B50 (no reference)
void CRefDataMgr::GetItemList(std::vector<RefObjItem*>& vecItem, int nCashItem, WORD wTID2,
                              WORD wTID3)
{
    vecItem.clear();
    for (CRefDataMap<RefObjItem>::iterator it = m_mapItem.begin(); it != m_mapItem.end(); ++it)
    {
        RefObjItem* pItem = it->second;
        if (!pItem->m_byService)
            continue;
        int nIsCash = (!pItem->m_TypeID.Bionic && pItem->m_TypeID.TID1 == 3 &&
                       pItem->m_TypeID.CashItem) ? 1 : 0;
        if (nIsCash == nCashItem && pItem->m_TypeID.TID2 == wTID2 && pItem->m_TypeID.TID3 == wTID3)
            vecItem.push_back(pItem);
    }
}

// 0x10028C40
const char* CRefDataMgr::GetText(const char* pszCode)
{
    TextMap::iterator it = m_mapText.find(std::string(pszCode));
    if (it == m_mapText.end())
        return "";
    return it->second.c_str();
}

// 0x10028D60
void CRefDataMgr::GetSiegeFortressList(std::vector<RefSiegeFortress*>& vecFortress)
{
    vecFortress.clear();
    for (CRefDataMap<RefSiegeFortress>::iterator it = m_mapSiegeFortress.begin();
         it != m_mapSiegeFortress.end(); ++it)
    {
        RefSiegeFortress* pFortress = it->second;
        if (pFortress->m_byService)
            vecFortress.push_back(pFortress);
    }
}

// 0x10011BE0
RefObjItem* CRefDataMgr::FindItem(DWORD dwID)
{
    CRefDataMap<RefObjItem>::iterator it = m_mapItem.find(dwID);
    if (it == m_mapItem.end())
        return NULL;
    return it->second;
}

// 0x10015BA0
RefSkill* CRefDataMgr::FindSkill(DWORD dwID)
{
    CRefDataMap<RefSkill>::iterator it = m_mapSkill.find(dwID);
    if (it == m_mapSkill.end())
        return NULL;
    return it->second;
}
