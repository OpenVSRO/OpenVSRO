#include "SPMLTableInfo.h"

// 0x9B5560: the row map constructs empty (the original then clears it once more, inline).
SPMLTableInfo::SPMLTableInfo()
    : dwTagId(0)
    , nColumnCount(0)
    , nCurrentRow(-1)
{
}
