#include "CQuestRewardData.h"

// 0x97F040
CQuestRewardData::CQuestRewardData()
{
    // The ctor only clears the two owned pointers. dwRewardID (+4) and bHasReward (+8) are left
    // uninitialized in the binary (quirk: they are always written by ReadRewardDefinition before
    // any caller reads them); zero-init here is harmless.
    m_Payload.pParams = NULL;
    m_Payload.pItemList = NULL;
}

// 0x97F540 (invoked by the scalar deleting destructor 0x97F660; the deleting thunk itself is
// compiler-emitted from this virtual destructor and is not hand-written).
CQuestRewardData::~CQuestRewardData()
{
    if (m_Payload.pParams)
    {
        delete m_Payload.pParams;      // POD; operator delete == CRT free (0xB42C7C)
        m_Payload.pParams = NULL;
    }

    if (m_Payload.pItemList)
    {
        // Each entry is an owned text node: deleting it runs the LWString destructor (which
        // pool-frees its buffer via CPoolAlloc::Deallocate 0x402AE0) and CRT-frees the node.
        LVector<SQuestRewardText*>::Type& vecTexts = m_Payload.pItemList->vecTexts;
        for (size_t i = 0; i < vecTexts.size(); ++i)
            delete vecTexts[i];
        vecTexts.clear();

        // Deleting the item list runs its vector's destructor (pool-frees the element buffer), then
        // CRT-frees the node.
        delete m_Payload.pItemList;
        m_Payload.pItemList = NULL;
    }
}

// 0x97F2E0
int CQuestRewardData::ReadRewardDefinition(CStringProcessW* pReader, STRING_SEPARATORS_W* pSeparators)
{
    LWString strDiscard;   // scratch token (the original's SEH-guarded local wide string)

    m_Payload.dwRewardID = pReader->ReadInt(NULL, true);
    pReader->ReadToken(&strDiscard, pSeparators, true, false);        // name/text field, discarded
    m_Payload.bHasReward = (BYTE)pReader->ReadInt(NULL, true);

    BYTE bHasParams   = (BYTE)pReader->ReadInt(NULL, true);           // 3rd value: gates the params block
    BYTE bHasItemList = (BYTE)pReader->ReadInt(NULL, true);           // 4th value: gates the item-list block

    if (m_Payload.bHasReward)
    {
        if (bHasItemList)
        {
            SQuestRewardItemList* pItemList = new SQuestRewardItemList;
            pItemList->bFlag5 = (BYTE)pReader->ReadInt(NULL, true);   // read 1st
            pItemList->bFlag0 = (BYTE)pReader->ReadInt(NULL, true);   // read 2nd
            pItemList->bFlag1 = (BYTE)pReader->ReadInt(NULL, true);
            pItemList->bFlag2 = (BYTE)pReader->ReadInt(NULL, true);
            pItemList->bFlag3 = (BYTE)pReader->ReadInt(NULL, true);
            // BUG: a previously parsed item list is not released first (leak on re-read).
            m_Payload.pItemList = pItemList;
        }
        else
        {
            for (int i = 0; i < 5; ++i)
                pReader->ReadInt(NULL, true);                        // skip the five item-list values
        }

        if (bHasParams)
        {
            SQuestRewardParams* pParams = new SQuestRewardParams;
            pParams->dwParam0 = pReader->ReadInt(NULL, true);
            pParams->dwParam1 = pReader->ReadInt(NULL, true);
            pParams->dwParam2 = pReader->ReadInt(NULL, true);
            pParams->dwParam3 = pReader->ReadInt(NULL, true);
            pParams->dwParam4 = pReader->ReadInt(NULL, true);
            pReader->ReadToken(&strDiscard, pSeparators, true, false);  // discarded token
            pReader->ReadInt(NULL, true);                              // three discarded trailing ints
            pReader->ReadInt(NULL, true);
            pReader->ReadInt(NULL, true);
            // BUG: a previously parsed params block is not released first (leak on re-read).
            m_Payload.pParams = pParams;
        }
    }

    return m_Payload.dwRewardID;
}
