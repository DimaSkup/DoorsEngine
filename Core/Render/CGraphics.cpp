// =================================================================================
// Filename: CGraphics.cpp
// Created:  14.10.22
// =================================================================================
#include <CoreCommon/pch.h>
#include <CoreCommon/sys.h>
#include <CoreCommon/sys_state.h>
#include <Engine/gpu_profiler.h>
#include "CGraphics.h"
#include "../Input/inputcodes.h"
#include "../Texture/texture_mgr.h"
#include "../Model/model_mgr.h"
#include "../Mesh/material_mgr.h"

// render passes
#include "shadow_pass.h"
#include "depth_pass.h"
#include "color_pass.h"
#include "debug_pass.h"
#include "post_fx_pass.h"
#include "editor_pass.h"

#include <Render/r_states.h>          // Render module
#include <Shaders/shader.h>           // Render module
#include "frame_buffer.h"

#include <math/frustum.h>
#include <math/intersection_tests.h>
#include <ECS/QuadTree/scene_object.h>
#include <ECS/QuadTree/quad_tree.h>
#include <Mesh/material.h>
#include <Model/grass_mgr.h>
#include <Model/animation_mgr.h>

using namespace DirectX;
using namespace Render;

namespace Core
{

// container for the light sources temp data during update process
struct LightTempData
{
    cvector<XMVECTOR>           dirLightsDirections;
    cvector<ECS::PointLight>    pointLightsData;
    cvector<XMFLOAT3>           pointLightsPositions;
    cvector<ECS::SpotLight>     spotLightsData;
    cvector<XMFLOAT3>           spotLightsPositions;
    cvector<XMFLOAT3>           spotLightsDirections;

    cvector<ECS::PointLight>    activePointLights;
} s_LightTmpData;

//---------------------------------------------------------

struct FrustumCullingTmpData
{
    void Resize(const size numRenderableEntts)
    {
        boundSpheres.resize(numRenderableEntts);
        idxsToVisEntts.resize(numRenderableEntts);
        enttsWorlds.resize(numRenderableEntts);
    }

    cvector<BoundingSphere> boundSpheres;
    cvector<index>          idxsToVisEntts;
    cvector<XMMATRIX>       enttsWorlds;
    cvector<XMFLOAT3>       positions;
};

static FrustumCullingTmpData s_tmpFrustumCullData;

//---------------------------------------------------------
// Desc:  default constructor and destructor
//---------------------------------------------------------
CGraphics::CGraphics()
{
  
    pShadowPass_ = new ShadowPass();
    pDepthPass_ = new DepthPass();
    pColorPass_ = new ColorPass();
    pDebugPass_ = new DebugPass();
    pPostFxPass_ = new PostFxPass();
    pEditorPass_ = new EditorPass();

    LogDbg(LOG, "constructor");
}

//---------------------------------------------------------

CGraphics::~CGraphics() 
{
    LogDbg(LOG, "start of destroying");
    Shutdown();
    LogDbg(LOG, "is destroyed");
}


// =================================================================================
//                             PUBLIC METHODS
// =================================================================================
void CGraphics::Init(HWND hwnd)
{
    // assert that ECS and render is already binded
    assert(pRender_  && "did you forget to bind the render?");
    assert(pEnttMgr_ && "did you forget to bind the ECS?");

    // initialize a frame buffer used for depth visualization
    FrameBufSpec fbSpec;
    memset(&fbSpec, 0, sizeof(fbSpec));

    snprintf(fbSpec.name, sizeof(fbSpec.name), "depth_visual");
    fbSpec.width     = GetD3D().GetWndWidth();
    fbSpec.height    = GetD3D().GetWndHeight();
#if 0
    fbSpec.texFormat = DXGI_FORMAT_R32_TYPELESS;
    fbSpec.rtvFormat = DXGI_FORMAT_R32_FLOAT;
    fbSpec.srvFormat = DXGI_FORMAT_R32_FLOAT;
    fbSpec.dsvFormat = DXGI_FORMAT_D32_FLOAT;
#else
    fbSpec.texFormat = DXGI_FORMAT_R32_FLOAT;
    fbSpec.rtvFormat = DXGI_FORMAT_R32_FLOAT;
    fbSpec.srvFormat = DXGI_FORMAT_R32_FLOAT;
    fbSpec.dsvFormat = DXGI_FORMAT_D32_FLOAT;

#endif
    fbSpec.nearZ     = INTERNAL_FRAME_BUF_NEAR_Z;
    fbSpec.farZ      = INTERNAL_FRAME_BUF_FAR_Z;

    assert(pDepthFB_ == nullptr);
    pDepthFB_ = new FrameBuffer();

    if (!pDepthFB_->Init(fbSpec))
        LogFatal(LOG, "can't initialize a frame buffer for depth visualization");
}

//---------------------------------------------------------
// Args:  camId:  identifier of a camera to get its data
// Out:   1. frustum in world space
//        2. camera parameters
//---------------------------------------------------------
void CGraphics::GetFrustumInWorld(
    const EntityID camId,
    Frustum& outFrustum,
    CameraParams& params)
{
    pEnttMgr_->cameraSys_.GetCameraParams(camId, params);

    // create a view frustum planes
    const float aspectRatio = params.viewportWidth / params.viewportHeight;
    const Frustum viewFrustum(params.fov, aspectRatio, params.zn, params.zf);

    // transform frustum to world space
    const Matrix invView = Matrix(params.invView);
    viewFrustum.Transform(outFrustum, invView);
}

//---------------------------------------------------------
// Desc:  update all the graphics stuff here
// Args:  - deltaTime:  time passed since the prev frame
//        - gameTime:   time passed since the start of the application
//---------------------------------------------------------
void CGraphics::Update(const float deltaTime, const float gameTime)
{
    // check to prevent fuck up
    assert(pEnttMgr_);
    assert(pRender_);

    gameTime_ = gameTime;

    ECS::TransformSystem&   transformSys = pEnttMgr_->transformSys_;
    ECS::NameSystem&        nameSys      = pEnttMgr_->nameSys_;

    CameraParams   camParams;
    Frustum        worldFrustum;
    SkyPlane&      skyPlane   = g_ModelMgr.GetSkyPlane();
    float          distFogged = 0;
    Terrain&       terrain    = g_ModelMgr.GetTerrain();

    EntityID camId = INVALID_ENTT_ID;

    // if frustum culling is locked we show in the editor only
    // scene parts which are visible by the game camera
    if (!bLockFrustumCull_)
        camId = pEnttMgr_->cameraSys_.GetActiveCamera();
    else
        camId = pEnttMgr_->nameSys_.GetIdByName("game_camera");

    UpdateCamera();
    GetFrustumInWorld(camId, worldFrustum, camParams);


    //
    // get visible entities: quad-tree search + frustum culling
    //
#if 1
    FrustumCulling(&camParams, &worldFrustum);
#else
    FrustumCullingEntts(worldFrustum);
    FrustumCullingParticles(worldFrustum);
    FrustumCullingPointLights(worldFrustum);
#endif

    // after this distance all the objects are completely fogged
    if (pRender_->IsFogEnabled())
        distFogged = pRender_->GetDistFogged();
    else
        distFogged = FLT_MAX;

    // update LOD and visibility for each terrain's patch
    g_ModelMgr.GetTerrain().Update(camParams, worldFrustum, distFogged);

    // update visibility of grass patches
    Vec3 camPos = { camParams.posX, camParams.posY, camParams.posZ };
    g_GrassMgr.Update(camPos, &worldFrustum);

    // update clouds positions
    skyPlane.Update(deltaTime);

    UpdateParticlesVB();


    // prepare data for rendering debug shapes
    if (pRender_->IsEnabledRenderPass(Render::PASS_DEBUG))
    {
        assert(pDebugPass_);
        pDebugPass_->Prepare(pEnttMgr_);
    }

    // Update shaders common data for this frame
    UpdateShadersDataPerFrame(deltaTime, gameTime);

    // push each 2D sprite into render list
    Push2dSpritesToRender();
}

//---------------------------------------------------------
// Args:  pCamParams - parameters of the currently active camera
//        pFrustum   - frustum volume in world space
//---------------------------------------------------------
void CGraphics::FrustumCulling(const CameraParams* pCamParams, const Frustum* pFrustum)
{
    assert(pCamParams);
    assert(pFrustum);

    const Matrix invView = Matrix(pCamParams->invView);

    // add frustum's AABB for rendering
    const Rect3d frustumBox = pFrustum->GetBoundBoxInWorld(&invView);

    // clamp search box to world
    Rect3d searchRect;
    Rect3d terrainBox = g_ModelMgr.GetTerrain().GetAABB();
    terrainBox.y1 = 160;
    IntersectRect3d(frustumBox, terrainBox, searchRect);

    SceneObject* pObj = pEnttMgr_->GetQuadTree().Search(searchRect, pFrustum);

    ECS::LightSystem&    lightSys       = pEnttMgr_->lightSys_;
    ECS::RenderSystem&   renderSys      = pEnttMgr_->renderSys_;
    ECS::ParticleSystem& particleSys    = pEnttMgr_->particleSys_;

    cvector<EntityID>& visEntts         = renderSys.GetAllVisibleEntts();
    cvector<EntityID>& visPointLights   = renderSys.GetVisiblePointLights();
    cvector<EntityID>& visEmitters      = particleSys.visEmitters_;

    visEntts.clear();
    visPointLights.clear();
    visEmitters.clear();

    // group entities according to its components
    // (the same entity may be in multiple groups at the same time)
    while (pObj)
    {
        const EntityID id    = pObj->GetId();
        const u32Flags flags = pEnttMgr_->GetComponents(id);

        // check if this entity have some components
        if (flags.TestBit(ECS::ModelComponent) && flags.TestBit(ECS::RenderedComponent))
            visEntts.push_back(id);

        else if (flags.TestBit(ECS::LightComponent))
            visPointLights.push_back(id);

        else if (flags.TestBit(ECS::ParticlesComponent))
        {
            // render only active and visible particle emitters
            if (pEnttMgr_->particleSys_.IsActive(id))
                visEmitters.push_back(id);
        }

        pObj = pObj->GetNextSearchLink();
    }

    // use as point lights only actual point lights
    for (index i = 0; i < visPointLights.size();)
    {
        if (lightSys.IsPointLight(visPointLights[i]))
        {
            i++;
            continue;
        }

        // swap n pop
        visPointLights[i] = visPointLights.back();
        visPointLights.pop_back();
    }
}

//---------------------------------------------------------
// Desc:   setup a ptr to render and ECS for using
//---------------------------------------------------------
void CGraphics::BindRender(Render::CRender* pRender)
{
    assert(pRender);
    pRender_ = pRender;
}

void CGraphics::BindECS(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);
    pEnttMgr_ = pEnttMgr;
}

//---------------------------------------------------------
// Desc:  render 3D scene
//---------------------------------------------------------
void CGraphics::Render3D()
{
    // shadow pass
    if (pRender_->IsEnabledRenderPass(Render::PASS_SHADOW))
    {
        assert(pShadowPass_);
        //PrepareShadowPass();
        pShadowPass_->Render();
        g_GpuProfiler.Timestamp(R_ShadowPass);
    }

    // depth pre-pass
    if (pRender_->IsEnabledRenderPass(Render::PASS_DEPTH))
    {
        assert(pDepthPass_);

        g_GpuProfiler.RenderStatBegin(R_DepthPrepass);
        PrepareDepthPass();
        pDepthPass_->Render();
        g_GpuProfiler.RenderStatEnd(R_DepthPrepass);

        if (pRender_->IsVisualizeDepth())
        {
            // reset raster state, blend state, depth-stencil state to default
            pRender_->ResetRenderStates();
            pDepthFB_->BindAndClear();

            ID3D11ShaderResourceView* pDepthSRV = GetD3D().GetDepthSRV();

            if (GetD3D().IsEnabled4xMSAA())
            {
                pRender_->SetTexturesPS(TEX_SLOT_DEPTH_MSAA, 1, &pDepthSRV);
                pRender_->BindShaderByName("DepthResolveShader");
            }
            else
            {
                pRender_->SetTexturesPS(TEX_SLOT_DEPTH, 1, &pDepthSRV);
                pRender_->BindShaderByName("VisualizeDepthShader");
            }

            pRender_->Draw(3, 0);
            pDepthFB_->Unbind();
        }
        

        g_GpuProfiler.Timestamp(R_DepthPrepass);
    }
    
    // color pass
    if (pRender_->IsEnabledRenderPass(Render::PASS_COLOR))
    {
        g_GpuProfiler.RenderStatBegin(R_ColorPass);

        PrepareColorPass();
        g_GpuProfiler.Timestamp(R_ColorPassBegin);
        pColorPass_->Render(pEnttMgr_);

        g_GpuProfiler.Timestamp(R_ColorPass);
        g_GpuProfiler.RenderStatEnd(R_ColorPass);
    }

    // debug shapes rendering pass
    if (pRender_->IsEnabledRenderPass(Render::PASS_DEBUG))
    {
        assert(pDebugPass_);
        pDebugPass_->Render(pEnttMgr_);
        g_GpuProfiler.Timestamp(R_DebugPass);
    }

    // post effects pass
    if (pRender_->IsEnabledRenderPass(Render::PASS_POST_FX))
    {
        assert(pPostFxPass_);
        pPostFxPass_->Render();
        g_GpuProfiler.Timestamp(R_PostFXPass);
    }
}

//---------------------------------------------------------
// Shutdowns the graphics rendering parts, releases the memory
//---------------------------------------------------------
void CGraphics::Shutdown()
{
    LogDbg(LOG, "graphics shutdown");

    SafeDelete(pShadowPass_);
    SafeDelete(pDepthPass_);
    SafeDelete(pColorPass_);
    SafeDelete(pDebugPass_);
    SafeDelete(pPostFxPass_);
    SafeDelete(pEditorPass_);
}


// =================================================================================
// Update / prepare scene
// =================================================================================

//---------------------------------------------------------
// SHADOW PASS:  prepare data for rendering
//---------------------------------------------------------
void CGraphics::PrepareShadowPass()
{
    assert(pShadowPass_);

    const cvector<EntityID>&  entts = pEnttMgr_->renderSys_.GetAllEnttsIds();
    Render::RenderCacheDepth& cache = pRender_->renderCacheDepthPass_;

    // build shadow transformation matrices (for shadow map)
    pShadowPass_->BuildShadowTransform(pEnttMgr_);

    // gather data for rendering
    pShadowPass_->PrepareStatic(entts, pEnttMgr_, cache);

    // update world matrices in the instanced buffer
    pRender_->UpdateInstanceBufWorlds(cache.worlds.data(), cache.worlds.size());
}

// --------------------------------------------------------
// DEPTH PASS:  prepare data for depth-only rendering
// --------------------------------------------------------
void CGraphics::PrepareDepthPass()
{
    assert(pDepthPass_);

    const cvector<EntityID>&  entts = pEnttMgr_->renderSys_.GetAllEnttsIds();
    Render::RenderCacheDepth& cache = pRender_->renderCacheDepthPass_;

    // gather data for rendering
    pDepthPass_->PrepareStatic(entts, pEnttMgr_, cache, viewProj_);

    // update world matrices in the instanced buffer
    //if (!cache.worlds.empty())
        pRender_->UpdateInstanceBufWorlds(cache.worlds.data(), cache.worlds.size());
}

// --------------------------------------------------------
// COLOR PASS:  prepare data for rendering
// --------------------------------------------------------
void CGraphics::PrepareColorPass()
{
    assert(pColorPass_);

    cvector<EntityID>&            entts = pEnttMgr_->renderSys_.GetAllVisibleEntts();
    Render::RenderCacheColorPass& cache = pRender_->renderCacheColorPass_;

    if (entts.size() == 0)
        return;

    // gather data for rendering
    pColorPass_->PrepareStatic(entts, pEnttMgr_, cache);

    // update instanced buffers
    pRender_->UpdateInstanceBufWorlds(
        cache.instancesBuf.worlds.data(),
        cache.instancesBuf.worlds.size());

    pRender_->UpdateInstanceBufMatColors(
        cache.instancesBuf.materials.data(),
        cache.instancesBuf.materials.size());
}

//---------------------------------------------------------
//---------------------------------------------------------
void CGraphics::UpdatePlayerPos(void)
{
    if (!Sys_IsGameMode())
        return;

    ECS::PlayerSystem& player = pEnttMgr_->playerSys_;
    XMFLOAT3        playerPos = player.GetPosition();
    Terrain&          terrain = g_ModelMgr.GetTerrain();
    const float   terrainSize = (float)terrain.heightMap_.GetWidth();

    // force the player to be always in world
    playerPos.x = clampf(playerPos.x, 0, terrainSize - 1);
    playerPos.z = clampf(playerPos.z, 0, terrainSize - 1);

    if (!player.IsFreeFlyMode())
    {
        // make player's offset by Y-axis to be always over the terrain even
        // when jump from lower to higher position
        const float groundLevel = terrain.GetScaledInterpolatedHeightAtPoint(playerPos.x, playerPos.z);
        const float minPlayerY  = groundLevel + player.GetOffsetOverTerrain();

        player.SetMinVerticalOffset(minPlayerY);
    }
}

//---------------------------------------------------------
// update the camera's states
//---------------------------------------------------------
void CGraphics::UpdateCamera(void)
{
    ECS::TransformSystem& transformSys = pEnttMgr_->transformSys_;
    ECS::CameraSystem&    camSys       = pEnttMgr_->cameraSys_;
    const EntityID        activeCamId  = camSys.GetActiveCamera();

    if (Sys_IsGameMode())
    {
        UpdatePlayerPos();

        g_SysState.cameraPos = ToVec3(pEnttMgr_->playerSys_.GetPosition());
        g_SysState.cameraDir = transformSys.GetDirVec3(activeCamId);
    }

    // we are in the editor mode
    else
    {
        g_SysState.cameraPos = transformSys.GetPosVec3(activeCamId);
        g_SysState.cameraDir = transformSys.GetDirVec3(activeCamId);
    }

    // update camera's matrices
    camSys.UpdateView(activeCamId);

    g_SysState.cameraView = camSys.GetView(activeCamId);
    g_SysState.cameraProj = camSys.GetProj(activeCamId);
    viewProj_             = g_SysState.cameraView * g_SysState.cameraProj;
}

//---------------------------------------------------------
// push 2d sprite to the render list
//---------------------------------------------------------
void CGraphics::Push2dSpritesToRender(void)
{
    ECS::SpriteSystem& spriteSys = pEnttMgr_->spriteSys_;
    const EntityID*      sprites = spriteSys.GetAllSpritesIds();

    Render::Sprite2D sprite;
    TexID texId = 0;

    for (index i = 0; i < spriteSys.GetNumAllSprites(); ++i)
    {
        spriteSys.GetData(
            sprites[i],
            texId,
            sprite.translucency,
            sprite.left,
            sprite.top,
            sprite.width,
            sprite.height);

        sprite.pSRV = g_TextureMgr.GetTexSRV(texId);
        pRender_->PushSpriteToRender(sprite);
    }

    const int wndWidth = g_Render.GetD3D().GetWndWidth();

#if 1
    // render a "scene depth" sprite
    assert(pDepthFB_);
    sprite.pSRV         = pDepthFB_->GetSRV();
    sprite.translucency = 1.0f;
    sprite.width        = 300;
    sprite.height       = sprite.width / pDepthFB_->GetAspect();
    sprite.left         = wndWidth - sprite.width;
    sprite.top          = 0;
    g_Render.PushSpriteToRender(sprite);
#endif
}

//---------------------------------------------------------
// Desc:   update vertex buffer with update particles before a new frame
//---------------------------------------------------------
void CGraphics::UpdateParticlesVB()
{
    ECS::ParticleSystem& particleSys = pEnttMgr_->particleSys_;
    const ECS::ParticlesRenderData& particlesData = particleSys.GetParticlesToRender();

    // prepare updated particles data for rendering
    VertexBuffer<BillboardSprite>& vb = g_ModelMgr.GetBillboardsBuffer();

    BillboardSprite* particlesBuf = (BillboardSprite*)particlesData.particles.data();
    const int numParticles        = (int)particlesData.particles.size();

    if (!particlesBuf || numParticles == 0)
        return;

    // update the vertex buffer with updated particles data
    if (!vb.UpdateDynamic(particlesBuf, numParticles))
    {
        LogErr(LOG, "didn't manage to update particles VB");
        return;
    }
}

//---------------------------------------------------------
// test all the renderable entities agains the world frustum
//---------------------------------------------------------
void CGraphics::FrustumCullingEntts(const Frustum& worldFrustum)
{
    ECS::EntityMgr&    mgr       = *pEnttMgr_;
    ECS::RenderSystem& renderSys = mgr.renderSys_;

    const cvector<EntityID>& rendEntts = renderSys.GetAllEnttsIds();
    cvector<EntityID>&       visEntts  = renderSys.GetAllVisibleEntts();

    size numVisEntts = 0;                                        // the number of currently visible entts

    if (rendEntts.size() == 0)
        return;

    FrustumCullingTmpData& tmpData = s_tmpFrustumCullData;
    tmpData.Resize(rendEntts.size());

    // get arr of bounding spheres for each renderable entt
    mgr.colliderSys_.GetBoundSpheres(
        rendEntts.data(),
        rendEntts.size(),
        tmpData.boundSpheres);

    // go through each entity and define if it is visible
    for (index idx = 0; idx < rendEntts.size(); ++idx)
    {
        tmpData.idxsToVisEntts[numVisEntts] = idx;

        const XMFLOAT3& c = tmpData.boundSpheres[idx].Center;
        const float     r = tmpData.boundSpheres[idx].Radius;

        numVisEntts += worldFrustum.TestSphere(Sphere(c.x, c.y, c.z, r));
    }

    // store ids of visible entts
    visEntts.resize(numVisEntts);

    for (index i = 0; i < numVisEntts; ++i)
        visEntts[i] = rendEntts[tmpData.idxsToVisEntts[i]];

    // this number of entities (instances) will be rendered onto the screen
    g_SysState.numDrawnEnttsInstances = (uint32)numVisEntts;
}

//--------------------------------------------------------
// Desc:  test which particles emitters are visible for this frame
//--------------------------------------------------------
void CGraphics::FrustumCullingParticles(const Frustum& worldFrustum)
{
    ECS::ParticleSystem&     particleSys = pEnttMgr_->particleSys_;
    cvector<EntityID>&       visEmitters = particleSys.visEmitters_;
    const cvector<EntityID>& allEmitters = particleSys.GetAllEmitters();

    visEmitters.clear();

    for (index i = 0; i < allEmitters.size(); ++i)
    {
        if (worldFrustum.TestRect(particleSys.GetEmitterWorldAABB(allEmitters[i])))
            visEmitters.push_back(allEmitters[i]);
    }

    //printf("vis emitters: %d\n", visEmitters.size());
}

//---------------------------------------------------------
// Desc:  cull invisible point lights so we don't use them
//        when calculate lighting in shaders
//---------------------------------------------------------
void CGraphics::FrustumCullingPointLights(const Frustum& worldFrustum)
{
    const ECS::LightSystem&     lightSys          = pEnttMgr_->lightSys_;
    const ECS::RenderSystem&    renderSys         = pEnttMgr_->renderSys_;

    const ECS::PointLights&     pointLights       = lightSys.GetPointLights();
    const size                  numAllPointLights = pointLights.data.size();

    cvector<EntityID>&          visPointLights    = renderSys.GetVisiblePointLights();
    cvector<DirectX::XMFLOAT3>& positions         = s_tmpFrustumCullData.positions;
    size                        numVisiblePointL  = 0;

    pEnttMgr_->transformSys_.GetPositions(
        pointLights.ids.data(),
        pointLights.ids.size(),
        positions);

    // define if we see point light if so we store its id
    visPointLights.resize(numAllPointLights);

    for (index i = 0; i < numAllPointLights; ++i)
    {
        const XMFLOAT3& p = positions[i];
        const Sphere  sph = { p.x, p.y, p.z, pointLights.data[i].range };

        if (worldFrustum.TestSphere(sph))
            visPointLights[numVisiblePointL++] = pointLights.ids[i];
    }

    visPointLights.resize(numVisiblePointL);
}

//---------------------------------------------------------
// Desc:   update shaders common data (some const buffers) for this frame: 
//         viewProj matrix, camera position, light sources data, etc.
// Args:   - dt:        the time passed since the prev frame
//         - gameTime:  the time passed since the start of the application
//---------------------------------------------------------
void CGraphics::UpdateShadersDataPerFrame(const float dt, const float gameTime)
{
    const SkyPlane& skyPlane   = g_ModelMgr.GetSkyPlane();

    ECS::CameraSystem&     camSys    = pEnttMgr_->cameraSys_;
    const EntityID         currCamId = camSys.GetActiveCamera();
    const ECS::CameraData& camData   = camSys.GetData(currCamId);

    // transform NDC space [-1,+1]^2 to texture space [0,1]^2
    const XMMATRIX toTexSpace =
    {
        0.5f,  0.0f, 0.0f, 0.0f,
        0.0f, -0.5f, 0.0f, 0.0f,
        0.0f,  0.0f, 1.0f, 0.0f,
        0.5f,  0.5f, 0.0f, 1.0f
    };
    pRender_->perFrameData_.toTexSpace = DirectX::XMMatrixTranspose(toTexSpace);

    // transform from world space into shadow map texture space
    pRender_->perFrameData_.shadowTransform = DirectX::XMMatrixTranspose(pShadowPass_->GetShadowTransform());

    const Vec3 camPos = camSys.GetPos(currCamId);
    pRender_->UpdateCbCamera(
        DirectX::XMMatrixTranspose(camData.view),
        DirectX::XMMatrixTranspose(camData.proj),
        camData.invView,
        DirectX::XMMatrixInverse(nullptr, camData.proj),
        XMFLOAT3{camPos.x, camPos.y, camPos.z},
        camData.nearZ,
        camData.farZ);

    // update matrix for transformation into SUN's light space
    const XMMATRIX& lightView = pShadowPass_->GetLightView();
    const XMMATRIX& lightProj = pShadowPass_->GetLightProj();
    pRender_->UpdateCbSunViewProj(DirectX::XMMatrixTranspose(lightView * lightProj));

    pRender_->UpdateCbViewProj(DirectX::XMMatrixTranspose(viewProj_));
    pRender_->UpdateCbTime(dt, gameTime);


    SetupLightsForFrame(pRender_->perFrameData_);

    // update const buffers with new data
    pRender_->UpdatePerFrame(pRender_->perFrameData_);

    // check if we have the sky entity
    const EntityID skyEnttId = pEnttMgr_->nameSys_.GetIdByName("sky");
    assert(skyEnttId != INVALID_ENTT_ID && "did you forget to create the skybox?");

    // update skybox offset
    const XMFLOAT3 skyOffset = pEnttMgr_->transformSys_.GetPosFloat3(skyEnttId);
    pRender_->UpdateCbSkyboxOffset(skyOffset.x, skyOffset.y, skyOffset.z);

    // update skyplane (clouds) params
    pRender_->UpdateCbSky(
        skyPlane.GetTranslation(0),
        skyPlane.GetTranslation(1),
        skyPlane.GetTranslation(2),
        skyPlane.GetTranslation(3),
        skyPlane.GetBrightness());
}

//---------------------------------------------------------
// Desc:  convert light source data from the ECS into Render format
//        (they are the same so we simply need to copy data)
//---------------------------------------------------------
void CGraphics::SetupLightsForFrame(Render::PerFrameData& outData)
{
    ECS::LightSystem&       lightSys         = pEnttMgr_->lightSys_;

    const ECS::DirLights&   dirLights        = lightSys.GetDirLights();
    const ECS::PointLights& pointLights      = lightSys.GetPointLights();
    const ECS::SpotLights&  spotLights       = lightSys.GetSpotLights();

    const size numAllDirLights               = lightSys.GetNumDirLights();
    const size numAllPointLights             = lightSys.GetNumPointLights();
    const size numAllSpotLights              = lightSys.GetNumSpotLights();

    const cvector<EntityID>& visPointLights  = pEnttMgr_->renderSys_.GetVisiblePointLights();
    const size numVisPointLights             = visPointLights.size();

    cvector<ECS::PointLight>& activePointL    = s_LightTmpData.activePointLights;
    cvector<XMFLOAT3>&        pointLPositions = s_LightTmpData.pointLightsPositions;
    cvector<ECS::SpotLight>&  spotLData       = s_LightTmpData.spotLightsData;
    cvector<XMVECTOR>&        dirLDirections  = s_LightTmpData.dirLightsDirections;

    // gather data of currently visible and active point light sources
    lightSys.GetPointLightsData(
        visPointLights.data(),
        visPointLights.size(),
        activePointL,
        pointLPositions);

    lightSys.GetSpotLightsData(
        spotLights.ids.data(),
        numAllSpotLights,
        spotLData,
        s_LightTmpData.spotLightsPositions,
        s_LightTmpData.spotLightsDirections);

    const int numActivePointLights = (int)activePointL.size();
    const int numActiveSpotLights  = (int)spotLData.size();

    g_SysState.numVisPointLight = (uint32)numActivePointLights;
    g_SysState.numVisSpotLight  = (uint32)numActiveSpotLights;

    // prepare enough memory for lights buffer
    outData.ResizeLightData((int)numAllDirLights, numActivePointLights, numActiveSpotLights);


    // ----------------------------------------------------
    // prepare point lights data

    if (numActivePointLights > 0)
    {
        // store light properties, range, and attenuation
        for (int i = 0; i < numActivePointLights; ++i)
        {
            outData.pointLights[i].ambient  = activePointL[i].ambient;
            outData.pointLights[i].diffuse  = activePointL[i].diffuse;
            outData.pointLights[i].specular = activePointL[i].specular;
            outData.pointLights[i].att      = activePointL[i].att;
            outData.pointLights[i].range    = activePointL[i].range;
}

        // store positions
        for (int i = 0; i < numActivePointLights; ++i)
        {
            outData.pointLights[i].position = pointLPositions[i];
        }
    }


    // ----------------------------------------------------
    // prepare data of directed lights

    for (index i = 0; i < numAllDirLights; ++i)
    {
        outData.dirLights[i].ambient  = dirLights.data[i].ambient;
        outData.dirLights[i].diffuse  = dirLights.data[i].diffuse;
        outData.dirLights[i].specular = dirLights.data[i].specular;
    }

    pEnttMgr_->transformSys_.GetDirections(
        dirLights.ids.data(),
        numAllDirLights,
        dirLDirections);

    for (int i = 0; XMVECTOR& direction : dirLDirections)
    {
        direction = DirectX::XMVector3Normalize(direction);
        DirectX::XMStoreFloat3(&outData.dirLights[i].direction, direction);
        ++i;
    }


    // ----------------------------------------------------
    // prepare data of spot lights

    if (numActiveSpotLights > 0)
    {
        for (index i = 0; i < numActiveSpotLights; ++i)
        {
            outData.spotLights[i].ambient   = spotLData[i].ambient;
            outData.spotLights[i].diffuse   = spotLData[i].diffuse;
            outData.spotLights[i].specular  = spotLData[i].specular;
            outData.spotLights[i].range     = spotLData[i].range;
            outData.spotLights[i].spot      = spotLData[i].spot;
            outData.spotLights[i].att       = spotLData[i].att;
        }

        for (int i = 0; const XMFLOAT3 & pos : s_LightTmpData.spotLightsPositions)
            outData.spotLights[i++].position = pos;

        for (int i = 0; XMFLOAT3& dir : s_LightTmpData.spotLightsDirections)
        {
            // normalize its direction here so we don't need to do it in our HLSL
            XMFloat3Normalize(dir);
            outData.spotLights[i++].direction = dir;
        }
    }
}

//---------------------------------------------------------
// Desc:  reset all the render states:
//        raster state, blend state, depth-stencil state, etc. to default
//---------------------------------------------------------
void CGraphics::ResetRenderStatesToDefault()
{
    pRender_->SwitchAlphaClipping(false);
    pRender_->ResetRenderStates();
}


//==================================================================================
// MODEL PREVIEW (for model editor, or model screenshot tool)
//==================================================================================


//==================================================================================
//                               COLLISIONS
//==================================================================================



//=============================================================================
// SHADOW MAPS STUFF
//=============================================================================

void CGraphics::InitShadowMap()
{
    assert(pShadowPass_);
    pShadowPass_->InitShadowMap();
}

void CGraphics::SetSceneBounds(Vec3 center, float radius)
{
    assert(center.x > 0 && center.y > 0 && center.z > 0);
    assert(radius > 0);
    assert(pShadowPass_);

    pShadowPass_->SetSceneBounds(center, radius);
}

} // namespace Core
