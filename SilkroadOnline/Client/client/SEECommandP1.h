#pragma once

#include <windows.h>

#include "IEECommand.h"
#include "IEEParameter.h"

// SEECommandP1<T> (RTTI .?AU?$SEECommandP1@...@@, base IEECommand; 5 slots; sizeof 0x10). A command
// bound to one parameter value of type T: BindParameter0 keeps the parameter's read-only value,
// GetParameter0 hands it out. The base of SEECCodeP1<T> (the key commands) and SEECFuncP1<T,P>.
// Instantiations (vftable: BindParameter0 / GetParameter0; the other slots are the IEECommand ones):
//   <SEFStaticEmit> 0xE0EDA8: 0xC90BA0 / 0xC90BC0      <Matrix> 0xE0EDC0: 0xC90BE0 / 0xC90C00
//   <n_vector<Matrix> >: 0xC90C20 / 0xC90C40           <Vector>: 0xC90C60 / 0xC90C80
//   <n_vector<Vector> >: 0xC90CA0 / 0xC90CC0           <float>: 0xC90CE0 / 0xC90D00
//   <n_vector<Vector4> >: 0xC90D20 / 0xC90D40          <CEEBlend<Vector,defblend<Vector> >*>: 0xC90D60 / 0xC90D80
//   <n_vector<unsigned long> >: 0xC90DA0 / 0xC90DC0
// (the derived SEECCodeP1<T> / SEECFuncP1 vftables reuse these two functions).
template <class T>
struct SEECommandP1 : public IEECommand
{
    SEECommandP1()
        : m_pValue(NULL)
    {
    }

    // vslot 0: bind the value of the parameter.
    virtual void BindParameter0(IEEParameter* pParam)
    {
        m_pValue = static_cast<const T*>(pParam->GetValueConst());
    }

    // vslot 2
    virtual void* GetParameter0()
    {
        return const_cast<T*>(m_pValue);
    }

    const T*    m_pValue;   // +0x0C
};

C_ASSERT(sizeof(SEECommandP1<float>) == (sizeof(void*) == 8 ? 24 : 0x10));
