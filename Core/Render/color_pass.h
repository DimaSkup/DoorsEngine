/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: color_pass.h
    Desc:     all the stuff related to creation and rendering of color and lighting

    Created:  15.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include <Common/render_types.h>            // from the Render module
#include <ECS/Entity/entity_mgr.h>
#include <cvector.h>

namespace Core
{

class ColorPass
{
public:
    void PrepareStatic(
        cvector<EntityID>& entts,
        ECS::EntityMgr* pEnttMgr,
        Render::RenderCacheColorPass& cache);

    void PrepareDynamic(
        const cvector<EntityID>& entts,
        ECS::EntityMgr* pEnttMgr,
        Render::RenderCacheColorPass& cache);

    void Render(ECS::EntityMgr* pEnttMgr);

    //-----------------------------------------------------

private:
    void PrepareStaticHelper(
        cvector<EntityID>& entts,
        ECS::EntityMgr* pEnttMgr,
        Render::RenderCacheColorPass& cache);

    void PrepareDynamicHelper(
        const cvector<EntityID>& entts,
        ECS::EntityMgr* pEnttMgr,
        Render::RenderCacheColorPass& cache);

    void RenderHelper(ECS::EntityMgr* pEnttMgr);

    //-----------------------------------------------------

    void RenderPlayerWeapon(ECS::EntityMgr* pEnttMgr);
    void RenderSkinnedModel(ECS::EntityMgr* pEnttMgr, const EntityID enttId);
    
    void RenderGrass();
    void RenderTerrain();
    void RenderDecals();
    void RenderSkyDome();
    void RenderSkyClouds();
    void RenderInstanceGroups(const cvector<Render::InstanceBatch>& batches, UINT& startInstanceLocation);
    void RenderParticles(ECS::EntityMgr* pEnttMgr);
};

} // namespace
