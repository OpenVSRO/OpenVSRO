#include "IInterfaceControl.h"

// 0xB3A400: both strings default-construct. Never called on its own in the binary (the CIFTControl
// ctor inlines it), but the derived ctor chains through it.
IInterfaceControl::IInterfaceControl()
{
}

// 0xB3A430
IInterfaceControl::~IInterfaceControl()
{
}
