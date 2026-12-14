#include "CGuildManager.h"
#include "CGFontTexture.h"
#include "CFTPRuntimeTexture.h"                  // the emblems
#include "AsyncTextureList.h"                    // RequestRemoteTexture / ReleaseRequestObject
#include "CCharacterDependentData.h"            // g_charDependentData: IsAllianceGuildName / IsHostileGuildName
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: FindFortressIdByGuildName
#include "CICPlayer.h"                          // g_pLocalPlayer: GetGuild
#include "CGame.h"                              // g_Game.m_settings.dwSelectedShardId
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// 0x00EEEF70 (static initialiser 0xD75DE5, destroyed at exit by 0xD7CD50).
CGuildManager g_guildManager;

namespace
{
    // The assert text and source of GuildManager.cpp.
    const char s_szGuildManagerFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\GuildManager.cpp";

    // The label colours (ARGB): a guild of the local player's alliance, a hostile guild, any other guild, and
    // the local player's own guild.
    const DWORD kColorAlliance = 0xFFA0FE68;
    const DWORD kColorHostile  = 0xFFFF0000;
    const DWORD kColorNeutral  = 0xFF66B9FF;
    const DWORD kColorOwn      = 0xFFFEAD2E;

    // Emblem revision arguments of UpdateGuildEmblems: leave the emblem as it is / no emblem.
    const DWORD kEmblemKeep = (DWORD)-1;

    // The colour of the label of the guild named strName.
    DWORD GetGuildLabelColor(const LWString& strName)
    {
        if (g_charDependentData.IsAllianceGuildName(strName))
            return kColorAlliance;
        if (g_charDependentData.IsHostileGuildName(strName))
            return kColorHostile;
        return kColorNeutral;
    }
}

// 0x9A4F00
CGuildManager::CGuildManager()
{
    // The vptr, the empty hash map (a sentinel list node, a bucket vector of 9 list ends, mask 1) and the empty
    // name are the member constructors.
}

// 0x9A3E50
CGuildManager::~CGuildManager()
{
    // The name is freed, then the hash map (the bucket vector, the node list and its head node).
}

// 0x9A2D70
LWString CGuildManager::GetGuildName() const
{
    return m_strGuildName;
}

// 0x9A2E30
void CGuildManager::SetGuildName(LWString strName)
{
    m_strGuildName.assign(strName, 0, LWString::npos);
}

// 0x9A4F40
SGuildRecord* CGuildManager::AcquireGuild(const LWString* pName, DWORD dwGuildId)
{
    LHashMap<LWString, SGuildRecord*>::Type::iterator it = m_hashGuild.find(*pName);
    if (it != m_hashGuild.end())
    {
        SGuildRecord* pGuild = it->second;
        ++pGuild->dwRefCount;
        return pGuild;
    }

    SGuildRecord* pGuild = new SGuildRecord;
    pGuild->dwRefCount = 1;
    CGFontTexture* pLabel = new CGFontTexture;
    pGuild->dwUnionCrestRevision = (DWORD)-1;
    pGuild->dwGuildCrestRevision = (DWORD)-1;
    pGuild->dwGuildId     = dwGuildId;
    pGuild->pNameLabel    = pLabel;
    pGuild->pGuildEmblem  = NULL;
    pGuild->pUnionEmblem  = NULL;
    pGuild->dwUnionId     = 0;

    pGuild->pNameLabel->SetAllColorSlots(GetGuildLabelColor(*pName));

    // The label text: "[guild name]".
    LWString strLabel;
    strLabel.assign(L"[", 1);
    strLabel.append(*pName, 0, LWString::npos);
    strLabel.append(L"]", 1);
    pGuild->pNameLabel->SetTextWithDefaultFont(&strLabel);

    pGuild->strName.assign(*pName, 0, LWString::npos);
    m_hashGuild.insert(LHashMap<LWString, SGuildRecord*>::Type::value_type(*pName, pGuild));
    return pGuild;
}

// 0x9A4650
int CGuildManager::ReleaseGuild(SGuildRecord* pGuild)
{
    LHashMap<LWString, SGuildRecord*>::Type::iterator it = m_hashGuild.find(pGuild->strName);
    if (it == m_hashGuild.end())
    {
        if (!BSAssertDialog(116, s_szGuildManagerFile, "it != m_hashGuild.end()"))
            __debugbreak();
    }

    if (--pGuild->dwRefCount == 0)
    {
        if (pGuild->pUnionEmblem)
        {
            ReleaseRequestObject(pGuild->pUnionEmblem);
            pGuild->pUnionEmblem = NULL;
        }
        if (pGuild->pGuildEmblem)
        {
            ReleaseRequestObject(pGuild->pGuildEmblem);
            pGuild->pGuildEmblem = NULL;
        }

        DWORD dwFortressId = g_GlobalDataManager.FindFortressIdByGuildName(pGuild->strName);
        if (dwFortressId)
            NotifyBoundControls(dwFortressId, NULL, NULL);

        delete pGuild->pNameLabel;
        delete pGuild;
        m_hashGuild.erase(it);
        return 0;
    }
    return (int)pGuild->dwRefCount;
}

// 0x9A4780
int CGuildManager::UpdateGuildEmblems(const LWString* pName, DWORD dwGuildId, DWORD dwCrestRevision,
                                      DWORD dwUnionId, DWORD dwUnionCrestRevision)
{
    LHashMap<LWString, SGuildRecord*>::Type::iterator it = m_hashGuild.find(*pName);
    if (it == m_hashGuild.end())
        return 0;

    SGuildRecord* pGuild = it->second;
    if (!pName->empty() && dwGuildId)
        pGuild->dwGuildId = dwGuildId;
    if (pGuild->dwUnionId != dwUnionId)
    {
        pGuild->dwUnionId = dwUnionId;
        pGuild->dwUnionCrestRevision = 0;
    }

    char szUnionFile[260];
    char szGuildFile[260];
    StringCchPrintfA(szUnionFile, sizeof(szUnionFile), "A%u_%u_%u.crb", g_Game.m_settings.dwSelectedShardId,
                     dwUnionId, dwUnionCrestRevision);
    StringCchPrintfA(szGuildFile, sizeof(szGuildFile), "G%u_%u_%u.crb", g_Game.m_settings.dwSelectedShardId,
                     dwGuildId, dwCrestRevision);

    // The emblem a new revision (or "none") replaces is released (as ReleaseGuild releases the last).
    if (dwUnionCrestRevision != kEmblemKeep)
    {
        if (dwUnionCrestRevision)
        {
            if (pGuild->dwUnionCrestRevision != dwUnionCrestRevision)
            {
                if (pGuild->pUnionEmblem)
                    ReleaseRequestObject(pGuild->pUnionEmblem);
                pGuild->pUnionEmblem = RequestRemoteTexture(szUnionFile, dwUnionCrestRevision);
                pGuild->dwUnionCrestRevision = dwUnionCrestRevision;
            }
        }
        else
        {
            if (pGuild->pUnionEmblem)
                ReleaseRequestObject(pGuild->pUnionEmblem);
            pGuild->pUnionEmblem = NULL;
            pGuild->dwUnionCrestRevision = 0;
        }
    }
    if (dwCrestRevision != kEmblemKeep)
    {
        if (dwCrestRevision)
        {
            if (pGuild->dwGuildCrestRevision != dwCrestRevision)
            {
                if (pGuild->pGuildEmblem)
                    ReleaseRequestObject(pGuild->pGuildEmblem);
                pGuild->pGuildEmblem = RequestRemoteTexture(szGuildFile, dwCrestRevision);
                pGuild->dwGuildCrestRevision = dwCrestRevision;
            }
        }
        else
        {
            if (pGuild->pGuildEmblem)
                ReleaseRequestObject(pGuild->pGuildEmblem);
            pGuild->pGuildEmblem = NULL;
            pGuild->dwGuildCrestRevision = 0;
        }
    }

    DWORD dwFortressId = g_GlobalDataManager.FindFortressIdByGuildName(*pName);
    if (dwFortressId)
        NotifyBoundControls(dwFortressId, pGuild->pGuildEmblem, pGuild->pUnionEmblem);
    return 1;
}

// 0x9A4450
void CGuildManager::UpdateGuildNameColors()
{
    for (LHashMap<LWString, SGuildRecord*>::Type::iterator it = m_hashGuild.begin(); it != m_hashGuild.end(); ++it)
    {
        SGuildRecord* pGuild = it->second;
        pGuild->pNameLabel->SetAllColorSlots(GetGuildLabelColor(pGuild->strName));
    }

    if (g_pLocalPlayer->GetGuild())
        g_pLocalPlayer->GetGuild()->pNameLabel->SetAllColorSlots(kColorOwn);
}
