#include "CEventGuideManager.h"

#include "Client/Interface/CInterfaceNetSender.h"

namespace
{
    // The guide ids of gameguidedata.txt start here; guide n is bit n - FIRST_GUIDE_ID of the mask.
    const int FIRST_GUIDE_ID = 50001;
}

// 0x977140
void CEventGuideManager::OnGuideSelected(int nGuideId, int nRepeatable)
{
    if (nGuideId)
        g_InterfaceNetSender.SendGuideShownMask((unsigned __int64)1 << (nGuideId - FIRST_GUIDE_ID));
}
