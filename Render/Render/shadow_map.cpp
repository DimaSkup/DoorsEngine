// 24.04.2026 by DimaSkup
#include "../Common/pch.h"
#include "shadow_map.h"
#include "CRender.h"

namespace Render
{

//---------------------------------------------------------
// Desc:  create a texture of the specified dimensions, views and viewport.
//---------------------------------------------------------
ShadowMap::ShadowMap(const UINT width, const UINT height) :
    width_(width),
    height_(height),
    pDepthMapSRV_(nullptr),
    pDepthMapDSV_(nullptr)
{
    ID3D11Device* pDevice = g_Render.GetDevice();
    assert(pDevice);

    if (width == 0 || height == 0)
        LogFatal(LOG, "invalid width or height (w: %u,  h: %u)", width, height);

    // viewport that matches the shadow map dimensions
    viewport_.TopLeftX  = 0.0f;
    viewport_.TopLeftY  = 0.0f;
    viewport_.Width     = (float)width;
    viewport_.Height    = (float)height;
    viewport_.MinDepth  = 0.0f;
    viewport_.MaxDepth  = 1.0f;

    // use typeless format because the DSV is going to interpret the bits
    // as DXGI_FORMAT_D24_UNORM_S8_UINT, whereas the SRV is going to interpret
    // the bits as DXGI_FORMAT_R24_UNORM_X8_TYPELESS
    D3D11_TEXTURE2D_DESC texDesc;
    memset(&texDesc, 0, sizeof(texDesc));

    texDesc.Width               = width;
    texDesc.Height              = height;
    texDesc.MipLevels           = 1;
    texDesc.ArraySize           = 1;
    texDesc.Format              = DXGI_FORMAT_R24G8_TYPELESS;
    texDesc.SampleDesc.Count    = 1;
    texDesc.SampleDesc.Quality  = 0;
    texDesc.Usage               = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags           = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    texDesc.CPUAccessFlags      = 0;
    texDesc.MiscFlags           = 0;

    HRESULT hr = S_OK;
    ID3D11Texture2D* pDepthMap = nullptr;

    hr = pDevice->CreateTexture2D(&texDesc, 0, &pDepthMap);
    if (FAILED(hr))
        LogFatal(LOG, "failed to create a depth map");

    // create a depth stencil view
    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc;
    memset(&dsvDesc, 0, sizeof(dsvDesc));

    dsvDesc.Flags               = 0;
    dsvDesc.Format              = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsvDesc.ViewDimension       = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice  = 0;

    hr = pDevice->CreateDepthStencilView(pDepthMap, &dsvDesc, &pDepthMapDSV_);
    if (FAILED(hr))
    {
        SafeRelease(&pDepthMap);
        LogFatal(LOG, "can't create a depth-stencil view");
    }

    // create a shader resource view
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
    memset(&srvDesc, 0, sizeof(srvDesc));

    srvDesc.Format                      = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    srvDesc.ViewDimension               = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels         = texDesc.MipLevels;
    srvDesc.Texture2D.MostDetailedMip   = 0;

    hr = pDevice->CreateShaderResourceView(pDepthMap, &srvDesc, &pDepthMapSRV_);
    if (FAILED(hr))
    {
        Shutdown();
        SafeRelease(&pDepthMap);
        LogFatal(LOG, "can't create a shader resource view");
    }

    // view saves a reference to the texture so we can release our reference
    SafeRelease(&pDepthMap);
}

//---------------------------------------------------------
// Desc:  default destructor
//---------------------------------------------------------
ShadowMap::~ShadowMap()
{
    Shutdown();
}

//---------------------------------------------------------
// release all the shadow map related resources
//---------------------------------------------------------
void ShadowMap::Shutdown()
{
    SafeRelease(&pDepthMapSRV_);
    SafeRelease(&pDepthMapDSV_);
}

//---------------------------------------------------------
// Desc:  shadow mapping algorithm requires two render passes. In the first one,
//        we render the scene depth from the viewpoint of the light into the shadow map;
//        in the second pass, we render the scene as normal to the back buffer from
//        our "player" camera, but use the shadow map as a shader input to implement
//        the shadowing algorithm. So we provide a method to access the shader
//        resource view to the shadow map
//---------------------------------------------------------
ID3D11ShaderResourceView* ShadowMap::DepthMapSRV()
{
    return pDepthMapSRV_;
}

//---------------------------------------------------------
// Desc:  prepare the OM stage for rendering to the shadow map. Observe that we set
//        a null render target, which essentially disables color writes. This is because
//        when we render the scene to the shadow map, all we care about is the depth
//        values of the scene relative to the light source. Graphics cards are optimized
//        for only drawing depth; a depth only render pass is significantly faster that
//        drawing color and depth
//---------------------------------------------------------
void ShadowMap::BindDsvAndSetNullRenderTarget()
{
    // set null RTV bacause we render only depth values. So disable color writes.
    g_Render.PushRenderTargets(0, nullptr, pDepthMapDSV_);
    g_Render.PushViewport(&viewport_);
    g_Render.ClearDepthStencilView(D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

//---------------------------------------------------------
// detach shadow map stuff from the rendering pipeline
//---------------------------------------------------------
void ShadowMap::Unbind()
{
    g_Render.PopRenderTargets();
    g_Render.PopViewport();
}

}
