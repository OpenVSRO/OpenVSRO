#pragma once

#include <windows.h>

// FMExePath.h: the host program's path (IFileManager::GetExeDirectory / GetExeFileName, slots 20 /
// 21 of both managers) and the name of the last file that could not be opened. The three buffers
// are contiguous in the original .bss (one translation unit); FMExePath.cpp defines them.

enum
{
    FM_EXE_PATH_SIZE = 264,
};

// 0x1003B658: file name + extension of the host exe.
extern char g_szExeName[FM_EXE_PATH_SIZE];
// 0x1003B760: drive + directory of the host exe (with the trailing backslash).
extern char g_szExeDir[FM_EXE_PATH_SIZE];
// 0x1003B868: the last name OpenFile / CW Open could not open (caption of several message boxes).
extern char g_szLastName[MAX_PATH];

// 0x1000BCC4: splits GetCommandLineA (first argument, quotes removed) into g_szExeDir /
// g_szExeName. Called by both manager constructors.
void InitExePath();
