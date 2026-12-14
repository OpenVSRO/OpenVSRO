#pragma once

#include <windows.h>

#include "SEECommandP1.h"

// SEECCodeP1<T> (RTTI .?AU?$SEECCodeP1@...@@, bases SEECommandP1<T>, IEECommand; 5 slots, the ones of
// SEECommandP1<T>; sizeof 0x10). A key command of the user programs with one parameter value: the
// command id is the code CEFElement::ApplyKeyCommands dispatches on, the value its argument. Made by
// the command factories of the EasyFx start-up (0xC93190 .. 0xC93570). vftables: <Matrix> 0xE0EF04,
// <n_vector<Matrix> > 0xE0EF1C, <Vector> 0xE0EF34, <n_vector<Vector> > 0xE0EF4C, <float> 0xE0EF64,
// <n_vector<Vector4> > 0xE0EF7C, <CEEBlend<Vector,defblend<Vector> >*> 0xE0EF94,
// <n_vector<unsigned long> > 0xE0EFAC.
template <class T>
struct SEECCodeP1 : public SEECommandP1<T>
{
    explicit SEECCodeP1(int nCommandId)
    {
        this->m_nCommandId = nCommandId;
    }
};

C_ASSERT(sizeof(SEECCodeP1<float>) == (sizeof(void*) == 8 ? 24 : 0x10));
