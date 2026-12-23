#include <CoreCommon/pch.h>
#include "post_fx_pass.h"
#include <Render/CRender.h>
#include <enum_pfx.h>

namespace Core
{

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
PostFxPass::PostFxPass()
{
    // check that all post effects definitions are setup properly
    static_assert(ARRAYSIZE(g_PostFxsNames) == NUM_POST_EFFECTS);
    static_assert(ARRAYSIZE(g_PostFxShaderName) == NUM_POST_EFFECTS);
}

//---------------------------------------------------------
// Desc:  render post-effects:  post process, depth visualization, etc.
//        (do it after the scene color and lighting have been rendered)
//---------------------------------------------------------
void PostFxPass::Render()
{
    Render::CRender* pRender = &Render::g_Render;

    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // FXAA is a kind of post-effects
    if (pRender->IsEnabledFXAA())
    {
        pRender->RenderFXAA();
        return;
    }

    // if execution of posts effects is turned off...
    if (!pRender->IsEnabledRenderPass(Render::PASS_POST_FX))
        return;

    // reset raster state, blend state, depth-stencil state to default
    pRender->ResetRenderStates();

    if (pRender->IsEnabledMSAA())
    {
        Render::D3DClass& d3d = pRender->GetD3D();
        ID3D11DeviceContext* pCtx = pRender->GetContext();

        // resolve MSAA -> single-sample (non MSAA)
        assert(d3d.postFxsPassTex_[0] && "resolved tex is wrong");
        assert(d3d.pMSAAColorTex_     && "MSAA color tex is wrong");
        pCtx->ResolveSubresource(d3d.postFxsPassTex_[0], 0, d3d.pMSAAColorTex_, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    }

    pRender->RenderPostFxs();
}

} // namespace
