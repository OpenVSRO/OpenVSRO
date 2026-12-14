#pragma once

#include "BSLib/PoolStl.h"
#include "CEEProgramBase.h"
#include "SEESourceRecord.h"

class CJArchiveFm;
class IEESaveArchive;

// CEESourceList (RTTI .?AVCEESourceList@@, base CEEProgramBase, vftable 0xE0F4FC, 3 slots; sizeof
// 0x18). A program made of a list of source records (heap blocks, released with free()). The derived
// CEEStaticProgram keeps one flat command list, CEEProgram one command list per frame; this class keeps
// no commands (slot 2 is empty). Every change of the list rebuilds the commands.
class CEESourceList : public CEEProgramBase
{
public:
    // 0xCA4510
    explicit CEESourceList(CEEGlobalData* pGlobalData);

    // 0xCA3A90 (the scalar deleting destructor 0xCA3EF0 is compiler-generated)
    virtual ~CEESourceList();

    // 0xCA2A90 (vslot 1): every record's parameter recomputes its value.
    virtual void EvaluateSources();

    // 0xCA1100 (vslot 2): nothing to rebuild here.
    virtual void RebuildCommands();

    // 0xCA67F0: append a source of that command type (an existing one for a unique type).
    SEESourceRecord* AddSource(const char* name, BYTE byOption);

    // 0xCA6910: the same with the frame range.
    SEESourceRecord* AddSourceWithRange(const char* name, BYTE byOption, BYTE byRangeMode,
                                        float fStart, float fStep, float fEnd);

    // 0xCA6B70: append a copy of every source (and its parameter value) to another list.
    void CopySourcesTo(CEESourceList* pDest);

    // 0xCA6780: append a source read from the archive (SEESourceRecord::Load).
    void LoadSource(CJArchiveFm* pArchive);

    // 0xCA3290: release every source, then rebuild the commands.
    void ClearSources();

public:
    LList<SEESourceRecord*>::Type m_sources;    // +0x0C
};

C_ASSERT(offsetof(CEESourceList, m_sources) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(CEESourceList) == (sizeof(void*) == 8 ? 40 : 0x18));

// 0xCA2B00: the source count, then every source record.
IEESaveArchive& operator<<(IEESaveArchive& archive, CEESourceList& program);

// 0xCA7280: replace the sources with the ones read, then rebuild the commands.
CJArchiveFm& operator>>(CJArchiveFm& archive, CEESourceList& program);
