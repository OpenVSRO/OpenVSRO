#include "CShader.h"

// 0xC5A6C0
CShader::CShader()
{
    // vptr install is compiler-emitted; the body has nothing else.
}

// 0xC5A6D0 (slot 0)
CShader::~CShader()
{
    // Reset the vptr only (compiler-emitted); no field teardown.
}
