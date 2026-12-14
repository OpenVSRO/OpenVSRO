#pragma once

#include <windows.h>
#include "DefualtCopy.h"
#include "DefualtBlend.h"

// BlendVariable<T, Copy, Blend> (RTTI .?AV?$BlendVariable@...@@; instances
// BlendVariable<unsigned char,DefualtCopy<unsigned char>,DefualtBlend<unsigned char>> (vftable 0xDD76E0,
// the alpha fades of the character select screen) and BlendVariable<float,DefualtCopy<float>,
// DefualtBlend<float>> (the character window's model preview)): a value that moves from a start to a
// target over a duration; Update advances the elapsed time and blends the current value.
//
// Layout (T = unsigned char: target +4, start +5, current +6, duration +8, elapsed +0xC, default
// duration +0x10; T = float: +4 / +8 / +0xC, duration +0x10, elapsed +0x14, default duration +0x18).
// The constructor is inlined into the owners (duration and elapsed 0, default duration 1; the values
// are left as they are); the destructor
// body only sets the vftable (0x854AD0 / 0x7EDE10, scalar deleting 0x7EDE50).
template <class T, class TCopy = DefualtCopy<T>, class TBlend = DefualtBlend<T> >
class BlendVariable
{
public:
    BlendVariable() : m_fDuration(0.0f), m_fElapsed(0.0f), m_fDefaultDuration(1.0f) {}
    virtual ~BlendVariable() {}

    // 0x855350 (unsigned char): blend from the current value to target over fDuration seconds; a
    // duration <= 0 takes the target at once.
    void SetTarget(const T& target, float fDuration)
    {
        TCopy::Copy(m_target, target);
        m_fDuration = fDuration;
        m_start = m_current;
        m_fElapsed = 0.0f;
        if ( fDuration <= 0.0f )
            TCopy::Copy(m_current, target);
    }
    // 0x855400 (unsigned char): the same with the target by value.
    void SetTargetValue(T target, float fDuration)
    {
        m_start = m_current;
        m_fDuration = fDuration;
        m_fElapsed = 0.0f;
        m_target = target;
        if ( fDuration <= 0.0f )
            m_current = target;
    }
    // 0x855380 (unsigned char) / 0x7EDF30 (float): advance by fSeconds and blend the current value
    // while the blend runs; returns the part of fSeconds past the end of the blend (0 while it runs).
    float Update(float fSeconds)
    {
        if ( m_fDuration > m_fElapsed )
        {
            m_fElapsed += fSeconds;
            if ( m_fDuration >= m_fElapsed )
            {
                fSeconds = 0.0f;
            }
            else
            {
                fSeconds = m_fElapsed - m_fDuration;
                m_fElapsed = m_fDuration;
            }
            TBlend::Blend(&m_start, &m_target, m_fElapsed / m_fDuration, &m_current);
        }
        return fSeconds;
    }
    // Inline in the callers (CIFCharacterWnd::SetAppearance): SetTarget over the default duration.
    void SetTargetDefault(const T& target)
    {
        SetTarget(target, m_fDefaultDuration);
    }
    // Inline in the callers: start and current jump to value; the remaining time of a running blend
    // becomes the new duration.
    void Restart(T value)
    {
        m_fDuration = m_fDuration - m_fElapsed;
        m_current = value;
        m_start = value;
        m_fElapsed = 0.0f;
    }

    T GetCurrent() const { return m_current; }

public:
    T       m_target;       // the value the blend ends at
    T       m_start;        // the value the blend starts from
    T       m_current;      // the blended value
    float   m_fDuration;    // seconds
    float   m_fElapsed;     // seconds
    float   m_fDefaultDuration; // the duration of SetTargetDefault (1 by the constructor)
    DWORD   m_adwReserved[4];   // never touched (every owner leaves these 16 bytes before its next member)
};

C_ASSERT(sizeof(BlendVariable<unsigned char>) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(BlendVariable<float>)         == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(FIELD_OFFSET(BlendVariable<unsigned char>, m_target)    == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(BlendVariable<unsigned char>, m_current)   == (sizeof(void*) == 8 ? 10 : 0x06));
C_ASSERT(FIELD_OFFSET(BlendVariable<unsigned char>, m_fDuration) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(FIELD_OFFSET(BlendVariable<unsigned char>, m_fDefaultDuration) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(FIELD_OFFSET(BlendVariable<float>, m_fDuration)         == (sizeof(void*) == 8 ? 20 : 0x10));
