#pragma once

#include "GFXFileManager/GFXFileManager.h"
#include "client/CGlobalObj.h"
#include "client/CWaveFile.h"
#include <stdio.h>
#include <vector>

static int RunClientWaveDataCheck()
{
    CreateDirectoryA("Report", NULL);
    FILE* report = NULL;
    fopen_s(&report, "Report\\WaveDataCheck.txt", "wb");
    if (!report)
        return 5;

    HMODULE module = LoadLibraryA("GFXFileManager.dll");
    PFN_GFXDLL_CREATE_OBJECT create = module ? reinterpret_cast<PFN_GFXDLL_CREATE_OBJECT>(
        GetProcAddress(module, MAKEINTRESOURCEA(1))) : NULL;
    PFN_GFXDLL_RELEASE_OBJECT release = module ? reinterpret_cast<PFN_GFXDLL_RELEASE_OBJECT>(
        GetProcAddress(module, MAKEINTRESOURCEA(2))) : NULL;
    IFileManager* files = NULL;
    if (create && release)
        create(2, &files, GFXDLL_INTERFACE_VERSION);
    bool passed = false;
    if (files && files->OpenContainer("Data", NULL, 0))
    {
        g_GlobalObj.m_apFileManager[2] = files;
        CWaveFile wave;
        const LString path("prim\\snd\\ui\\questopen.wav");
        if (SUCCEEDED(wave.OpenFromArchive(path, NULL, CWaveFile::WAVEFILE_READ)))
        {
            const DWORD expectedSampleBytes = 27553;
            std::vector<BYTE> samples(28066, 0xA5);
            DWORD read = 0;
            passed = wave.GetSize() == expectedSampleBytes
                && wave.GetFormat()->wBitsPerSample == 8
                && SUCCEEDED(wave.ReadFromData(&samples[0], static_cast<DWORD>(samples.size()), &read))
                && read == expectedSampleBytes;
            for (size_t i = expectedSampleBytes; i < samples.size(); ++i)
                passed = passed && samples[i] == 0xA5;
            wave.Close();
            fprintf(report, "%s: questopen.wav copied %lu of %Iu requested bytes\n",
                    passed ? "PASS" : "FAIL", read, samples.size());
        }
        else
            fprintf(report, "FAIL: questopen.wav could not be loaded\n");
        g_GlobalObj.m_apFileManager[2] = NULL;
    }
    else
        fprintf(report, "FAIL: Data container could not be opened\n");
    if (files)
        release(files);
    fclose(report);
    return passed ? 0 : 1;
}
