/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  collider_system.h
    Desc:      ECS system to handle bounding shapes of entities
    Created:   26.09.2024 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Components/collider.h"
#include "../Systems/transform_system.h"
#include <math/rect3d.h>
#include <math/sphere.h>

namespace ECS
{

class ColliderSystem
{
public:
    ColliderSystem(Collider* pColliderComponent, TransformSystem* pTransSys);
    ~ColliderSystem() {}

    void TranslateWorldBoundings(const EntityID id);
    void TranslateWorldBoundings(const EntityID* ids, const size count);

    void UpdateWorldBoundings(const EntityID id);
    void UpdateWorldBoundings(const EntityID* ids, const size count);

    // add one record
    bool Add(
        const EntityID id,
        const DirectX::BoundingSphere& localSphere,
        const DirectX::BoundingSphere& worldSphere);

    bool Add(
        const EntityID id,
        const DirectX::BoundingBox& localBox,
        const DirectX::BoundingBox& worldBox);

    // add multiple records
    bool Add(
        const EntityID* ids,
        const size numEntts,
        const DirectX::BoundingSphere& localSphere,
        const DirectX::BoundingSphere* worldSpheres);

    bool Add(
        const EntityID* ids,
        const size numEntts,
        const DirectX::BoundingBox& localBox,
        const DirectX::BoundingBox* worldBoxes);

    const ColliderData& GetColliderData(const EntityID id) const;

    void GetBoundSpheres(
        const EntityID* ids,
        const size numEntts,
        cvector<DirectX::BoundingSphere>& outSpheres);

    const DirectX::BoundingBox&    GetLocalBoundBox   (const EntityID id) const;
    const DirectX::BoundingBox&    GetWorldBoundBox   (const EntityID id) const;
    const DirectX::BoundingSphere& GetLocalBoundSphere(const EntityID id) const;
    const DirectX::BoundingSphere& GetWorldBoundSphere(const EntityID id) const;

    Rect3d                         GetLocalBoxRect3d  (const EntityID id) const;
    Rect3d                         GetWorldBoxRect3d  (const EntityID id) const;
    Sphere                         GetLocalSphere     (const EntityID id) const;
    Sphere                         GetWorldSphere     (const EntityID id) const;

    void GetWorldBoxAndSphere(const EntityID id, Rect3d& outRect, Sphere& outSphere) const;

    // for debug
    bool AssertHasComponent(const EntityID* ids, const size count) const;
    void PrintDump(const bool bShowDetailedInfo) const;

private:
    // private functions...
    index GetIdx(const EntityID id) const;

    ColliderData& GetData(const EntityID id) const;

    // private data...
    Collider*        pColliderComponent_;
    TransformSystem* pTransSys_;
};


//---------------------------------------------------------
// inline functions
//---------------------------------------------------------

//-----------------------------------------------------
// Desc:  return idx if there is a record by such ID;
//        or return 0 (it is an index to "invalid" bounding shape)
//-----------------------------------------------------
inline index ColliderSystem::GetIdx(const EntityID id) const
{
    const cvector<EntityID>& ids = pColliderComponent_->ids;
    const index idx = ids.get_idx(id);

    if (ids.is_valid_index(idx) && ids[idx] == id)
        return idx;

    LogErr(LOG, "no collider by id: %d", (int)id);
    return 0;
}

//--------------------------------------------------------
// Desc:  get collider data of entity by id
//--------------------------------------------------------
inline const ColliderData& ColliderSystem::GetColliderData(const EntityID id) const
{
    return pColliderComponent_->data[GetIdx(id)];
}

//--------------------------------------------------------
// (for internal purposes)
// get collider data of entity by id
//--------------------------------------------------------
inline ColliderData& ColliderSystem::GetData(const EntityID id) const
{
    return pColliderComponent_->data[GetIdx(id)];
}

//--------------------------------------------------------
// Desc:  get an axis-aligned bounding box around entity by input ID
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline const DirectX::BoundingBox& ColliderSystem::GetLocalBoundBox(const EntityID id) const
{
    return GetColliderData(id).localBox;
}

inline const DirectX::BoundingBox& ColliderSystem::GetWorldBoundBox(const EntityID id) const
{
    return GetColliderData(id).worldBox;
}

//--------------------------------------------------------
// Desc:  get a bounding sphere around entity by ID
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline const DirectX::BoundingSphere& ColliderSystem::GetLocalBoundSphere(const EntityID id) const
{
    return GetColliderData(id).localSphere;
}

inline const DirectX::BoundingSphere& ColliderSystem::GetWorldBoundSphere(const EntityID id) const
{
    return GetColliderData(id).worldSphere;
}

//--------------------------------------------------------
// Desc:  get an axis-aligned bounding box around entity by input ID (as a Rect3d)
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline Rect3d ColliderSystem::GetLocalBoxRect3d(const EntityID id) const
{
    const DirectX::BoundingBox& box = GetLocalBoundBox(id);
    const DirectX::XMFLOAT3&      c = box.Center;
    const DirectX::XMFLOAT3&      e = box.Extents;

    return Rect3d({c.x, c.y, c.z}, {e.x, e.y, e.z});
}

inline Rect3d ColliderSystem::GetWorldBoxRect3d(const EntityID id) const
{
    const DirectX::BoundingBox& box = GetWorldBoundBox(id);
    const DirectX::XMFLOAT3&      c = box.Center;
    const DirectX::XMFLOAT3&      e = box.Extents;

    return Rect3d({c.x, c.y, c.z}, {e.x, e.y, e.z});
}

//--------------------------------------------------------
// Desc:  get a bounding sphere around entity by id
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline Sphere ColliderSystem::GetLocalSphere(const EntityID id) const
{
    const DirectX::BoundingSphere& s = GetLocalBoundSphere(id);
    return Sphere{ s.Center.x, s.Center.y, s.Center.z, s.Radius };
}

inline Sphere ColliderSystem::GetWorldSphere(const EntityID id) const
{
    const DirectX::BoundingSphere& s = GetWorldBoundSphere(id);
    return Sphere{ s.Center.x, s.Center.y, s.Center.z, s.Radius };
}

//--------------------------------------------------------
// Desc:  get at once both world AABB and sphere for entity by id
//--------------------------------------------------------
inline void ColliderSystem::GetWorldBoxAndSphere(
    const EntityID id,
    Rect3d& outRect,
    Sphere& outSphere) const
{
    const ColliderData& data = GetColliderData(id);

    const DirectX::BoundingBox&    b = data.worldBox;
    const DirectX::XMFLOAT3&       c = b.Center;
    const DirectX::XMFLOAT3&       e = b.Extents;
    const DirectX::BoundingSphere& s = data.worldSphere;

    outRect   = Rect3d{ c.x-e.x, c.x+e.x, c.y-e.y, c.y+e.y, c.z-e.z, c.z+e.z };
    outSphere = Sphere{ s.Center.x, s.Center.y, s.Center.z, s.Radius };
}

} // namespace ECS
