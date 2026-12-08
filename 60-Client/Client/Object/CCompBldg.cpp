#include "CCompBldg.h"

// 0xC1FB80: the original calls CCompoundObj::Constructor (0xC32E50) and then stores the CCompBldg
// vftable. Here the compiler emits the CCompoundObj base-subobject construction first and installs the
// CCompBldg vptr afterwards, matching the original's single vftable store. CCompBldg adds no fields, so
// the body is empty. (The heavy CCompoundObj field initialization lives in the CCompoundObj constructor
// wave, 0xC32E50; until it is ported the compiler-chained base construction stands in for it.)
CCompBldg::CCompBldg()
{
}

// 0xC1FBA0: reinstall the CCompBldg vptr and tail-call CCompoundObj::Destructor (0xC323E0). The
// compiler installs the CCompBldg vptr at entry and runs the base-subobject destructor on the way out;
// CCompBldg owns no members to tear down, so the body is empty.
CCompBldg::~CCompBldg()
{
}
