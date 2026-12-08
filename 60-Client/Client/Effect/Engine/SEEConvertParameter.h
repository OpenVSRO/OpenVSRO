#pragma once

#include <windows.h>
#include <stddef.h>

#include "IEEParameter.h"
#include "EESerialize.h"

struct SEESourceRecord;

// SEEConvertParameter<In, Out> (RTTI .?AU?$SEEConvertParameter@...@@, base IEEParameter; 6 slots).
// A parameter with an edited input value and a value converted from it by Evaluate through the
// conversion function its factory installs (degrees into a rotation matrix, an animation index into
// the frame table of a program source, ...). The commands bind to the converted value
// (GetValueConst); the input is what the tool edits (GetValue). CopyTo / Save / Load cover both.
// Instantiations (vftable: GetValue / GetValueConst / Evaluate / CopyTo / Save / Load):
//   <Vector, Vector>   0xE0ED74: 0xC90A10 / 0xC90A20 / 0xC90A30 / 0xC90A50 / 0xC90A80 / 0xC90AB0
//   <Vector4, Matrix>  0xE0EEB4: 0xC92430 / 0xC92440 / 0xC92450 / 0xC924E0 / 0xC92490 / 0xC92510
//   <Vector, Matrix>   0xE0EED0: 0xC925B0 / 0xC925C0 / 0xC925D0 / 0xC92620 / 0xC925F0 / 0xC92650
//   <float, n_vector<Vector> >   0xE0F038: 0xC9B0B0 / 0xC9B0C0 / 0xC9B0D0 / 0xC9B120 / 0xC9B0F0 / 0xC9B140
//   <float, n_vector<Matrix> >   0xE0F054: 0xC9C270 / 0xC9C280 / 0xC9C290 / 0xC9D310 / 0xC9C350 / 0xC9D330
//   <Vector, n_vector<Vector4> > 0xE0F070: 0xC9C500 / 0xC9C510 / 0xC9C520 / 0xC9D370 / 0xC9C5E0 / 0xC9D3A0
template <class In, class Out>
struct SEEConvertParameter : public IEEParameter
{
    // The conversion function: the output for the input, for the source record the parameter
    // belongs to.
    typedef void (__cdecl* PFN_Convert)(const In* pInput, Out* pOutput, SEESourceRecord* pSource);

    explicit SEEConvertParameter(PFN_Convert pfnConvert)
        : m_pfnConvert(pfnConvert)
    {
    }

    // slot 0: the input.
    virtual void* GetValue()
    {
        return &m_input;
    }

    // slot 1: the converted value.
    virtual void* GetValueConst()
    {
        return &m_output;
    }

    // slot 2: pContext is the source record of the program.
    virtual void Evaluate(void* pContext)
    {
        m_pfnConvert(&m_input, &m_output, static_cast<SEESourceRecord*>(pContext));
    }

    // slot 3: both values into pDest (a parameter of the same type).
    virtual void CopyTo(IEEParameter* pDest)
    {
        SEEConvertParameter<In, Out>* pOther = static_cast<SEEConvertParameter<In, Out>*>(pDest);
        pOther->m_input = m_input;
        pOther->m_output = m_output;
    }

    // slot 4
    virtual void Save(IEESaveArchive* pArchive)
    {
        *pArchive << m_input << m_output;
    }

    // slot 5
    virtual void Load(CJArchiveFm* pArchive)
    {
        *pArchive >> m_input >> m_output;
    }

    PFN_Convert m_pfnConvert;   // +0x04
    In          m_input;        // +0x08
    Out         m_output;       // after the input (+0x0C for a float, +0x14 for a Vector, +0x18 for a Vector4)
};
