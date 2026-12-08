#include "IInterfaceVariable.h"

// 0xB361F0: the name default-constructs; m_nType is deliberately left uninitialised (quirk 5). This
// base ctor is never called on its own in the binary (the SIFTVariable ctor inlines it), but the
// derived ctor chains through it.
IInterfaceVariable::IInterfaceVariable()
{
}
