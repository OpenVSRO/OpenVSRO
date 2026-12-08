#pragma once

#include <windows.h>
#include <map>
#include <vector>

class CFStream;

// The portal of a cell of a dungeon block (CRefBlock::m_mapPortal): the cell of the block that
// leads out, and the block and the point of the region it leads to.
struct REF_PORTAL
{
    WORD    wCellID;        // +0
    WORD    wBlockID;       // +2
    WORD    wPointID;       // +4
};

C_ASSERT(sizeof(REF_PORTAL) == 6);

// A custom edge of a block (12 bytes; set by slot 4, read by slot 5).
struct REF_CUSTOM_EDGE
{
    DWORD   adw[3];
};

// Portals by cell ID (the node: key +0C, portal +10).
typedef std::map<DWORD, REF_PORTAL> RefPortalMap;

// CRefBlock (vftable 0xAF992C, 0x24 bytes; PathFindEngine\AIDataCommon.h): a block of the AI
// navigation data of a dungeon. For every pair of its cells the two points of the way between
// them (cell count x cell count DWORDs), its custom edges and the portals of its cells.
class CRefBlock
{
public:
    // sub_555530 (__stdcall)
    CRefBlock();
    // sub_5555A0 (deleting destructor vf00 0x5559B0): only the portal map; the tables are freed
    // by Release.
    virtual ~CRefBlock();                                                           // 0

    // vf01 (0x5555F0): the ID and the counts; the custom edges (dwEdgeCount + 1) and the zeroed
    // point table are allocated. Returns the table.
    virtual void* Create(DWORD dwID, DWORD dwCellCount, DWORD dwEdgeCount);         // 1
    // vf02 (0x5556B0): the tables freed, the counts cleared, the portals removed.
    virtual void Release();                                                         // 2
    // vf03 (0x555710): the points between two cells; only a free entry is set (no range
    // check). 1 when set, else 0 after an assert.
    virtual BYTE SetPortalPoints(DWORD dwCurCellID, DWORD dwDestCellID, DWORD dwPoints); // 3
    // vf04 (0x555740): a custom edge (ID up to the edge count). 1 when set, else 0 after an
    // assert.
    virtual BYTE SetCustomEdge(DWORD dwEdgeID, const REF_CUSTOM_EDGE* pEdge);       // 4
    // vf05 (0x555780): a custom edge, NULL after the assert dialog for an ID above the count.
    virtual REF_CUSTOM_EDGE* GetCustomEdge(DWORD dwCustomEdgeID);                  // 5
    // vf06 (0x5557C0): the two points of the way between two cells (HIWORD first, LOWORD
    // second); for a cell out of range the current cell ID after an assert.
    virtual DWORD GetPortalPoints(DWORD dwCurCellID, DWORD dwDestCellID);           // 6
    // vf07 (0x5557F0): the portal of the cell, NULL without one.
    virtual REF_PORTAL* GetPortal(DWORD dwCellID);                                  // 7

public:
    DWORD               m_dwID;                         // +04
    DWORD               m_dwCellCount;                  // +08
    DWORD               m_dwTotalContainEdgeCount;      // +0C
    DWORD*              m_pdwPortalPoints;              // +10 [dest cell][cur cell]
    REF_CUSTOM_EDGE*    m_pCustomEdge;                  // +14
    RefPortalMap        m_mapPortal;                    // +18
};

C_ASSERT(FIELD_OFFSET(CRefBlock, m_dwID) == 0x04);

C_ASSERT(FIELD_OFFSET(CRefBlock, m_pdwPortalPoints) == 0x10);

C_ASSERT(FIELD_OFFSET(CRefBlock, m_mapPortal) == 0x18);

C_ASSERT(sizeof(CRefBlock) == 0x24);

// sub_555850 (__cdecl): a block from the navigation data file: the ID and the counts (slot 1),
// the point table, then the portals (a portal of a cell that already has one asserts and is
// not inserted). Returns the stream.
CFStream& operator>>(CFStream& file, CRefBlock& block);

class CFStream;

class CRefBlock;

// CRefDungeon (vftable 0xAF9950, 0x1C bytes; PathFindEngine\AIDataCommon.h): the AI navigation
// data of a dungeon region: its blocks and, for every pair of blocks, the portal cell of the
// current block on the fastest way to the destination block (block count x block count WORDs).
class CRefDungeon
{
public:
    // sub_555A20 (__stdcall)
    CRefDungeon();
    // CRefDungeon::dtor 0x555A80 (deleting destructor vf00 0x555DB0): only the block vector;
    // the blocks and the table are freed by Release.
    virtual ~CRefDungeon();                                                         // 0

    // vf01 (0x555AF0): the region ID, dwBlockCount empty block slots and the table.
    // Returns the table.
    virtual WORD* Create(WORD wRegionID, DWORD dwBlockCount);                      // 1
    // vf02 (0x555B40): every block released and deleted, the slots and the table freed.
    virtual void Release();                                                         // 2
    // 0x559000 (ReturnConst_0_5, shared by unrelated vtables): 0.
    virtual int Slot03(DWORD dw1, DWORD dw2);                                       // 3
    // vf04 (0x555C40): the block, NULL for an ID out of range.
    virtual CRefBlock* GetBlock(DWORD dwBlockID);                                   // 4
    // vf05 (0x555CA0): the portal cell of the current block on the fastest way to the
    // destination block (the WORD of the table); -1 after an assert for a block out of range.
    virtual int GetFastestCell(DWORD dwCurBlockID, DWORD dwDestBlockID);            // 5

    WORD GetRegionID() const { return m_wRegionID; }
    DWORD GetBlockCount() const { return (DWORD)m_vecBlock.size(); }

public:
    WORD                        m_wRegionID;            // +04
    std::vector<CRefBlock*>     m_vecBlock;             // +08
    WORD*                       m_pwFastestCell;        // +18 [dest block][cur block]
};

C_ASSERT(FIELD_OFFSET(CRefDungeon, m_wRegionID) == 0x04);

C_ASSERT(FIELD_OFFSET(CRefDungeon, m_vecBlock) == 0x08);

C_ASSERT(FIELD_OFFSET(CRefDungeon, m_pwFastestCell) == 0x18);

C_ASSERT(sizeof(CRefDungeon) == 0x1C);

// sub_555CE0 (dungeon in ecx; __cdecl stream): a CRefBlock per slot (its ID must be the slot
// index, else an assert), then the table. Returns the stream.
CFStream& operator>>(CFStream& file, CRefDungeon& dungeon);
