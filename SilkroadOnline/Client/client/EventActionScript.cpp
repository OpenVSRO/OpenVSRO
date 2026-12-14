#include "EventActionScript.h"
#include <windows.h>
#include "ED_Job.h"
#include "BSNet/Msg.h"
#include "CGame.h"
#include "MsgStreamBuffer.h"
#include "EDA_ShowMsg.h"
#include "EDA_SpawnGObj.h"
#include "ScriptKeywordTable.h"                 // RegisterScriptKeyword / LookupScriptKeyword, g_mapScriptKeywords
#include "ScriptText.h"                         // StripScriptComments / ParseDateTimeStrings
#include "StringConvert.h"                      // WideToLString
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the character and item records
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "gfx/gfxmainframe/StringLineReaderW.h"
#include "gfx/gfxmainframe/StringProcessW.h"
#include "gfx/gfxmainframe/StringSeparatorsW.h"
#include <stdlib.h>                             // _wtol / _wtof / free
#include <new>                                  // operator new

namespace
{
    // The keywords of the script (their ids in g_mapScriptKeywords).
    enum
    {
        KW_NAME             = 0,    // [Name]
        KW_SCHEDULE         = 1,    // [Schedule]
        KW_COMMAND          = 2,    // [Command]
        KW_BEGIN            = 5,
        KW_END              = 6,
        KW_INTERVAL         = 7,
        KW_COUNT            = 8,
        KW_SHOW_MESSAGE     = 9,
        KW_SPAWN_OBJECT     = 10,
        KW_ANNOUNCE         = 11,
        KW_POSITION         = 12,
        KW_SPECIFIED        = 13,
        KW_SCOPED           = 14,
        KW_INITIAL_ACTION   = 15,
        KW_MONSTER_CLASS    = 16,
        KW_DROP_RATIO       = 17,
        KW_COUNT_PER_SPAWN  = 18,
        KW_CODENAME         = 19,
        KW_OPT_LEVEL        = 20,
        KW_GEN_OPTION       = 21,
        KW_MONSTER          = 24,
        KW_ITEM             = 25,
        KW_RANDOM           = 26,
        KW_SEQUENTIAL       = 27,
        KW_FORCE_MOVE_TO    = 28,
        KW_FOLLOW_OWN_AI    = 29,
        KW_CLASS_NORMAL     = 30,   // .. KW_CLASS_ELITE 36: monster classes 0 .. 6
        KW_CLASS_ELITE      = 36,
        KW_APPLY_RANDOM_VARIANCE = 37,
        KW_MAKE_AS_UNREPARABLE   = 38,
        KW_CLASS_STRONG     = 39,   // monster class 7
    };

    // The section being read.
    enum { SECTION_NONE = 0, SECTION_NAME = 1, SECTION_SCHEDULE = 2, SECTION_COMMAND = 3 };
    // The action the [Command] lines fill.
    enum { COMMAND_NONE = 0, COMMAND_SHOW_MESSAGE = 1, COMMAND_SPAWN_OBJECT = 2 };

    // The 36 keywords, registered once (the table is shared with nothing else).
    void RegisterKeywords()
    {
        RegisterScriptKeyword(KW_NAME,                  L"[Name]");
        RegisterScriptKeyword(KW_SCHEDULE,              L"[Schedule]");
        RegisterScriptKeyword(KW_COMMAND,               L"[Command]");
        RegisterScriptKeyword(KW_BEGIN,                 L"Begin:");
        RegisterScriptKeyword(KW_END,                   L"End:");
        RegisterScriptKeyword(KW_INTERVAL,              L"Interval:");
        RegisterScriptKeyword(KW_COUNT,                 L"Count:");
        RegisterScriptKeyword(KW_SHOW_MESSAGE,          L"ShowMessage:");
        RegisterScriptKeyword(KW_SPAWN_OBJECT,          L"SpawnObject:");
        RegisterScriptKeyword(KW_ANNOUNCE,              L"Announce:");
        RegisterScriptKeyword(KW_POSITION,              L"Position:");
        RegisterScriptKeyword(KW_SPECIFIED,             L"Specified:");
        RegisterScriptKeyword(KW_SCOPED,                L"Scoped:");
        RegisterScriptKeyword(KW_INITIAL_ACTION,        L"InitialAction:");
        RegisterScriptKeyword(KW_MONSTER_CLASS,         L"MonsterClass:");
        RegisterScriptKeyword(KW_DROP_RATIO,            L"DropRatio:");
        RegisterScriptKeyword(KW_COUNT_PER_SPAWN,       L"CountPerSpawn:");
        RegisterScriptKeyword(KW_CODENAME,              L"Codename:");
        RegisterScriptKeyword(KW_OPT_LEVEL,             L"OptLevel:");
        RegisterScriptKeyword(KW_GEN_OPTION,            L"GenOption:");
        RegisterScriptKeyword(KW_MONSTER,               L"MONSTER");
        RegisterScriptKeyword(KW_ITEM,                  L"ITEM");
        RegisterScriptKeyword(KW_RANDOM,                L"RANDOM");
        RegisterScriptKeyword(KW_SEQUENTIAL,            L"SEQUENTIAL");
        RegisterScriptKeyword(KW_FORCE_MOVE_TO,         L"FORCE_MOVE_TO");
        RegisterScriptKeyword(KW_FOLLOW_OWN_AI,         L"FOLLOW_OWN_AI");
        RegisterScriptKeyword(30,                       L"NORMAL");
        RegisterScriptKeyword(31,                       L"CHAMPION");
        RegisterScriptKeyword(32,                       L"RARE");
        RegisterScriptKeyword(33,                       L"UNIQUE");
        RegisterScriptKeyword(34,                       L"GIANT");
        RegisterScriptKeyword(35,                       L"TITAN");
        RegisterScriptKeyword(KW_CLASS_ELITE,           L"ELITE");
        RegisterScriptKeyword(KW_APPLY_RANDOM_VARIANCE, L"APPLY_RANDOM_VARIANCE");
        RegisterScriptKeyword(KW_MAKE_AS_UNREPARABLE,   L"MAKE_AS_UNREPARABLE");
        RegisterScriptKeyword(KW_CLASS_STRONG,          L"STRONG");
    }

    // The next tab-separated token of the line.
    void NextToken(CStringProcessW* pLine, LWString* pstrToken, STRING_SEPARATORS_W* pSeparators)
    {
        pLine->ReadToken(pstrToken, pSeparators, true, false);
    }
}

// 0x4F3310
int LoadEventActionScript(const char* pszFile)
{
    HANDLE hFile = CreateFileA(pszFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return 0;
    const DWORD dwSize = GetFileSize(hFile, NULL);
    if ( !dwSize || dwSize == INVALID_FILE_SIZE || dwSize > 1024 * 1024 || (dwSize & 1) )
    {
        CloseHandle(hFile);
        return 0;
    }
    // operator new maps to malloc in this CRT; the buffer is freed with free.
    wchar_t* pszText = static_cast<wchar_t*>(::operator new(sizeof(wchar_t) * ((dwSize >> 1) + 1)));
    pszText[dwSize >> 1] = 0;
    DWORD dwRead = 0;
    const BOOL bRead = ReadFile(hFile, pszText, dwSize, &dwRead, NULL);
    CloseHandle(hFile);

    if ( !bRead || dwRead != dwSize || !StripScriptComments(pszText) )
    {
        free(pszText);
        return 0;
    }

    // The characters after the byte-order mark (the original gives the reader the byte size and keeps
    // the mark in the first token).
    wchar_t* pszStart = pszText;
    int nChars = (int)(dwSize >> 1);
    if ( nChars > 0 && pszStart[0] == 0xFEFF )
    {
        ++pszStart;
        --nChars;
    }
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszStart, nChars);
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);

    int nSection = SECTION_NONE;
    int nCommand = COMMAND_NONE;
    if ( g_mapScriptKeywords.empty() )
        RegisterKeywords();

    ED_Job job;
    BOOL bFailed = FALSE;
    EDA_ShowMsg* pShowMsg = NULL;
    EDA_SpawnGObj* pSpawn = NULL;
    int nRefObjCount = 0;

    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        NextToken(pLine, &strToken, &separators);
        const int nKeyword = LookupScriptKeyword(strToken);

        if ( nKeyword == KW_NAME )
        {
            NextToken(pLine, &strToken, &separators);
            if ( !job.m_strName.empty() || strToken.empty() )
            {
                bFailed = TRUE;
                break;
            }
            job.m_strName = WideToLString(strToken);
            nSection = SECTION_NAME;
            nCommand = COMMAND_NONE;
            continue;
        }
        if ( nKeyword == KW_SCHEDULE )
        {
            nSection = SECTION_SCHEDULE;
            nCommand = COMMAND_NONE;
            continue;
        }
        if ( nKeyword == KW_COMMAND )
        {
            nSection = SECTION_COMMAND;
            nCommand = COMMAND_NONE;
            continue;
        }

        if ( nSection == SECTION_SCHEDULE )
        {
            // m_by20: the end is a time (0) or a count (1); m_dw24 begin; m_dw28 interval;
            // m_dw2C the end time or the count.
            if ( nKeyword == KW_BEGIN || nKeyword == KW_END )
            {
                NextToken(pLine, &strToken, &separators);
                const LWString strDate = strToken;
                NextToken(pLine, &strToken, &separators);
                DWORD* pdwTarget = &job.m_dw24;
                if ( nKeyword == KW_END )
                {
                    job.m_by20 = 0;
                    pdwTarget = &job.m_dw2C;
                }
                if ( !ParseDateTimeStrings(pdwTarget, strDate, strToken) )
                {
                    bFailed = TRUE;
                    break;
                }
            }
            else if ( nKeyword == KW_INTERVAL )
            {
                NextToken(pLine, &strToken, &separators);
                if ( strToken.empty() )
                {
                    bFailed = TRUE;
                    break;
                }
                job.m_dw28 = _wtol(strToken.c_str());
            }
            else if ( nKeyword == KW_COUNT )
            {
                NextToken(pLine, &strToken, &separators);
                if ( strToken.empty() )
                {
                    bFailed = TRUE;
                    break;
                }
                job.m_by20 = 1;
                job.m_dw2C = _wtol(strToken.c_str());
            }
            else
            {
                bFailed = TRUE;
                break;
            }
            continue;
        }
        if ( nSection != SECTION_COMMAND )
        {
            bFailed = TRUE;
            break;
        }

        if ( nKeyword == KW_SHOW_MESSAGE )
        {
            // A message job has that one action only.
            if ( !job.m_vecAction.empty() )
            {
                bFailed = TRUE;
                break;
            }
            EDA_ShowMsg* pAction = new EDA_ShowMsg();
            pAction->m_nType = ED_ACTION_SHOW_MSG;
            job.m_vecAction.push_back(pAction);
            NextToken(pLine, &strToken, &separators);
            pAction->m_by08 = static_cast<BYTE>(_wtol(strToken.c_str()));
            pShowMsg = pAction;
            nCommand = COMMAND_SHOW_MESSAGE;
        }
        else if ( nKeyword == KW_SPAWN_OBJECT )
        {
            // Spawn actions only join other spawn actions.
            bool bMixed = false;
            for ( LVector<ED_Action*>::Type::iterator it = job.m_vecAction.begin(); it != job.m_vecAction.end(); ++it )
            {
                if ( (*it)->m_nType != ED_ACTION_SPAWN_GOBJ )
                {
                    bMixed = true;
                    break;
                }
            }
            if ( bMixed )
            {
                bFailed = TRUE;
                break;
            }
            EDA_SpawnGObj* pAction = new EDA_SpawnGObj();
            pAction->m_nType = ED_ACTION_SPAWN_GOBJ;
            job.m_vecAction.push_back(pAction);
            NextToken(pLine, &strToken, &separators);
            const int nKind = LookupScriptKeyword(strToken);
            if ( nKind == KW_MONSTER )
                pAction->m_byKind = 0;
            else if ( nKind == KW_ITEM )
                pAction->m_byKind = 1;
            else
            {
                bFailed = TRUE;
                break;
            }
            pSpawn = pAction;
            pAction->m_byCount = 0;
            nCommand = COMMAND_SPAWN_OBJECT;
            nRefObjCount = 0;
        }
        else if ( nCommand == COMMAND_SHOW_MESSAGE )
        {
            if ( nKeyword != KW_ANNOUNCE || !pShowMsg )
            {
                bFailed = TRUE;
                break;
            }
            NextToken(pLine, &strToken, &separators);
            pShowMsg->m_vecText.push_back(WideToLString(strToken));
        }
        else
        {
            if ( nCommand != COMMAND_SPAWN_OBJECT || !pSpawn )
            {
                bFailed = TRUE;
                break;
            }
            switch ( nKeyword )
            {
            case KW_POSITION:
                NextToken(pLine, &strToken, &separators);
                bFailed = strToken.empty();
                pSpawn->m_Pos.wRegion = static_cast<WORD>(_wtol(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                if ( strToken.empty() )
                    bFailed = TRUE;
                pSpawn->m_Pos.x = static_cast<float>(_wtof(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                if ( strToken.empty() )
                    bFailed = TRUE;
                pSpawn->m_Pos.y = static_cast<float>(_wtof(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                if ( strToken.empty() )
                    bFailed = TRUE;
                pSpawn->m_Pos.z = static_cast<float>(_wtof(strToken.c_str()));
                break;
            case KW_SPECIFIED:
            {
                // One more monster by code name (up to MAX_REF_OBJ).
                NextToken(pLine, &strToken, &separators);
                pSpawn->m_dwMode = 1;
                CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByCodeName(strToken);
                if ( !pData || nRefObjCount >= EDA_SpawnGObj::MAX_REF_OBJ || !pData->GetRecord()->dwID )
                {
                    bFailed = TRUE;
                    break;
                }
                pSpawn->m_adwRefObj[nRefObjCount] = pData->GetRecord()->dwID;
                ++nRefObjCount;
                pSpawn->m_byCount = static_cast<BYTE>(nRefObjCount);
                break;
            }
            case KW_SCOPED:
            {
                nRefObjCount = 0;
                pSpawn->m_dwMode = 0;
                NextToken(pLine, &strToken, &separators);
                bFailed = strToken.empty();
                pSpawn->m_byCount = static_cast<BYTE>(_wtol(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                if ( strToken.empty() )
                    bFailed = TRUE;
                pSpawn->m_by25 = static_cast<BYTE>(_wtol(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                const int nOrder = LookupScriptKeyword(strToken);
                if ( nOrder == KW_RANDOM )
                    pSpawn->m_by20 = 0;
                else if ( nOrder == KW_SEQUENTIAL )
                    pSpawn->m_by20 = 1;
                else
                    bFailed = TRUE;
                break;
            }
            case KW_INITIAL_ACTION:
            {
                NextToken(pLine, &strToken, &separators);
                const int nAction = LookupScriptKeyword(strToken);
                if ( nAction == KW_FORCE_MOVE_TO )
                    pSpawn->m_byPosMode = 0;
                else if ( nAction == KW_FOLLOW_OWN_AI )
                    pSpawn->m_byPosMode = 1;
                else
                    bFailed = TRUE;   // the place is still read
                NextToken(pLine, &strToken, &separators);
                pSpawn->m_Pos2.wRegion = static_cast<WORD>(_wtol(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                pSpawn->m_Pos2.x = static_cast<float>(_wtof(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                pSpawn->m_Pos2.y = static_cast<float>(_wtof(strToken.c_str()));
                NextToken(pLine, &strToken, &separators);
                pSpawn->m_Pos2.z = static_cast<float>(_wtof(strToken.c_str()));
                break;
            }
            case KW_MONSTER_CLASS:
            {
                NextToken(pLine, &strToken, &separators);
                const int nClass = LookupScriptKeyword(strToken);
                if ( nClass >= KW_CLASS_NORMAL && nClass <= KW_CLASS_ELITE )
                    pSpawn->m_by26C = static_cast<BYTE>(nClass - KW_CLASS_NORMAL);
                else if ( nClass == KW_CLASS_STRONG )
                    pSpawn->m_by26C = 7;
                else
                    bFailed = TRUE;
                break;
            }
            case KW_DROP_RATIO:
                NextToken(pLine, &strToken, &separators);
                bFailed = strToken.empty();
                pSpawn->m_w26E = static_cast<WORD>(_wtol(strToken.c_str()));
                break;
            case KW_COUNT_PER_SPAWN:
                NextToken(pLine, &strToken, &separators);
                bFailed = strToken.empty();
                pSpawn->m_by19 = static_cast<BYTE>(_wtol(strToken.c_str()));
                break;
            case KW_CODENAME:
                NextToken(pLine, &strToken, &separators);
                pSpawn->m_dw270 = g_GlobalDataManager.GetItemIdByWideName(strToken.c_str());
                if ( !pSpawn->m_dw270 )
                    bFailed = TRUE;
                break;
            case KW_OPT_LEVEL:
                NextToken(pLine, &strToken, &separators);
                bFailed = strToken.empty();
                pSpawn->m_by274 = static_cast<BYTE>(_wtol(strToken.c_str()));
                break;
            case KW_GEN_OPTION:
            {
                NextToken(pLine, &strToken, &separators);
                const int nOption = LookupScriptKeyword(strToken);
                if ( nOption == KW_APPLY_RANDOM_VARIANCE )
                    pSpawn->m_by278 = 1;
                else if ( nOption == KW_MAKE_AS_UNREPARABLE )
                    pSpawn->m_by278 = 2;
                else
                    bFailed = TRUE;
                break;
            }
            default:
                bFailed = TRUE;
                break;
            }
            if ( bFailed )
                break;
        }
    }

    int nResult = 0;
    if ( !bFailed && !job.m_strName.empty() && job.m_dw28 &&
         !job.m_vecAction.empty() && job.m_vecAction.size() < 0xFF )
    {
        // A message job repeats its texts: the count is the repeat times the text count.
        if ( job.m_vecAction.size() == 1 && job.m_vecAction[0]->m_nType == ED_ACTION_SHOW_MSG )
        {
            EDA_ShowMsg* pMsg = static_cast<EDA_ShowMsg*>(job.m_vecAction[0]);
            job.m_dw2C = pMsg->m_by08 * static_cast<DWORD>(pMsg->m_vecText.size());
            job.m_by20 = 1;
        }
        CMsg payload;
        payload.Reset();
        try
        {
            if ( job.Write(&payload, ED_Job::VERSION) && BeginNetRequest(0x7010, FALSE) )
            {
                CMsgStreamBuffer msg(0x7010);
                msg.BeginWrite();
                msg << WORD(21);
                msg.WriteBytes(payload.PtrAt(MSG_HEADER_SIZE), payload.GetPayloadSize());
                msg.BeginRead();
                SendNetMessage(&msg);
                nResult = 1;
            }
        }
        catch (int)
        {
            // The event script cannot fit in one legacy request.
            nResult = 0;
        }
    }
    job.Clear();
    free(pszText);
    return nResult;
}
