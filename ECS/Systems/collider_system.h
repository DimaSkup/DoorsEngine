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
#include <DirectXCollision.h>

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

    bool SetLocalCollider(const EntityID id,
                          const Vec3 center,
                          const Vec3 extents,
                          const float radius);

    // add multiple records
    bool Add(
        const EntityID* ids,
        const size numEntts,
        const DirectX::BoundingSphere* localSpheres,
        const DirectX::BoundingBox* localBoxes,
        const eColliderType* types);


    const ColliderData& GetColliderData(const EntityID id) const;

    const eColliderType GetColliderTypeByName(const char* typeName) const;

    void GetBoundSpheres(
        const EntityID* ids,
        const size numEntts,
        cvector<Sphere>& outSpheres);

    const DirectX::BoundingBox    GetLocalBoundBox   (const EntityID id) const;
    const DirectX::BoundingBox    GetWorldBoundBox   (const EntityID id) const;
    const DirectX::BoundingSphere GetLocalBoundSphere(const EntityID id) const;
    const DirectX::BoundingSphere GetWorldBoundSphere(const EntityID id) const;

    Rect3d                        GetLocalBox        (const EntityID id) const;
    Rect3d                        GetWorldBox        (const EntityID id) const;
    Sphere                        GetLocalSphere     (const EntityID id) const;
    Sphere                        GetWorldSphere     (const EntityID id) const;

    void GetWorldBoxAndSphere(const EntityID id, Rect3d& outRect, Sphere& outSphere) const;

    // for debug
    void PrintDump(const bool bShowDetailedInfo) const;

private:
    // private functions...
    index GetIdx(const EntityID id) const;

    ColliderData& GetData(const EntityID id) const;

    // private data...
    Collider*        pColliderComponent_;
    TransformSystem* pTransformSys_;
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

    LogErr(LOG, ERR_INVALID_ID, id);
    return 0;
}

//--------------------------------------------------------
// Desc:  get collider data of entity by id
//--------------------------------------------------------
inline const ColliderData& ColliderSystem::GetColliderData(const EntityID id) const
{
    return pColliderComponent_->data[GetIdx(id)];
}

inline const eColliderType ColliderSystem::GetColliderTypeByName(const char* typeName) const
{
    assert(typeName && typeName[0] != '\0');

    if (strcmp(typeName, "box") == 0)
        return COLLIDER_BOX;

    else if (strcmp(typeName, "sphere") == 0)
        return COLLIDER_SPHERE;

    LogErr(LOG, "unknown collider type: %s", typeName);
    return NUM_COLLIDER_TYPES;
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
inline const DirectX::BoundingBox ColliderSystem::GetLocalBoundBox(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    const Vec3& c = data.localCenter;
    const Vec3& e = data.localExtents;
    return DirectX::BoundingBox({ c.x, c.y, c.z }, { e.x, e.y, e.z });
}

inline const DirectX::BoundingBox ColliderSystem::GetWorldBoundBox(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    const Vec3& c = data.worldCenter;
    const Vec3& e = data.worldExtents;
    return DirectX::BoundingBox({ c.x, c.y, c.z }, { e.x, e.y, e.z });
}

//--------------------------------------------------------
// Desc:  get a bounding sphere around entity by ID
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline const DirectX::BoundingSphere ColliderSystem::GetLocalBoundSphere(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    const Vec3& c = data.localCenter;
    return DirectX::BoundingSphere({ c.x, c.y, c.z }, data.radiusL);
}

inline const DirectX::BoundingSphere ColliderSystem::GetWorldBoundSphere(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    const Vec3& c = data.worldCenter;
    return DirectX::BoundingSphere({ c.x, c.y, c.z }, data.radiusW);
}

//--------------------------------------------------------
// Desc:  get an axis-aligned bounding box around entity by input ID (as a Rect3d)
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline Rect3d ColliderSystem::GetLocalBox(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    return Rect3d(data.localCenter, data.localExtents);
}

inline Rect3d ColliderSystem::GetWorldBox(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    return Rect3d(data.worldCenter, data.worldExtents);
}

//--------------------------------------------------------
// Desc:  get a bounding sphere around entity by id
//        1. in local space
//        2. in world space
//--------------------------------------------------------
inline Sphere ColliderSystem::GetLocalSphere(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    return Sphere{ data.localCenter, data.radiusL };
}

inline Sphere ColliderSystem::GetWorldSphere(const EntityID id) const
{
    const ColliderData& data = GetData(id);
    return Sphere{ data.worldCenter, data.radiusW };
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
    outRect   = Rect3d(data.worldCenter, data.worldExtents);
    outSphere = Sphere(data.worldCenter, data.radiusW);
}

} // namespace ECS
