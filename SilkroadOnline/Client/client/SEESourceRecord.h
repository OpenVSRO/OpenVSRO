#pragma once

#include <windows.h>
#include <stddef.h>

struct SEETypeRegistry;
struct SEECommandType;
struct IEEParameter;
struct  IEECommand;
class  CEEGlobalData;
class  CJArchiveFm;
class  IEESaveArchive;

// SEESourceRecord (no RTTI, no vftable; 0x24 bytes). One source of an easy-effect program: the
// command type it names, its option byte, its own parameter and the frame range it covers. A
// CEESourceList keeps them as heap blocks (operator new(0x24), released with free()); a CEESource
// embeds one at +0x0C. The constructor sets only the two owner pointers and clears the type and the
// parameter; the range fields are filled by AddSourceWithParameters / Load.
//
// Range mode bits (m_byRangeMode): bit 0 start in percent of the frame count; bit 1 step in percent;
// bits 2.. (value % 5) the end: 0 absolute, 1 percent, 2 start + end, 3 start - percent(-end),
// 4 start + end * step (end < 1 = no frames).
struct SEESourceRecord
{
    // 0xCA0F20
    explicit SEESourceRecord(CEEGlobalData* pGlobalData);

    // 0xCA5320: bind the command type of that name (unknown names are not checked) and, when the
    // type has its own parameter type, create a fresh parameter of it.
    void BindName(const char* name);

    // 0xCA10C0: the option byte, only once a type is bound.
    void SetOption(BYTE byOption);

    // 0xCA0F40: the first frame, the frame step and the last frame of the source; returns the number
    // of frames it covers (0 = none).
    int GetFrameRange(int* pFirst, float* pStep, int* pLast);

    // 0xCA4470: a new command of the bound type, bound to its parameters; NULL without a type.
    IEECommand* CreateCommand();

    // 0xCA29D0: a "bound" flag, then the type name, option, range and the parameter's value.
    void Save(IEESaveArchive* pArchive);

    // 0xCA5460: the counterpart of Save; a bound record gets a fresh parameter of its type.
    void Load(CJArchiveFm* pArchive);

    SEETypeRegistry*    m_pRegistry;    // +00 copied from the global data
    CEEGlobalData*      m_pGlobalData;  // +04 the owning effect's global data (frame count, bindings)
    BYTE                m_byRangeMode;  // +08 see above
    BYTE                m_pad09[3];     // +09
    float               m_fStart;       // +0C
    float               m_fStep;        // +10
    float               m_fEnd;         // +14
    SEECommandType*     m_pType;        // +18 the bound command type
    BYTE                m_byOption;     // +1C passed to the command factory
    BYTE                m_pad1D[3];     // +1D
    IEEParameter*       m_pParam;       // +20 the source's own parameter (released with free())
};

C_ASSERT(offsetof(SEESourceRecord, m_byRangeMode) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SEESourceRecord, m_fStart) == (sizeof(void*) == 8 ? 20 : 0x0C));
C_ASSERT(offsetof(SEESourceRecord, m_fEnd) == (sizeof(void*) == 8 ? 28 : 0x14));
C_ASSERT(offsetof(SEESourceRecord, m_pType) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(SEESourceRecord, m_byOption) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SEESourceRecord, m_pParam) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(SEESourceRecord) == (sizeof(void*) == 8 ? 56 : 0x24));
