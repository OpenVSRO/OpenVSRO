#pragma once

#include <windows.h>

class IEESaveArchive;
class CJArchiveFm;

// IEEParameter (RTTI .?AUIEEParameter@@, vftable 0x00E0EC94, 6 slots, all __purecall). The value
// interface of the easy-effect programs: an effect parameter (SEEParameter<T>, SEERefreshParameter<T>,
// SEEConvertParameter<From,To>) owns one value and exposes it to the commands. Parameters are created
// by the type registry's factories, kept by name in CEEGlobalData or by a source record
// (SEESourceRecord::m_pParam), and released with free() - there is no virtual destructor.
//
// VTABLE (declaration order == slot order):
//   0 GetValue   1 GetValueConst   2 Evaluate   3 CopyTo   4 Save   5 Load
// e.g. SEEParameter<SEFStaticEmit> 0xE0ECB0: 0xC8E870 / 0xC8E880 / 0xC8E890 / 0xC909A0 / 0xC909D0 /
// 0xC923D0. The standalone constructor (0xC8E790) is dead; the compiler installs the vftable.
struct IEEParameter
{
    // slot 0: the value (SEEParameter<T>: &m_value at +4).
    virtual void* GetValue() = 0;

    // slot 1: the value, read-only use (the commands bind to this one).
    virtual void* GetValueConst() = 0;

    // slot 2: recompute the value; pContext is the source record (CEESourceList / CEESource) or the
    // owning CEEGlobalData (CEEGlobalData::EvaluateParameters).
    virtual void Evaluate(void* pContext) = 0;

    // slot 3: copy the value into another parameter of the same type (CEESourceList::CopySourcesTo).
    virtual void CopyTo(IEEParameter* pDest) = 0;

    // slot 4: write the value (IEESaveArchive::Write of the value bytes).
    virtual void Save(IEESaveArchive* pArchive) = 0;

    // slot 5: read the value (CJArchiveFm::Read).
    virtual void Load(CJArchiveFm* pArchive) = 0;
};

C_ASSERT(sizeof(IEEParameter) == (sizeof(void*) == 8 ? 8 : 4));
