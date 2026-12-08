#pragma once

#include <windows.h>
#include <d3dx9math.h>       // D3DXMATRIX, D3DXVECTOR3

// IEasyFxEffect (RTTI .?AUIEasyFxEffect@@ -> a struct). The interface a running effect hands to the
// game (IEasyFxSystem::CreateEffect); the game drives its effects through it.
// Abstract root, no base, primary vftable 0x00E0F55C with 13 __purecall slots; the one implementation
// is CEFEffect (its table at +0x240, 0xE0F594). The object is a bare 4-byte vptr.
struct IEasyFxEffect
{
    // 0xCA93A0: install the vftable and return this (compiler-emitted base constructor).
    IEasyFxEffect();

    // slot 0: advance the effect by one tick (dwTime nonzero) and rebuild its render batches; 0 once
    // the effect has finished.
    virtual char Update(DWORD dwTime) = 0;
    // slot 1: draw the effect.
    virtual void Render() = 0;
    // slot 2: stop the effect and give it back to its pool.
    virtual void Release() = 0;
    // slot 3: restart the frame count (the next Update is frame 0).
    virtual void ResetFrame() = 0;
    // slot 4: keep the effect running (re-arming its retired elements) while set.
    virtual int SetLoop(char bLoop) = 0;
    // slot 5
    virtual char IsLoop() = 0;
    // slot 6: move the effect by *pDelta.
    virtual void Translate(const D3DXVECTOR3* pDelta) = 0;
    // slot 7: place the effect by a world transform.
    virtual void SetTransform(const D3DXMATRIX* pTransform) = 0;
    // slot 8: place the effect at *pPosition.
    virtual void SetPosition(const D3DXVECTOR3* pPosition) = 0;
    // slot 9: the effect's alpha (255 = opaque).
    virtual char SetAlpha(char byAlpha) = 0;
    // slot 10: the effect's scale (relative to the scale of its file).
    virtual void SetScale(float fScale) = 0;
    // slot 11
    virtual char GetAlpha() = 0;
    // slot 12: nonzero keeps the batched renderer from drawing the effect.
    virtual int SetHidden(int bHidden) = 0;
};
