#pragma once
#include "GFXFileManager/GFXFileManager.h"
#include "client/CGlobalDataManager.h"
#include "client/CTextStringManager.h"
#include "client/Data/CSkillData.h"
#include "client/WorldMap_LocalInfo.h"
#include <stdio.h>

// Audit the real media tables through the same readers used by the game.
static int RunClientMapCheck()
{
    CreateDirectoryA("Report", NULL);
    FILE* report = NULL;
    fopen_s(&report, "Report\\MapDataCheck.txt", "wb");
    if (!report) return 5;
    HMODULE module = LoadLibraryA("GFXFileManager.dll");
    PFN_GFXDLL_CREATE_OBJECT create = module ? reinterpret_cast<PFN_GFXDLL_CREATE_OBJECT>(
        GetProcAddress(module, MAKEINTRESOURCEA(1))) : NULL;
    IFileManager* files = NULL;
    if (create) create(2, &files, GFXDLL_INTERFACE_VERSION);
    if (!files || !files->OpenContainer("Media", NULL, 0))
    {
        fprintf(report, "FAIL: cannot open media container\n");
        fclose(report);
        return 2;
    }
    g_TextStringManager.LoadTextStrings("server_dep\\silkroad\\textdata\\textdataname.txt", 4, files, -1, 1);
    g_TextStringManager.LoadTextStrings("server_dep\\silkroad\\textdata\\textzonename.txt", 4, files, -1, 0);
    g_TextStringManager.LoadTextStrings("server_dep\\silkroad\\textdata\\textuisystem.txt", 4, files, -1, 0);
    g_TextStringManager.LoadTextStrings("server_dep\\silkroad\\textdata\\textquest.txt", 4, files, -1, 1);
    g_TextStringManager.LoadTextStrings("server_dep\\silkroad\\textdata\\texthelp.txt", 4, files, -1, 0);
    g_TextStringManager.LoadTextStrings("server_dep\\silkroad\\textdata\\textevent.txt", 4, files, -1, 0);
    g_GlobalDataManager.LoadData(files, "server_dep\\silkroad\\textdata\\worldmap_localinfo.txt", 4, 0);
    size_t labels = 0, missing = 0;
    for (LMap<DWORD, CWorldMap_LocalInfo*>::Type::const_iterator it =
         g_GlobalDataManager.m_mapWorldMapLocalInfo.begin();
         it != g_GlobalDataManager.m_mapWorldMapLocalInfo.end(); ++it)
    {
        const SWorldMapLocalData* row = it->second->GetData();
        if (row->byType != 1) continue;
        ++labels;
        const LWString* text = g_TextStringManager.GetText(row->strNameCode);
        if (text->empty()) ++missing;
        fprintf(report, "%s id=%d map=%d key=%ls text=%ls\n", text->empty() ? "MISSING" : "OK",
            row->nID, row->anPlacement[1], row->strNameCode.c_str(), text->c_str());
    }
    fprintf(report, "SUMMARY records=%Iu labels=%Iu missing=%Iu\n",
        g_GlobalDataManager.m_mapWorldMapLocalInfo.size(), labels, missing);
    fclose(report);
    // File handles stay valid until process exit, matching lazy text lookup ownership.
    return labels && !missing ? 0 : 1;
}

static int RunClientRefSkillCheck()
{
    CreateDirectoryA("Report", NULL);
    FILE* report = NULL;
    fopen_s(&report, "Report\\RefSkillDataCheck.tsv", "wb");
    if (!report) return 5;
    HMODULE module = LoadLibraryA("GFXFileManager.dll");
    PFN_GFXDLL_CREATE_OBJECT create = module ? reinterpret_cast<PFN_GFXDLL_CREATE_OBJECT>(
        GetProcAddress(module, MAKEINTRESOURCEA(1))) : NULL;
    IFileManager* files = NULL;
    if (create) create(2, &files, GFXDLL_INTERFACE_VERSION);
    if (!files || !files->OpenContainer("Media", NULL, 0))
    {
        fclose(report);
        return 2;
    }
    g_GlobalDataManager.LoadData(files, "server_dep\\silkroad\\textdata\\skilldataenc.txt", 1, TRUE);
    g_GlobalDataManager.LoadData(files, "server_dep\\silkroad\\textdata\\skilldata_virtual.txt", 1, FALSE);
    const size_t baseCount = g_GlobalDataManager.m_mapSkill.size();
    g_GlobalDataManager.LoadData(files, "server_dep\\silkroad\\textdata\\skilldata_refskill.txt", 1, 3);
    const size_t totalCount = g_GlobalDataManager.m_mapSkill.size();
    LVector<DWORD>::Type ids;
    ids.reserve(totalCount);
    for (LMap<DWORD, CSkillData*>::Type::const_iterator it = g_GlobalDataManager.m_mapSkill.begin();
         it != g_GlobalDataManager.m_mapSkill.end(); ++it)
        ids.push_back(it->first);
    g_GlobalDataManager.ClearReferenceObjects();
    for (size_t index = 0; index < ids.size(); ++index)
    {
        const DWORD id = ids[index];
        if (!g_GlobalDataManager.LoadRecordOnDemand(CGlobalDataManager::RECORD_FILE_SKILL, id))
            continue;
        LMap<DWORD, CSkillData*>::Type::const_iterator it = g_GlobalDataManager.m_mapSkill.find(id);
        if (it == g_GlobalDataManager.m_mapSkill.end())
            continue;
        const SSkillRecord* row = it->second->GetRecord();
        fprintf(report, "%lu\t%ls", id, row->strBasicCode.c_str());
        for (size_t i = 0; i < _countof(row->anParam); ++i)
            fprintf(report, "\t%d", row->anParam[i]);
        fputc('\n', report);
    }
    fclose(report);
    return baseCount && g_GlobalDataManager.m_mapSkill.size() == totalCount ? 0 : 1;
}
