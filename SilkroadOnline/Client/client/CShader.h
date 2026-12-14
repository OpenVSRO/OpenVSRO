#pragma once
#include <windows.h>
#include <stddef.h>

// CShader (vftable 0xE0DE94, 3 slots: virtual dtor + 2 pure) — abstract base of the shader wrappers
// (CVertexShader derives it: CVertexShader::~ calls CShader::~ at 0xC5A6D0). It carries no data of its
// own beyond the vptr (object extent 4); the concrete shader classes add their fields after it.
class CShader
{
public:
    // 0xC5A6C0: install the vptr only.
    CShader();

    // 0xC5A6D0 (slot 0, scalar deleting dtor 0xC5A6E0): reset the vptr; the thunk frees via CRT free when
    // its flags bit 0 is set.
    virtual ~CShader();

    // Slots 1 and 2 are pure in the base; the concrete shaders implement them. CVertexShader proves both
    // signatures: slot 1 Bind (0xC5A8D0) activates the shader on the device, slot 2 Release (0xC5A730)
    // releases its D3D objects. Both are thiscall(void) with the return value ignored at every call site.
    virtual void Bind() = 0;      // slot 1 (__purecall in the base)
    virtual void Release() = 0;   // slot 2 (__purecall in the base)
};

C_ASSERT(sizeof(CShader) == (sizeof(void*) == 8 ? 8 : 4));
