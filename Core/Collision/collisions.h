/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: collisions.h
    Desc:     collisions functional

    Created:  19.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <ECS/Entity/entity_mgr.h>
#include <DirectXMath.h>

namespace Core
{

//-----------------------------------------------
// forward declaration (pointer use only)
//-----------------------------------------------
class Model;

//-----------------------------------------------
// class name:  Collisions
//-----------------------------------------------
class Collisions
{
public:
    bool TestRayIntersectEntts(
        const DirectX::XMVECTOR& rayOriginW,
        const DirectX::XMVECTOR& rayDirW,
        ECS::EntityMgr* pEnttMgr,
        IntersectionData& outData) const;

    // picking in the editor
    EntityID TestEnttSelection(ECS::EntityMgr* pEnttMgr, int sx, int sy);

private:
    void RayEnttTest(
        ECS::EntityMgr* pEnttMgr,
        const EntityID enttId,
        const DirectX::XMVECTOR& rayOrigW,
        const DirectX::XMVECTOR& rayDirW,
        float& tmin,
        IntersectionData& outData,
        DirectX::XMVECTOR& outRayOrigL,
        DirectX::XMVECTOR& outRayDirL) const;

    bool RayModelTest(
        const Model* pModel,
        const DirectX::XMVECTOR& rayOrigin,
        const DirectX::XMVECTOR& rayDir,
        float& tmin,
        IntersectionData& outData) const;

    void GatherIntersectionData(
        const DirectX::XMMATRIX& world,
        const DirectX::XMVECTOR& rayOrigL,
        const DirectX::XMVECTOR& rayDirL,
        const DirectX::XMVECTOR& rayOrigW,
        const DirectX::XMVECTOR& rayDirW,
        const float t,
        IntersectionData& outData) const;
};

} // namespace
