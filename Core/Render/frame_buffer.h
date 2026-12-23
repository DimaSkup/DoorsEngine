// ====================================================================================/////
// Filename:       FrameBuffer.h
// 
// Description:    FrameBuffer allows you to render your scene to a 
//                 texture resource instead of just the back buffer. 
//                 It also allows you to retrieve 
//                 the data rendered to it in the form of a regular texture
//
// Created:        20.09.23  by DimaSkup
// ====================================================================================
#pragma once

#include <d3d11.h>
#include <DirectXMath.h>


namespace Core
{
    
struct FrameBufSpec
{
    char        name[16];
    UINT        width;
    UINT        height;
    DXGI_FORMAT texFormat;   // texture surface format
    DXGI_FORMAT rtvFormat;
    DXGI_FORMAT srvFormat;
    DXGI_FORMAT dsvFormat;
    float       nearZ;
    float       farZ;
};

///////////////////////////////////////////////////////////

class FrameBuffer
{
public:
    FrameBuffer();
    ~FrameBuffer();

    // move-semantic
    FrameBuffer(FrameBuffer&&) noexcept;
    FrameBuffer& operator=(FrameBuffer&&) noexcept;

    // restrict a copying of this class instance 
    FrameBuffer(const FrameBuffer& obj) = delete;
    FrameBuffer& operator=(const FrameBuffer& obj) = delete;

    bool Init(const FrameBufSpec& fbSpec);

    void ResizeBuffers(const int width, const int height);

    void Shutdown();

    void BindAndClear();
    void Unbind();

    //
    // inline getters
    //
    bool IsInit()                                      const { return isInit_; }

    ID3D11ShaderResourceView*  GetSRV()                const { return pShaderResourceView_; }
    ID3D11ShaderResourceView** GetAddressOfSRV()             { return &pShaderResourceView_; }

    const DirectX::XMMATRIX&   GetProjMatrix()         const { return projection_; }
    const DirectX::XMMATRIX&   GetOrthoMatrix()        const { return orthoMatrix_; }

    UINT  GetWidth()     const { return spec_.width; }
    UINT  GetHeight()    const { return spec_.height; }
    float GetAspect()    const { return (float)GetWidth() / (float)GetHeight(); }
    float GetNearZ()     const { return spec_.nearZ; }
    float GetFarZ()      const { return spec_.farZ; }


private:
    void CreateRenderTargetTexture();
    void CreateRenderTargetView();
    void CreateShaderResourceView();
    void CreateDepthStencilBuffer();
    void CreateDepthStencilView();
    void SetupViewportAndMatrices();

private:
    FrameBufSpec              spec_;                            // params of this frame buffer
    ID3D11Texture2D*          pRenderTargetTex_     = nullptr;
    ID3D11RenderTargetView*   pRenderTargetView_    = nullptr;
    ID3D11ShaderResourceView* pShaderResourceView_  = nullptr;
    ID3D11Texture2D*          pDepthStencilBuffer_  = nullptr;
    ID3D11DepthStencilView*   pDepthStencilView_    = nullptr;
    D3D11_VIEWPORT            viewport_             = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    DirectX::XMMATRIX         projection_           = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX         orthoMatrix_          = DirectX::XMMatrixIdentity();
    bool                      isInit_               = false;
};

} // namespace Core
