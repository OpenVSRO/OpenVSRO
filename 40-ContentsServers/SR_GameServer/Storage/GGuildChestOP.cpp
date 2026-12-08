#include "GGuildChestOP.h"

C_ASSERT(FIELD_OFFSET(CGGuildChestOP, m_bInUse) == 0x08);

// The pool initializers are not in this part (name string user sub_4BE480);
// CGGuildChestOP::vf44 (0x4BC040).
GSTORAGEOP_IMPLEMENT_POOL(CGGuildChestOP)

// sub_4BC070
BOOL CGGuildChestOP::CanStoreThisItem(CGStorage* pStorage, CGItem* pItem)
{
    return GStorageOP_CanStoreNonSpecialty(pItem);
}
