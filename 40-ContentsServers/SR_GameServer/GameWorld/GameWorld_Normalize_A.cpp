#include "GameWorld_Normalize_A.h"

// GameWorld_Normalize_A.cpp: CGameWorld_Normalize_A (0x60BAA0 .. 0x60BC00).

// CGameWorld_Normalize_A::vf55
void CGameWorld_Normalize_A::LoadParams(const RefGameWorld* pRef)
{
    CDataDrivenGameWorld::LoadParams(pRef);
}

// CGameWorld_Normalize_A::vf47
BYTE CGameWorld_Normalize_A::CheckWorldLayer(const WORD* pwWorldLayer)
{
    return CDataDrivenGameWorld::CheckWorldLayer(pwWorldLayer) != 0;
}

// CGameWorld_Normalize_A::vf16
void CGameWorld_Normalize_A::Update()
{
    CDataDrivenGameWorld::Update();
}

// CGameWorld_Normalize_A::vf17
BYTE CGameWorld_Normalize_A::CloseLayer(WORD wLayerID)
{
    return CDataDrivenGameWorld::CloseLayer(wLayerID);
}

// CGameWorld_Normalize_A::vf04
int CGameWorld_Normalize_A::Release()
{
    return CDataDrivenGameWorld::Release();
}

// CGameWorld_Normalize_A::vf20 (the result compared with 1 without effect)
DWORD CGameWorld_Normalize_A::CheckEnter(CGObjPC* pPC, WORD wLayerID)
{
    return (WORD)CDataDrivenGameWorld::CheckEnter(pPC, wLayerID);
}

// CGameWorld_Normalize_A::vf21
BOOL CGameWorld_Normalize_A::CanEnter(CGObjPC* pPC, DWORD* pdwResult)
{
    return CDataDrivenGameWorld::CanEnter(pPC, pdwResult);
}
