#include "SVScrollColumn.h"
#include "Client/Interface/CIFWnd.h"

// 0x7DC0C0
SVScrollColumn::SVScrollColumn(int nIndex_, int nLeft_, int nWidth_)
    : nIndex(nIndex_)
    , nLeft(nLeft_)
    , nWidth(nWidth_)
    , pCurrentPage(NULL)
{
    // mapPages: built empty (and cleared once more by the original).
}

// 0x7DBA80
CIFWnd* SVScrollColumn::SelectPage(int nPageId)
{
    if ( pCurrentPage )
        pCurrentPage->SetVisible(0);
    // The original dereferences the found iterator unchecked (the library asserts on end()).
    pCurrentPage = mapPages.find(nPageId)->second;
    pCurrentPage->SetVisible(1);
    return pCurrentPage;
}
