#include "GameRefData.h"

#include "BSLib/BSDebug.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "RefDataParser.h"
#include "RefDataParser2.h"

// 0x100D6BBC
CGameRefData* CGameRefData::s_pInstance = NULL;

// Archivo y línea de la aserción de las cargas en el original.
static const char* const s_pszRefDataHeader =
    "d:\\work2005\\source\\jmx_commonservers\\tools\\servicemanager\\framework\\SR_GameRefData.h";
enum { REFDATA_ASSERT_LINE = 915 };

// Carga un archivo de registros: crea un T por cada grupo de columnas que lee T::Read y lo
// guarda con su clave (los repetidos no sustituyen al primero). Instancias: 0x1003C500
// RefSkillMastery, 0x1003C640 RefQuest, 0x1003C780 RefMagicOption, 0x1003C8C0 RefMagicOptAssign,
// 0x1003CA30 RefLevelExpOffset, 0x1003CB60 RefSiegeFortress, 0x1003CDE0 RefServerEventID,
// 0x10044FF0 RefObjItem, 0x10045130 RefObjChar, 0x10045290 RefSkill (archivo en eax o edi, mapa
// en edi o en la pila).
template <class T>
static bool LoadRefDataFile(const char* pszFile, CRefRecordMap<T>& mapRecord)
{
    CRefDataParser parser;
    if (!parser.Open(pszFile))
    {
        SMLog(SM_LOG_WARNING, "RefData file : %s missing!", pszFile);
        return false;
    }
    while (parser.m_pCursor)
    {
        T* pRecord = new T;
        if (!pRecord->Read(parser))
        {
            // El registro a medio leer se borra (el binario lo pierde).
            delete pRecord;
            if (!BSAssertDialog(REFDATA_ASSERT_LINE, s_pszRefDataHeader, "false"))
                DebugBreak();
            return false;
        }
        mapRecord.insert(std::make_pair(pRecord->GetKey(), pRecord));
    }
    return true;
}

// Carga una lista de archivos de registros (ItemData.txt, CharacterData.txt, SkillData.txt):
// cada columna es el nombre de un archivo de la misma carpeta que la lista. Instancias:
// 0x10043FB0 RefObjItem, 0x10044280 RefObjChar, 0x10044550 RefSkill.
template <class T>
static bool LoadRefDataList(std::string strFile, CRefRecordMap<T>& mapRecord)
{
    CRefDataParser* pParser = new CRefDataParser;
    if (!pParser)
    {
        SMLog(SM_LOG_FATAL, "^2pParser is NULL");
        return false;
    }
    // En las salidas con error pParser se borra (el binario lo pierde con el archivo y su búfer).
    if (!pParser->Open(strFile.c_str()))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load %s", strFile.c_str());
        delete pParser;
        return false;
    }
    bool bOk = true;
    size_t nSlash = strFile.rfind("\\");
    std::string strFolder = strFile.substr(0, nSlash + 1);
    if (nSlash == std::string::npos)
    {
        // Con el "^" del código de color (al texto del original le falta).
        SMLog(SM_LOG_FATAL, "^2failed to load %s", strFile.c_str());
        delete pParser;
        return false;
    }
    while (pParser->m_pCursor)
    {
        const char* pszName = pParser->GetString(&bOk);
        if (!bOk)
        {
            delete pParser;
            return false;
        }
        strFile = strFolder;
        strFile += pszName;
        if (!LoadRefDataFile<T>(strFile.c_str(), mapRecord))
        {
            SMLog(SM_LOG_FATAL, "^2failed to load %s", strFile.c_str());
            delete pParser;
            return false;
        }
    }
    delete pParser;
    return true;
}

// 0x1000A270
CGameRefData* CGameRefData::GetInstance()
{
    if (!s_pInstance)
    {
        s_pInstance = new CGameRefData;
        if (!LoadAll())
        {
            SMLog(SM_LOG_FATAL, "failed to initialize reference data !!!");
            delete s_pInstance;
            s_pInstance = NULL;
            return NULL;
        }
    }
    return s_pInstance;
}

// 0x1003B3A0
bool CGameRefData::LoadAll()
{
    CGameRefData* pRefData = s_pInstance;
    bool bLoaded = true;
    if (!LoadRefDataFile("SR_GameRefData\\QuestData.txt", pRefData->m_mapQuest))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\QuestData.txt");
        bLoaded = false;
    }
    if (!LoadRefDataList(std::string("SR_GameRefData\\ItemData.txt"), pRefData->m_mapItem))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\ItemData.txt");
        bLoaded = false;
    }
    if (!LoadRefDataList(std::string("SR_GameRefData\\CharacterData.txt"), pRefData->m_mapChar))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\CharacterData.txt");
        bLoaded = false;
    }
    if (!LoadRefDataList(std::string("SR_GameRefData\\SkillData.txt"), pRefData->m_mapSkill))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SkillData.txt");
        bLoaded = false;
    }
    if (!LoadRefDataFile("SR_GameRefData\\SkillMasteryData.txt", pRefData->m_mapSkillMastery))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SkillMasteryData.txt");
        bLoaded = false;
    }
    if (!LoadRefDataFile("SR_GameRefData\\MagicOption.txt", pRefData->m_mapMagicOption))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\MagicOption.txt");
        bLoaded = false;
    }
    if (!LoadRefDataFile("SR_GameRefData\\MagicOptionAssign.txt", pRefData->m_mapMagicOptAssign))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\MagicOptionAssign.txt");
        bLoaded = false;
    }
    if (!LoadRefDataFile("SR_GameRefData\\LevelData.txt", pRefData->m_mapLevelExpOffset))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\LevelData.txt");
        bLoaded = false;
    }
    if (!LoadRefDataFile("SR_GameRefData\\SiegeFortress.txt", pRefData->m_mapSiegeFortress))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SiegeFortress.txt");
        bLoaded = false;
    }
    if (!pRefData->LoadTextData("SR_GameRefData\\TextDataName.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\TextDataName.txt");
        bLoaded = false;
    }
    if (!pRefData->LoadTextData("SR_GameRefData\\TextUISystem.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\TextUISystem.txt");
        bLoaded = false;
    }
    if (!pRefData->LoadTextData("SR_GameRefData\\TextQuest.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\TextQuest.txt");
        bLoaded = false;
    }
    if (!LoadRefDataFile("SR_GameRefData\\RefServerEventID.txt", pRefData->m_mapServerEventID))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\RefServerEventID.txt");
        bLoaded = false;
    }
    pRefData->BuildMagicOptionSets();
    return bLoaded;
}

// 0x1003B630
bool CGameRefData::LoadTextDataColumns(const char* pszFile, int nColumnCount)
{
    CRefDataParser parser;
    if (!parser.Open(pszFile))
        return false;
    bool bOk = false;
    std::string astrColumn[10];
    while (parser.m_pCursor)
    {
        for (int nColumn = 0; nColumn < nColumnCount; ++nColumn)
        {
            astrColumn[nColumn] = parser.GetString(&bOk);
            if (!bOk)
                return false;
        }
        m_hashText.insert(RefTextHashMap::value_type(astrColumn[0], astrColumn[8]));
    }
    return true;
}

// 0x1003B800
bool CGameRefData::LoadTextData(const char* pszFile)
{
    int nKeyColumn = 1;
    int nTextColumn = 8;
    CRefDataParser2 parser;
    if (!parser.Open(pszFile))
    {
        SMLog(SM_LOG_WARNING, "Text RefData file %s missing!", pszFile);
        return false;
    }
    // Los dos textos se vacían en cada fila (en el binario una fila sin la columna 1 o sin la 8
    // se queda con el valor de la fila anterior).
    std::string astrColumn[2];
    for (CLineParser::ColumnMap* pColumns = parser.ReadLine(); pColumns;
         pColumns = parser.ReadLine())
    {
        astrColumn[0].clear();
        astrColumn[1].clear();
        CLineParser::ColumnMap::iterator it = pColumns->find(nKeyColumn);
        if (it != pColumns->end())
            astrColumn[0] = it->second;
        it = pColumns->find(nTextColumn);
        if (it != pColumns->end())
            astrColumn[1] = it->second;
        m_hashText.insert(RefTextHashMap::value_type(astrColumn[0], astrColumn[1]));
        parser.ClearLine();
    }
    return true;
}

// 0x1003BA60
void CGameRefData::ReleaseTextData()
{
    s_pInstance->m_hashText.clear();
}

// 0x1003BB60
void CGameRefData::BuildMagicOptionSets()
{
    for (RefMagicOptAssignMap::iterator itAssign = m_mapMagicOptAssign.begin();
         itAssign != m_mapMagicOptAssign.end(); ++itAssign)
    {
        RefMagicOptAssign* pAssign = itAssign->second;
        RefMagicOptionSetMap::iterator itSet = m_mapMagicOptionSet.find(pAssign->Race);
        if (itSet == m_mapMagicOptionSet.end())
        {
            std::set<WORD> setEmpty;
            m_mapMagicOptionSet.insert(RefMagicOptionSetMap::value_type(pAssign->Race, setEmpty));
            itSet = m_mapMagicOptionSet.find(pAssign->Race);
        }
        std::set<WORD>& setOption = itSet->second;
        for (int nSlot = 0; nSlot < 25; ++nSlot)
        {
            const std::string& strOption = pAssign->AvailMOpt[nSlot];
            // Las ranuras acaban en el primer "xxx" y solo las opciones del nombre de la ranura
            // entran en el conjunto de la raza (el corte del original exige una ranura vacía e
            // igual a "xxx" a la vez y no compara la ranura: cada raza recibía todas las opciones
            // con Service 1).
            if (strOption == "xxx")
                break;
            for (RefMagicOptionMap::iterator itOption = m_mapMagicOption.begin();
                 itOption != m_mapMagicOption.end(); ++itOption)
            {
                RefMagicOption* pOption = itOption->second;
                if (pOption->Service == 1 && pOption->MOptName128 == strOption)
                    setOption.insert((WORD)pOption->ID);
            }
        }
    }
}

// 0x1003BAB0
bool CGameRefData::GetMagicOptionSet(BYTE byRace, std::set<WORD>& setOption)
{
    RefMagicOptionSetMap::iterator it = m_mapMagicOptionSet.find(byRace);
    if (it == m_mapMagicOptionSet.end())
        return false;
    setOption = it->second;
    return true;
}

// 0x1003BEB0
void CGameRefData::GetItemList(std::vector<RefObjItem*>& vecItem, BOOL bCashItem, WORD wTypeID2,
                               WORD wTypeID3)
{
    vecItem.clear();
    for (RefObjItemMap::iterator it = m_mapItem.begin(); it != m_mapItem.end(); ++it)
    {
        RefObjItem* pItem = it->second;
        if (!pItem->Service)
            continue;
        const RefTypeID& type = pItem->TypeID;
        BOOL bIsCashItem = (!type.Bionic && type.TypeID1 == 3 && type.CashItem) ? TRUE : FALSE;
        if (bIsCashItem == bCashItem && type.TypeID2 == wTypeID2 && type.TypeID3 == wTypeID3)
            vecItem.push_back(pItem);
    }
}

// 0x1003BFA0
const char* CGameRefData::GetText(const char* pszKey)
{
    RefTextHashMap::iterator it = m_hashText.find(pszKey);
    if (it == m_hashText.end())
        return "";
    return it->second.c_str();
}

// 0x10014E70
RefObjItem* CGameRefData::GetRefObjItem(DWORD dwID)
{
    RefObjItemMap::iterator it = m_mapItem.find(dwID);
    if (it == m_mapItem.end())
        return NULL;
    return it->second;
}

// 0x1001AE40
RefSkill* CGameRefData::GetRefSkill(DWORD dwID)
{
    RefSkillMap::iterator it = m_mapSkill.find(dwID);
    if (it == m_mapSkill.end())
        return NULL;
    return it->second;
}

// 0x10010430
RefLevelExpOffset* CGameRefData::GetRefLevelExpOffset(DWORD dwLevel)
{
    RefLevelExpOffsetMap::iterator it = m_mapLevelExpOffset.find(dwLevel);
    if (it == m_mapLevelExpOffset.end())
        return NULL;
    return it->second;
}

// 0x100293C0
RefMagicOption* CGameRefData::GetRefMagicOption(DWORD dwID)
{
    RefMagicOptionMap::iterator it = m_mapMagicOption.find(dwID);
    if (it == m_mapMagicOption.end())
        return NULL;
    return it->second;
}
