#pragma once

#include <windows.h>
#include <stddef.h>

#include "IEEParameter.h"
#include "EESerialize.h"

// SEEParameter<T> (RTTI .?AU?$SEEParameter@...@@, base IEEParameter; 6 slots; sizeof 4 + sizeof(T)).
// A parameter holding a plain value: the commands bind to the value, Evaluate does nothing, CopyTo /
// Save / Load copy, write and read it (EESerialize.h). Made by the type registry's factories
// (EasyFx start-up 0xCA0500). Instantiations (vftable: GetValue / GetValueConst / Evaluate / CopyTo /
// Save / Load):
//   <float>          0xE0ED3C: 0xC90720 / 0xC90730 / 0xC90740 / 0xC908F0 / 0xC90900 / 0xC92350
//   <Vector>         0xE0ED58: 0xC90790 / 0xC907A0 / 0xC907B0 / 0xC90920 / 0xC90940 / 0xC90960
//   <SEFStaticEmit>  0xE0ECB0: 0xC8E870 / 0xC8E880 / 0xC8E890 / 0xC909A0 / 0xC909D0 / 0xC923D0
//   <Matrix>         0xE0EE98: 0xC91FA0 / 0xC91FB0 / 0xC91FC0 / 0xC92390 / 0xC91FF0 / 0xC923B0
//   <n_vector<CPrimAnimation*> > 0xE0EFE4: 0xC99BA0 / 0xC99BB0 / 0xC99BC0 / 0xC9B070 / 0xC9A430 / 0xC9C230
//   <CEEBlend<unsigned long,diffuseblend> > 0xE0F094: 0xC9D910 / 0xC9D920 / 0xC9D930 / 0xC9E290 /
//       0xC9DBA0 / 0xC9E3A0 (constructor 0xC9D8C0)
//   <CEEBlend<Vector,defblend<Vector> > >   0xE0F0B8: 0xC9EA40 / 0xC9EA50 / 0xC9EA60 / 0xC9F400 /
//       0xC9ED00 / 0xC9F540 (constructor 0xC9E9F0)
// No virtual destructor: the parameters are released with free() (a container value leaks its
// buffer, as in the binary).
template <class T>
struct SEEParameter : public IEEParameter
{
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

    // slot 2
    virtual void Evaluate(void* /*pContext*/)
    {
    }

    // slot 3: the value into pDest (a parameter of the same type).
    virtual void CopyTo(IEEParameter* pDest)
    {
        static_cast<SEEParameter<T>*>(pDest)->m_value = m_value;
    }

    // slot 4
    virtual void Save(IEESaveArchive* pArchive)
    {
        *pArchive << m_value;
    }

    // slot 5
    virtual void Load(CJArchiveFm* pArchive)
    {
        *pArchive >> m_value;
    }

    T   m_value;    // +0x04
};
