#pragma once

// Loud reporting for shader-compilation and input-layout creation failures.
//
// A failed CreateInputLayout used to drop draws silently (Apply() returning
// E_NOTIMPL), which hid a whole class of missing-terrain bugs. Every such
// failure now writes one deduplicated line to dx11_shader_errors.log in the
// client directory, mirrors it to the debug output, and asserts in debug
// builds (the shipped build defines NDEBUG, so the log is the signal there).
// The caller supplies which shader failed and the vertex format in use.

#include <assert.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <set>
#include <stdio.h>
#include <string>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace CD3D11Failure
{
    inline std::string BlobText(ID3DBlob* blob)
    {
        if (!blob || !blob->GetBufferSize())
            return std::string();
        return std::string(static_cast<const char*>(blob->GetBufferPointer()),
                           blob->GetBufferSize());
    }

    inline void Report(const char* where, HRESULT hr, const std::string& detail)
    {
        char head[96];
        sprintf_s(head, "[DX11-FAIL] %s hr=0x%08X ", where, static_cast<unsigned>(hr));
        std::string line(head);
        line += detail;
        line += "\r\n";

        static std::set<std::string> seen;
        if (!seen.insert(line).second)
            return; // already reported this exact failure
        OutputDebugStringA(line.c_str());
        FILE* file = NULL;
        if (fopen_s(&file, "dx11_shader_errors.log", "a") == 0 && file)
        {
            fputs(line.c_str(), file);
            fclose(file);
        }
#ifndef NDEBUG
        assert(false && "dx11 shader/layout creation failed (see dx11_shader_errors.log)");
#endif
    }
}
