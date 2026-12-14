#pragma once

#include "CEEProgramBase.h"
#include "SEESourceRecord.h"

// CEESource (RTTI .?AVCEESource@@, base CEEProgramBase, vftable 0xE0F4DC, 3 slots; sizeof 0x30). A
// program made of exactly one source record (embedded at +0x0C). Its two derived classes keep the
// commands: CEEStaticCommand one command, CEEOneCommand one per frame. The stored effect objects hold
// their "view", "render" and "extinct" commands as CEEStaticCommand members and re-point them by name
// through SetSource.
class CEESource : public CEEProgramBase
{
public:
    // 0xCA1B50
    explicit CEESource(CEEGlobalData* pGlobalData);

    // 0xCA1B80 (the scalar deleting destructor 0xCA2510 is compiler-generated)
    virtual ~CEESource();

    // 0xCA10D0 (vslot 1): let the record's parameter recompute its value.
    virtual void EvaluateSources();

    // 0xCA5810: bind the record to another command type and option, then rebuild the commands.
    void SetSource(const char* name, BYTE byOption);

public:
    SEESourceRecord m_record;   // +0x0C
};

C_ASSERT(offsetof(CEESource, m_record) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(CEESource) == (sizeof(void*) == 8 ? 80 : 0x30));

class IEESaveArchive;
class CJArchiveFm;

// 0xCA2A70: the source record.
IEESaveArchive& operator<<(IEESaveArchive& archive, CEESource& program);

// 0xCA57E0: the source record read in, the commands rebuilt (before and after).
CJArchiveFm& operator>>(CJArchiveFm& archive, CEESource& program);
