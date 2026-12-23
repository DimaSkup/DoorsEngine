#include "../Common/pch.h"
#include "hresult_dbg.h"
#include <winerror.h>
#include <comdef.h>

//---------------------------------------------------------
// print out messages from the D3D11 debug layer
//---------------------------------------------------------
void DumpD3D11Messages(ID3D11Device* pDevice)
{
    assert(pDevice);

    ID3D11InfoQueue* infoQueue = nullptr;

    HRESULT hr = pDevice->QueryInterface(__uuidof(ID3D11InfoQueue), (void**)(&infoQueue));

    if (FAILED(hr))
        return;

    UINT64 count = infoQueue->GetNumStoredMessages();

    for (UINT64 i = 0; i < count; ++i)
    {
        SIZE_T msgLen = 0;

        infoQueue->GetMessage(i, nullptr, &msgLen);

        char bytes[1024];
        D3D11_MESSAGE* msg = (D3D11_MESSAGE*)bytes;

        if (SUCCEEDED(infoQueue->GetMessage(i, msg, &msgLen)))
        {
            LogErr(LOG, msg->pDescription);
        }
    }

    infoQueue->ClearStoredMessages();
    infoQueue->Release();
}

//---------------------------------------------------------
// printf detailed info about input HRESULT
//---------------------------------------------------------
void PrintHRESULT(long hr)
{
    PrintHRESULT(nullptr, hr);
}

//---------------------------------------------------------
// printf detailed info about input HRESULT
//---------------------------------------------------------
void PrintHRESULT(ID3D11Device* pDevice, long hr)
{
    // first of all print out all the messages from D3D11 debug layer
    if (pDevice)
        DumpD3D11Messages(pDevice);

    _com_error err(hr);
    char errMsg[512];
    LPWSTR msg = nullptr;

    // force using only English in error messages
    FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_SYSTEM,
        nullptr,
        hr,
        MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US),
        (LPWSTR)&msg,
        0,
        nullptr
    );

    // print a text message about HRESULT
    if (msg)
    {
        memset(errMsg, 0, sizeof(errMsg));
        ConvToStr(msg, errMsg);
        LogErr(LOG, "HRESULT: 0x%08X - %s\n\n", hr, errMsg);
        LocalFree(msg);
        msg = nullptr;
    }
}
