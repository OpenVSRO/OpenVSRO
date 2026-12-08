#include "SQuestInfo.h"

#include "Client/Net/MsgStreamBuffer.h"      // CMsgStreamBuffer
#include "Client/CGlobalDataManager.h"   // g_GlobalDataManager (FindQuest 0x938140)
#include "CQuestData.h"           // m_byFlagC (GetData 0x97E460 + 0xB2)

// 0x008B9FC0
SQuestInfo::SQuestInfo()
    : m_questId(0)
    , m_byte08(0)
    , m_byte09(0)
    , m_flags(0)
    , m_param0C(-1)      // the only non-zero default
    , m_byte10(0)
    , m_contentCount(0)
{
    // m_pad0B / m_pad12 are left uninitialised, as in the original. The vftable is installed by the
    // compiler; m_contents and m_ids default-construct (empty map head node, null vector pointers).
}

// 0x008B9CC0 (body of the virtual destructor)
SQuestInfo::~SQuestInfo()
{
    ClearContents();
    // m_ids (LVector) frees its buffer and m_contents (LMap) erases its tree + head node via their own
    // member destructors, in reverse declaration order - exactly the inlined teardown the original shows.
}

// 0x008B8E50
void SQuestInfo::ClearContents()
{
    for (ContentsMap::iterator it = m_contents.begin(); it != m_contents.end(); ++it)
        delete it->second;   // owning raw pointer; virtual ~__SQuestContents (vslot 0) + CRT free
    m_contents.clear();
    // Does not touch m_ids or the scalar fields.
}

// 0x008B8D80 (retn 4)
__SQuestContents* SQuestInfo::GetOrCreateContents(DWORD key)
{
    // The original locates the slot with lower_bound and treats "not end()" as a hit, WITHOUT a
    // key-equality recheck. Keys are inserted in ascending order, so lower_bound of a present key lands
    // exactly on it, and of a new (largest) key lands on end(); that equivalence is preserved here.
    ContentsMap::iterator it = m_contents.lower_bound(key);
    if (it != m_contents.end())
        return it->second;

    __SQuestContents* contents = new __SQuestContents();
    m_contents.insert(std::make_pair(key, contents));
    return contents;
}

// 0x008B9680 (retn 4; return value ignored by callers)
SQuestInfo& SQuestInfo::Assign(const SQuestInfo& src)
{
    // 1. Scalars first (the vftable is NOT copied). Order matches the original.
    m_questId      = src.m_questId;
    m_byte08       = src.m_byte08;
    m_byte09       = src.m_byte09;
    m_flags        = src.m_flags;
    m_param0C      = src.m_param0C;
    m_byte10       = src.m_byte10;
    m_contentCount = src.m_contentCount;

    // 2. Drop our current contents (no self-assign guard in the original - preserved).
    ClearContents();

    // 3. Deep-copy each source contents entry into a freshly created destination entry.
    for (ContentsMap::const_iterator it = src.m_contents.begin(); it != src.m_contents.end(); ++it)
        GetOrCreateContents(it->first)->Assign(*it->second);

    // 4. Replace the id vector with a copy of the source's (clear + append, as in the original).
    m_ids.clear();
    for (IdVector::const_iterator id = src.m_ids.begin(); id != src.m_ids.end(); ++id)
        m_ids.push_back(*id);

    return *this;
}

// 0x008B94D0 (retn 4)
void SQuestInfo::ReadFromPacket(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_byte08, 1);
    pMsg->ReadBytes(&m_byte09, 1);
    pMsg->ReadBytes(&m_flags, 1);
    if ( m_flags & 0x04 )
        pMsg->ReadBytes(&m_param0C, 4);

    // The quest is looked up unconditionally (no NULL check in the original).
    CQuestData* pQuestData = g_GlobalDataManager.FindQuest(m_questId);
    if ( m_param0C == (DWORD)-1 && pQuestData->m_byFlagC )
        m_param0C = 0;

    if ( m_flags & 0x08 )
        pMsg->ReadBytes(&m_byte10, 1);

    if ( m_flags & 0x10 )
    {
        pMsg->ReadBytes(&m_contentCount, 1);
        for ( int i = 0; i < m_contentCount; ++i )
        {
            BYTE byIndex;
            pMsg->ReadBytes(&byIndex, 1);
            __SQuestContents* pContents = GetOrCreateContents(byIndex);
            if ( pContents )
                pContents->ReadFromPacket(pMsg);
        }
    }

    if ( !(m_flags & 0x04) )
        m_ids.clear();

    if ( m_flags & 0x40 )
    {
        BYTE byCount;
        pMsg->ReadBytes(&byCount, 1);
        for ( int i = 0; i < byCount; ++i )
        {
            DWORD dwId;
            pMsg->ReadBytes(&dwId, 4);
            m_ids.push_back(dwId);
        }
    }
}
