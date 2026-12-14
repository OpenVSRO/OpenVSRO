#pragma once

#include "BSLib/RuntimeDiagnostics.h"
#include <stdio.h>

inline void ReportGameRegionOwnership(WORD world, WORD region, unsigned ownerIndex,
                                      WORD ownerBody, unsigned localIndex)
{
    char directory[MAX_PATH], path[MAX_PATH];
    if (!RuntimeDiagnostics::ReportDirectory(directory))
        return;
    sprintf_s(path, "%s\\RegionOwnership-%lu.tsv", directory, GetCurrentProcessId());
    HANDLE file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    if (GetFileSize(file, NULL) == 0)
    {
        const char header[] = "World\tRegion\tOwnerGameServer\tOwnerBody\tLocalGameServer\r\n";
        WriteFile(file, header, sizeof(header) - 1, &written, NULL);
    }
    char line[128];
    const int count = sprintf_s(line, "%u\t%u\t%u\t%u\t%u\r\n",
                                world, region, ownerIndex, ownerBody, localIndex);
    WriteFile(file, line, count, &written, NULL);
    CloseHandle(file);
}
