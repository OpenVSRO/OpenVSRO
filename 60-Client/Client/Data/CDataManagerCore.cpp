#include "CDataManagerCore.h"
#include "Client/CGame.h"                      // g_Game (its pack files / settings)

#include <stdio.h>     // sprintf_s
#include <stdlib.h>    // free
#include <new>         // ::operator new

#include "BSLib/BSDebug.h"                            // BS_ASSERT_DIALOG / BSAssertDialog
#include "GFXFileManager/FileManager.h"               // IFileManager (Open 11 / Read 18 / Close 17 / GetFileSize 35)
#include "gfxmainframe/String/StringLineReaderW.h"       // CStringLineReaderW
#include "gfxmainframe/String/StringProcessW.h"          // CStringProcessW
#include "gfxmainframe/String/StringSeparatorsW.h"       // STRING_SEPARATORS_W
#include "RefShopLookups.h"                      // g_GlobalDataManager + GetItemData / SItemRecord
#include "Client/Object/VisualChange/Condition_Item.h"                           // the real query-condition classes (ex stand-ins)
#include "Client/Object/VisualChange/Condition_Avartar.h"

typedef CharacterVisualChange::CObject    CObject;
typedef CharacterVisualChange::Condition  Condition;

// --- foreign globals / factory (owned elsewhere; modelled here only as typed externs) --------------

// The media pack file manager and the media (base) path are members of g_Game (m_pMediaFM 0xEED344,
// m_settings.strMediaPath 0xEED61C); the original reaches them through the inlined accessors 0x4F9C70
// and 0x4F9CA0.

// The visual-change object factory CreateVisualChangeObject (0x4E9E50) is now ported; its declaration
// lives in CharacterVisualChange.h and its body in CreateVisualChangeObject.cpp.

// The object-vs-query predicate of FindMatchingVisual / CollectMatchingObjectIds is
// CObject::MatchesCondition (0x4E8800). The query is a real Condition-derived object (built as a
// Condition_Item / Condition_Avartar in CheckEquipItemVisualSlot below).

// 0x4EDB00
CharacterVisualChange::CDataManagerCore::CDataManagerCore()
{
    // The vptr install and both containers' default construction are compiler-emitted.
}

// 0x4ED9D0 (vftable slot 0; scalar deleting thunk 0x4EDB70 frees via the CRT free when its flag bit 0
// is set -- compiler-emitted, not hand-written).
CharacterVisualChange::CDataManagerCore::~CDataManagerCore()
{
    ClearVisualObjects();
    // ~m_vecItemIds then ~m_mapObjects run next (compiler-emitted, reverse member order).
}

// 0x4EC1F0 (vftable slot 1)
int CharacterVisualChange::CDataManagerCore::ApplyVisualChanges(const Condition* pGameTime)
{
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        CObject* pObj = it->second;
        if (pObj)
            pObj->RejectRequest(pGameTime);   // CObject vftable slot 1; the result is discarded
    }
    return 1;
}

// 0x4EC120
void CharacterVisualChange::CDataManagerCore::ClearVisualObjects()
{
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        delete it->second;   // virtual scalar deleting destructor (CObject vftable slot 0)
        it->second = NULL;
    }
    m_mapObjects.clear();
}

// 0x4EC170
DWORD CharacterVisualChange::CDataManagerCore::FindMatchingVisual(const Condition* pCondition)
{
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        CObject* pObj = it->second;
        if (pObj && pObj->MatchesCondition(pCondition))
            return (DWORD)pObj->m_dwID;
    }
    return 0;
}

// 0x4EC9D0
BOOL CharacterVisualChange::CDataManagerCore::CheckEquipItemVisualSlot()
{
    CharacterVisualChange::Condition_Item    condItem;      // kind 1 (ordinary item)
    CharacterVisualChange::Condition_Avartar condAvatar;    // kind 2 (avatar item)

    for (ItemIdVector::iterator it = m_vecItemIds.begin(); it != m_vecItemIds.end(); ++it)
    {
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(*it);
        BS_ASSERT_DIALOG(pItem != NULL);   // quirk: release continues and dereferences NULL below

        WORD wTypeId = pItem->wTypeBits;

        const Condition* pCond;
        // tid1 == 3, tid2 == 1, tid3 == 13 -> an avatar item (matched on type id + visual slot).
        if (!(wTypeId & 0x02) && (wTypeId & 0x1C) == 0x0C &&
            (wTypeId & 0x60) == 0x20 && (wTypeId & 0x780) == 0x680)
        {
            condAvatar.m_dwTypeId     = wTypeId;
            condAvatar.m_dwVisualSlot = pItem->dwItemCategoryMask;
            pCond = &condAvatar;
        }
        else
        {
            condItem.m_dwTypeId = wTypeId;
            pCond = &condItem;
        }

        if (!FindMatchingVisual(pCond))
            return FALSE;   // this item id has no matching visual object
    }
    return TRUE;            // also TRUE for an empty list
}

// 0x4ECC50
void CharacterVisualChange::CDataManagerCore::AddValidObjectId(DWORD dwItemId, int nObjectId)
{
    // quirk: the decompiler's (char, int) signature is a misread -- the first stack arg (the item id)
    // is pushed only when the second (the paired visual-change object id) is a real id.
    if (nObjectId != 0 && nObjectId != -1)
        m_vecItemIds.push_back(dwItemId);
}

// 0x4ECC70
void CharacterVisualChange::CDataManagerCore::CollectMatchingObjectIds(const Condition* pCondition,
                                                                       ItemIdVector* pOut)
{
    pOut->clear();
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        CObject* pObj = it->second;
        if (pObj && pObj->MatchesCondition(pCondition))
            pOut->push_back((DWORD)pObj->m_dwID);
    }
}

// 0x4EC960
CharacterVisualChange::CObject* CharacterVisualChange::CDataManagerCore::GetObject(DWORD dwID) const
{
    ObjectMap::const_iterator it = m_mapObjects.find(dwID);
    return it != m_mapObjects.end() ? it->second : NULL;
}

// 0x4EC9B0
CharacterVisualChange::VisualData* CharacterVisualChange::CDataManagerCore::GetVisualData(DWORD dwID) const
{
    CObject* pObject = GetObject(dwID);
    return pObject ? pObject->m_pVisualData : NULL;
}

// 0x4ED530
int CharacterVisualChange::CDataManagerCore::LoadData()
{
    char szPath[512];
    sprintf_s(szPath, 512, "%stextdata\\charactervisualchange.txt", g_Game.m_settings.strMediaPath.c_str());

    IFileManager* pFM = g_Game.m_pMediaFM;
    HANDLE hFile = pFM->Open(szPath, GENERIC_READ, 0);                 // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
    {
        // quirk: the file-open failure path returns the assert dialog's result (not a clean 0) and
        // allocates no buffer. BSAssertDialog returns FALSE when the caller should break.
        bool bContinue = BSAssertDialog(__LINE__, __FILE__,
                                        "File Not Find. (LoadData) : \"%s\"", szPath);
        if (!bContinue)
            __debugbreak();
        return bContinue;
    }

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD nChars = dwSize >> 1;                                        // UTF-16LE: byte count / 2

    // operator new maps to the CRT malloc in this build, so the matching release below is free().
    wchar_t* pBuf = (wchar_t*)::operator new(2 * (nChars + 1));
    pBuf[nChars] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pBuf, dwSize, &dwRead);                           // slot 18

    CStringLineReaderW reader(FALSE, TRUE);                            // keep CR/LF, skip blank lines
    reader.Attach(pBuf + 1, (int)nChars - 1);                         // skip the one UTF-16 BOM wchar

    STRING_SEPARATORS_W seps;
    seps.Add(L'\t', 0);   // tab ends a token (not included)
    seps.Add(L'\r', 0);   // CR ends a token (not included)

    while (CStringProcessW* pLine = reader.NextNonEmptyLine())
    {
        if (!pLine->ReadInt(NULL, true))                  // column 0: enable flag (0 => skip the row)
            continue;
        DWORD dwID = (DWORD)pLine->ReadInt(NULL, true);   // column 1: visual-object id

        LWString strName;                                 // column 2: name token, read and discarded
        pLine->ReadToken(&strName, &seps, true, false);

        int nType = pLine->ReadInt(NULL, true);           // column 3: object class (1..7)

        CObject* pObj = CreateVisualChangeObject(nType);
        if (!pObj || pObj->LoadFromTokens(dwID, pLine, &seps))
        {
            // quirk: an unknown type gives pObj == NULL, which is still inserted (a dead id). quirk: a
            // duplicate id trips this debug assert; in release map::insert silently fails and leaks pObj.
            BS_ASSERT_DIALOG(GetObject(dwID) == NULL);
            m_mapObjects.insert(ObjectMap::value_type(dwID, pObj));
        }
        else
        {
            delete pObj;   // LoadFromTokens failed -> drop the object (CObject vftable slot 0)
        }
    }

    free(pBuf);                                                        // paired with the operator new above
    pFM->Close(hFile);                                                 // slot 17

    int nRet = CheckEquipItemVisualSlot();
    BS_ASSERT_DIALOG(nRet == 1);   // every registered item id must resolve to a visual object
    return nRet;
}
