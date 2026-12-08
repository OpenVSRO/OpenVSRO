#pragma once

#include <windows.h>

// CBlowFish.h: CBlowFish of GFXFileManager.dll (RTTI .?AVCBlowFish@@, vftable 0x10032E48, 1 slot,
// 0x104C bytes), the cipher of the pack directory entries (CPFileManager::m_blowFish). Not the
// BSNet\security CBlowFish (same RTTI name, another class: P-array and S-boxes on the heap, fixed
// 8-byte key): this one keeps the tables inline and XORs the key with the Silkroad base key
// (0x1003A228) first. Blocks are two native DWORDs; buffers are ECB 8-byte blocks, zero padded.

class CBlowFish
{
public:
    enum
    {
        BLOCK_SIZE  = 8,
        KEY_MAX     = 56,       // Initialize uses at most this many key bytes
        P_COUNT     = 18,
        S_BOX_COUNT = 4,
        S_BOX_SIZE  = 256,
    };

    // 0x10011CE7 (vftable only; Initialize fills the tables).
    CBlowFish();
    // 0x10012671 (scalar deleting destructor, slot 0); body 0x10011CF0 (vftable only).
    virtual ~CBlowFish();

    // 0x100123B5: key[i] ^ base key[i] for nLen bytes (at most KEY_MAX), the tables reset to the
    // initial values (0x100391C8 / 0x10039210) and the standard Blowfish key schedule.
    void Initialize(const BYTE* pKey, int nLen);
    // 0x100124F8: n rounded up to BLOCK_SIZE.
    DWORD GetOutputLength(DWORD n);
    // 0x1001250B: n bytes encrypted into pOut (pIn == pOut allowed), the last block zero padded;
    // returns GetOutputLength(n).
    DWORD Encode(const BYTE* pIn, BYTE* pOut, DWORD n);
    // 0x10012606: n bytes (whole blocks) decrypted into pOut (pIn == pOut allowed).
    void Decode(const BYTE* pIn, BYTE* pOut, DWORD n);

private:
    // 0x10011CF7: one block (16 rounds).
    void Encode(DWORD* pxl, DWORD* pxr);
    // 0x10012055
    void Decode(DWORD* pxl, DWORD* pxr);

    CBlowFish(const CBlowFish&);
    CBlowFish& operator=(const CBlowFish&);

public:
    DWORD   m_P[P_COUNT];               // +0004
    DWORD   m_S[S_BOX_COUNT][S_BOX_SIZE]; // +004C
};

C_ASSERT(FIELD_OFFSET(CBlowFish, m_P) == 4);
C_ASSERT(FIELD_OFFSET(CBlowFish, m_S) == 0x4C);
C_ASSERT(sizeof(CBlowFish) == 0x104C);
