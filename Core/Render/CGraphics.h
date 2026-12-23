// =================================================================================
// Filename:     CGraphics.h
// Description:  controls all the main parts of rendering process:
//               mainly update frame data and prepare data for the rendering
// Revising:     07.11.22
// =================================================================================
#pragma once

#include <enum_pfx.h>
#include <camera_params.h>


// engine stuff
#include "../Engine/engine_configs.h"

// render stuff
#include "../Mesh/material.h"
#include "../Mesh/material_mgr.h"
#include "Render/d3dclass.h"            // from Render module
#include "Render/CRender.h"             // from Render module

// ECS
#include <ECS/Entity/entity_mgr.h>

#include <DirectXCollision.h>

//-----------------------------------------------------
// forward declaration (global namespace)
//-----------------------------------------------------
class Matrix;
class Frustum;

namespace Core
{

//-----------------------------------------------------
// forward declaration (pointer use only; for the Core namespace)
//-----------------------------------------------------
class Model;
class ShadowPass;
class DepthPass;
class ColorPass;
class DebugPass;
class PostFxPass;
class EditorPass;
class FrameBuffer;


//-----------------------------------------------------
// class name:  CGraphics
//-----------------------------------------------------
class CGraphics
{
public:
    CGraphics();
    ~CGraphics();

    // restrict a copying of this class instance
    CGraphics(const CGraphics& obj) = delete;
    CGraphics& operator=(const CGraphics& obj) = delete;


    void Init(HWND hwnd);
    void Shutdown();

    void Update(const float dt, const float totalGameTime);
    void Render3D();

    void BindRender(Render::CRender* pRender);
    void BindECS   (ECS::EntityMgr* pEnttMgr);

    //---------------------------------
    // render related methods
    //---------------------------------
    void GetFrustumInWorld        (const EntityID camId, Frustum& outFrustum, CameraParams& params);
    void FrustumCullingEntts      (const Frustum& worldFrustum);
    void FrustumCullingParticles  (const Frustum& worldFrustum);
    void FrustumCullingPointLights(const Frustum& worldFrustum);

    void InitShadowMap();

    void LockFrustumCulling(const bool onOff);
    bool IsLockedFrustumCulling(void) const;

    void SetSceneBounds(Vec3 center, float radius);

    inline ShadowPass* GetShadowPass() { return pShadowPass_; }
    inline DepthPass*  GetDepthPass()  { return pDepthPass_; }
    inline ColorPass*  GetColorPass()  { return pColorPass_; }
    inline DebugPass*  GetDebugPass()  { return pDebugPass_; }
    inline PostFxPass* GetPostFxPass() { return pPostFxPass_; }
    inline EditorPass* GetEditorPass() { return pEditorPass_; }

private:

    inline Render::D3DClass&    GetD3D()     const { return pRender_->GetD3D(); }
    inline ID3D11Device*        GetDevice()  const { return pRender_->GetDevice(); }
    inline ID3D11DeviceContext* GetContext() const { return pRender_->GetContext(); }

    //---------------------------------
    // updating
    //---------------------------------
    void FrustumCulling(const CameraParams* pCamParams, const Frustum* pFrustum);
    void PrepareShadowPass();
    void PrepareDepthPass();
    void PrepareColorPass();

    void UpdateParticlesVB        (void);
    void UpdateShadersDataPerFrame(const float dt, const float gameTime);
    void SetupLightsForFrame      (Render::PerFrameData& perFrameData);

    void UpdatePlayerPos        (void);
    void UpdateCamera           (void);
    void Push2dSpritesToRender  (void);
    void ResetRenderStatesToDefault();

public:
    DirectX::XMMATRIX       WVO_            = DirectX::XMMatrixIdentity();  // main_world * baseView * ortho
    DirectX::XMMATRIX       viewProj_       = DirectX::XMMatrixIdentity();  // view * projection

    DirectX::XMMATRIX       worldMatrix_    = DirectX::XMMatrixIdentity();  // main_world
    DirectX::XMMATRIX       baseViewMatrix_ = DirectX::XMMatrixIdentity();  // for UI rendering
    DirectX::XMMATRIX       orthoMatrix_    = DirectX::XMMatrixIdentity();  // for UI rendering

    Render::CRender*        pRender_  = nullptr;
    ECS::EntityMgr*         pEnttMgr_ = nullptr;

private:
    ShadowPass* pShadowPass_;
    DepthPass*  pDepthPass_;
    ColorPass*  pColorPass_;
    DebugPass*  pDebugPass_;
    PostFxPass* pPostFxPass_;
    EditorPass* pEditorPass_;

    FrameBuffer* pDepthFB_;

    float gameTime_ = 0;
    bool bLockFrustumCull_ = false;
};


//==================================================================================
// inline functions
//==================================================================================

//---------------------------------------------------------
// 1. turn on/off locking of the frustum culling for the scene camera
// 2. is frustum culling is locked?
//---------------------------------------------------------
inline void CGraphics::LockFrustumCulling(const bool onOff)
{
    bLockFrustumCull_ = onOff;
}

inline bool CGraphics::IsLockedFrustumCulling(void) const
{
    return bLockFrustumCull_;
}

} // namespace Core
