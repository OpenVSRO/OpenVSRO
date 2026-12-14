#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "BSLib/PoolStl.h"          // LList / LMap / LVector : the client's pooled (allocator_nonthread) std::
#include "EngineCommon/MemPool.h"   // CMemPool

struct __PML_TAG_BASIC;
struct __PML_TAG_STRING;
struct __PML_TAG_COMMAND;
struct __PML_TAG_IMAGE;
struct __PML_DATA_OUTPUT;
class CIFWnd;
class CIFStatic;
class CGFontTexture;

// CPMLLayer (RTTI .?AVCPMLLayer@@, vftable 0xDE183C, PMLLayer.cpp). A PML (markup) layout layer: root class,
// no base. It lays the tags of a __PML_DATA_OUTPUT out into lines of resources (text runs, images, child
// layers, tables) and draws them inside its owner window. Exactly ONE virtual - the scalar deleting
// destructor in slot 0 (0x9B1260) generated from the virtual ~CPMLLayer (0x9B0A50). The layers come from
// the pool g_pmlLayerPool (0xEEEFB8, element 0x7C = sizeof).
//
// All the nested types below are named by the RTTI of their CMemPool<..> pools (PMLLayer.cpp, tags
// "PML007".."PML018", 100 per block). None has a vtable; the pool's Delete runs their destructor.
class CPMLLayer
{
public:
    // 16-byte text style: the value of each font-style stack node. Pushed by <font> / <strong>.
    struct SFontStyle
    {
        // 0x9A61D0: Reset. (CIFPML::RebuildLayout fills it from its text board: the font height, the back
        // colour, the text colour and the style word of its CGFontTexture.)
        SFontStyle() { Reset(); }
        // 0x9A5250: {0, 0, 0xFFFFFFFF, 0}. Returns 0.
        int Reset() { word0 = 0; word1 = 0; word2 = 0xFFFFFFFF; word3 = 0; return 0; }

        DWORD word0;   // +0x00 the font (CGFXMainFrame::GetFontHandle index; <font index=>)
        DWORD word1;   // +0x04 the colour of the box behind the text (<font bgcolor=>)
        DWORD word2;   // +0x08 the text colour (<font color=>)
        DWORD word3;   // +0x0C the style bits (<font style=>; <strong> = 2 bold)
    };

    // 8-byte paragraph style: the value of each spacing stack node. Pushed by <p> / <left|center|right>.
    struct SSpacingStyle
    {
        // 0x9A61C0: Reset.
        SSpacingStyle() { Reset(); }
        // 0x9A5240: the spacing 0 and the alignment byte 0 (the original leaves the other three bytes of
        // alignWord alone).
        void Reset() { word0 = 0; alignWord = 0; }

        DWORD word0;     // +0x00 the line spacing (<p line_margin=>)
        DWORD alignWord; // +0x04 low byte = the line alignment (1 left, 2 center, 3 right; <p align=>)
    };

    // The common head of the four resource records a line holds (name ours: the pools only name the four
    // records). byKind: 1 _PMLResText, 2 _PMLResImage, 3 _PMLResLayer, 4 _PMLResTable.
    struct SPMLResource
    {
        BYTE  byKind;    // +0x00
        BYTE  byPad01;   // +0x01
        short nX;        // +0x02 x in the layer
        short nY;        // +0x04 y in the layer
        short nWidth;    // +0x06
    };

    // CPMLLayer::_PMLResText: a laid-out text run (pool "PML015" 0xEEF2D0).
    struct _PMLResText : SPMLResource
    {
        _PMLResText() : pFont(0) { byKind = 1; nX = 0; nY = 0; nWidth = 0; }
        CGFontTexture* pFont;   // +0x08 the run's glyphs (pool "PML008" 0xEEF068)
    };

    // CPMLLayer::_PMLResImage: an <img> (pool "PML016" 0xEEF328).
    struct _PMLResImage : SPMLResource
    {
        _PMLResImage() : bAbsolute(1), pImage(0) { byKind = 2; nX = 0; nY = 0; nWidth = 0; }
        BYTE       bAbsolute;   // +0x08 abs_pos: placed at nX/nY, outside the line flow
        BYTE       byPad09[3];  // +0x09
        CIFStatic* pImage;      // +0x0C the image window (a CIFStatic child of the owner)
    };

    // CPMLLayer::_PMLResLayer: a child layer in the line flow (pool "PML017" 0xEEF380).
    struct _PMLResLayer : SPMLResource
    {
        _PMLResLayer() : pLayer(0) { byKind = 3; nX = 0; nY = 0; nWidth = 0; }
        CPMLLayer* pLayer;   // +0x08
    };

    struct __PML_TABLE;
    struct __PML_TABLE_DATA;

    // CPMLLayer::_PMLResTable: a finished table (pool "PML018" 0xEEF3D8).
    struct _PMLResTable : SPMLResource
    {
        _PMLResTable() : pTable(0) { byKind = 4; nX = 0; nY = 0; nWidth = 0; }
        __PML_TABLE* pTable;   // +0x08 (pool "PML012")
    };

    // CPMLLayer::_PMLResList: one layout line (pool "PML007" 0xEEF010; New 0x9AEBA0 zeroes the scalars).
    struct _PMLResList
    {
        _PMLResList() : nY(0), nHeight(0), nSpacing(0), alignment(0) {}

        int                            nY;          // +0x00 the line's top in the layer
        int                            nHeight;     // +0x04 the tallest resource of the line
        int                            nSpacing;    // +0x08 the space below the line
        char                           alignment;   // +0x0C 1 left, 2 center, 3 right (0 = inherit)
        LVector<SPMLResource*>::Type   resources;   // +0x10 the line's resources, left to right (owned)
    };

    // CPMLLayer::__PML_TABLE: a laid-out table, kept by a _PMLResTable (pool "PML012" 0xEEF1C8).
    struct __PML_TABLE
    {
        // CPMLLayer::__PML_TABLE::__CELL: a laid-out cell (pool "PML014" 0xEEF278).
        struct __CELL
        {
            // 0x9A5270
            __CELL();

            DWORD      dwId;          // +0x00 the <td> tag id
            short      nX;            // +0x04 x in the table
            short      nWidth;        // +0x06
            short      nHeight;       // +0x08
            BYTE       byAlign;       // +0x0A 1 left, 2 center, 3 right (0 = the row's)
            BYTE       byVAlign;      // +0x0B 1 top, 2 middle, 3 bottom (0 = the row's)
            DWORD      dwBackColor;   // +0x0C 0 = the row's
            CPMLLayer* pContent;      // +0x10 the cell's content layer (owned by the parent's keyed layers)
        };

        // CPMLLayer::__PML_TABLE::__CELL_LIST: a laid-out row (pool "PML013" 0xEEF220).
        struct __CELL_LIST
        {
            // 0x9A9170
            __CELL_LIST();
            // 0x9AC950: the cells back to their pool.
            ~__CELL_LIST();

            short                    nY;       // +0x00 y in the table
            short                    nHeight;  // +0x02
            LList<__CELL*>::Type     cells;    // +0x04 (owned)
        };

        // 0x9A9130
        __PML_TABLE();
        // 0x9AEDE0: the rows back to their pool.
        ~__PML_TABLE();

        // 0x9AC630: copy the finished table data (its geometry and every row and cell) into this table,
        // in place of its rows.
        void CopyFrom(const __PML_TABLE_DATA* pData);

        DWORD                        dwId;           // +0x00 the <table> tag id (its SPMLTableInfo key)
        short                        nX;             // +0x04 x in the layer
        short                        nY;             // +0x06
        short                        nWidth;         // +0x08 <table width=>, then the laid-out width
        short                        nHeight;        // +0x0A <table height=>, then the laid-out height
        BYTE                         byCellPadding;  // +0x0C <table cellpadding=>
        BYTE                         byBorder;       // +0x0D <table border=>: the border thickness
        WORD                         wPad0E;         // +0x0E
        DWORD                        dwBorderColor;  // +0x10 <table bordercolor=>
        LList<__CELL_LIST*>::Type    rows;           // +0x14 (owned; __TR in a __PML_TABLE_DATA)
    };

    // CPMLLayer::__PML_TABLE_DATA: the table being parsed, m_pTableData (pool "PML009" 0xEEF0C0). It has
    // the __PML_TABLE layout plus the defaults its rows and cells inherit.
    struct __PML_TABLE_DATA : __PML_TABLE
    {
        // CPMLLayer::__PML_TABLE_DATA::__TD: a parsed <td> (pool "PML011" 0xEEF170).
        struct __TD : __PML_TABLE::__CELL
        {
            // 0x9A52A0: spans 1.
            __TD();

            short nColSpan;   // +0x14 <td colspan=>
            short nRowSpan;   // +0x16 <td rowspan=>
        };

        // CPMLLayer::__PML_TABLE_DATA::__TR: a parsed <tr> (pool "PML010" 0xEEF118); its cells are __TD.
        struct __TR : __PML_TABLE::__CELL_LIST
        {
            // 0x9ACAD0
            __TR();
            // 0x9ACAF0: the __TD cells back to their pool.
            ~__TR();

            BYTE  byAlign;       // +0x10 the cells' default alignment (0 = the table's)
            BYTE  byVAlign;      // +0x11
            WORD  wPad12;        // +0x12
            DWORD dwBackColor;   // +0x14 <tr bgcolor=> (0 = the table's)
        };

        // 0x9AEF60
        __PML_TABLE_DATA();
        // 0x9AEF80: the __TR rows back to their pool.
        ~__PML_TABLE_DATA();

        BYTE  byAlign;       // +0x20 <table align=>
        BYTE  byVAlign;      // +0x21 <table valign=>
        WORD  wPad22;        // +0x22
        DWORD dwBackColor;   // +0x24 <table bgcolor=>
    };

public:
    // 0x9B1150: construct an empty layer (installs the vftable, zeroes the scalars). The six std::
    // container members self-construct empty (each creates its own sentinel/header).
    CPMLLayer();
    // 0x9B0A50 (scalar deleting destructor 0x9B1260, vtable slot 0): drop the owned child layers and the
    // resources, then the std:: members free their own nodes.
    virtual ~CPMLLayer();

    // 0x9A52C0 (body shared with __PML_TABLE_DATA::__TD): the layer's origin. Returns x.
    int   SetOrigin(int x, int y) { m_originX = x; m_originY = y; return x; }
    // 0x9A52E0: {origin x, origin y, width, height}.
    RECT* GetRectangle(RECT* pOut) const
    {
        pOut->left = m_originX; pOut->top = m_originY; pOut->right = m_widthLimit; pOut->bottom = m_finalHeight;
        return pOut;
    }
    // 0x9A5300 (body shared with __PML_TABLE_DATA::__TD): {width, height}.
    SIZE* GetSize(SIZE* pOut) const { pOut->cx = m_widthLimit; pOut->cy = m_finalHeight; return pOut; }

    // 0x9A9280: an image window of the owner with the id nId and the texture strTexture at *pRect ({x, y,
    // cx, cy}; a zero cx / cy becomes the texture's size), its UV corners from pUV (NULL: the full quad).
    // NULL when the window or its texture cannot be made.
    CIFStatic* CreateImageResource(int nId, const LString& strTexture, RECT* pRect, const float* pUV);
    // 0x9ACC60: delete the separately drawn child layers.
    void  ClearSeparateLayers();
    // 0x9ACE00: delete the keyed child layers (the table cell contents).
    void  ClearKeyedLayers();
    // 0x9ADA40: draw every line's resources inside the owner's rectangle scrolled up by nScrollY, then the
    // separate child layers.
    void  Draw(int nScrollY);
    // 0x9ADC90: draw a table (borders, cell backgrounds, the aligned cell contents). The base point is
    // recomputed from the owner; nBaseX / nBaseY are passed but not used.
    void  DrawTable(const __PML_TABLE* pTable, int nScrollY, int nBaseX, int nBaseY);
    // 0x9ADF00: current (back) line, NULL when there is none.
    _PMLResList* GetCurrentResourceLine();
    // 0x9ADF20: a <tr>: a new row of the table being built.
    void  AddTableRow(const __PML_TAG_COMMAND* pTag);
    // 0x9AE050: lay the table being built out (column widths, row heights, spans, inherited colours and
    // alignment, every cell's place). Returns its size.
    SIZE  ComputeTableLayout(DWORD dwTableId);
    // 0x9AE970: push a text style (the front is the current one); returns the stored record.
    SFontStyle* PushFontStyle(DWORD dwFont, DWORD dwBackColor, DWORD dwColor, DWORD dwStyle);
    // 0x9AE9B0: the current text style, NULL when the stack is empty.
    SFontStyle* GetCurrentFontStyle();
    // 0x9AE9D0: push a paragraph style; returns the stored record.
    SSpacingStyle* PushSpacingStyle(DWORD dwSpacing, DWORD dwAlignWord);
    // 0x9AEA10: the current paragraph style, NULL when the stack is empty.
    SSpacingStyle* GetCurrentSpacingStyle();
    // 0x9AEA30: remember a resource under a set_id (first one wins). TRUE when it was added.
    BOOL  AddResourceLookup(DWORD dwKey, SPMLResource* pResource);
    // 0x9AEA60: the resource remembered under a set_id, NULL when there is none.
    SPMLResource* FindResource(DWORD dwKey);
    // 0x9AF0F0: start a new line at nY (inheriting the previous line's alignment when none is given).
    // Returns the line count.
    int   AppendResourceLine(int nY, int nHeight, int nSpacing, char alignment);
    // 0x9AF180: shift every centered / right aligned line's resources by its alignment.
    void  ApplyLineAlignment();
    // 0x9AF330: lay a text run out from (x, y), wrapped at the width limit. Returns the next position.
    POINT LayoutText(const __PML_TAG_STRING* pTag, int x, int y);
    // 0x9AF500: an <img> at (x, y). Returns the next position.
    POINT LayoutImage(const __PML_TAG_IMAGE* pTag, int x, int y);
    // 0x9AF810: a laid-out child layer into the current line (flowing) or the separate list.
    void  AttachChildLayer(CPMLLayer* pChild);
    // 0x9AF8D0: finalize width/height from the measured extents (layout mode 3 subtracts the last line
    // spacing), then apply line alignment.
    void  FinalizeLayout();
    // 0x9AF910: pop the current text style (nothing on an empty stack).
    void  PopFontStyle();
    // 0x9AF940: pop the current paragraph style (nothing on an empty stack).
    void  PopSpacingStyle();
    // 0x9AFAE0: a <layer> tag at **pTag: a child layer in its area (or anchored to a set_id resource).
    POINT LayoutLayerTag(LList<__PML_TAG_BASIC*>::Type::iterator* pTag, int x, int y);
    // 0x9AFF60: delete every line with its resources.
    void  ClearResources();
    // 0x9B05D0: a closing command tag (</p>, </font>, </table> ...). Returns the next position.
    POINT LayoutClosingTag(const __PML_TAG_COMMAND* pTag, int x, int y);
    // 0x9B07B0: a <table>: a new table being built at (*pX, *pY) (on a new line). TRUE.
    bool  BeginTable(const __PML_TAG_COMMAND* pTag, int* pX, int* pY);
    // 0x9B0BD0: an opening command tag at **pTag. Returns the next position.
    POINT LayoutOpeningTag(LList<__PML_TAG_BASIC*>::Type::iterator* pTag, int x, int y);
    // 0x9B1280: lay out the tags from *pTag of pDocument in pArea ({x, y, cx, cy}; cx 0 = no limit) for
    // pOwner with the base text style pText and paragraph style pParagraph, up to the tag closing the
    // first one. bFlow: the layer flows in its parent's line. FALSE when there is nothing to lay out.
    // *pTag is left on the closing tag.
    BOOL  Layout(CIFWnd* pOwner, RECT* pArea, SFontStyle* pText, SSpacingStyle* pParagraph,
                 __PML_DATA_OUTPUT* pDocument, LList<__PML_TAG_BASIC*>::Type::iterator* pTag, BYTE bFlow);
    // 0x9B1570: a child layer laid out from *pTag in pArea; nMode 3 keeps it under its closing tag id in
    // m_keyedChildLayers. NULL when it lays nothing out.
    CPMLLayer* CreateChildLayer(BYTE nMode, RECT* pArea, LList<__PML_TAG_BASIC*>::Type::iterator* pTag,
                                BYTE bFlow);
    // 0x9B1620: a <td> (pCell, at *pTag): a new cell of the current row with its content laid out in a
    // keyed child layer.
    void  AddTableCell(const __PML_TAG_COMMAND* pCell, LList<__PML_TAG_BASIC*>::Type::iterator* pTag);

    // 0x9ACD80 (a free function of the layer's source file; static here): how a command tag places
    // its content: 1 <sml2>, 2 <layer> or a tag with an abs_pos (attribute 11 = its y) - a separate
    // layer, 3 <td>, 0 inline.
    static BYTE ClassifyLayoutTagBlock(const __PML_TAG_COMMAND* pTag);

public:
    CIFWnd*             m_pOwner;          // +0x04 the window the layer draws in (and creates images under)
    DWORD               m_dwStartTagId;    // +0x08 the id of the tag the layer started at (its closer ends it)
    BYTE                m_layoutMode;      // +0x0C ClassifyLayoutTagBlock of that tag (3 => subtract last spacing)
    BYTE                m_childFlowFlag;   // +0x0D the layer flows in its parent's line
    WORD                m_pad0E;           // +0x0E
    int                 m_originX;         // +0x10 origin in the owner
    int                 m_originY;         // +0x14
    int                 m_widthLimit;      // +0x18 layout width limit (INT_MAX => measured width)
    int                 m_finalHeight;     // +0x1C final layout height
    int                 m_measuredWidth;   // +0x20 measured maximum width
    int                 m_measuredHeight;  // +0x24 measured maximum height
    __PML_DATA_OUTPUT*  m_pDocument;       // +0x28 the document laid out (handed to the child layers)

    // +0x2C text-style stack: front = current. Pooled std::list, 24-byte nodes.
    LList<SFontStyle>::Type    m_fontStyles;
    // +0x38 paragraph-style stack: front = current. Pooled std::list, 16-byte nodes.
    LList<SSpacingStyle>::Type m_spacingStyles;

    BYTE                m_buildingTable;   // +0x44 inside a <table>
    BYTE                m_pad45[3];        // +0x45
    __PML_TABLE_DATA*   m_pTableData;      // +0x48 the table being built (owned)

    // +0x4C set_id -> resource aliases (non-owning).
    LMap<DWORD, SPMLResource*>::Type      m_resourceLookup;
    // +0x58 owned lines: the current line is the back element.
    LList<_PMLResList*>::Type             m_lineResourceList;
    // +0x64 owned keyed child layers (the table cell contents), by their closing tag id.
    LMap<DWORD, CPMLLayer*>::Type         m_keyedChildLayers;
    // +0x70 owned child layers drawn on their own (not flowing in a line).
    LList<CPMLLayer*>::Type               m_separateChildList;
};

C_ASSERT(sizeof(CPMLLayer::SPMLResource) == 8);
C_ASSERT(sizeof(CPMLLayer::_PMLResText) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CPMLLayer::_PMLResImage, pImage) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(CPMLLayer::_PMLResImage) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CPMLLayer::_PMLResLayer) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(CPMLLayer::_PMLResTable) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CPMLLayer::_PMLResList, alignment) == 12);
C_ASSERT(offsetof(CPMLLayer::_PMLResList, resources) == 16);
C_ASSERT(sizeof(CPMLLayer::_PMLResList) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(sizeof(CPMLLayer::__PML_TABLE::__CELL) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE::__CELL, pContent) == 16);
C_ASSERT(sizeof(CPMLLayer::__PML_TABLE::__CELL_LIST) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE::__CELL_LIST, cells) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CPMLLayer::__PML_TABLE) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE, byCellPadding) == 12);
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE, dwBorderColor) == 16);
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE, rows) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(sizeof(CPMLLayer::__PML_TABLE_DATA::__TD) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE_DATA::__TD, nColSpan) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(sizeof(CPMLLayer::__PML_TABLE_DATA::__TR) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE_DATA::__TR, byAlign) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE_DATA::__TR, dwBackColor) == (sizeof(void*) == 8 ? 28 : 0x14));
C_ASSERT(sizeof(CPMLLayer::__PML_TABLE_DATA) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE_DATA, byAlign) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CPMLLayer::__PML_TABLE_DATA, dwBackColor) == (sizeof(void*) == 8 ? 44 : 0x24));

C_ASSERT(offsetof(CPMLLayer, m_pOwner) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CPMLLayer, m_dwStartTagId) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CPMLLayer, m_layoutMode) == (sizeof(void*) == 8 ? 20 : 0x0C));
C_ASSERT(offsetof(CPMLLayer, m_childFlowFlag) == (sizeof(void*) == 8 ? 21 : 0x0D));
C_ASSERT(offsetof(CPMLLayer, m_originX) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CPMLLayer, m_originY) == (sizeof(void*) == 8 ? 28 : 0x14));
C_ASSERT(offsetof(CPMLLayer, m_widthLimit) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(CPMLLayer, m_finalHeight) == (sizeof(void*) == 8 ? 36 : 0x1C));
C_ASSERT(offsetof(CPMLLayer, m_measuredWidth) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CPMLLayer, m_measuredHeight) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(offsetof(CPMLLayer, m_pDocument) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(CPMLLayer, m_fontStyles)        == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(CPMLLayer, m_spacingStyles) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(offsetof(CPMLLayer, m_buildingTable) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(offsetof(CPMLLayer, m_pTableData) == (sizeof(void*) == 8 ? 96 : 0x48));
C_ASSERT(offsetof(CPMLLayer, m_resourceLookup) == (sizeof(void*) == 8 ? 104 : 0x4C));
C_ASSERT(offsetof(CPMLLayer, m_lineResourceList) == (sizeof(void*) == 8 ? 120 : 0x58));
C_ASSERT(offsetof(CPMLLayer, m_keyedChildLayers) == (sizeof(void*) == 8 ? 136 : 0x64));
C_ASSERT(offsetof(CPMLLayer, m_separateChildList) == (sizeof(void*) == 8 ? 152 : 0x70));
C_ASSERT(sizeof(CPMLLayer) == (sizeof(void*) == 8 ? 168 : 0x7C));   // also the object size of its pool (0xEEEFB8)

// 0x00EEEFB8 (static ctor 0xD75E00): the layer pool, "PML006" (defined in CPMLLayer.cpp).
extern CMemPool<0x504D4C3030360000ui64, CPMLLayer, 100, 1> g_pmlLayerPool;
