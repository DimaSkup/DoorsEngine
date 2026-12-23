/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: depth_pass.h
    Desc:     all the stuff handling depth pre-pass + ambient occlusion

    Created:  16.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <Common/render_types.h>            // from the Render module
#include <ECS/Entity/entity_mgr.h>
#include <DirectXMath.h>

namespace Core
{

class DepthPass
{
public:
    void PrepareStatic(const cvector<EntityID>& entts,
                       ECS::EntityMgr* pEnttMgr,
                       Render::RenderCacheDepth& cache,
                       DirectX::XMMATRIX& viewProj);

    void PrepareDynamic(const cvector<EntityID>& entts,
                        ECS::EntityMgr* pEnttMgr,
                        Render::RenderCacheDepth& cache);

    void Render();

private:
    void PrepareStaticHelper(const cvector<EntityID>& entts,
                             ECS::EntityMgr* pEnttMgr,
                             Render::RenderCacheDepth& cache,
                             DirectX::XMMATRIX& viewProj);

    void PrepareDynamicHelper(const cvector<EntityID>& entts,
                              ECS::EntityMgr* pEnttMgr,
                              Render::RenderCacheDepth& cache);
    void RenderHelper();
};

} // namespace
