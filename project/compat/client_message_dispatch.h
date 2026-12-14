#pragma once

#include <windows.h>
#include "client/SMsgMap.h"

// The handler forms of InvokeMessageHandler: the stored code address called on the adjusted object.
typedef int  (__thiscall* PFN_MSG_I)(void* pThis);
typedef int  (__thiscall* PFN_MSG_I_U)(void* pThis, UINT n);
typedef int  (__thiscall* PFN_MSG_I_UU)(void* pThis, UINT_PTR n1, UINT_PTR n2);
typedef int  (__thiscall* PFN_MSG_I_UUU)(void* pThis, UINT_PTR n1, UINT_PTR n2, UINT_PTR n3);
typedef int  (__thiscall* PFN_MSG_I_MSG)(void* pThis, MSG* pMsg);
typedef int  (__thiscall* PFN_MSG_I_MSG_U)(void* pThis, MSG* pMsg, UINT n);

// 0xB92540
inline int DispatchNativeClientMessage(void* pTarget, UINT nId, const SMsgMapEntry* pEntry, const MSG* pMsg)
{
    if ( !pEntry->handler.pfn )
        return 1;

    void* pThis = reinterpret_cast<BYTE*>(pTarget) + pEntry->handler.nThisAdjust;
    void* pfn = pEntry->handler.pfn;
    // The signatures 44..47 pass the message itself; 44 / 45 use its +0x14 field (pt.x) as the
    // handler's "not handled" mark.
    MSG* pMutableMsg = const_cast<MSG*>(pMsg);
    BOOL bNotHandled;
    switch ( pEntry->nSig )
    {
    case MSGSIG_I_ID:
        return reinterpret_cast<PFN_MSG_I_U>(pfn)(pThis, nId);
    case MSGSIG_V_WPARAM_LPARAM:
        reinterpret_cast<PFN_MSG_I_UU>(pfn)(pThis, pMsg->wParam, pMsg->lParam);
        return 1;
    case MSGSIG_V:
        reinterpret_cast<PFN_MSG_I>(pfn)(pThis);
        return 1;
    case MSGSIG_V_ID:
        reinterpret_cast<PFN_MSG_I_U>(pfn)(pThis, nId);
        return 1;
    case MSGSIG_I_WPARAM_LOWORD_LPARAM:
        return reinterpret_cast<PFN_MSG_I_UUU>(pfn)(pThis, pMsg->wParam, LOWORD(pMsg->lParam), pMsg->lParam);
    case MSGSIG_V_WPARAM_POINT:
        reinterpret_cast<PFN_MSG_I_UUU>(pfn)(pThis, pMsg->wParam, LOWORD(pMsg->lParam), HIWORD(pMsg->lParam));
        return 1;
    case MSGSIG_I:
        return reinterpret_cast<PFN_MSG_I>(pfn)(pThis);
    case MSGSIG_V_MESSAGE_HWND:
    case MSGSIG_I_MESSAGE_HWND:
    {
        UINT_PTR nData;
        UINT_PTR nSource;
        if (pEntry->nCode == 2 && (pEntry->nCommand == 1
            || (pEntry->nCommand >= 0x806B && pEntry->nCommand <= 0x806F)))
        {
            // Control notifications carry two native pointers in place of a Windows MSG.
            UINT_PTR args[2];
            memcpy(args, pMsg, sizeof(args));
            nSource = args[0];
            nData = args[1];
        }
        else
        {
            nSource = reinterpret_cast<UINT_PTR>(pMsg->hwnd);
            nData = pMsg->message;
        }
        const int result = reinterpret_cast<PFN_MSG_I_UU>(pfn)(pThis, nData, nSource);
        return pEntry->nSig == MSGSIG_I_MESSAGE_HWND ? result : 1;
    }
    case MSGSIG_V_ID_MESSAGE_HWND:
        reinterpret_cast<PFN_MSG_I_UUU>(pfn)(pThis, nId, pMsg->message, (UINT_PTR)pMsg->hwnd);
        return 1;
    case MSGSIG_I_ID_MESSAGE_HWND:
        return reinterpret_cast<PFN_MSG_I_UUU>(pfn)(pThis, nId, pMsg->message, (UINT_PTR)pMsg->hwnd);
    case MSGSIG_V_MSG_RESULT:
        reinterpret_cast<PFN_MSG_I_MSG>(pfn)(pThis, pMutableMsg);
        bNotHandled = pMutableMsg->pt.x;
        pMutableMsg->pt.x = 0;
        return !bNotHandled;
    case MSGSIG_V_MSG_ID_RESULT:
        reinterpret_cast<PFN_MSG_I_MSG_U>(pfn)(pThis, pMutableMsg, nId);
        bNotHandled = pMutableMsg->pt.x;
        pMutableMsg->pt.x = 0;
        return !bNotHandled;
    case MSGSIG_V_MSG:
        reinterpret_cast<PFN_MSG_I_MSG>(pfn)(pThis, pMutableMsg);
        return 1;
    case MSGSIG_I_MSG:
        return reinterpret_cast<PFN_MSG_I_MSG>(pfn)(pThis, pMutableMsg);
    default:
        return 0;
    }
}
