#include "CPMLLayer.h"

#include <d3d9.h>                    // IDirect3DTexture9::GetLevelDesc (the image texture's size)
#include <new>                       // placement new (inlined by CMemPool::New)
#include <vector>                    // the scratch column/row vectors of ComputeTableLayout (client std::allocator)

#include "__PML_DATA_OUTPUT.h"
#include "__PML_TAG_COMMAND.h"
#include "__PML_TAG_IMAGE.h"
#include "__PML_TAG_LAYER.h"
#include "__PML_TAG_STRING.h"
#include "CGFontTexture.h"
#include "CGFXMainFrame.h"           // g_pMainFrame->GetFontHandle
#include "CGame.h"                   // g_Game.m_settings
#include "CIFStatic.h"               // the image windows, g_CIFStaticRuntimeClass
#include "ScreenPrimitives.h"        // DrawScreenFilledRect (0x842230)
#include "StringConvert.h"           // WideToLString (0x4FC950)

// --- the pools of PMLLayer.cpp (static ctors 0xD75E00..; "PML006".."PML018", 100 per block) ---
CMemPool<0x504D4C3030360000ui64, CPMLLayer, 100, 1>                              g_pmlLayerPool;        // 0xEEEFB8 "PML006"
CMemPool<0x504D4C3030370000ui64, CPMLLayer::_PMLResList, 100, 1>                 g_pmlResListPool;      // 0xEEF010 "PML007"
CMemPool<0x504D4C3030380000ui64, CGFontTexture, 100, 1>                          g_pmlFontTexturePool;  // 0xEEF068 "PML008"
CMemPool<0x504D4C3030390000ui64, CPMLLayer::__PML_TABLE_DATA, 100, 1>            g_pmlTableDataPool;    // 0xEEF0C0 "PML009"
CMemPool<0x504D4C3031300000ui64, CPMLLayer::__PML_TABLE_DATA::__TR, 100, 1>      g_pmlTableRowPool;     // 0xEEF118 "PML010"
CMemPool<0x504D4C3031310000ui64, CPMLLayer::__PML_TABLE_DATA::__TD, 100, 1>      g_pmlTableCellPool;    // 0xEEF170 "PML011"
CMemPool<0x504D4C3031320000ui64, CPMLLayer::__PML_TABLE, 100, 1>                 g_pmlTablePool;        // 0xEEF1C8 "PML012"
CMemPool<0x504D4C3031330000ui64, CPMLLayer::__PML_TABLE::__CELL_LIST, 100, 1>    g_pmlRowPool;          // 0xEEF220 "PML013"
CMemPool<0x504D4C3031340000ui64, CPMLLayer::__PML_TABLE::__CELL, 100, 1>         g_pmlCellPool;         // 0xEEF278 "PML014"
CMemPool<0x504D4C3031350000ui64, CPMLLayer::_PMLResText, 100, 1>                 g_pmlResTextPool;      // 0xEEF2D0 "PML015"
CMemPool<0x504D4C3031360000ui64, CPMLLayer::_PMLResImage, 100, 1>                g_pmlResImagePool;     // 0xEEF328 "PML016"
CMemPool<0x504D4C3031370000ui64, CPMLLayer::_PMLResLayer, 100, 1>                g_pmlResLayerPool;     // 0xEEF380 "PML017"
CMemPool<0x504D4C3031380000ui64, CPMLLayer::_PMLResTable, 100, 1>                g_pmlResTablePool;     // 0xEEF3D8 "PML018"

typedef LList<__PML_TAG_BASIC*>::Type::iterator PMLTagIterator;

// The command tag under a tag-list iterator (the list holds the __PML_TAG_BASIC base, +4 in a command).
static __PML_TAG_COMMAND* CommandAt(const PMLTagIterator* pTag)
{
    __PML_TAG_BASIC* pBasic = **pTag;
    return pBasic ? static_cast<__PML_TAG_COMMAND*>(pBasic) : NULL;
}

// ================================================================================================
// the table records
// ================================================================================================

// 0x9A5270
CPMLLayer::__PML_TABLE::__CELL::__CELL()
    : dwId(0), nX(0), nWidth(0), nHeight(0), byAlign(0), byVAlign(0), dwBackColor(0), pContent(NULL)
{
}

// 0x9A52A0
CPMLLayer::__PML_TABLE_DATA::__TD::__TD()
    : nColSpan(1), nRowSpan(1)
{
}

// 0x9A9170
CPMLLayer::__PML_TABLE::__CELL_LIST::__CELL_LIST()
    : nY(0), nHeight(0)
{
}

// 0x9AC950
CPMLLayer::__PML_TABLE::__CELL_LIST::~__CELL_LIST()
{
    for (LList<__CELL*>::Type::iterator it = cells.begin(); it != cells.end(); ++it)
        g_pmlCellPool.Delete(*it);
    // The list frees its nodes and sentinel in its own destructor.
}

// 0x9ACAD0
CPMLLayer::__PML_TABLE_DATA::__TR::__TR()
    : byAlign(0), byVAlign(0), dwBackColor(0)
{
}

// 0x9ACAF0
CPMLLayer::__PML_TABLE_DATA::__TR::~__TR()
{
    // The cells of a parsed row are __TD records from their own pool; empty the list before the
    // __CELL_LIST part would hand them to the __CELL pool.
    for (LList<__CELL*>::Type::iterator it = cells.begin(); it != cells.end(); ++it)
        g_pmlTableCellPool.Delete(static_cast<__TD*>(*it));
    cells.clear();
}

// 0x9A9130
CPMLLayer::__PML_TABLE::__PML_TABLE()
    : dwId(0), nX(0), nY(0), nWidth(0), nHeight(0), byCellPadding(0), byBorder(0), dwBorderColor(0)
{
}

// 0x9AEDE0
CPMLLayer::__PML_TABLE::~__PML_TABLE()
{
    for (LList<__CELL_LIST*>::Type::iterator it = rows.begin(); it != rows.end(); ++it)
        g_pmlRowPool.Delete(*it);
}

// 0x9AEF60
CPMLLayer::__PML_TABLE_DATA::__PML_TABLE_DATA()
    : byAlign(0), byVAlign(0), dwBackColor(0)
{
}

// 0x9AEF80
CPMLLayer::__PML_TABLE_DATA::~__PML_TABLE_DATA()
{
    // The rows of a parsed table are __TR records; empty the list before ~__PML_TABLE runs.
    for (LList<__CELL_LIST*>::Type::iterator it = rows.begin(); it != rows.end(); ++it)
        g_pmlTableRowPool.Delete(static_cast<__TR*>(*it));
    rows.clear();
}

// 0x9AC630
void CPMLLayer::__PML_TABLE::CopyFrom(const __PML_TABLE_DATA* pData)
{
    dwId          = pData->dwId;
    nX            = pData->nX;
    nY            = pData->nY;
    nWidth        = pData->nWidth;
    nHeight       = pData->nHeight;
    byCellPadding = pData->byCellPadding;
    byBorder      = pData->byBorder;
    dwBorderColor = pData->dwBorderColor;

    // The rows already here go back to their pool first, and an exhausted pool ends the copy (the
    // original appends to the rows and does not check the pool).
    for (LList<__CELL_LIST*>::Type::iterator itOld = rows.begin(); itOld != rows.end(); ++itOld)
        g_pmlRowPool.Delete(*itOld);
    rows.clear();
    for (LList<__CELL_LIST*>::Type::const_iterator itRow = pData->rows.begin(); itRow != pData->rows.end(); ++itRow)
    {
        const __CELL_LIST* pSourceRow = *itRow;
        __CELL_LIST* pRow = g_pmlRowPool.New();
        if (!pRow)
            return;
        pRow->nY      = pSourceRow->nY;
        pRow->nHeight = pSourceRow->nHeight;
        for (LList<__CELL*>::Type::const_iterator itCell = pSourceRow->cells.begin();
             itCell != pSourceRow->cells.end(); ++itCell)
        {
            __CELL* pCell = g_pmlCellPool.New();
            if (!pCell)
                break;
            *pCell = **itCell;   // the cell part of the __TD (the content layer pointer is shared)
            pRow->cells.push_back(pCell);
        }
        rows.push_back(pRow);
    }
}

// ================================================================================================
// CPMLLayer
// ================================================================================================

// 0x9B1150 — construct an empty layer: the vftable store is implicit and the six std:: container members
// self-construct empty, so only the scalar fields are initialized here. The original leaves +0x0E and
// +0x45 untouched, and this does too.
CPMLLayer::CPMLLayer()
{
    m_pOwner = NULL;
    m_dwStartTagId = 0;
    m_layoutMode = 0;
    m_childFlowFlag = 0;
    m_originX = 0;
    m_originY = 0;
    m_widthLimit = 0;
    m_finalHeight = 0;
    m_measuredWidth = 0;
    m_measuredHeight = 0;
    m_pDocument = NULL;
    m_buildingTable = 0;
    m_pTableData = NULL;
}

// 0x9B0A50 — destroy the layer (the scalar deleting thunk 0x9B1260 is compiler-emitted). Drop the owned
// keyed/separate child layers and the lines, then let the std:: members free their own nodes as this
// object is destroyed. (A table still being built, m_pTableData, is not given back - as in the original.)
CPMLLayer::~CPMLLayer()
{
    if (!m_keyedChildLayers.empty())
        ClearKeyedLayers();
    if (!m_separateChildList.empty())
        ClearSeparateLayers();
    ClearResources();
    m_fontStyles.clear();      // 0x9A8560
    m_spacingStyles.clear();   // 0x9A8570

    // The resource-lookup aliases are non-owning; the original re-empties the tree before teardown.
    m_resourceLookup.clear();
    m_pDocument = NULL;
}

// 0x9A9280
CIFStatic* CPMLLayer::CreateImageResource(int nId, const LString& strTexture, RECT* pRect, const float* pUV)
{
    CIFStatic* pImage = static_cast<CIFStatic*>(CGWnd::CreateWnd(m_pOwner, &g_CIFStaticRuntimeClass, pRect, nId, 0));
    if (!pImage)
        return NULL;

    RECT rcNoMargins = { 0, 0, 0, 0 };
    pImage->SetClientMargins(&rcNoMargins);
    pImage->m_byPhaseGate = 0;                         // inline setter 0xB9DAD0
    pImage->SetPrimaryTextureName(strTexture, 0, 0);   // CTextBoard slot 13

    IDirect3DTexture9* pTexture = static_cast<IDirect3DTexture9*>(pImage->m_currentPrimaryTexture);
    if (!pTexture)
    {
        CGWnd::ScheduleWindowDelete(pImage);
        return NULL;
    }

    // A size left 0 by the tag is the texture's own.
    D3DSURFACE_DESC desc;
    pTexture->GetLevelDesc(0, &desc);
    if (!pRect->right)
        pRect->right = desc.Width;
    if (!pRect->bottom)
        pRect->bottom = desc.Height;
    pImage->SetExtentAlias(pRect->right, pRect->bottom);   // slot 21 (0x652970)

    if (pUV)
        pImage->SetUVRect(pUV[0], pUV[1], pUV[2], pUV[3], pUV[4], pUV[5], pUV[6], pUV[7]);
    else
        pImage->SetUVRect(0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    return pImage;
}

// 0x9ACC60
void CPMLLayer::ClearSeparateLayers()
{
    for (LList<CPMLLayer*>::Type::iterator it = m_separateChildList.begin(); it != m_separateChildList.end(); ++it)
        g_pmlLayerPool.Delete(*it);
    m_separateChildList.clear();
}

// 0x9ACE00
void CPMLLayer::ClearKeyedLayers()
{
    for (LMap<DWORD, CPMLLayer*>::Type::iterator it = m_keyedChildLayers.begin(); it != m_keyedChildLayers.end(); ++it)
        g_pmlLayerPool.Delete(it->second);
    m_keyedChildLayers.clear();
}

// 0x9ADA40
void CPMLLayer::Draw(int nScrollY)
{
    RECT rcOwner;   // {x, y, cx, cy}
    m_pOwner->GetRect(&rcOwner);
    const int nBaseX = rcOwner.left + m_originX;
    const int nBaseY = rcOwner.top + m_originY;
    const int nViewBottom = rcOwner.top + rcOwner.bottom;

    for (LList<_PMLResList*>::Type::iterator itLine = m_lineResourceList.begin(); itLine != m_lineResourceList.end(); ++itLine)
    {
        _PMLResList* pLine = *itLine;
        const int nLineBottom = nBaseY + pLine->nY + pLine->nHeight;   // the resources sit on the line's bottom

        for (LVector<SPMLResource*>::Type::iterator it = pLine->resources.begin(); it != pLine->resources.end(); ++it)
        {
            SPMLResource* pResource = *it;
            switch (pResource->byKind)
            {
            case 1:
            {
                CGFontTexture* pFont = static_cast<_PMLResText*>(pResource)->pFont;
                if (pFont)
                {
                    int y = nLineBottom - nScrollY - pFont->GetFontVariant();
                    if (nLineBottom - nScrollY >= rcOwner.top && y <= nViewBottom)
                        pFont->DrawTextAt(nBaseX + pResource->nX, y, 255);
                }
                break;
            }
            case 2:
            {
                _PMLResImage* pResImage = static_cast<_PMLResImage*>(pResource);
                CIFStatic* pImage = pResImage->pImage;
                if (!pImage)
                    break;
                SIZE size;
                int y;
                bool bVisible;
                if (pResImage->bAbsolute)
                {
                    // Culled and drawn scrolled (the original draws it unscrolled).
                    y = nBaseY + pResource->nY - nScrollY;
                    pImage->GetSize(&size);
                    bVisible = y + size.cy >= rcOwner.top && y <= nViewBottom;
                }
                else
                {
                    pImage->GetSize(&size);
                    y = nLineBottom - size.cy - nScrollY;
                    bVisible = nLineBottom - nScrollY >= rcOwner.top && y <= nViewBottom;
                }
                if (bVisible)
                {
                    pImage->MoveTo(nBaseX + pResource->nX, y);
                    pImage->DispatchEnabledPhases();
                }
                break;
            }
            case 3:
                static_cast<_PMLResLayer*>(pResource)->pLayer->Draw(nScrollY);
                break;
            case 4:
                DrawTable(static_cast<_PMLResTable*>(pResource)->pTable, nScrollY, nBaseX, nBaseY);
                break;
            }
        }
    }

    for (LList<CPMLLayer*>::Type::iterator it = m_separateChildList.begin(); it != m_separateChildList.end(); ++it)
        (*it)->Draw(nScrollY);
}

// 0x9ADC90
void CPMLLayer::DrawTable(const __PML_TABLE* pTable, int nScrollY, int /*nBaseX*/, int /*nBaseY*/)
{
    RECT rcOwner;   // {x, y, cx, cy}
    m_pOwner->GetRect(&rcOwner);
    const int nLeft = rcOwner.left + m_originX + pTable->nX;
    const int nTop  = rcOwner.top + m_originY + pTable->nY - nScrollY;
    if (nTop + pTable->nHeight < rcOwner.top || nTop > rcOwner.top + rcOwner.bottom)
        return;

    const int nBorder = pTable->byBorder;
    const int nPadding = pTable->byCellPadding;
    bool bBorder = false;
    if (nBorder && pTable->dwBorderColor)
    {
        // The table's top and left edges; every cell adds its right and bottom edge.
        bBorder = true;
        DrawScreenFilledRect(nLeft, nTop, nLeft + pTable->nWidth, nTop + nBorder, pTable->dwBorderColor);
        DrawScreenFilledRect(nLeft, nTop, nLeft + nBorder, nTop + pTable->nHeight, pTable->dwBorderColor);
    }

    for (LList<__PML_TABLE::__CELL_LIST*>::Type::const_iterator itRow = pTable->rows.begin(); itRow != pTable->rows.end(); ++itRow)
    {
        const __PML_TABLE::__CELL_LIST* pRow = *itRow;
        for (LList<__PML_TABLE::__CELL*>::Type::const_iterator itCell = pRow->cells.begin(); itCell != pRow->cells.end(); ++itCell)
        {
            const __PML_TABLE::__CELL* pCell = *itCell;
            const int x = nLeft + pCell->nX;
            const int y = nTop + pRow->nY;
            if (bBorder)
            {
                DrawScreenFilledRect(x + pCell->nWidth, y, x + pCell->nWidth + nBorder,
                                     y + nBorder + pCell->nHeight, pTable->dwBorderColor);
                DrawScreenFilledRect(x, y + pCell->nHeight, x + nBorder + pCell->nWidth,
                                     y + nBorder + pCell->nHeight, pTable->dwBorderColor);
            }
            if (pCell->dwBackColor)
                DrawScreenFilledRect(x, y, x + pCell->nWidth, y + pCell->nHeight, pCell->dwBackColor);

            if (pCell->pContent)
            {
                SIZE size;
                pCell->pContent->GetSize(&size);
                int nOffsetX;
                if (pCell->byAlign == 2)
                    nOffsetX = (pCell->nWidth - size.cx) >> 1;
                else if (pCell->byAlign == 3)
                    nOffsetX = pCell->nWidth - nPadding - size.cx;
                else
                    nOffsetX = nPadding;
                int nOffsetY;
                if (pCell->byVAlign == 2)
                    nOffsetY = (pCell->nHeight - size.cy) >> 1;
                else if (pCell->byVAlign == 3)
                    nOffsetY = pCell->nHeight - nPadding - size.cy;
                else
                    nOffsetY = nPadding;
                // The content layer is drawn unscrolled at its origin relative to the owner.
                pCell->pContent->SetOrigin(x + nOffsetX - rcOwner.left, y + nOffsetY - rcOwner.top);
                pCell->pContent->Draw(0);
            }
        }
    }
}

// 0x9ADF00
CPMLLayer::_PMLResList* CPMLLayer::GetCurrentResourceLine()
{
    if (m_lineResourceList.empty())
        return NULL;
    return m_lineResourceList.back();   // current line is the back record
}

// 0x9ADF20
void CPMLLayer::AddTableRow(const __PML_TAG_COMMAND* pTag)
{
    if (!m_pTableData)
        return;

    __PML_TABLE_DATA::__TR* pRow = g_pmlTableRowPool.New();   // (New grows the pool, never NULL)
    for (LMap<DWORD, DWORD>::Type::const_iterator it = pTag->m_mapAttrs.begin(); it != pTag->m_mapAttrs.end(); ++it)
    {
        switch (it->first)
        {
        case 3:     // height
            pRow->nHeight = (short)it->second;
            break;
        case 4:     // bgcolor
            pRow->dwBackColor = it->second;
            break;
        case 7:     // align - Not in the original (fix): the row's own alignment (the original stored it into the TABLE's
                    // default, changing every later row that sets none)
            pRow->byAlign = (BYTE)it->second;
            break;
        case 8:     // valign
            pRow->byVAlign = (BYTE)it->second;
            break;
        }
    }
    m_pTableData->rows.push_back(pRow);
}

// 0x9AE050
SIZE CPMLLayer::ComputeTableLayout(DWORD dwTableId)
{
    SIZE size = { 0, 0 };
    if (!m_pTableData)
        return size;
    const SPMLTableInfo* pInfo = m_pDocument->FindTable(dwTableId);
    if (!pInfo)
        return size;

    __PML_TABLE_DATA* pTable = m_pTableData;
    const int nColumns = pInfo->nColumnCount;
    std::vector<short> columnWidths(nColumns, 0);
    std::vector<short> rowHeights(pInfo->mapRowCells.size(), 0);
    std::vector<short> rowSpanLeft(nColumns, 0);   // rows a cell above still covers, per column

    // Pass 1: the widest cell of each column and the tallest of each row (a spanning cell split evenly).
    // (AddTableCell takes a colspan / rowspan of 0 as 1.)
    unsigned int nRow = 0;
    for (LList<__PML_TABLE::__CELL_LIST*>::Type::iterator itRow = pTable->rows.begin(); itRow != pTable->rows.end(); ++itRow)
    {
        __PML_TABLE_DATA::__TR* pRow = static_cast<__PML_TABLE_DATA::__TR*>(*itRow);
        int nColumn = 0;
        for (LList<__PML_TABLE::__CELL*>::Type::iterator itCell = pRow->cells.begin(); itCell != pRow->cells.end(); ++itCell)
        {
            __PML_TABLE_DATA::__TD* pCell = static_cast<__PML_TABLE_DATA::__TD*>(*itCell);
            for (; nColumn < nColumns && rowSpanLeft[nColumn] >= 1; ++nColumn)
                --rowSpanLeft[nColumn];

            short nColumnWidth = pCell->nWidth / pCell->nColSpan;
            for (int c = nColumn; c < nColumn + pCell->nColSpan; ++c)
                if (columnWidths[c] < nColumnWidth)
                    columnWidths[c] = nColumnWidth;

            short nRowHeight = pCell->nHeight / pCell->nRowSpan;
            for (unsigned int r = nRow; (int)r < (int)(nRow + pCell->nRowSpan); ++r)
                if (rowHeights[r] < nRowHeight)
                    rowHeights[r] = nRowHeight;

            if (pCell->nRowSpan > 1)
                rowSpanLeft[nColumn] = pCell->nRowSpan - 1;
            nColumn += pCell->nColSpan;
        }
        if (rowHeights[nRow] < pRow->nHeight)
            rowHeights[nRow] = pRow->nHeight;
        ++nRow;
    }

    // Pass 2: the table size; the room the table's own width / height leaves is shared out evenly.
    const short nCellPad2 = (short)(2 * pTable->byCellPadding);
    const BYTE  byBorder  = pTable->byBorder;
    short nTotalWidth  = byBorder;
    short nTotalHeight = byBorder;
    short nSumWidths = 0;
    short nSumHeights = 0;
    for (std::vector<short>::iterator it = columnWidths.begin(); it != columnWidths.end(); ++it)
    {
        nTotalWidth = (short)(nCellPad2 + *it + byBorder + nTotalWidth);
        nSumWidths = (short)(nSumWidths + *it);
    }
    for (std::vector<short>::iterator it = rowHeights.begin(); it != rowHeights.end(); ++it)
    {
        nSumHeights = (short)(nSumHeights + *it);
        nTotalHeight = (short)(nTotalHeight + nCellPad2 + *it + byBorder);
    }
    // The extra room goes to the columns / rows there are (the original divides by an empty vector's
    // zero size).
    if (pTable->nWidth - nSumWidths > 0 && !columnWidths.empty())
    {
        unsigned int nExtra = (unsigned int)(pTable->nWidth - nSumWidths) / columnWidths.size();
        for (std::vector<short>::iterator it = columnWidths.begin(); it != columnWidths.end(); ++it)
        {
            *it = (short)(*it + nExtra);
            nTotalWidth = (short)(nTotalWidth + nExtra);
        }
    }
    if (pTable->nHeight - nSumHeights > 0 && !rowHeights.empty())
    {
        unsigned int nExtra = (unsigned int)(pTable->nHeight - nSumHeights) / rowHeights.size();
        for (std::vector<short>::iterator it = rowHeights.begin(); it != rowHeights.end(); ++it)
        {
            *it = (short)(*it + nExtra);
            nTotalHeight = (short)(nTotalHeight + nExtra);
        }
    }
    pTable->nWidth = nTotalWidth;
    pTable->nHeight = nTotalHeight;

    // Pass 3: inherit the colours / alignment and place every row and cell.
    rowSpanLeft.clear();
    rowSpanLeft.resize(nColumns, 0);
    short nRowY = byBorder;
    nRow = 0;
    for (LList<__PML_TABLE::__CELL_LIST*>::Type::iterator itRow = pTable->rows.begin(); itRow != pTable->rows.end(); ++itRow)
    {
        __PML_TABLE_DATA::__TR* pRow = static_cast<__PML_TABLE_DATA::__TR*>(*itRow);
        if (!pRow->dwBackColor)
            pRow->dwBackColor = pTable->dwBackColor;
        if (!pRow->byAlign)
            pRow->byAlign = pTable->byAlign;
        if (!pRow->byVAlign)
            pRow->byVAlign = pTable->byVAlign;

        short nCellX = byBorder;
        int nColumn = 0;
        for (LList<__PML_TABLE::__CELL*>::Type::iterator itCell = pRow->cells.begin(); itCell != pRow->cells.end(); ++itCell)
        {
            __PML_TABLE_DATA::__TD* pCell = static_cast<__PML_TABLE_DATA::__TD*>(*itCell);
            if (!pCell->dwBackColor)
                pCell->dwBackColor = pRow->dwBackColor;
            if (!pCell->byAlign)
                pCell->byAlign = pRow->byAlign;
            if (!pCell->byVAlign)
                pCell->byVAlign = pRow->byVAlign;

            for (; nColumn < nColumns && rowSpanLeft[nColumn] >= 1; ++nColumn)
            {
                nCellX = (short)(nCellX + nCellPad2 + columnWidths[nColumn] + byBorder);
                --rowSpanLeft[nColumn];
            }

            short nSpanWidth = 0;
            for (int c = nColumn; c < nColumn + pCell->nColSpan; ++c)
                nSpanWidth = (short)(nSpanWidth + nCellPad2 + columnWidths[c] + byBorder);
            short nSpanHeight = 0;
            for (unsigned int r = nRow; (int)r < (int)(nRow + pCell->nRowSpan); ++r)
                nSpanHeight = (short)(nSpanHeight + nCellPad2 + rowHeights[r] + byBorder);

            pCell->nX = nCellX;
            pCell->nWidth = (short)(nSpanWidth - byBorder);
            nCellX = (short)(nCellX + nSpanWidth);
            pCell->nHeight = (short)(nSpanHeight - byBorder);
            if (pCell->nRowSpan > 1)
                rowSpanLeft[nColumn] = pCell->nRowSpan - 1;
            nColumn += pCell->nColSpan;
        }

        pRow->nY = nRowY;
        pRow->nHeight = (short)(nCellPad2 + rowHeights[nRow]);
        nRowY = (short)(nRowY + nCellPad2 + rowHeights[nRow] + byBorder);
        ++nRow;
    }

    size.cx = pTable->nWidth;
    size.cy = pTable->nHeight;
    return size;
}

// 0x9AE970
CPMLLayer::SFontStyle* CPMLLayer::PushFontStyle(DWORD dwFont, DWORD dwBackColor, DWORD dwColor, DWORD dwStyle)
{
    SFontStyle style;
    style.word0 = dwFont;
    style.word1 = dwBackColor;
    style.word2 = dwColor;
    style.word3 = dwStyle;
    m_fontStyles.push_front(style);
    return &m_fontStyles.front();
}

// 0x9AE9B0
CPMLLayer::SFontStyle* CPMLLayer::GetCurrentFontStyle()
{
    if (m_fontStyles.empty())
        return NULL;
    return &m_fontStyles.front();
}

// 0x9AE9D0
CPMLLayer::SSpacingStyle* CPMLLayer::PushSpacingStyle(DWORD dwSpacing, DWORD dwAlignWord)
{
    SSpacingStyle spacing;
    spacing.word0 = dwSpacing;
    spacing.alignWord = dwAlignWord;
    m_spacingStyles.push_front(spacing);
    return &m_spacingStyles.front();
}

// 0x9AEA10
CPMLLayer::SSpacingStyle* CPMLLayer::GetCurrentSpacingStyle()
{
    if (m_spacingStyles.empty())
        return NULL;
    return &m_spacingStyles.front();
}

// 0x9AEA30
BOOL CPMLLayer::AddResourceLookup(DWORD dwKey, SPMLResource* pResource)
{
    // Unique insert: an existing key is left unchanged.
    return m_resourceLookup.insert(std::make_pair(dwKey, pResource)).second ? TRUE : FALSE;
}

// 0x9AEA60
CPMLLayer::SPMLResource* CPMLLayer::FindResource(DWORD dwKey)
{
    LMap<DWORD, SPMLResource*>::Type::iterator it = m_resourceLookup.find(dwKey);
    if (it == m_resourceLookup.end())
        return NULL;
    return it->second;
}

// 0x9AF0F0
int CPMLLayer::AppendResourceLine(int nY, int nHeight, int nSpacing, char alignment)
{
    _PMLResList* pCurrentLine = GetCurrentResourceLine();

    _PMLResList* pLine = g_pmlResListPool.New();
    pLine->nY       = nY;
    pLine->nHeight  = nHeight;
    pLine->nSpacing = nSpacing;
    pLine->bAlignmentApplied = 0;   // a pooled record may carry a previous line's flag
    if (!pCurrentLine || alignment)
        pLine->alignment = alignment;
    else
        pLine->alignment = pCurrentLine->alignment;   // inherit the previous line's alignment

    m_lineResourceList.push_back(pLine);
    return (int)m_lineResourceList.size();
}

// 0x9AF180
void CPMLLayer::ApplyLineAlignment()
{
    SIZE size;
    GetSize(&size);
    for (LList<_PMLResList*>::Type::iterator itLine = m_lineResourceList.begin(); itLine != m_lineResourceList.end(); ++itLine)
    {
        _PMLResList* pLine = *itLine;
        if (pLine->resources.empty() || pLine->alignment == 1 || pLine->bAlignmentApplied)
            continue;

        const SPMLResource* pFirst = pLine->resources.front();
        const SPMLResource* pLast = pLine->resources.back();
        short nShift = 0;
        if (pLine->alignment == 2)
            nShift = (short)(((size.cx - (short)(pLast->nX + pLast->nWidth - pFirst->nX)) >> 1) - pFirst->nX);
        else if (pLine->alignment == 3)
            nShift = (short)(size.cx - (pLast->nX + pLast->nWidth));

        // Shifted once; a second call leaves the line alone (bAlignmentApplied above).
        for (LVector<SPMLResource*>::Type::iterator it = pLine->resources.begin(); it != pLine->resources.end(); ++it)
        {
            SPMLResource* pResource = *it;
            switch (pResource->byKind)
            {
            case 1:
                pResource->nX = (short)(pResource->nX + nShift);
                break;
            case 2:
                if (!static_cast<_PMLResImage*>(pResource)->bAbsolute)
                    pResource->nX = (short)(pResource->nX + nShift);
                break;
            case 3:
            {
                CPMLLayer* pLayer = static_cast<_PMLResLayer*>(pResource)->pLayer;
                if (pLayer->m_childFlowFlag)
                {
                    pResource->nX = (short)(pResource->nX + nShift);
                    pLayer->SetOrigin(pResource->nX, pResource->nY);
                }
                break;
            }
            case 4:
                pResource->nX = (short)(pResource->nX + nShift);
                static_cast<_PMLResTable*>(pResource)->pTable->nX =
                    (short)(static_cast<_PMLResTable*>(pResource)->pTable->nX + nShift);
                break;
            }
        }
        pLine->bAlignmentApplied = 1;
    }
}

// 0x9AF330
POINT CPMLLayer::LayoutText(const __PML_TAG_STRING* pTag, int x, int y)
{
    POINT pos = { x, y };
    if (!pTag)
        return pos;
    SFontStyle* pStyle = GetCurrentFontStyle();
    if (!pStyle)
        return pos;

    const wchar_t* pszText = pTag->m_strText.c_str();
    while (pszText)
    {
        // One wrapped line of the text per font texture.
        CGFontTexture* pFont = g_pmlFontTexturePool.New();
        pFont->SetFontHandle(g_pMainFrame->GetFontHandle(pStyle->word0));
        pFont->SetBackColor(pStyle->word1);
        pFont->SetColorSlot(CGFontTexture::SLOT_NORMAL, pStyle->word2);
        pFont->SetMaskSlot(CGFontTexture::SLOT_NORMAL, pStyle->word3);
        pFont->SelectState(0);
        pFont->SetMaxWidth(m_widthLimit - pos.x);
        pFont->SetLineSpacing(0);
        pszText = pFont->LayoutText(pszText, g_Game.m_settings.by12C);
        short nWidth = pFont->GetTextWidth();
        int nHeight = pFont->GetFontVariant();

        _PMLResText* pResource = g_pmlResTextPool.New();   // (New grows the pool, never NULL)
        pResource->pFont  = pFont;
        pResource->nX     = (short)pos.x;
        pResource->nY     = (short)pos.y;
        pResource->nWidth = nWidth;

        _PMLResList* pLine = GetCurrentResourceLine();
        pLine->resources.push_back(pResource);
        if (pLine->nHeight < nHeight)
            pLine->nHeight = nHeight;

        if (pszText)
        {
            // The rest of the text goes on a new line.
            pos.y += pLine->nSpacing + pLine->nHeight;
            pos.x = 0;
            AppendResourceLine(pos.y, 0, pLine->nSpacing, 0);
            m_measuredWidth = m_widthLimit;
        }
        else
        {
            pos.x += nWidth;
            if (m_measuredWidth < pos.x)
                m_measuredWidth = pos.x;
        }
        // (the line just filled, measured from the new position - as the original)
        int nBottom = pLine->nHeight + pLine->nSpacing + pos.y;
        if (m_measuredHeight < nBottom)
            m_measuredHeight = nBottom;
    }
    return pos;
}

// 0x9AF500
POINT CPMLLayer::LayoutImage(const __PML_TAG_IMAGE* pTag, int x, int y)
{
    POINT pos = { x, y };
    if (!pTag || pTag->m_btClosing == 1)
        return pos;
    GetCurrentFontStyle();   // (result unused)
    if (pTag->m_dwTagId != 13)
        return pos;

    _PMLResImage* pResource = g_pmlResImagePool.New();   // (New grows the pool, never NULL)

    RECT rcImage = { x, y, 0, 0 };   // {x, y, cx, cy}
    BYTE bAbsolute = 0;
    for (LMap<DWORD, DWORD>::Type::const_iterator it = pTag->m_mapAttrs.begin(); it != pTag->m_mapAttrs.end(); ++it)
    {
        switch (it->first)
        {
        case 2:  rcImage.right  = it->second; break;   // width
        case 3:  rcImage.bottom = it->second; break;   // height
        case 10: rcImage.left   = it->second; break;   // abs_pos x
        case 11: bAbsolute = 1; rcImage.top = it->second; break;   // abs_pos y
        }
    }

    CIFStatic* pImage = CreateImageResource(pTag->m_dwId + 1000, WideToLString(pTag->m_strSrc), &rcImage, pTag->m_fUV);
    if (!pImage)
    {
        g_pmlResImagePool.Delete(pResource);
        return pos;
    }
    pResource->pImage    = pImage;
    pResource->nX        = (short)rcImage.left;
    pResource->nY        = (short)rcImage.top;
    pResource->nWidth    = (short)rcImage.right;
    pResource->bAbsolute = bAbsolute;

    _PMLResList* pLine = GetCurrentResourceLine();
    pLine->resources.push_back(pResource);
    if (!bAbsolute)
    {
        if (rcImage.bottom > pLine->nHeight)
            pLine->nHeight = rcImage.bottom;
        pos.x = rcImage.right + x;
        if (m_measuredWidth < pos.x)
            m_measuredWidth = pos.x;
        int nBottom = y + pLine->nHeight + pLine->nSpacing;
        if (m_measuredHeight < nBottom)
            m_measuredHeight = nBottom;
    }

    // set_id: the image can anchor a <layer target_id=>.
    LMap<DWORD, DWORD>::Type::const_iterator itSetId = pTag->m_mapAttrs.find(5);
    if (itSetId != pTag->m_mapAttrs.end())
        AddResourceLookup(itSetId->second, pLine->resources.back());
    return pos;
}

// 0x9AF810
void CPMLLayer::AttachChildLayer(CPMLLayer* pChild)
{
    SIZE size;
    pChild->GetSize(&size);
    if (pChild->m_childFlowFlag)
    {
        _PMLResLayer* pResource = g_pmlResLayerPool.New();   // (New grows the pool, never NULL)
        pResource->nX     = (short)pChild->m_originX;
        pResource->nY     = (short)pChild->m_originY;
        pResource->nWidth = (short)size.cx;
        pResource->pLayer = pChild;
        GetCurrentResourceLine()->resources.push_back(pResource);
    }
    else
    {
        m_separateChildList.push_back(pChild);
    }
}

// 0x9AF8D0
void CPMLLayer::FinalizeLayout()
{
    if (m_widthLimit == 0x7FFFFFFF)
        m_widthLimit = m_measuredWidth;
    bool bSubtractLastSpacing = (m_layoutMode == 3);
    m_finalHeight = m_measuredHeight;
    if (bSubtractLastSpacing)
        m_finalHeight -= GetCurrentResourceLine()->nSpacing;   // the last line's spacing
    ApplyLineAlignment();
}

// 0x9AF910
void CPMLLayer::PopFontStyle()
{
    // The original returns an uninitialized value on the empty-stack path; no caller uses it.
    if (!m_fontStyles.empty())
        m_fontStyles.pop_front();
}

// 0x9AF940
void CPMLLayer::PopSpacingStyle()
{
    if (!m_spacingStyles.empty())
        m_spacingStyles.pop_front();
}

// 0x9AFAE0
POINT CPMLLayer::LayoutLayerTag(PMLTagIterator* pTag, int x, int y)
{
    POINT pos = { x, y };
    __PML_TAG_BASIC* pBasic = **pTag;
    if (pBasic->m_btType != 2)
        return pos;
    __PML_TAG_COMMAND* pCommand = CommandAt(pTag);
    if (pCommand->m_btKind != 2)
        return pos;
    __PML_TAG_LAYER* pLayerTag = static_cast<__PML_TAG_LAYER*>(pCommand);
    if (pLayerTag->m_btClosing == 1 || pLayerTag->m_dwTagId != 14)
        return pos;

    SPMLResource* pAnchor = NULL;
    BYTE bLikeText = 0;
    for (LMap<DWORD, DWORD>::Type::const_iterator it = pLayerTag->m_mapAttrs.begin(); it != pLayerTag->m_mapAttrs.end(); ++it)
    {
        if (it->first == 6)            // target_id: placed on a set_id resource
            pAnchor = FindResource(it->second);
        else if (it->first == 24)      // like_text: flows like text on a new line
            bLikeText = it->second != 0;
    }

    if (x > 0 && bLikeText)
    {
        _PMLResList* pLine = GetCurrentResourceLine();
        pos.x = 0;
        pos.y = y + pLine->nSpacing + pLine->nHeight;
        AppendResourceLine(pos.y, 0, pLine->nSpacing, 0);
    }

    int* pArea = pLayerTag->m_rcArea;   // {x, y, cx, cy}
    if (pAnchor)
    {
        pArea[0] = m_originX + pAnchor->nX;
        pArea[1] = m_originY + pAnchor->nY;
        if (pAnchor->byKind == 2)
        {
            SIZE size;
            static_cast<_PMLResImage*>(pAnchor)->pImage->GetSize(&size);
            pArea[2] = size.cx;
            pArea[3] = size.cy;
        }
        bLikeText = 0;
    }
    else
    {
        if (bLikeText)
        {
            pArea[0] = pos.x;
            pArea[1] = pos.y;
        }
        pArea[0] += m_originX;
        pArea[1] += m_originY;
    }

    CPMLLayer* pChild = CreateChildLayer(2, reinterpret_cast<RECT*>(pArea), pTag, bLikeText);
    if (!pChild)
        return pos;
    AttachChildLayer(pChild);
    if (pChild->m_childFlowFlag)
    {
        // A flowing layer ends the line it sits on.
        SIZE size;
        pChild->GetSize(&size);
        _PMLResList* pLine = GetCurrentResourceLine();
        if (size.cy > pLine->nHeight)
            pLine->nHeight = size.cy;
        int nBottom = pLine->nHeight + pos.y + pLine->nSpacing;
        if (m_measuredHeight < nBottom)
            m_measuredHeight = nBottom;
        pos.x = 0;
        pos.y += pLine->nSpacing + size.cy;
        AppendResourceLine(pos.y, 0, pLine->nSpacing, 0);
    }
    return pos;
}

// 0x9AFF60
void CPMLLayer::ClearResources()
{
    for (LList<_PMLResList*>::Type::iterator itLine = m_lineResourceList.begin(); itLine != m_lineResourceList.end(); ++itLine)
    {
        _PMLResList* pLine = *itLine;
        for (LVector<SPMLResource*>::Type::iterator it = pLine->resources.begin(); it != pLine->resources.end(); ++it)
        {
            SPMLResource* pResource = *it;
            switch (pResource->byKind)
            {
            case 1:
                g_pmlFontTexturePool.Delete(static_cast<_PMLResText*>(pResource)->pFont);
                g_pmlResTextPool.Delete(static_cast<_PMLResText*>(pResource));
                break;
            case 2:
                CGWnd::ScheduleWindowDelete(static_cast<_PMLResImage*>(pResource)->pImage);
                g_pmlResImagePool.Delete(static_cast<_PMLResImage*>(pResource));
                break;
            case 3:
                g_pmlLayerPool.Delete(static_cast<_PMLResLayer*>(pResource)->pLayer);
                g_pmlResLayerPool.Delete(static_cast<_PMLResLayer*>(pResource));
                break;
            case 4:
                g_pmlTablePool.Delete(static_cast<_PMLResTable*>(pResource)->pTable);
                g_pmlResTablePool.Delete(static_cast<_PMLResTable*>(pResource));
                break;
            // (Only these four kinds are ever created, so no other record can be dropped here.)
            }
        }
        pLine->resources.clear();
        g_pmlResListPool.Delete(pLine);
    }
    m_lineResourceList.clear();
}

// 0x9B05D0
POINT CPMLLayer::LayoutClosingTag(const __PML_TAG_COMMAND* pTag, int x, int y)
{
    POINT pos = { x, y };
    if (!pTag)
        return pos;

    switch (pTag->m_dwTagId)
    {
    case 2:     // </sml2>
    case 11:    // </tr>
    case 12:    // </td>
        break;
    case 4:     // </p>: a new line in the outer paragraph style
    {
        _PMLResList* pLine = GetCurrentResourceLine();
        pos.x = 0;
        pos.y += pLine->nHeight + pLine->nSpacing;
        PopSpacingStyle();
        SSpacingStyle* pSpacing = GetCurrentSpacingStyle();
        if (pSpacing)
            AppendResourceLine(pos.y, 0, pSpacing->word0, (char)pSpacing->alignWord);
        break;
    }
    case 5:     // </center>
    case 6:     // </left>
    case 7:     // </right>
    {
        _PMLResList* pLine = GetCurrentResourceLine();
        pos.y += pLine->nHeight + pLine->nSpacing;
        pos.x = 0;
        PopSpacingStyle();
        SSpacingStyle* pSpacing = GetCurrentSpacingStyle();
        // Not in the original (fix): checked for NULL like the </p> branch (the original dereferenced it here).
        if (pSpacing)
            AppendResourceLine(pos.y, 0, pSpacing->word0, (char)pSpacing->alignWord);
        break;
    }
    case 8:     // </font>
    case 9:     // </strong>
        PopFontStyle();
        break;
    case 10:    // </table>: lay the table out and put it on its own line
    {
        if (!m_pTableData)
            return pos;
        _PMLResList* pLine = GetCurrentResourceLine();
        m_buildingTable = 0;
        SIZE size = ComputeTableLayout(m_pTableData->dwId);

        _PMLResTable* pResource = g_pmlResTablePool.New();   // (New grows the pool, never NULL)
        pResource->nX     = (short)pos.x;
        pResource->nY     = (short)pos.y;
        pResource->nWidth = (short)size.cx;
        __PML_TABLE* pTable = g_pmlTablePool.New();
        pResource->pTable = pTable;
        pTable->CopyFrom(m_pTableData);
        pLine->resources.push_back(pResource);
        g_pmlTableDataPool.Delete(m_pTableData);

        pos.x += size.cx;
        m_pTableData = NULL;
        if (m_measuredWidth < pos.x)
            m_measuredWidth = pos.x;
        if (m_measuredHeight < size.cy + pos.y)
            m_measuredHeight = size.cy + pos.y;
        pos.y += pLine->nSpacing + size.cy;
        pos.x = 0;
        AppendResourceLine(pos.y, 0, pLine->nSpacing, 0);
        break;
    }
    default:
        return pos;
    }

    if (m_measuredHeight < pos.y)
        m_measuredHeight = pos.y;
    return pos;
}

// 0x9B07B0
bool CPMLLayer::BeginTable(const __PML_TAG_COMMAND* pTag, int* pX, int* pY)
{
    if (*pX > 0)
    {
        // A table starts on its own line.
        _PMLResList* pLine = GetCurrentResourceLine();
        *pX = 0;
        *pY += pLine->nSpacing + pLine->nHeight;
        AppendResourceLine(*pY, 0, pLine->nSpacing, 0);
    }
    if (m_pTableData)
        g_pmlTableDataPool.Delete(m_pTableData);

    m_pTableData = g_pmlTableDataPool.New();   // (New grows the pool, never NULL)
    m_pTableData->nX = (short)*pX;
    m_pTableData->nY = (short)*pY;
    m_pTableData->dwId = pTag->m_dwId;
    for (LMap<DWORD, DWORD>::Type::const_iterator it = pTag->m_mapAttrs.begin(); it != pTag->m_mapAttrs.end(); ++it)
    {
        switch (it->first)
        {
        case 2:  m_pTableData->nWidth        = (short)it->second; break;
        case 3:  m_pTableData->nHeight       = (short)it->second; break;
        case 4:  m_pTableData->dwBackColor   = it->second;        break;
        case 16: m_pTableData->byBorder      = (BYTE)it->second;  break;
        case 17: m_pTableData->dwBorderColor = it->second;        break;
        case 18: m_pTableData->byCellPadding = (BYTE)it->second;  break;
        case 7:  m_pTableData->byAlign       = (BYTE)it->second;  break;
        case 8:  m_pTableData->byVAlign      = (BYTE)it->second;  break;
        }
    }
    return true;
}

// 0x9B0BD0
POINT CPMLLayer::LayoutOpeningTag(PMLTagIterator* pTag, int x, int y)
{
    POINT pos = { x, y };
    __PML_TAG_COMMAND* pCommand = CommandAt(pTag);
    if (!pCommand)
        return pos;
    if (pCommand->m_btClosing == 1)
        return LayoutClosingTag(pCommand, x, y);

    SFontStyle* pFont = GetCurrentFontStyle();
    switch (pCommand->m_dwTagId)
    {
    case 2:     // <sml2>
        break;
    case 3:     // <br>
    {
        _PMLResList* pLine = GetCurrentResourceLine();
        pos.y = y + pLine->nSpacing + pLine->nHeight;
        pos.x = 0;
        AppendResourceLine(pos.y, 0, pLine->nSpacing, 0);
        break;
    }
    case 4:     // <p line_margin= align= abs_pos=>
    {
        SSpacingStyle spacing = *GetCurrentSpacingStyle();
        BYTE bAbsolute = 0;
        int nAbsX = 0;
        int nAbsY = 0;
        for (LMap<DWORD, DWORD>::Type::const_iterator it = pCommand->m_mapAttrs.begin(); it != pCommand->m_mapAttrs.end(); ++it)
        {
            if (it->first == 12)
                spacing.word0 = it->second;
            else if (it->first == 7)
                spacing.alignWord = (spacing.alignWord & ~0xFF) | (BYTE)it->second;
            else if (it->first == 10)
                nAbsX = it->second;
            else if (it->first == 11)
            {
                bAbsolute = 1;
                nAbsY = it->second;
            }
        }
        PushSpacingStyle(spacing.word0, spacing.alignWord);
        if (bAbsolute)
        {
            // The paragraph is a separate layer at abs_pos.
            RECT rcArea = { nAbsX, nAbsY, 0, 0 };
            CPMLLayer* pChild = CreateChildLayer(2, &rcArea, pTag, 0);
            if (pChild)
            {
                AttachChildLayer(pChild);
                PopSpacingStyle();
            }
        }
        else
        {
            _PMLResList* pLine = GetCurrentResourceLine();
            if (x > 0)
            {
                pos.y = y + pLine->nHeight + pLine->nSpacing;
                pos.x = 0;
            }
            AppendResourceLine(pos.y, 0, spacing.word0, (char)spacing.alignWord);
        }
        break;
    }
    case 5:     // <center>
    case 6:     // <left>
    case 7:     // <right>
    {
        BYTE byAlign = pCommand->m_dwTagId == 5 ? 2 : pCommand->m_dwTagId == 7 ? 3 : 1;
        SSpacingStyle* pSpacing = GetCurrentSpacingStyle();
        DWORD dwSpacing = pSpacing->word0;
        DWORD dwAlignWord = (pSpacing->alignWord & ~0xFF) | byAlign;
        PushSpacingStyle(dwSpacing, dwAlignWord);
        _PMLResList* pLine = GetCurrentResourceLine();
        if (x <= 0)
        {
            pLine->alignment = byAlign;   // the line just started takes the alignment
        }
        else
        {
            pos.y = y + pLine->nHeight + pLine->nSpacing;
            pos.x = 0;
            AppendResourceLine(pos.y, 0, dwSpacing, byAlign);
        }
        break;
    }
    case 8:     // <font index= color= style= bgcolor= abs_pos=>
    {
        SFontStyle style = *pFont;
        BYTE bAbsolute = 0;
        int nAbsX = 0;
        int nAbsY = 0;
        for (LMap<DWORD, DWORD>::Type::const_iterator it = pCommand->m_mapAttrs.begin(); it != pCommand->m_mapAttrs.end(); ++it)
        {
            switch (it->first)
            {
            case 13: style.word0 = it->second; break;
            case 14: style.word2 = it->second; break;
            case 15: style.word3 = it->second; break;
            case 4:  style.word1 = it->second; break;
            case 10: nAbsX = it->second; break;
            case 11: bAbsolute = 1; nAbsY = it->second; break;
            }
        }
        PushFontStyle(style.word0, style.word1, style.word2, style.word3);
        if (bAbsolute)
        {
            RECT rcArea = { nAbsX, nAbsY, 0, 0 };
            CPMLLayer* pChild = CreateChildLayer(2, &rcArea, pTag, 0);
            if (pChild)
            {
                AttachChildLayer(pChild);
                PopFontStyle();
            }
        }
        break;
    }
    case 9:     // <strong>: the current style in bold
        PushFontStyle(pFont->word0, pFont->word1, pFont->word2, 2);
        break;
    case 10:    // <table>
    {
        int nX = x;
        int nY = y;
        if (BeginTable(pCommand, &nX, &nY))
        {
            m_buildingTable = 1;
            pos.x = nX;
            pos.y = nY;
        }
        break;
    }
    case 11:    // <tr>
        AddTableRow(pCommand);
        break;
    case 12:    // <td>
        AddTableCell(pCommand, pTag);
        break;
    default:
        return pos;
    }

    if (m_measuredHeight < pos.y)
        m_measuredHeight = pos.y;
    return pos;
}

// 0x9B1280
BOOL CPMLLayer::Layout(CIFWnd* pOwner, RECT* pArea, SFontStyle* pText, SSpacingStyle* pParagraph,
                       __PML_DATA_OUTPUT* pDocument, PMLTagIterator* pTag, BYTE bFlow)
{
    if (!pOwner)
        return FALSE;
    if (*pTag == pDocument->m_listTags.end())
        return FALSE;

    m_pOwner = pOwner;
    m_pDocument = pDocument;
    m_dwStartTagId = (**pTag)->m_dwId;
    m_childFlowFlag = bFlow;
    m_layoutMode = ClassifyLayoutTagBlock(CommandAt(pTag));
    if (!m_layoutMode)
        return FALSE;
    ++*pTag;

    m_originX     = pArea->left;
    m_originY     = pArea->top;
    m_widthLimit  = pArea->right;
    m_finalHeight = pArea->bottom;
    if (!m_widthLimit)
        m_widthLimit = 0x7FFFFFFF;

    POINT pos = { 0, 0 };
    m_measuredWidth = 0;
    m_measuredHeight = 0;
    ClearResources();
    if (!m_separateChildList.empty())
        ClearSeparateLayers();
    if (!m_keyedChildLayers.empty())
        ClearKeyedLayers();
    PushFontStyle(pText->word0, pText->word1, pText->word2, pText->word3);
    PushSpacingStyle(pParagraph->word0, pParagraph->alignWord);
    AppendResourceLine(0, 0, pParagraph->word0, (char)pParagraph->alignWord);

    // Lay the tags out up to the one closing the start tag (attribute 1 = the id of the tag it closes).
    bool bClosed = false;
    while (*pTag != pDocument->m_listTags.end())
    {
        __PML_TAG_BASIC* pBasic = **pTag;
        if (pBasic->m_btType == 1)
        {
            pos = LayoutText(static_cast<__PML_TAG_STRING*>(pBasic), pos.x, pos.y);
        }
        else
        {
            if (pBasic->m_btType != 2)
                return FALSE;
            __PML_TAG_COMMAND* pCommand = static_cast<__PML_TAG_COMMAND*>(pBasic);
            switch (pCommand->m_btKind)
            {
            case 0: pos = LayoutOpeningTag(pTag, pos.x, pos.y);                                   break;
            case 1: pos = LayoutImage(static_cast<__PML_TAG_IMAGE*>(pCommand), pos.x, pos.y);     break;
            case 2: pos = LayoutLayerTag(pTag, pos.x, pos.y);                                     break;
            }
            if (pCommand->m_btClosing == 1 && pCommand->m_mapAttrs.find(1)->second == m_dwStartTagId)
            {
                bClosed = true;
                break;
            }
        }
        ++*pTag;
    }
    if (bClosed)
        FinalizeLayout();

    m_fontStyles.clear();      // 0x9A8560
    m_spacingStyles.clear();   // 0x9A8570
    m_resourceLookup.clear();
    return TRUE;
}

// 0x9B1570
CPMLLayer* CPMLLayer::CreateChildLayer(BYTE nMode, RECT* pArea, PMLTagIterator* pTag, BYTE bFlow)
{
    CPMLLayer* pChild = g_pmlLayerPool.New();
    if (!pChild->Layout(m_pOwner, pArea, GetCurrentFontStyle(), GetCurrentSpacingStyle(), m_pDocument, pTag, bFlow))
    {
        g_pmlLayerPool.Delete(pChild);
        return NULL;
    }
    if (nMode == 3)
        m_keyedChildLayers.insert(std::make_pair((**pTag)->m_dwId, pChild));   // under its closing tag
    return pChild;
}

// 0x9B1620
void CPMLLayer::AddTableCell(const __PML_TAG_COMMAND* pCell, PMLTagIterator* pTag)
{
    if (!m_pTableData)
        return;
    m_pTableData->rows.back();   // a <td> needs a <tr> (the checked iterator fails on an empty list)

    __PML_TABLE_DATA::__TD* pData = g_pmlTableCellPool.New();   // (New grows the pool, never NULL)
    pData->dwId = pCell->m_dwId;
    for (LMap<DWORD, DWORD>::Type::const_iterator it = pCell->m_mapAttrs.begin(); it != pCell->m_mapAttrs.end(); ++it)
    {
        switch (it->first)
        {
        case 2:  pData->nWidth      = (short)it->second; break;
        case 3:  pData->nHeight     = (short)it->second; break;
        case 4:  pData->dwBackColor = it->second;        break;
        // A span of 0 is taken as 1 (the original keeps it, and ComputeTableLayout divides by it).
        case 19: pData->nColSpan    = it->second ? (short)it->second : 1; break;
        case 20: pData->nRowSpan    = it->second ? (short)it->second : 1; break;
        case 7:  pData->byAlign     = (BYTE)it->second;  break;
        case 8:  pData->byVAlign    = (BYTE)it->second;  break;
        }
    }

    // The cell's content is a keyed child layer; the cell grows to it.
    RECT rcArea = { 0, 0, 0, 0 };
    pData->pContent = CreateChildLayer(3, &rcArea, pTag, 0);
    if (pData->pContent)
    {
        SIZE size;
        pData->pContent->GetSize(&size);
        if (pData->nWidth < size.cx)
            pData->nWidth = (short)size.cx;
        if (pData->nHeight < size.cy)
            pData->nHeight = (short)size.cy;
    }
    // (re-read: the content may have added rows of a nested table to its own layer only, never to ours)
    m_pTableData->rows.back()->cells.push_back(pData);
}

// 0x9ACD80
BYTE CPMLLayer::ClassifyLayoutTagBlock(const __PML_TAG_COMMAND* pTag)
{
    switch (pTag->m_dwTagId)
    {
    case 2:     // sml2
        return 1;
    case 14:    // layer
        return 2;
    case 12:    // td
        return 3;
    }
    return pTag->m_mapAttrs.find(11) == pTag->m_mapAttrs.end() ? 0 : 2;
}
