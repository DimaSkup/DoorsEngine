// 24.04.2026 by DimaSkup
#pragma once

#include <d3d11.h>

namespace Render
{

class ShadowMap
{
public:
    ShadowMap(const UINT width, const UINT height);
    ~ShadowMap();

    ID3D11ShaderResourceView* DepthMapSRV();

    void BindDsvAndSetNullRenderTarget();
    void Unbind();

private:
    void Shutdown();

    // restrict
    ShadowMap(const ShadowMap& rhs);
    ShadowMap& operator=(const ShadowMap& rhs);

private:
    UINT width_;
    UINT height_;

    ID3D11ShaderResourceView* pDepthMapSRV_;
    ID3D11DepthStencilView* pDepthMapDSV_;

    D3D11_VIEWPORT viewport_;
};

} // namespace
