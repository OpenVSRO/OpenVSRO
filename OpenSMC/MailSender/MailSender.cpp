#include <windows.h>
#include <ole2.h>

namespace
{
    void SetMailStringProp(IDispatch* pMail, OLECHAR* szName, const char* pszVal)
    {
        if (!pMail || !pszVal)
            return;
        DISPID dispid = 0;
        if (SUCCEEDED(pMail->GetIDsOfNames(IID_NULL, &szName, 1, LOCALE_USER_DEFAULT, &dispid)))
        {
            int nLen = MultiByteToWideChar(CP_ACP, 0, pszVal, -1, NULL, 0);
            BSTR bstr = SysAllocStringLen(NULL, nLen > 0 ? nLen - 1 : 0);
            if (bstr)
            {
                MultiByteToWideChar(CP_ACP, 0, pszVal, -1, bstr, nLen);
                VARIANTARG v;
                VariantInit(&v);
                v.vt      = VT_BSTR;
                v.bstrVal = bstr;
                DISPID dispidPut = DISPID_PROPERTYPUT;
                DISPPARAMS dp = { &v, &dispidPut, 1, 1 };
                pMail->Invoke(dispid, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT, &dp, NULL, NULL, NULL);
                SysFreeString(bstr);
            }
        }
    }
}

extern "C" __declspec(dllexport) BOOL __cdecl SendMail(
    const char* pszTo,
    const char* pszSubject,
    const char* pszBody,
    const char* pszAttachment)
{
    CoInitialize(NULL);

    CLSID clsid;
    if (FAILED(CLSIDFromProgID(L"Outlook.Application", &clsid)))
    {
        MessageBoxA(NULL, "outlook is not installed. please install outlook.", "error", MB_ICONERROR);
        CoUninitialize();
        return FALSE;
    }

    IDispatch* pApp = NULL;
    if (FAILED(CoCreateInstance(clsid, NULL, CLSCTX_LOCAL_SERVER, IID_IDispatch, (void**)&pApp)) || !pApp)
    {
        MessageBoxA(NULL, "outlook is not installed. please install outlook.", "error", MB_ICONERROR);
        CoUninitialize();
        return FALSE;
    }

    // CreateItem(0) -> olMailItem
    DISPID dispidCreateItem = 0;
    OLECHAR* szCreateItem = L"CreateItem";
    if (SUCCEEDED(pApp->GetIDsOfNames(IID_NULL, &szCreateItem, 1, LOCALE_USER_DEFAULT, &dispidCreateItem)))
    {
        VARIANTARG arg;
        VariantInit(&arg);
        arg.vt   = VT_I4;
        arg.lVal = 0;
        DISPPARAMS params = { &arg, NULL, 1, 0 };
        VARIANT varResult;
        VariantInit(&varResult);

        if (SUCCEEDED(pApp->Invoke(dispidCreateItem, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD, &params, &varResult, NULL, NULL))
            && varResult.vt == VT_DISPATCH && varResult.pdispVal)
        {
            IDispatch* pMail = varResult.pdispVal;
            SetMailStringProp(pMail, L"To", pszTo);
            SetMailStringProp(pMail, L"Subject", pszSubject);
            SetMailStringProp(pMail, L"Body", pszBody);

            if (pszAttachment && pszAttachment[0])
            {
                DISPID dispidAttachments = 0;
                OLECHAR* szAttachments = L"Attachments";
                if (SUCCEEDED(pMail->GetIDsOfNames(IID_NULL, &szAttachments, 1, LOCALE_USER_DEFAULT, &dispidAttachments)))
                {
                    DISPPARAMS dpGet = { NULL, NULL, 0, 0 };
                    VARIANT varAttach;
                    VariantInit(&varAttach);
                    if (SUCCEEDED(pMail->Invoke(dispidAttachments, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET, &dpGet, &varAttach, NULL, NULL))
                        && varAttach.vt == VT_DISPATCH && varAttach.pdispVal)
                    {
                        DISPID dispidAdd = 0;
                        OLECHAR* szAdd = L"Add";
                        if (SUCCEEDED(varAttach.pdispVal->GetIDsOfNames(IID_NULL, &szAdd, 1, LOCALE_USER_DEFAULT, &dispidAdd)))
                        {
                            int nLen = MultiByteToWideChar(CP_ACP, 0, pszAttachment, -1, NULL, 0);
                            BSTR bstrPath = SysAllocStringLen(NULL, nLen > 0 ? nLen - 1 : 0);
                            if (bstrPath)
                            {
                                MultiByteToWideChar(CP_ACP, 0, pszAttachment, -1, bstrPath, nLen);
                                VARIANTARG vPath;
                                VariantInit(&vPath);
                                vPath.vt = VT_BSTR;
                                vPath.bstrVal = bstrPath;
                                DISPPARAMS dpAdd = { &vPath, NULL, 1, 0 };
                                varAttach.pdispVal->Invoke(dispidAdd, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD, &dpAdd, NULL, NULL, NULL);
                                SysFreeString(bstrPath);
                            }
                        }
                        varAttach.pdispVal->Release();
                    }
                }
            }

            DISPID dispidSend = 0;
            OLECHAR* szSend = L"Send";
            if (SUCCEEDED(pMail->GetIDsOfNames(IID_NULL, &szSend, 1, LOCALE_USER_DEFAULT, &dispidSend)))
            {
                DISPPARAMS dpEmpty = { NULL, NULL, 0, 0 };
                pMail->Invoke(dispidSend, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD, &dpEmpty, NULL, NULL, NULL);
            }
            pMail->Release();
        }
    }

    pApp->Release();
    CoUninitialize();
    return TRUE;
}
