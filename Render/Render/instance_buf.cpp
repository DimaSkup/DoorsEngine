/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: instance_buf.cpp
    Desc:     a wrapper over instance buffers
    Created:  11.10.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Common/pch.h"
#include "instance_buf.h"
#include <assert.h>
#include <log.h>
#include <mem_helpers.h>


namespace Render
{

//---------------------------------------------------------
// default constructor / destructor
//---------------------------------------------------------
InstanceBuffer::InstanceBuffer() :
    elemSize_(0),
    numElems_(0),
    pBuf_(nullptr)
{
}

InstanceBuffer::~InstanceBuffer()
{
    Shutdown();
}

//---------------------------------------------------------
// init the buffer with input description, element size, and number of elements
//---------------------------------------------------------
bool InstanceBuffer::Init(
    ID3D11Device* pDevice,
    const D3D11_BUFFER_DESC& desc,
    const UINT elemSize,
    const UINT numElems)
{
    assert(pDevice);
    assert(elemSize > 0);
    assert(numElems > 0);

    if (pBuf_ != nullptr)
    {
        LogErr(LOG, "the instance buffer is already initialized!");
        return false;
    }

    HRESULT hr = pDevice->CreateBuffer(&desc, nullptr, &pBuf_);
    if (FAILED(hr))
    {
        LogErr(LOG, "can't create an instance buffer");
        return false;
    }

    elemSize_ = elemSize;
    numElems_ = numElems;

    return true;
}

//---------------------------------------------------------

void InstanceBuffer::Shutdown()
{
    SafeRelease(&pBuf_);
    elemSize_ = 0;
    numElems_ = 0;
}


} // namespace
