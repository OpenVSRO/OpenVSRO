// MailSender.dll - clean-room reimplementation of the punishment-mail sender.
// The original is a small MFC42 automation wrapper: it creates Outlook through
// COM (progid "outlook.Application"), builds a mail item with CreateItem(0),
// puts To/BCC/Subject/Body on it by dispid and invokes dispid 0xF0A6 of the item
// with a single VT_I2 variant holding 1. The originator argument
// is never used by the original and is kept unused here. Any automation failure
// after the application object exists shows "please close previusly opened
// message window!!!" (the original string, typo included).
#include <windows.h>
#include <oleauto.h>
#include <objbase.h>
#include <string.h>

namespace
{

// MFC's InvokeHelper conversion for a narrow string argument: ANSI -> BSTR.
BSTR AllocBstr(const char* s)
{
    if (!s)
        return NULL;
    int len = MultiByteToWideChar(CP_ACP, 0, s, -1, NULL, 0);
    if (len <= 0)
        return SysAllocString(L"");
    BSTR bstr = SysAllocStringLen(NULL, len - 1);   // len counts the terminator, the BSTR adds its own
    if (bstr)
        MultiByteToWideChar(CP_ACP, 0, s, -1, bstr, len);
    return bstr;
}

bool InvokeBstrPut(IDispatch* dispatch, DISPID dispid, const char* value)
{
    VARIANTARG arg;
    VariantInit(&arg);
    arg.vt = VT_BSTR;
    arg.bstrVal = AllocBstr(value);
    DISPID named = DISPID_PROPERTYPUT;
    DISPPARAMS params;
    params.rgvarg = &arg;
    params.rgdispidNamedArgs = &named;
    params.cArgs = 1;
    params.cNamedArgs = 1;
    HRESULT hr = dispatch->Invoke(dispid, IID_NULL, LOCALE_USER_DEFAULT,
                                  DISPATCH_PROPERTYPUT, &params, NULL, NULL, NULL);
    SysFreeString(arg.bstrVal);
    return SUCCEEDED(hr);
}

bool InvokeSendItem(IDispatch* item, const VARIANT* arg)
{
    DISPPARAMS params;
    params.rgvarg = const_cast<VARIANTARG*>(arg);
    params.rgdispidNamedArgs = NULL;
    params.cArgs = 1;
    params.cNamedArgs = 0;
    HRESULT hr = item->Invoke(0xF0A6, IID_NULL, LOCALE_USER_DEFAULT,
                              DISPATCH_METHOD, &params, NULL, NULL, NULL);
    return SUCCEEDED(hr);
}

} // namespace

extern "C" {

// Returns 1 on success (and, as in the original, also after an automation
// failure caught below), 0 when Outlook itself cannot be created. The service
// manager's typedef treats the result as void.
__declspec(dllexport) int __cdecl SendMail(const char* /*originator*/, const char* recipient,
                                           const char* blindCopy, const char* subject,
                                           const char* text)
{
    // The original calls CoInitialize and never CoUninitialize; kept.
    CoInitialize(NULL);

    VARIANTARG var;
    VariantInit(&var);
    var.vt = VT_I2;
    var.iVal = 1;

    IDispatch* application = NULL;
    CLSID clsid;
    HRESULT hr = CLSIDFromProgID(L"outlook.Application", &clsid);
    if (SUCCEEDED(hr))
        hr = CoCreateInstance(clsid, NULL, CLSCTX_LOCAL_SERVER, IID_IDispatch,
                              (void**)&application);
    if (application == NULL)
    {
        MessageBoxA(NULL,
                    "outlook is not installed !!!\n"
                    "please install outlook (not outlook express)",
                    "error", MB_ICONHAND);
        VariantClear(&var);
        return 0;
    }

    IDispatch* item = NULL;
    bool ok = false;
    try
    {
        // Application.CreateItem(olMailItem == 0), dispid 0x10A.
        VARIANTARG arg;
        VariantInit(&arg);
        arg.vt = VT_I4;
        arg.lVal = 0;
        DISPPARAMS params;
        params.rgvarg = &arg;
        params.rgdispidNamedArgs = NULL;
        params.cArgs = 1;
        params.cNamedArgs = 0;
        VARIANT result;
        VariantInit(&result);
        hr = application->Invoke(0x10A, IID_NULL, LOCALE_USER_DEFAULT,
                                 DISPATCH_METHOD, &params, &result, NULL, NULL);
        ok = SUCCEEDED(hr) && (result.vt == VT_DISPATCH);
        if (ok)
            item = result.pdispVal;
        else
            VariantClear(&result);

        if (ok)
            ok = InvokeBstrPut(item, 0xE04, recipient);   // To
        if (ok)
            ok = InvokeBstrPut(item, 0xE02, blindCopy);   // BCC
        if (ok)
            ok = InvokeBstrPut(item, 0x37, subject);      // Subject
        if (ok)
            ok = InvokeBstrPut(item, 0xF404, text);       // Body
        if (ok)
            ok = InvokeSendItem(item, &var);
    }
    catch (...)
    {
        ok = false;
    }

    if (!ok)
        MessageBoxA(NULL, "please close previusly opened message window!!!",
                    "error", MB_ICONHAND);

    if (item)
        item->Release();
    application->Release();
    VariantClear(&var);
    return 1;
}

} // extern "C"

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID)
{
    return TRUE;
}
