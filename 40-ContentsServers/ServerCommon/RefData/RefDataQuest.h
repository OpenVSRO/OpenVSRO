#pragma once

#include "ReferenceData.h"

// The AI (hive, tactics, nest), ranking and quest / event reward tables of the reference data
// (CRefInstanceGenerator in ServerCommon\RefData\RefInstanceGenerator.cpp of the original). The builders
// are the entries of their slots in the table of CReferenceData::BuildFromTable.

// ---------------------------------------------------------------------------------------------
// Ranking rows (only kept while the ranking packets are built)

// TAB_REFRANKING_*ACTIVITY row (44 bytes, RecCtor 0x4dd750).
struct RefRankingActivity
{
    RefRankingActivity()
        : Rank(0), b20(0), dw24(0), b28(0)
    {
    }

    BYTE             Rank;                       // +0   key of the map
    std::string      CharName;                   // +4
    BYTE             b20;                        // +20
    DWORD            dw24;                       // +24
    BYTE             b28;                        // +28
};

C_ASSERT(sizeof(RefRankingActivity) == 0x2C);

// TAB_REFRANKING_*CONTRIBUTION row (40 bytes, RecCtor 0x4dd6e0).
struct RefRankingContribution
{
    RefRankingContribution()
        : Rank(0), b20(0), dw24(0)
    {
    }

    BYTE             Rank;                       // +0   key of the map
    std::string      CharName;                   // +4
    BYTE             b20;                        // +20
    DWORD            dw24;                       // +24
};

C_ASSERT(sizeof(RefRankingContribution) == 0x28);

typedef std::map<DWORD, RefRankingActivity*> RefRankingActivityMap;
typedef std::map<DWORD, RefRankingContribution*> RefRankingContributionMap;

// ---------------------------------------------------------------------------------------------
// Row readers: the key of the row, 0 for a row that is dropped.

// ---------------------------------------------------------------------------------------------
// Lookups (NULL when there is no such row)

// ---------------------------------------------------------------------------------------------
// Builders (the PFN_REF_BUILD entries of their slots)

// CRefInstanceGenerator::BuildRankingActivityTable (0x4a9240) / BuildRankingContributionTable
// (0x4a9550): the packet of a type (1..3) is rewritten: the row count (BYTE), then per rank the
// rank, the name (WORD length + characters) and the other columns. A packet that overflows
// asserts and throws.
int RefData_BuildRankingActivityTable(RefRankingPackets& packets, BYTE byType,
                                      const RefRankingActivityMap& mapRow);
int RefData_BuildRankingContributionTable(RefRankingPackets& packets, BYTE byType,
                                          const RefRankingContributionMap& mapRow);

