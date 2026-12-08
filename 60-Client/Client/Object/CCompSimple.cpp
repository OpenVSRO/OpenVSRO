#include "CCompSimple.h"

// 0xC1FC00: the original calls CCompoundObj::Constructor (0xC32E50) and then stores the CCompSimple
// vftable (0xE0CFD4). The compiler emits the CCompoundObj base-subobject construction first and installs
// the CCompSimple vptr afterwards, matching the original's single vftable store. CCompSimple adds no
// fields, so the body is empty. (The CCompoundObj field initialization lives in the CCompoundObj
// constructor wave, 0xC32E50; until it is ported the compiler-chained base construction stands in.)
CCompSimple::CCompSimple()
{
}

// 0xC1FC20: reinstall the CCompSimple vptr and tail-call CCompoundObj::Destructor (0xC323E0). The
// compiler installs the CCompSimple vptr at entry and runs the base-subobject destructor on the way out;
// CCompSimple owns no members to tear down, so the body is empty.
CCompSimple::~CCompSimple()
{
}
