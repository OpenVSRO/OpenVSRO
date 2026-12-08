#include "GCOSInventoryOP.h"

C_ASSERT(FIELD_OFFSET(CGCOSInventoryOP, m_bInUse) == 0x08);

// sub_4BCCF0 / sub_4BCDB0 / sub_4BCEB0 (the pool), CGCOSInventoryOP::vf44 (0x4BB820).
GSTORAGEOP_IMPLEMENT_POOL(CGCOSInventoryOP)

// CGCOSInventoryOP::vf27 (0x4BB850): item slot 22.
BOOL CGCOSInventoryOP::CanStoreThisItem(CGStorage* pStorage, CGItem* pItem)
{
    return GObj_Cast(pItem)->IsSpecialty() != 0;
}
