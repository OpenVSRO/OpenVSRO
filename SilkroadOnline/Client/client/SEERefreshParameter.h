#pragma once

#include <windows.h>
#include <stddef.h>

#include "IEEParameter.h"
#include "EESerialize.h"

struct SEESourceRecord;

template <class T>
inline void LoadRefreshValue(CJArchiveFm& archive, T& value) { archive >> value; }
template <class T>
inline void LoadRefreshValue(CJArchiveFm& archive, T*& value)
{
    DWORD legacyPointer;
    archive >> legacyPointer;
    value = NULL; // Runtime graph pointers are rebuilt by Evaluate, never restored from disk.
}
template <class T>
inline void SaveRefreshValue(IEESaveArchive& archive, const T& value) { archive << value; }
template <class T>
inline void SaveRefreshValue(IEESaveArchive& archive, T* const&)
{
    const DWORD legacyPointer = 0;
    archive << legacyPointer;
}

// SEERefreshParameter<T> (RTTI .?AU?$SEERefreshParameter@...@@, base IEEParameter; 6 slots; sizeof
// 8 + sizeof(T)). A parameter whose value is rebuilt from its source by Evaluate through the refresh
// function its factory installs (the frame tables of a program source, the graph pointer of
// "BlendScaleGraphPointer"). Instantiations (vftable: GetValue / GetValueConst / Evaluate / CopyTo /
// Save / Load):
//   <CEEBlend<Vector,defblend<Vector> >*> 0xE0ECE4: 0xC8E8C0 / 0xC8E8D0 / 0xC8E8E0 / 0xC90B30 /
//       0xC90B40 / 0xC926A0 (the pointer itself is copied, written and read)
//   <n_vector<Vector> >        0xE0F000: 0xC9AA80 / 0xC9AA90 / 0xC9AAA0 / 0xC9AD70 / 0xC9AB80 / 0xC9AD90
//   <n_vector<unsigned long> > 0xE0F01C: 0xC9ADD0 / 0xC9ADE0 / 0xC9ADF0 / 0xC9B030 / 0xC9AEC0 / 0xC9B050
template <class T>
struct SEERefreshParameter : public IEEParameter
{
    // The refresh function: the value rebuilt for the source record the parameter belongs to.
    typedef void (__cdecl* PFN_Refresh)(T* pValue, SEESourceRecord* pSource);

    explicit SEERefreshParameter(PFN_Refresh pfnRefresh)
        : m_pfnRefresh(pfnRefresh)
    {
    }

    // slot 0
    virtual void* GetValue()
    {
        return &m_value;
    }

    // slot 1
    virtual void* GetValueConst()
    {
        return &m_value;
    }

    // slot 2: pContext is the source record of the program.
    virtual void Evaluate(void* pContext)
    {
        m_pfnRefresh(&m_value, static_cast<SEESourceRecord*>(pContext));
    }

    // slot 3: the value into pDest (a parameter of the same type).
    virtual void CopyTo(IEEParameter* pDest)
    {
        static_cast<SEERefreshParameter<T>*>(pDest)->m_value = m_value;
    }

    // slot 4
    virtual void Save(IEESaveArchive* pArchive)
    {
        SaveRefreshValue(*pArchive, m_value);
    }

    // slot 5
    virtual void Load(CJArchiveFm* pArchive)
    {
        LoadRefreshValue(*pArchive, m_value);
    }

    PFN_Refresh m_pfnRefresh;   // +0x04
    T           m_value;        // +0x08
};
