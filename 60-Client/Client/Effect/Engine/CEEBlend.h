#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap, LVector

// CEEBlend<T, B> (RTTI .?AV?$CEEBlend@...; 1-slot vftable = the deleting destructor; sizeof 0x18). A
// key-framed curve of the effect parameters (the scale and diffuse graphs of CEFCScaleGraph /
// CEFCDiffuseGraph, SEEParameter<CEEBlend<..>>): values keyed by a time in [0, 1], m_fMinTime /
// m_fMaxTime the first and the last key time, evaluated by blending the two keys around a time with
// the policy B.
//
// Instantiations (Evaluate / InsertKey / SampleUniform / operator= / operator<< / operator>> /
// deleting destructor):
//   <Vector, defblend<Vector> >        0xC89140 / 0xCBFAE0 / 0xC94CD0 / 0xC9F040 / 0xC9EC10 / 0xC9F420 / 0xC9E4B0
//   <float, defblend<float> >          0xCBC8E0 / -        / -        / -        / 0xCBC370 / 0xCBF880 / 0xCC03B0
//   <unsigned char, defblend<..> >     0xCBCAA0 / -        / -        / -        / 0xCBC450 / 0xCBF970 / 0xCC0410
//   <unsigned long, diffuseblend>      0xC94F60 / 0xCBF1B0 / 0xC954A0 / 0xC9DEE0 / 0xC9DAC0 / 0xC9E2B0 / 0xC9D6F0
// (the destructors of the embedded <float> / <unsigned char> graphs 0xCC0330 / 0xCC0370).
template <class T, class B>
class CEEBlend
{
public:
    typedef typename LMap<float, T>::Type KeyMap;

    CEEBlend()
        : m_fMinTime(0.0f), m_fMaxTime(0.0f)
    {
    }

    virtual ~CEEBlend()
    {
    }

    // The copy of a SEEParameter<CEEBlend<..>> (IEEParameter::CopyTo; 0xC9F040 / 0xC9DEE0): the time
    // range, then only the keys whose time lies in [0, 1].
    CEEBlend& operator=(const CEEBlend& other)
    {
        m_fMinTime = other.m_fMinTime;
        m_fMaxTime = other.m_fMaxTime;
        m_keys.clear();
        for (typename KeyMap::const_iterator it = other.m_keys.begin(); it != other.m_keys.end(); ++it)
        {
            if (it->first >= 0.0f && it->first <= 1.0f)
                m_keys.insert(*it);
        }
        return *this;
    }

    // The value at fTime into *pOut: the first key before m_fMinTime, the last one from m_fMaxTime on,
    // a key's own value at its time, else the blend of the two keys around fTime (weighted by the
    // distance to the other key). false when there is no key (or no key after fTime inside the range).
    bool Evaluate(float fTime, T* pOut) const
    {
        if (m_keys.empty())
            return false;
        if (fTime < m_fMinTime)
        {
            *pOut = m_keys.begin()->second;
            return true;
        }
        if (fTime >= m_fMaxTime)
        {
            *pOut = m_keys.rbegin()->second;
            return true;
        }

        typename KeyMap::const_iterator itPrev = m_keys.begin();
        for (typename KeyMap::const_iterator it = m_keys.begin(); it != m_keys.end(); itPrev = it, ++it)
        {
            if (fTime == itPrev->first)
            {
                *pOut = itPrev->second;
                return true;
            }
            if (fTime < it->first)
            {
                // (On the first pass itPrev == it: m_fMinTime is the time of the first key, so fTime is
                // never below it there.)
                float fSpan = it->first - itPrev->first;
                *pOut = B::Blend(itPrev->second, it->second, (it->first - fTime) / fSpan,
                                 (fTime - itPrev->first) / fSpan);
                return true;
            }
        }
        return false;
    }

    // The key at fTime (clamped to [0, 1]) set to *pValue, or to the curve's own value there when
    // pValue is NULL; the range grows to cover it. Returns the stored value.
    T& InsertKey(float fTime, const T* pValue)
    {
        if (fTime < 0.0f)
            fTime = 0.0f;
        else if (fTime > 1.0f)
            fTime = 1.0f;

        if (!m_keys.empty())
        {
            if (m_fMinTime > fTime)
                m_fMinTime = fTime;
            if (m_fMaxTime < fTime)
                m_fMaxTime = fTime;
        }
        else
        {
            m_fMaxTime = fTime;
            m_fMinTime = fTime;
        }

        if (pValue)
        {
            m_keys[fTime] = *pValue;
        }
        else
        {
            T value = T();
            Evaluate(fTime, &value);
            m_keys[fTime] = value;
        }
        return m_keys[fTime];
    }

    // The curve sampled at evenly spaced times into every element of out (a single element takes the
    // value at time 0); out is left alone when the curve has no key.
    void SampleUniform(typename LVector<T>::Type& out) const
    {
        if (m_keys.empty())
            return;
        int nCount = (int)out.size();
        if (nCount == 1)
        {
            Evaluate(0.0f, &out[0]);
            return;
        }
        for (int i = 0; i < nCount; ++i)
            Evaluate((float)i / (float)(nCount - 1), &out[i]);
    }

public:
    float   m_fMinTime;     // +0x04 the time of the first key
    float   m_fMaxTime;     // +0x08 the time of the last key
    KeyMap  m_keys;         // +0x0C
};
