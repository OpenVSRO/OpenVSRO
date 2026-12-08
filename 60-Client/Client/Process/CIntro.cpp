#include "CIntro.h"
#include "Client/Interface/CGWnd.h"                              // CGWnd::CreateWnd (the script window)
#include "Client/Script/CGScript.h"                           // g_CGScriptRuntimeClass, ClearAll
#include "Client/Script/ScriptText.h"                          // StripScriptComments
#include "Client/Interface/SGWndRuntimeClass.h"
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "gfxmainframe/String/StringLineReaderW.h" // CStringLineReaderW
#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW
#include "gfxmainframe/String/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "Client/Util/StringConvert.h"                      // WideToLString
#include <stdlib.h>                             // _wtof / _wtol
#include <string.h>                             // wcsncmp / wcscmp

// 0x00EE7BE8 (constructed by 0xD660B0, destructor registered with atexit: 0xD7C140)
CIntro g_Intro;

namespace
{
    const float kRegionSize       = 1920.0f;     // units per region side
    const int   kSectionNameChars = 8;           // "[SCRIPT]" / "[CAMERA]"
    const int   kEndMarkChars     = 5;           // "[END]"
    const int   kAreaPrefixChars  = 5;           // "AREA="

    enum EScriptSection
    {
        SECTION_NONE   = 0,
        SECTION_CAMERA = 1,
        SECTION_SCRIPT = 2,
    };

    // The built-in camera path (LoadCameraScript without the file): time, region, position, then
    // pitch, yaw, roll and distance.
    struct SDefaultCameraKey
    {
        float fTime;
        WORD  wRegionId;
        float afPosition[3];
        float afTrack[4];
    };

    const SDefaultCameraKey kDefaultCameraKeys[] =
    {
        { 0.0f, 0x694E, { 8319.4248f, 504.605438f, 468.392426f }, { -0.979038f, 4.33498001f, -0.00683999993f, 10.0f } },
        { 1.0f, 0x694E, { 7380.31787f, 517.609314f, 190.489334f }, { 0.350961f, 4.55998182f, -0.00683999993f, 10.0f } },
        { 2.0f, 0x694E, { 6254.55322f, 147.516434f, -34.0301743f }, { 0.0909610018f, 4.50498104f, -0.418004006f, 10.0f } },
        { 3.0f, 0x694E, { 5498.979f, 128.208206f, -99.3505402f }, { -0.0340389982f, 5.11998701f, -0.418004006f, 10.0f } },
        { 4.0f, 0x694E, { 4754.89893f, 313.844391f, 729.904358f }, { -0.154038996f, 5.60498714f, 0.0710719973f, 10.0f } },
        { 5.0f, 0x694E, { 4497.96582f, 281.481995f, 1009.14856f }, { 0.195960999f, 4.83498383f, 0.527531981f, 10.0f } },
        { 6.0f, 0x694E, { 3892.28491f, 133.262436f, 1054.60107f }, { 0.0159610007f, 4.77498293f, -0.227724001f, 10.0f } },
        { 7.0f, 0x694E, { 3245.52368f, 116.632248f, 1084.50061f }, { 0.000961999991f, 4.3799839f, 0.0150680002f, 10.0f } },
        { 8.0f, 0x694E, { 3038.24243f, 100.669861f, 670.116943f }, { -0.0340379998f, 5.21998215f, -0.0587880015f, 10.0f } },
        { 9.0f, 0x694E, { 2289.49219f, 124.655785f, 474.017609f }, { -0.0790380016f, 6.97498608f, -0.0587880015f, 10.0f } },
        { 10.0f, 0x694E, { 1994.69971f, 274.240784f, 962.891968f }, { 0.180961996f, 8.04498863f, 0.0178720001f, 10.0f } },
        { 11.0f, 0x694E, { 1839.13782f, 488.471619f, 1603.72937f }, { 0.325962007f, 8.63499355f, 0.0178720001f, 10.0f } },
        { 12.0f, 0x694E, { 1522.07251f, 147.674103f, 2158.02734f }, { -0.159202993f, 7.67497301f, 0.0178720001f, 10.0f } },
        { 13.0f, 0x694E, { 1035.66858f, 126.855377f, 2134.76587f }, { -0.334203005f, 5.89497519f, 0.0178720001f, 10.0f } },
    };

    // The region next to wRegionId by nStepX sectors in x and nStepZ in z (each byte wraps on its own).
    WORD OffsetRegion(WORD wRegionId, int nStepX, int nStepZ)
    {
        BYTE byX = (BYTE)((wRegionId & 0xFF) + nStepX);
        BYTE byZ = (BYTE)((wRegionId >> 8) + nStepZ);
        return (WORD)(byX | (byZ << 8));
    }
}

// 0x56DD80
CIntro::CIntro()   // the strings, the key vector and the region set empty
    : m_pScriptWnd(NULL)
{
}

// 0x56DC00
CIntro::~CIntro()
{
    ReleaseScript();
    for ( size_t i = 0; i < m_cameraKeys.size(); ++i )
        delete m_cameraKeys[i];
    m_cameraKeys.clear();
    // m_regions, m_cameraKeys, m_strScript, m_strArea - implicit.
}

// 0x56A950
void CIntro::ReleaseScript()
{
    if ( m_pScriptWnd )
    {
        static_cast<CGScript*>(m_pScriptWnd)->ClearAll(1);
        CGScript::DestroyScript(static_cast<CGScript*>(m_pScriptWnd));
        m_pScriptWnd = NULL;
    }
}

// 0x56B380
void CIntro::StartScriptPlayback()
{
    if ( m_strScript.empty() )
        return;
    CGScript::DestroyAllScriptsNow();
    // Off screen, no parent: {x, y, cx, cy}.
    RECT rcHidden = { -10000, -10000, 0, 0 };
    m_pScriptWnd = CGWnd::CreateWnd(reinterpret_cast<CGWnd*>(-1), &g_CGScriptRuntimeClass, &rcHidden, 0, 0);
    CGScript* pScript = static_cast<CGScript*>(m_pScriptWnd);
    // The script text is parsed in place (the line reader cuts the lines in the string's buffer).
    pScript->ParseScript(const_cast<wchar_t*>(m_strScript.c_str()), (int)m_strScript.size());
    LString strArea = WideToLString(m_strArea);
    pScript->HandleRegionTransition(strArea);
}

// 0x56BE40
int CIntro::GetLastCameraKeyframe(WORD* pRegionId, D3DXVECTOR3* pPosition, float* pTrack) const
{
    if ( m_cameraKeys.empty() )
        return 0;
    const SIntroCameraKey* pKey = m_cameraKeys.back();
    *pRegionId = pKey->wRegionId;
    *pPosition = pKey->vPosition;
    pTrack[0] = pKey->afTrack[0];
    pTrack[1] = pKey->afTrack[1];
    pTrack[2] = pKey->afTrack[2];
    pTrack[3] = pKey->afTrack[3];
    return 1;
}

// 0x56C870
void CIntro::CollectNeighboringRegions(const SIntroCameraKey* pKey)
{
    m_regions.insert(pKey->wRegionId);
    if ( pKey->wRegionId & 0x8000 )
        return;   // a dungeon: no neighbours

    // Past the far edge the position reaches (x / 1920) regions further, below 0 one more.
    if ( pKey->vPosition.x >= kRegionSize )
        m_regions.insert(OffsetRegion(pKey->wRegionId, -(int)(pKey->vPosition.x / -1920.0), 0));
    if ( pKey->vPosition.x <= 0.0f )
        m_regions.insert(OffsetRegion(pKey->wRegionId, -(int)(pKey->vPosition.x / -1920.0) - 1, 0));
    if ( pKey->vPosition.z >= kRegionSize )
        m_regions.insert(OffsetRegion(pKey->wRegionId, 0, -(int)(pKey->vPosition.z / -1920.0)));
    if ( pKey->vPosition.z <= 0.0f )
        m_regions.insert(OffsetRegion(pKey->wRegionId, 0, -(int)(pKey->vPosition.z / -1920.0) - 1));
}

// The no-file branch of 0x56CB10 (inlined there, one key after the other).
void CIntro::AddDefaultCameraKeys()
{
    for ( size_t i = 0; i < sizeof(kDefaultCameraKeys) / sizeof(kDefaultCameraKeys[0]); ++i )
    {
        const SDefaultCameraKey& key = kDefaultCameraKeys[i];
        m_cameraKeys.push_back(new SIntroCameraKey(key.fTime, key.wRegionId, key.afPosition[0],
                                                   key.afPosition[1], key.afPosition[2], key.afTrack[0],
                                                   key.afTrack[1], key.afTrack[2], key.afTrack[3]));
    }
}

// 0x56CB10
void CIntro::LoadCameraScript(const LString& strPath, IFileManager* pFileManager, char bStartScript)
{
    if ( !pFileManager )
        return;
    HANDLE hFile = pFileManager->Open(strPath.c_str(), GENERIC_READ, 0);    // slot 11
    if ( hFile == INVALID_HANDLE_VALUE )
    {
        AddDefaultCameraKeys();
        return;
    }

    // UTF-16LE: the byte-order mark, then the text.
    DWORD nChars = pFileManager->GetFileSize(hFile, NULL) >> 1;            // slot 35
    // BUG(CL-1305): nChars - 1 characters are read, so the character before the terminator stays
    // uninitialised; the reader is given nChars characters.
    wchar_t* pszText = new wchar_t[nChars + 1];
    pszText[nChars] = 0;
    wchar_t chByteOrderMark[2] = { 0, 0 };
    DWORD dwRead = 0;
    pFileManager->Read(hFile, chByteOrderMark, sizeof(wchar_t), &dwRead);  // slot 18
    pFileManager->Read(hFile, pszText, 2 * nChars - 2, &dwRead);
    pFileManager->Close(hFile);                                            // slot 17
    if ( !StripScriptComments(pszText) )
    {
        delete[] pszText;
        return;
    }
    // BUG(CL-1306): on this path pszText is never freed.

    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText, (int)nChars);
    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'\t').AddSeparator(L' ');

    EScriptSection nSection = SECTION_NONE;
    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        LWString strToken;
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( !wcsncmp(strToken.c_str(), L"[SCRIPT]", kSectionNameChars) )
        {
            nSection = SECTION_SCRIPT;
            continue;
        }
        if ( !wcsncmp(strToken.c_str(), L"[CAMERA]", kSectionNameChars) )
        {
            nSection = SECTION_CAMERA;
            continue;
        }
        if ( !wcsncmp(strToken.c_str(), L"[END]", kEndMarkChars) )
        {
            nSection = SECTION_NONE;
            continue;
        }

        if ( nSection == SECTION_SCRIPT )
        {
            // The line's tokens joined by single spaces; lines joined by "\r\n".
            if ( !m_strScript.empty() )
                m_strScript.append(L"\r\n");
            m_strScript.append(strToken, 0, LWString::npos);
            pLine->ReadToken(&strToken, &separators, true, false);
            while ( !strToken.empty() )
            {
                m_strScript.append(1, L' ');
                m_strScript.append(strToken, 0, LWString::npos);
                pLine->ReadToken(&strToken, &separators, true, false);
            }
        }
        else if ( nSection == SECTION_CAMERA )
        {
            if ( !wcsncmp(strToken.c_str(), L"AREA=", kAreaPrefixChars) )
            {
                m_strArea.assign(strToken.substr(kAreaPrefixChars, strToken.size() - kAreaPrefixChars), 0,
                                 LWString::npos);
                continue;
            }
            // <label> S_CameraInsert <time> <region x> <region z> <x> <y> <z> <pitch> <yaw> <roll> <distance>
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( wcscmp(strToken.c_str(), L"S_CameraInsert") != 0 )
                continue;
            SIntroCameraKey* pKey = new SIntroCameraKey();
            pLine->ReadToken(&strToken, &separators, true, false);
            pKey->fTime = (float)_wtof(strToken.c_str());
            pLine->ReadToken(&strToken, &separators, true, false);
            BYTE byRegionX = (BYTE)_wtol(strToken.c_str());
            pLine->ReadToken(&strToken, &separators, true, false);
            BYTE byRegionZ = (BYTE)_wtol(strToken.c_str());
            pKey->wRegionId = MAKEWORD(byRegionX, byRegionZ);
            pLine->ReadToken(&strToken, &separators, true, false);
            pKey->vPosition.x = (float)_wtof(strToken.c_str());
            pLine->ReadToken(&strToken, &separators, true, false);
            pKey->vPosition.y = (float)_wtof(strToken.c_str());
            pLine->ReadToken(&strToken, &separators, true, false);
            pKey->vPosition.z = (float)_wtof(strToken.c_str());
            for ( int i = 0; i < 4; ++i )
            {
                pLine->ReadToken(&strToken, &separators, true, false);
                pKey->afTrack[i] = (float)_wtof(strToken.c_str());
            }
            m_cameraKeys.push_back(pKey);
            CollectNeighboringRegions(pKey);
        }
    }

    if ( bStartScript )
        StartScriptPlayback();
}
