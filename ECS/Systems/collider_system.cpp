/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: collider_system.cpp
    Desc:     ECS system to handle bounding shapes of entities

    Created:  26.09.2024  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "collider_system.h"
#pragma warning (disable : 4996)

using namespace DirectX;

namespace ECS
{

// static arrays for internal purposes
static cvector<index> s_Idxs;

//**********************************************************************************
// PRIVATE INTERNAL HELPERS
//**********************************************************************************

//---------------------------------------------------------
// Desc:  compute a merged AABB based on input array of AABBs
//---------------------------------------------------------
BoundingBox ComputeMergedAABB(const BoundingBox* AABBs, const size count)
{
    assert(AABBs);
    assert(count > 0);

    XMVECTOR vMin{ FLT_MAX, FLT_MAX, FLT_MAX };
    XMVECTOR vMax{ FLT_MIN, FLT_MIN, FLT_MIN };

    // go through each subset (mesh)
    for (int i = 0; i < count; ++i)
    {
        // define min/max point of this mesh
        const XMVECTOR center = XMLoadFloat3(&AABBs[i].Center);
        const XMVECTOR extents = XMLoadFloat3(&AABBs[i].Extents);

        vMin = XMVectorMin(vMin, center - extents);
        vMax = XMVectorMax(vMax, center + extents);
    }

    // compute a model's AABB
    BoundingBox outAABB;
    XMStoreFloat3(&outAABB.Center, 0.5f * (vMin + vMax));
    XMStoreFloat3(&outAABB.Extents, 0.5f * (vMax - vMin));

    return outAABB;
}

//==================================================================================
// BOUNDING SYSTEM IMPLEMENTATION
//==================================================================================
ColliderSystem::ColliderSystem(Collider* pComponent, TransformSystem* pTransSys) :
    pColliderComponent_(pComponent),
    pTransformSys_(pTransSys)
{
    assert(pComponent);
    assert(pTransSys);

    // alloc memory ahead
    pComponent->ids.reserve(128);
    pComponent->data.reserve(128);
}

//---------------------------------------------------------
// Desc:  relocate world bounding box and world bounding sphere
//        according to current world position of entity by id
//---------------------------------------------------------
void ColliderSystem::TranslateWorldBoundings(const EntityID id)
{
    TranslateWorldBoundings(&id, 1);
}

void ColliderSystem::TranslateWorldBoundings(const EntityID* ids, const size count)
{
    assert(ids);
    assert(count > 0);

    for (index i = 0; i < count; ++i)
    {
        ColliderData& data = pColliderComponent_->data[GetIdx(ids[i])];
        const XMFLOAT3 pos = pTransformSys_->GetPosFloat3(ids[i]);

        // translate the center (in world space)
        data.worldCenter.x = data.localCenter.x + pos.x;
        data.worldCenter.y = data.localCenter.y + pos.y;
        data.worldCenter.z = data.localCenter.z + pos.z;
    }
}

//---------------------------------------------------------
// Desc:  recompute world bounding box and world bounding sphere
//        according to current world transformation of entity by id
//---------------------------------------------------------
void ColliderSystem::UpdateWorldBoundings(const EntityID id)
{
    UpdateWorldBoundings(&id, 1);
}

void ColliderSystem::UpdateWorldBoundings(const EntityID* ids, const size count)
{
    if (!ids || count <= 0)
    {
        LogErr(LOG, "invalid input args");
        return;
    }

    for (index i = 0; i < count; ++i)
    {
        const DirectX::XMMATRIX& W = pTransformSys_->GetWorld(ids[i]);

        ColliderData& data = GetData(ids[i]);
        const Vec3& c = data.localCenter;
        const Vec3& e = data.localExtents;

        // in local space
        const DirectX::BoundingSphere sphL = DirectX::BoundingSphere({ c.x, c.y, c.z }, data.radiusL);
        const DirectX::BoundingBox    boxL = DirectX::BoundingBox({ c.x, c.y, c.z }, { e.x, e.y, e.z });

        // in world space
        DirectX::BoundingSphere sphW;
        DirectX::BoundingBox boxW;

        // transform a local box with the world matrix
        sphL.Transform(sphW, W);
        boxL.Transform(boxW, W);

        data.worldCenter  = { boxW.Center.x,  boxW.Center.y,  boxW.Center.z };
        data.worldExtents = { boxW.Extents.x, boxW.Extents.y, boxW.Extents.z };
        data.radiusW      = sphW.Radius;
    }
}

//---------------------------------------------------------
// update a collider (in local space) for entity by ID
//---------------------------------------------------------
bool ColliderSystem::SetLocalCollider(const EntityID id,
                                      const Vec3 center,
                                      const Vec3 extents,
                                      const float radius)
{
    assert(radius > 0);

    const index idx = GetIdx(id);
    if (idx == 0)
    {
        LogErr(LOG, ERR_INVALID_ID, id);
        return false;
    }

    ColliderData& data = pColliderComponent_->data[idx];

    data.localCenter  = center;
    data.localExtents = extents;
    data.radiusL      = radius;

    UpdateWorldBoundings(id);

    return true;
}

//---------------------------------------------------------
// add colliders to multiple entities at once
//---------------------------------------------------------
bool ColliderSystem::Add(
    const EntityID* ids,
    const size numEntts,
    const DirectX::BoundingSphere* localSpheres,
    const DirectX::BoundingBox* localBoxes,
    const eColliderType* types)
{
    assert(ids);
    assert(numEntts > 0);
    assert(localSpheres);
    assert(localBoxes);
    assert(types);

    Collider& comp = *pColliderComponent_;


    for (index i = 0; i < numEntts; ++i)
    {
        assert(types[i] >= 0 && types[i] < NUM_COLLIDER_TYPES);

        const EntityID id = ids[i];
        const DirectX::XMMATRIX& W = pTransformSys_->GetWorld(id);

        // calc boundaries in world space
        DirectX::BoundingBox    worldBox;
        DirectX::BoundingSphere worldSphere;
        localBoxes[i].Transform(worldBox, W);
        localSpheres[i].Transform(worldSphere, W);


        // if we just need to push back
        if (id > comp.ids.back())
        {
            comp.ids.push_back(id);
            comp.data.push_back(ColliderData {

                .localCenter  = { localBoxes[i].Center.x,  localBoxes[i].Center.y,  localBoxes[i].Center.z },
                .localExtents = { localBoxes[i].Extents.x, localBoxes[i].Extents.y, localBoxes[i].Extents.z },
                .worldCenter  = { worldBox.Center.x,  worldBox.Center.y,  worldBox.Center.z },
                .worldExtents = { worldBox.Extents.x, worldBox.Extents.y, worldBox.Extents.z },

                .radiusL      = localSpheres[i].Radius,
                .radiusW      = worldSphere.Radius,
                .type         = types[i],

            });
        }

        // execute sorted insertion of ID and initial data
        else
        {
            const index idx = comp.ids.get_insert_idx(id);
            assert(comp.ids[idx] != id);

            comp.ids.insert_before(idx, id);
            comp.data.insert_before(idx, ColliderData {

                .localCenter  = { localBoxes[i].Center.x,  localBoxes[i].Center.y,  localBoxes[i].Center.z },
                .localExtents = { localBoxes[i].Extents.x, localBoxes[i].Extents.y, localBoxes[i].Extents.z },
                .worldCenter  = { worldBox.Center.x,  worldBox.Center.y,  worldBox.Center.z },
                .worldExtents = { worldBox.Extents.x, worldBox.Extents.y, worldBox.Extents.z },

                .radiusL      = localSpheres[i].Radius,
                .radiusW      = worldSphere.Radius,
                .type         = types[i],

            });
        }
    }

    return true;
}

//--------------------------------------------------------
// Desc:  gather bounding spheres in world space for each input entity
//--------------------------------------------------------
void ColliderSystem::GetBoundSpheres(
    const EntityID* ids,
    const size numEntts,
    cvector<Sphere>& outSpheres)
{
    assert(ids);
    assert(numEntts > 0);

    Collider& comp = *pColliderComponent_;
    comp.ids.get_idxs(ids, numEntts, s_Idxs);

#if DEBUG || _DEBUG
    // check if all the indices are valid
    for (int i = 0; const index idx : s_Idxs)
        assert(comp.ids.is_valid_index(idx) && comp.ids[idx] == ids[i]);
#endif

    outSpheres.resize(numEntts);

    for (int i = 0; const index idx : s_Idxs)
    {
        outSpheres[i++] = { comp.data[idx].worldCenter, comp.data[idx].radiusW };
    }
}

//--------------------------------------------------------
// DEBUG PRINT:  printf into console info about colliders
//--------------------------------------------------------
void ColliderSystem::PrintDump(const bool bShowDetailedInfo) const
{
    Collider& comp = *pColliderComponent_;

    if (bShowDetailedInfo)
    {
        printf("\n");
        for (index i = 0; i < comp.ids.size(); ++i)
        {
            const ColliderData& data = comp.data[i];

            const Vec3& lc = data.localCenter;
            const Vec3& le = data.localExtents;
            const Vec3& wc = data.worldCenter;
            const Vec3& we = data.worldExtents;

            printf("[%d] id: %u\n", (int)i, comp.ids[i]);

            if (data.type == COLLIDER_BOX)
                printf("\ttype: AABB (box)\n");
            else if (data.type == COLLIDER_SPHERE)
                printf("\ttype: sphere\n");
            else
                LogErr(LOG, "unknown collider type: %d", data.type);

            printf("\tlocal center  <%.2f %.2f %.2f>\n", lc.x, lc.y, lc.z);
            printf("\tlocal entents <%.2f %.2f %.2f>\n", le.x, le.y, le.z);
            printf("\tworld center  <%.2f %.2f %.2f>\n", wc.x, wc.y, wc.z);
            printf("\tworld extents <%.2f %.2f %.2f>\n", we.x, we.y, we.z);
            printf("\tlocal radius = %.2f\n", data.radiusL);
            printf("\tworld radius = %.2f\n", data.radiusW);
        }
        printf("\n");
    }

    // print only basic info
    else
    {
        printf("\n");
        for (index i = 0; i < comp.ids.size(); ++i)
        {
            printf("[%d] id: %u\n", (int)i, comp.ids[i]);
        }
        printf("\n");
    }
}

} // namespace ECS
