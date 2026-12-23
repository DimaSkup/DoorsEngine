/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: instance_buf.h
    Desc:     a wrapper over instance buffers
    Created:  11.10.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <d3d11.h>

namespace Render
{

class InstanceBuffer
{
public:
    InstanceBuffer();
    ~InstanceBuffer();

    bool Init(ID3D11Device* pDevice,
              const D3D11_BUFFER_DESC& desc,
              const UINT elemSize,
              const UINT numElems);

    void Shutdown();


    ID3D11Buffer*        Get()               { return pBuf_; }
    ID3D11Buffer* const* GetAddrOf()         { return &pBuf_; }
    UINT                 GetElemSize() const { return elemSize_; }
    UINT                 GetNumElems() const { return numElems_; }

private:
    UINT          elemSize_;
    UINT          numElems_;
    ID3D11Buffer* pBuf_;
};


} // namespace
