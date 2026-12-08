#include "SNpcCustomizationRecord.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x9D4510: CodeName128, three skipped columns, model file, name key, scale percent, size and the
// heading offset in degrees (stored in radians).
void SNpcCustomizationRecord::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    pLine->ReadToken(&strCodeName, pSeparators, true, false);
    pLine->SkipTo(L'\t', true);
    pLine->SkipTo(L'\t', true);
    pLine->SkipTo(L'\t', true);
    pLine->ReadToken(&strModelFile, pSeparators, true, false);
    pLine->ReadToken(&strNameStrID, pSeparators, true, false);
    nScalePercent  = pLine->ReadInt(NULL, true);
    fSize          = pLine->ReadFloat(NULL, true);
    fHeadingOffset = pLine->ReadFloat(NULL, true) * 0.01745329238474369f;
}
