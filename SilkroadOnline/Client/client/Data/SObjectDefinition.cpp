#include "client/Data/SObjectDefinition.h"

#include <wchar.h>                  // _wcslwr_s

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "client/RefDataString.h"               // SetRefDataString, REFDATA_FOLDER_*
#include "client/StringConvert.h"               // WideToLString
#include "client/CGlobalDataManager.h"          // g_GlobalDataManager: the siege fortress records
#include "client/SSiegeFortressRecord.h"


// 0x4FCDB0: split src on any of pszDelims starting at *pPos, skipping empty tokens. Source passed
// BY VALUE in the original (seven dwords). Returns false at the end. Real std string ops.
bool SplitToken(LWString src, LWString* pOut, const wchar_t* pszDelims, size_t* pPos)
{
    size_t start = src.find_first_not_of(pszDelims, *pPos);
    if (start == LWString::npos)
    {
        *pPos = src.size();
        return false;
    }
    size_t end = src.find_first_of(pszDelims, start);
    *pOut = src.substr(start, end == LWString::npos ? LWString::npos : end - start);
    *pPos = (end == LWString::npos) ? src.size() : end;
    return true;
}

// 0x9718C0
SObjectDefinition::SObjectDefinition()
    : wTypeBits(0)
    , wPad002(0)
    , dwID(0)
    , dwOrgObjID(0)
    , dwDecayTime(0)
    , byCountry(0)
    , byCountryCopy(0)
    , wPad09E(0)
    , dwRarity(0)
    , byCanTrade(0)
    , byCanSell(0)
    , byCanBuy(0)
    , byCanBorrow(0)
    , byCanDrop(0)
    , byCanPick(0)
    , byCanRepair(0)
    , byCanRevive(0)
    , byCanUse(0)
    , byCanThrow(0)
    , wPad0AE(0)
    , qwPrice(0)
    , qwSellPrice(0)
    , dwCostRepair(0)
    , dwCostRevive(0)
    , dwCostBorrow(0)
    , dwKeepingFee(0)
    , dwMaxContain(0)
    , dwRegionID(0)
    , dwDir(0)
    , dwOffsetX(0)
    , dwOffsetY(0)
    , dwOffsetZ(0)
    , dwSpeed1(0)
    , dwSpeed2(0)
    , dwScale(0)
    , dwBCHeight(0)
    , dwBCRadius(0)
    , dwEventID(0)
    , dwLinkID(0)
{
    for (int i = 0; i < 4; ++i)
    {
        adwReqLevelType[i] = 0;
        adwReqLevel[i] = 0;
    }
    // The ten LString/LWString members and the vector default-construct themselves (META-RULE).
}

// 0x9725E0
SObjectDefinition::~SObjectDefinition()
{
    // Each element is a raw operator-new LString (0x1C); delete it. The vector buffer and the ten
    // string members tear themselves down afterwards (real library types).
    for (LVector<LString*>::Type::iterator it = m_vecAssocFileObj.begin();
         it != m_vecAssocFileObj.end(); ++it)
    {
        delete *it;
    }
}

// 0x972910
void SObjectDefinition::ParseObjectDefinition(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString tok;   // reused for every text column

    dwID = (DWORD)pLine->ReadInt(NULL, true);

    pLine->ReadToken(&tok, pSeparators, true, false);
    SetRefDataString(&strCodeName, tok.c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&tok, pSeparators, true, false);          // ObjName128: read and discarded

    pLine->ReadToken(&tok, pSeparators, true, false);
    SetRefDataString(&strOrgObjCodeName, tok.c_str(), REFDATA_FOLDER_NONE);
    dwOrgObjID = 0;

    pLine->ReadToken(&tok, pSeparators, true, false);
    SetRefDataString(&strNameStrID, tok.c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&tok, pSeparators, true, false);
    SetRefDataString(&strDescStrID, tok.c_str(), REFDATA_FOLDER_NONE);

    WORD c1 = (WORD)pLine->ReadInt(NULL, true);  // CashItem
    WORD c2 = (WORD)pLine->ReadInt(NULL, true);  // Bionic
    WORD c3 = (WORD)pLine->ReadInt(NULL, true);  // TypeID1
    WORD c4 = (WORD)pLine->ReadInt(NULL, true);  // TypeID2
    WORD c5 = (WORD)pLine->ReadInt(NULL, true);  // TypeID3
    WORD c6 = (WORD)pLine->ReadInt(NULL, true);  // TypeID4

    dwDecayTime = (DWORD)pLine->ReadInt(NULL, true);
    byCountry = byCountryCopy = (BYTE)pLine->ReadInt(NULL, true);   // one read, stored twice
    dwRarity = (DWORD)pLine->ReadInt(NULL, true);

    byCanTrade  = (BYTE)pLine->ReadInt(NULL, true);
    byCanSell   = (BYTE)pLine->ReadInt(NULL, true);
    byCanBuy    = (BYTE)pLine->ReadInt(NULL, true);
    byCanBorrow = (BYTE)pLine->ReadInt(NULL, true);
    byCanDrop   = (BYTE)pLine->ReadInt(NULL, true);
    byCanPick   = (BYTE)pLine->ReadInt(NULL, true);
    byCanRepair = (BYTE)pLine->ReadInt(NULL, true);
    byCanRevive = (BYTE)pLine->ReadInt(NULL, true);
    byCanUse    = (BYTE)pLine->ReadInt(NULL, true);
    byCanThrow  = (BYTE)pLine->ReadInt(NULL, true);

    qwPrice = (DWORD)pLine->ReadInt64(NULL, true);                 // quirk 2: high dword forced 0
    dwCostRepair = (DWORD)pLine->ReadInt(NULL, true);
    dwCostRevive = (DWORD)pLine->ReadInt(NULL, true);
    dwCostBorrow = (DWORD)pLine->ReadInt(NULL, true);
    dwKeepingFee = (DWORD)pLine->ReadInt(NULL, true);
    qwSellPrice = (DWORD)pLine->ReadInt64(NULL, true);            // quirk 2

    for (int i = 0; i < 4; ++i)
    {
        adwReqLevelType[i] = (DWORD)pLine->ReadInt(NULL, true);
        adwReqLevel[i] = (DWORD)pLine->ReadInt(NULL, true);
    }

    dwMaxContain = (DWORD)pLine->ReadInt(NULL, true);
    dwRegionID   = (DWORD)pLine->ReadInt(NULL, true);
    dwDir        = (DWORD)pLine->ReadInt(NULL, true);
    dwOffsetX    = (DWORD)pLine->ReadInt(NULL, true);
    dwOffsetY    = (DWORD)pLine->ReadInt(NULL, true);
    dwOffsetZ    = (DWORD)pLine->ReadInt(NULL, true);
    dwSpeed1     = (DWORD)pLine->ReadInt(NULL, true);
    dwSpeed2     = (DWORD)pLine->ReadInt(NULL, true);
    dwScale      = (DWORD)pLine->ReadInt(NULL, true);
    dwBCHeight   = (DWORD)pLine->ReadInt(NULL, true);
    dwBCRadius   = (DWORD)pLine->ReadInt(NULL, true);
    dwEventID    = (DWORD)pLine->ReadInt(NULL, true);

    // AssocFileObj128: a comma-separated list; each part becomes a pool-heap LString element.
    pLine->ReadToken(&tok, pSeparators, true, false);
    _wcslwr_s(&tok[0], tok.size() + 1);
    size_t pos = 0;
    LWString part;
    while (SplitToken(tok, &part, L",", &pos))
    {
        LString* pElem = new LString;                             // raw operator new(0x1C)
        SetRefDataString(pElem, WideToLString(part).c_str(), REFDATA_FOLDER_RES);
        m_vecAssocFileObj.push_back(pElem);
    }
    // A truly empty AssocFileObj128 column leaves the model file as it is (the original reads
    // front() of the empty vector).
    if (!m_vecAssocFileObj.empty())
        strModelFile.assign(m_vecAssocFileObj.front()->c_str());

    pLine->ReadToken(&tok, pSeparators, true, false);
    _wcslwr_s(&tok[0], tok.size() + 1);
    SetRefDataString(&strAssocFileDrop, WideToLString(tok).c_str(), REFDATA_FOLDER_RES);

    pLine->ReadToken(&tok, pSeparators, true, false);
    _wcslwr_s(&tok[0], tok.size() + 1);
    SetRefDataString(&strAssocFileIcon, WideToLString(tok).c_str(), REFDATA_FOLDER_ICON);

    pLine->ReadToken(&tok, pSeparators, true, false);            // AssocFile1_128: NOT lowercased
    SetRefDataString(&strAssocFile1, WideToLString(tok).c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&tok, pSeparators, true, false);            // AssocFile2_128: NOT lowercased
    SetRefDataString(&strAssocFile2, WideToLString(tok).c_str(), REFDATA_FOLDER_NONE);

    // quirk 10: c6 (TypeID4) is not masked before the shift; a value > 31 truncates by the WORD.
    wTypeBits = (WORD)((c1 & 1) | ((c2 & 1) << 1) | ((c3 & 7) << 2)
                     | ((c4 & 3) << 5) | ((c5 & 0xF) << 7) | (c6 << 11));
    dwLinkID = 0;

    // Link resolve: only NPC (bionic, TID1/2/3 == 1/2/2) or item-link (TID1 == 4) rows with a
    // non-empty, non-"xxx" AssocFile1 look up the link id by matching the name table.
    bool bTypeOk = Bionic()
        ? (GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 2)
        : (GetTID1() == 4);
    if (bTypeOk && !strAssocFile1.empty() && strAssocFile1 != "xxx")
    {
        // The siege fortress records of the global data manager (inline accessor 0x8CB9E0, +0x548):
        // the link id is the id of the fortress whose code name is AssocFile1.
        LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
        for (LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = pFortresses->begin();
             it != pFortresses->end(); ++it)
        {
            // quirk 5: name re-converted per row, no break -- the last equal name wins.
            if (WideToLString(it->second->strCodeName) == strAssocFile1)
                dwLinkID = it->first;
        }
    }
}
