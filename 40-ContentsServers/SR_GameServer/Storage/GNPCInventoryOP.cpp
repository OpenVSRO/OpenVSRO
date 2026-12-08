#include "GNPCInventoryOP.h"

C_ASSERT(FIELD_OFFSET(CGNPCInventoryOP, m_bInUse) == 0x08);

// sub_4BCAD0 / sub_4BCB90 / sub_4BCC90 (the pool), CGNPCInventoryOP::vf44 (0x4BB7F0).
GSTORAGEOP_IMPLEMENT_POOL(CGNPCInventoryOP)
