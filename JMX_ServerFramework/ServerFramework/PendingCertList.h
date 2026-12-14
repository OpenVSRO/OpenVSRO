#pragma once

#include <list>
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/CertRecordCodec.h"

// The A003 writer frames each list as 0, (1, packed record)*, 2.
// Own partial lists until all records required by the caller have arrived.
template <class T>
class PendingCertList
{
public:
    PendingCertList() : m_pList(new std::list<T*>) {}
    ~PendingCertList()
    {
        if (!m_pList)
            return;
        for (typename std::list<T*>::iterator it = m_pList->begin(); it != m_pList->end(); ++it)
            operator delete(*it);
        delete m_pList;
    }

    bool Read(ServerFramework::CMassiveMsg* pMsg, int& remaining)
    {
        if (remaining < 2)
            return false;
        BYTE flag;
        *pMsg >> flag;
        --remaining;
        if (flag != 0)
            return false;
        while (remaining > 0)
        {
            *pMsg >> flag;
            --remaining;
            if (flag == 2)
                return true;
            if (flag != 1 || remaining <= (int)CertRecordCodec<T>::WIRE_SIZE)
                return false;
            m_pList->push_back(NULL);
            m_pList->back() = (T*)operator new(sizeof(T));
            BYTE bytes[CertRecordCodec<T>::WIRE_SIZE];
            pMsg->Read(bytes, sizeof(bytes));
            CertRecordCodec<T>::Decode(*m_pList->back(), bytes);
            remaining -= (int)sizeof(bytes);
        }
        return false;
    }

    bool Empty() const { return m_pList->empty(); }

    std::list<T*>* Release()
    {
        std::list<T*>* pList = m_pList;
        m_pList = NULL;
        return pList;
    }

private:
    PendingCertList(const PendingCertList&);
    PendingCertList& operator=(const PendingCertList&);
    std::list<T*>* m_pList;
};
