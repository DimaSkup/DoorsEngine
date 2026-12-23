/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: shadow_pass.h
    Desc:     all the stuff related to creation and rendering of shadow maps

    Created:  15.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include <ECS/Entity/entity_mgr.h>
#include <Common/render_types.h>            // from the Render module
#include <Render/shadow_map.h>

namespace Core
{


class ShadowPass
{
public:
    ~ShadowPass();

    void InitShadowMap();
    void SetSceneBounds(const Vec3& center, const float radius);
    void BuildShadowTransform(ECS::EntityMgr* pEnttMgr);

    void PrepareStatic(
        const cvector<EntityID>& entts,
        ECS::EntityMgr* pEnttMgr,
        Render::RenderCacheDepth& cache);

    void PrepareDynamic(
        const cvector<EntityID>& entts,
        ECS::EntityMgr* pEnttMgr,
        Render::RenderCacheDepth& cache);

    void Render();

    inline const DirectX::XMMATRIX& GetLightView()       const { return lightView_; }
    inline const DirectX::XMMATRIX& GetLightProj()       const { return lightProj_; }
    inline const DirectX::XMMATRIX& GetShadowTransform() const { return shadowTransform_; }

private:
    void RenderInstancesMasked(
        const cvector<Render::InstanceBatchDepth>& instanceBatches,
        UINT& startInstanceLocation);

    void RenderInstancesOpaque(
        const cvector<Render::InstanceBatchDepth>& instanceBatches,
        UINT& startInstanceLocation);

    void RenderAnimatedEntts(const EntityID enttId, ECS::EntityMgr* pEnttMgr);

    void RenderTerrain();

private:
    static const int shadowMapSize_ = 8192;
    Render::ShadowMap* pShadowMap_ = nullptr;

    DirectX::BoundingSphere sceneBounds_;
    DirectX::XMMATRIX lightView_;
    DirectX::XMMATRIX lightProj_;
    DirectX::XMMATRIX shadowTransform_;
};

} // namespace
