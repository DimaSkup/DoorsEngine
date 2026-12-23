// ====================================================================================
// Filename:       FrameBuffer.cpp
// Created:        20.09.23  by DimaSkup
// ====================================================================================
#include <CoreCommon/pch.h>
#include "frame_buffer.h"
#include <Render/CRender.h>

namespace Core
{

FrameBuffer::FrameBuffer()
{
}

FrameBuffer::~FrameBuffer()
{
    Shutdown();
}

///////////////////////////////////////////////////////////

FrameBuffer::FrameBuffer(FrameBuffer&& rhs) noexcept
    :
    pRenderTargetTex_(std::exchange(rhs.pRenderTargetTex_, nullptr)),
    pRenderTargetView_   (std::exchange(rhs.pRenderTargetView_, nullptr)),
    pShaderResourceView_ (std::exchange(rhs.pShaderResourceView_, nullptr)),
    pDepthStencilBuffer_ (std::exchange(rhs.pDepthStencilBuffer_, nullptr)),
    pDepthStencilView_   (std::exchange(rhs.pDepthStencilView_, nullptr)),
    viewport_            { rhs.viewport_ },
    projection_          { rhs.projection_ },
    orthoMatrix_         { rhs.orthoMatrix_ }
{
    // move-constructor
}

///////////////////////////////////////////////////////////

FrameBuffer& FrameBuffer::operator=(FrameBuffer&& rhs) noexcept
{
    // move-assignment
    if (this != &rhs)
    {
        Shutdown();                          // lifetime of *this ends
        std::construct_at(this, std::move(rhs));
    }

    return *this;
}

///////////////////////////////////////////////////////////

void FrameBuffer::Shutdown()
{
    SafeRelease(&pDepthStencilView_);
    SafeRelease(&pDepthStencilBuffer_);
    SafeRelease(&pShaderResourceView_);
    SafeRelease(&pRenderTargetView_);
    SafeRelease(&pRenderTargetTex_);
    isInit_ = false;
}


// ====================================================================================
//                               public methods
// ====================================================================================

bool FrameBuffer::Init(const FrameBufSpec& spec)
{
    // 1. this function will do the setup of the render texture object. The function creates
    //    a render target texture by first setting up the description of the texture and
    //    then creating that texture. 
    // 2. It then uses that texture to setup a render target view
    //    so that the texture can be drawn to as a render target. 
    // 3. The third thing we do is create a shader resource view of that texture so that 
    //    we can supply the rendered data to calling objects
    // 4. This function will also create a projection and ortho matrix for correct 
    //    perspective rendering of the render texture, since the dimensions of the render
    //    texture may vary. Remember to always keep the aspect ratio of this render
    //    to texture the same as the aspect ratio of where the texture will be used, 
    //    or there will be some size distortion.

    try
    {
        CAssert::True(spec.name[0] != '\0',                            "name for frame buffer isn't specified!");
        CAssert::True((spec.width > 0) && (spec.height > 0),           "wrong texture dimensions");
        CAssert::True((spec.nearZ > 0.0f) && (spec.nearZ < spec.farZ), "wrong screen near or depth values");

        // store the basic params
        spec_ = spec;

        // check if passed formats are valid
        UINT supportTex = 0;
        UINT supportRTV = 0;
        UINT supportSRV = 0;
        UINT supportDSV = 0;

        Render::GetD3dDevice()->CheckFormatSupport(spec_.texFormat, &supportTex);
        Render::GetD3dDevice()->CheckFormatSupport(spec_.rtvFormat, &supportRTV);
        Render::GetD3dDevice()->CheckFormatSupport(spec_.srvFormat, &supportSRV);
        Render::GetD3dDevice()->CheckFormatSupport(spec_.dsvFormat, &supportDSV);

        CAssert::True(supportTex & D3D11_FORMAT_SUPPORT_TEXTURE2D,     "invalid format: texture");
        CAssert::True(supportRTV & D3D11_FORMAT_SUPPORT_RENDER_TARGET, "invalid format: Render Target");
        CAssert::True(supportSRV & D3D11_FORMAT_SUPPORT_SHADER_SAMPLE, "invalid format: Shader Resource");
        CAssert::True(supportDSV & D3D11_FORMAT_SUPPORT_DEPTH_STENCIL, "invalid format: Depth-Stencil");

        // prevent memory leakage
        Shutdown();

        CreateRenderTargetTexture();
        CreateRenderTargetView();
        CreateShaderResourceView();
        CreateDepthStencilBuffer();
        CreateDepthStencilView();
        SetupViewportAndMatrices();

        isInit_ = true;
    }
    catch (EngineException & e)
    {
        Shutdown();
        LogErr(LOG, e.what());
        LogErr(LOG, "can't init a frame buffer: %s", spec.name);
        return false;
    }

    return true;
}

//---------------------------------------------------------
// handle window resizing
//---------------------------------------------------------
void FrameBuffer::ResizeBuffers(const int w, const int h)
{
    try
    {
        spec_.width = w;
        spec_.height = h;


        // 1. Clear render targets from device context
        //    crear the previous window size specific context
        assert(0 && "FIXME");

        //ID3D11RenderTargetView* nullViews[] = { nullptr };
        //Render::g_Render.SetRenderTargets(_countof(nullViews), nullViews, nullptr);

        // 2. Release rendering target
        SafeRelease(&pDepthStencilBuffer_);
        SafeRelease(&pDepthStencilView_);
        SafeRelease(&pShaderResourceView_);
        SafeRelease(&pRenderTargetTex_);
        SafeRelease(&pRenderTargetView_);
        Render::GetD3dContext()->Flush();

        // 4. recreate the render target view, depth stencil buffer/view, and viewport
        CreateRenderTargetTexture();
        CreateRenderTargetView();
        CreateShaderResourceView();
        CreateDepthStencilBuffer();
        CreateDepthStencilView();
        SetupViewportAndMatrices();
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        Shutdown();
        throw EngineException("can't resize buffers for the framebuffer");
    }
}

//---------------------------------------------------------
// this func changes where we are currently rendering to. We are usually rendering
// to the back buffer (or another render texture), but when we call this function,
// we will now be rendering to this render texture.
// Note that we also need to set the viewport for this render texture, since
// the dimensions might be different that the back buffer or wherever we were
// rendering to before this function was called
//---------------------------------------------------------
void FrameBuffer::BindAndClear()
{
    Render::g_Render.PushRenderTargets(1, &pRenderTargetView_, pDepthStencilView_);
    Render::g_Render.PushViewport(&viewport_);

    Render::g_Render.ClearRenderTargets();
    Render::g_Render.ClearDepthStencilView(D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

void FrameBuffer::Unbind()
{
    Render::g_Render.PopRenderTargets();
    Render::g_Render.PopViewport();
}

// ====================================================================================
//                               private methods
// ====================================================================================

//---------------------------------------------------------
// Desc:   create a render target texture buffer
//---------------------------------------------------------
void FrameBuffer::CreateRenderTargetTexture()
{
    HRESULT hr = S_OK;
    D3D11_TEXTURE2D_DESC desc;
    ZeroMemory(&desc, sizeof(desc));

    // setup the render target texture description
    desc.Width              = spec_.width;
    desc.Height             = spec_.height;
    desc.MipLevels          = 1;
    desc.ArraySize          = 1;
    desc.Format             = spec_.texFormat;
    desc.SampleDesc.Count   = 1;
    desc.Usage              = D3D11_USAGE_DEFAULT;
    desc.BindFlags          = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    desc.CPUAccessFlags     = 0;
    desc.MiscFlags          = 0;

    // create the render target texture
    hr = Render::GetD3dDevice()->CreateTexture2D(&desc, nullptr, &pRenderTargetTex_);
    CAssert::NotFailed(hr, "can't create the render target texture");
}

//---------------------------------------------------------

void FrameBuffer::CreateRenderTargetView()
{
    HRESULT hr = S_OK;
    D3D11_RENDER_TARGET_VIEW_DESC desc;
    ZeroMemory(&desc, sizeof(desc));

    // setup the description of the render target view
    desc.Format             = spec_.rtvFormat;
    desc.ViewDimension      = D3D11_RTV_DIMENSION_TEXTURE2D;
    desc.Texture2D.MipSlice = 0;

    // create the render target view
    hr = Render::GetD3dDevice()->CreateRenderTargetView(pRenderTargetTex_, &desc, &pRenderTargetView_);
    CAssert::NotFailed(hr, "can't create the render target view");
}

//---------------------------------------------------------
// create a shader resource view related to the render target
//---------------------------------------------------------
void FrameBuffer::CreateShaderResourceView()
{
    HRESULT hr = S_OK;
    D3D11_SHADER_RESOURCE_VIEW_DESC desc;
    ZeroMemory(&desc, sizeof(desc));

    // setup the description of the shader resource view
    desc.Format                    = spec_.srvFormat;
    desc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
    desc.Texture2D.MostDetailedMip = 0;
    desc.Texture2D.MipLevels       = 1;

    // create the shader resource view
    hr = Render::GetD3dDevice()->CreateShaderResourceView(pRenderTargetTex_, &desc, &pShaderResourceView_);
    CAssert::NotFailed(hr, "can't create the shader resource view");
}

//---------------------------------------------------------

void FrameBuffer::CreateDepthStencilBuffer()
{
    HRESULT hr = S_OK;
    D3D11_TEXTURE2D_DESC desc;
    ZeroMemory(&desc, sizeof(desc));

    // set up the description of the depth buffer
    desc.Width              = spec_.width;
    desc.Height             = spec_.height;
    desc.MipLevels          = 1;
    desc.ArraySize          = 1;
    desc.Format             = spec_.dsvFormat;;
    desc.SampleDesc.Count   = 1;
    desc.SampleDesc.Quality = 0;
    desc.Usage              = D3D11_USAGE_DEFAULT;
    desc.BindFlags          = D3D11_BIND_DEPTH_STENCIL;
    desc.CPUAccessFlags     = 0;
    desc.MiscFlags          = 0;

    // create the texture for the depth buffer using the filled out description
    hr = Render::GetD3dDevice()->CreateTexture2D(&desc, nullptr, &pDepthStencilBuffer_);
    CAssert::NotFailed(hr, "can't create the texture for the depth buffer");
}

//---------------------------------------------------------

void FrameBuffer::CreateDepthStencilView()
{
    HRESULT hr = S_OK;
    D3D11_DEPTH_STENCIL_VIEW_DESC desc;
    ZeroMemory(&desc, sizeof(desc));

    // set up the depth stencil view description
    desc.Format             = spec_.dsvFormat;
    desc.ViewDimension      = D3D11_DSV_DIMENSION_TEXTURE2D;
    desc.Texture2D.MipSlice = 0;

    // create the depth stencil view
    hr = Render::GetD3dDevice()->CreateDepthStencilView(pDepthStencilBuffer_, nullptr, &pDepthStencilView_);
    CAssert::NotFailed(hr, "can't create the depth stencil view");
}

//---------------------------------------------------------

void FrameBuffer::SetupViewportAndMatrices()
{
    const float w  = (float)spec_.width;
    const float h  = (float)spec_.height;
    const float zn = spec_.nearZ;
    const float zf = spec_.farZ;

    // Setup the viewport for rendering
    viewport_.TopLeftX = 0;
    viewport_.TopLeftY = 0;
    viewport_.Width    = w;
    viewport_.Height   = h;
    viewport_.MinDepth = 0;
    viewport_.MaxDepth = 1;

    // setup the projection matrix
    projection_ = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PIDIV4, w/h, zn, zf);

    // create an orthographic projection matrix for 2D rendering
    orthoMatrix_ = DirectX::XMMatrixOrthographicLH(w, h, zn, zf);
}

} // namespace
