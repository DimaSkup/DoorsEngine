/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: collisions.cpp
    Desc:     collisions functional

    Created:  19.05.2026 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "collisions.h"
#include "../Model/model_mgr.h"
#include <Render/CRender.h>

namespace Core
{

// internal usings
using DirectX::XMFLOAT3;
using DirectX::XMVECTOR;
using DirectX::XMMATRIX;

//---------------------------------------------------------
// Desc:  calculate intersection between a ray and some entity or terrain;
//        the ray goes from camera pos to coordinate calculated
//        by input screen sx, sy pixel coordinate;
//
// Out:   - outData:  output container for calculated intersection data
//---------------------------------------------------------
bool Collisions::TestRayIntersectEntts(
    const XMVECTOR& rayOrigW,
    const XMVECTOR& rayDirW,
    ECS::EntityMgr* pEnttMgr,
    IntersectionData& outData) const
{
    assert(pEnttMgr);

    const EntityID playerId  = pEnttMgr->nameSys_.GetIdByName("player");

    // ...and in local space
    XMVECTOR rayOrigL = {0,0,0};
    XMVECTOR rayDirL  = {0,0,1};

    // the distance along the ray where the intersection occurs
    float tmin = FLT_MAX;  


    // go through each visible entt and check if we have an intersection with it
    for (const EntityID enttId : pEnttMgr->renderSys_.GetAllVisibleEntts())
    {
        if (enttId == playerId)
            continue;

        RayEnttTest(pEnttMgr, enttId, rayOrigW, rayDirW, tmin, outData, rayOrigL, rayDirL);
    }

    // if we didn't intersect any entity...
    if (outData.enttId == 0)
        return false;

    // transform triangle's points from local to world space
    const XMMATRIX& world = pEnttMgr->transformSys_.GetWorld(outData.enttId);

    GatherIntersectionData(world, rayOrigL, rayDirL, rayOrigW, rayDirW, tmin, outData);
    return true;
}

//---------------------------------------------------------
// Desc:  calculate a normal vector by 3 input positions
//---------------------------------------------------------
Vec3 CalcNormalVec(const XMFLOAT3& p0, const XMFLOAT3& p1, const XMFLOAT3& p2)
{
    using namespace DirectX;

    const XMVECTOR pos0 = XMLoadFloat3(&p0);
    const XMVECTOR pos1 = XMLoadFloat3(&p1);
    const XMVECTOR pos2 = XMLoadFloat3(&p2);

    const XMVECTOR e0 = XMVectorSubtract(pos1, pos0);
    const XMVECTOR e1 = XMVectorSubtract(pos2, pos0);

    const XMVECTOR n = XMVector3Normalize(XMVector3Cross(e1, e0));

    return ToVec3(n);
}

//---------------------------------------------------------
// Desc:  ray/entity test (test ray agains each mesh of entity's model)
//---------------------------------------------------------
void Collisions::RayEnttTest(
    ECS::EntityMgr* pEnttMgr,
    const EntityID enttId,
    const XMVECTOR& rayOrigW,
    const XMVECTOR& rayDirW,
    float& tmin,
    IntersectionData& outData,
    XMVECTOR& outRayOrigL,
    XMVECTOR& outRayDirL) const
{
    assert(pEnttMgr);
    using namespace DirectX;

    const ModelID modelId = pEnttMgr->modelSys_.GetModelIdRelatedToEntt(enttId);
    const Model&    model = g_ModelMgr.GetModelById(modelId);

    // transform ray to model's local space
    const XMMATRIX& invWorld = pEnttMgr->transformSys_.GetInvWorld(enttId);
    const XMVECTOR  rayOrigL = XMVector3Transform(rayOrigW, invWorld);
    const XMVECTOR  rayDirL  = XMVector3Normalize(XMVector3TransformNormal(rayDirW, invWorld));

    // the length of the ray from origin to the intersection point with the AABB
    float dist = 0;

    // ray/AABB test
    if (!model.GetModelAABB().Intersects(rayOrigL, rayDirL, dist))
        return;

    // ray/model test (test ray agains each mesh of the model)
    if (!RayModelTest(&model, rayOrigL, rayDirL, tmin, outData))
        return;

    outData.enttId = enttId;
    outData.modelId = modelId;

    outRayOrigL = rayOrigL;
    outRayDirL = rayDirL;
}
 
//---------------------------------------------------------
// Desc:  execute ray/model test
//---------------------------------------------------------
bool Collisions::RayModelTest(
    const Model* pModel,
    const XMVECTOR& rayOrigin,
    const XMVECTOR& rayDir,
    float& tmin,
    IntersectionData& outData) const
{
    assert(pModel);

    const Vertex3D* vertices = pModel->GetVertices();
    const UINT*     indices  = pModel->GetIndices();
    bool          bIntersect = false;

    const MeshGeometry& meshes = pModel->GetMeshes();

    for (int i = 0; i < pModel->GetNumSubsets(); ++i)
    {
        const Subset& mesh = meshes.subsets_[i];
        const uint32 vertexStart = mesh.vertexStart;

        for (uint32 baseIdx = mesh.indexStart; baseIdx < mesh.indexStart + mesh.indexCount; baseIdx += 3)
        {
            const UINT i0 = indices[baseIdx + 0];
            const UINT i1 = indices[baseIdx + 1];
            const UINT i2 = indices[baseIdx + 2];

            // vertices for this triangle
            const XMVECTOR v0 = XMLoadFloat3(&vertices[vertexStart + i0].pos);
            const XMVECTOR v1 = XMLoadFloat3(&vertices[vertexStart + i1].pos);
            const XMVECTOR v2 = XMLoadFloat3(&vertices[vertexStart + i2].pos);

            float t = 0.0f;

            if (!DirectX::TriangleTests::Intersects(rayOrigin, rayDir, v0, v1, v2, t))
                continue;

            if (t > tmin)
                continue;

            // this is the new nearest picked entt and its triangle
            tmin = t;
            outData.idxV0 = vertexStart+i0;
            outData.idxV1 = vertexStart+i1;
            outData.idxV2 = vertexStart+i2;
            bIntersect = true;
        }
    }

    return bIntersect;
}

//---------------------------------------------------------
// Desc:  gather and calculate data about intersection of a ray and some entity
// 
// Args:  - rayOrigL, rayDirL:  ray's origin and direction in local space
//        - rayOrigW, rayDirW:  ... in world space
//        - t:                  the distance along the ray where the intersection occurs
// Out:   - outData:            output container for calculated intersection data
//---------------------------------------------------------
void Collisions::GatherIntersectionData(
    const XMMATRIX& world,
    const XMVECTOR& rayOrigL,
    const XMVECTOR& rayDirL,
    const XMVECTOR& rayOrigW,
    const XMVECTOR& rayDirW,
    const float t,
    IntersectionData& outData) const
{
    using namespace DirectX;

    const Model&    model = g_ModelMgr.GetModelById(outData.modelId);
    const Vertex3D* verts = model.GetVertices();
    const Vertex3D&    v0 = verts[outData.idxV0];
    const Vertex3D&    v1 = verts[outData.idxV1];
    const Vertex3D&    v2 = verts[outData.idxV2];

    // vertices positions in local space
    const XMVECTOR posL[3] = {
        XMLoadFloat3(&v0.pos),
        XMLoadFloat3(&v1.pos),
        XMLoadFloat3(&v2.pos)
    };

    // vertices positions in world space
    const XMVECTOR posW[3] = {
        XMVector3TransformCoord(posL[0], world),
        XMVector3TransformCoord(posL[1], world),
        XMVector3TransformCoord(posL[2], world)
    };

    // store endpoints of the intersected triangle
    XMFLOAT3 pos0, pos1, pos2;

    XMStoreFloat3(&pos0, posW[0]);
    XMStoreFloat3(&pos1, posW[1]);
    XMStoreFloat3(&pos2, posW[2]);

    outData.vx0 = pos0.x;
    outData.vy0 = pos0.y;
    outData.vz0 = pos0.z;

    outData.vx1 = pos1.x;
    outData.vy1 = pos1.y;
    outData.vz1 = pos1.z;

    outData.vx2 = pos2.x;
    outData.vy2 = pos2.y;
    outData.vz2 = pos2.z;

    // calc intersection point in local space and transform it to world space
    const XMVECTOR intersectPL = rayOrigL + rayDirL * t;
    const XMVECTOR intersectPW = XMVector3TransformCoord(intersectPL, world);
    XMFLOAT3 intersect;
    XMStoreFloat3(&intersect, intersectPW);

    // store origin of the ray (in world space)
    XMFLOAT3 rayOrig;
    XMStoreFloat3(&rayOrig, rayOrigW);

    outData.rayOrigX = rayOrig.x;
    outData.rayOrigY = rayOrig.y;
    outData.rayOrigZ = rayOrig.z;

    // store intersection point (in world space)
    outData.px = intersect.x;
    outData.py = intersect.y;
    outData.pz = intersect.z;

    // calc and store a distance to the intersection point
    outData.distToIntersect = XMVectorGetX(XMVector3Length(rayOrigW - intersectPW));

    // ...and a normal vec of the intersected triangle (in world space)
    const Vec3 rayDir = ToVec3(rayDirW);
    Vec3 normal = CalcNormalVec(pos0, pos1, pos2);

    if (Vec3Dot(normal, rayDir) > 0)
    {
        normal.x = -normal.x;
        normal.y = -normal.y;
        normal.z = -normal.z;
    }

    outData.nx = normal.x;
    outData.ny = normal.y;
    outData.nz = normal.z;
}

//---------------------------------------------------------
// PICKING OF ENTITY IN THE EDITOR
// 
// Args:  sx, sy - screen pixel coords
// 
// Out:   0      - there is no entity, we didn't select any
//        ID     - we selected some entity so return its ID
//---------------------------------------------------------
EntityID Collisions::TestEnttSelection(ECS::EntityMgr* pEnttMgr, int sx, int sy)
{
    using namespace DirectX;

    assert(pEnttMgr);

    // input 2d screen coords => 3d ray in world space 
    XMVECTOR rayOrigW;
    XMVECTOR rayDirW;
    const EntityID camId = pEnttMgr->cameraSys_.GetActiveCamera();
    pEnttMgr->cameraSys_.ScreenToWorld(camId, sx, sy, rayOrigW, rayDirW);


    EntityID selectedEnttId = 0;    // no entity is picked by default
    float tmin = FLT_MAX;           // the distance along the ray where the intersection occurs
    float dist = 0;                 // the length of the ray from origin to the intersection point with the AABB

    // go through each visible entt and check if we have an intersection with it
    for (const EntityID enttId : pEnttMgr->renderSys_.GetAllVisibleEntts())
    {
        // RAY: world => local space
        const XMMATRIX& invW = pEnttMgr->transformSys_.GetInvWorld(enttId);
        XMVECTOR rayOrigL = XMVector3TransformCoord(rayOrigW, invW);
        XMVECTOR rayDirL  = XMVector3Normalize(XMVector3TransformNormal(rayDirW, invW));

        // RAY vs AABB
        const ModelID modelId = pEnttMgr->modelSys_.GetModelIdRelatedToEntt(enttId);
        const Model&    model = g_ModelMgr.GetModelById(modelId);
        
        if (!model.GetModelAABB().Intersects(rayOrigL, rayDirL, dist))
            continue;

        const Vertex3D* verts = model.GetVertices();
        const UINT*   indices = model.GetIndices();

        // RAY vs TRIANGLES
        const MeshGeometry& meshes = model.GetMeshes();

        for (int i = 0; i < model.GetNumSubsets(); ++i)
        {
            const Subset& mesh = meshes.subsets_[i];
            const uint32 vertexStart = mesh.vertexStart;

            for (uint32 baseIdx = mesh.indexStart; baseIdx < mesh.indexStart+mesh.indexCount; baseIdx += 3)
            {
                const UINT i0 = indices[baseIdx + 0];
                const UINT i1 = indices[baseIdx + 1];
                const UINT i2 = indices[baseIdx + 2];

                // vertices for this triangle
                const XMVECTOR v0 = XMLoadFloat3(&verts[vertexStart + i0].pos);
                const XMVECTOR v1 = XMLoadFloat3(&verts[vertexStart + i1].pos);
                const XMVECTOR v2 = XMLoadFloat3(&verts[vertexStart + i2].pos);

                float t = 0.0f;

                if (!DirectX::TriangleTests::Intersects(rayOrigL, rayDirL, v0, v1, v2, t))
                    continue;

                if (t > tmin)
                    continue;

                // this is the new nearest picked entt
                tmin = t;
                selectedEnttId = enttId;
            }
        }
    }

    // print a msg about selection of the entity
    if (selectedEnttId)
    {
        const char* name = pEnttMgr->nameSys_.GetNameById(selectedEnttId);

        SetConsoleColor(YELLOW);
        LogMsg("picked entt (id: %" PRIu32 "; name: % s)", selectedEnttId, name);
        SetConsoleColor(RESET);
    }

    // return ID of the selected entt, or 0 if we didn't pick any
    return selectedEnttId;
}

} // namespace
