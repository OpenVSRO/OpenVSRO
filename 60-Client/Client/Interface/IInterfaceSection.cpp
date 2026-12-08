#include "IInterfaceSection.h"

// 0xB3C270: stores the vftable only (no data members). Never called on its own in the binary (the
// CIFTSection ctor inlines it), but the derived ctor chains through it.
IInterfaceSection::IInterfaceSection()
{
}
