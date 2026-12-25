// =================================================================================
// Filename:     collider.h
// Description:  an ECS component stores Colliders data for entities
// 
// Created:      26.09.24
// =================================================================================
#pragma once
#include <types.h>
#include <cvector.h>

namespace ECS
{

enum eColliderType
{
    COLLIDER_BOX = 0,
    COLLIDER_SPHERE,

    NUM_COLLIDER_TYPES,
};

// =================================================================================
// HELPER DATA TYPES
// =================================================================================
struct ColliderData
{
    Vec3 localCenter;
    Vec3 localExtents;

    Vec3 worldCenter;
    Vec3 worldExtents;

    float radiusL;      // radius of a bounding sphere in local space
    float radiusW;      // radius of a bounding sphere in world space

    eColliderType type;
};

// =================================================================================
// ECS COMPONENT
// =================================================================================
struct Collider
{
    Collider()
    {
        // add "invalid" collider
        ids.push_back(INVALID_ENTT_ID);
        data.push_back(ColliderData());
        ColliderData& c = data.back();

        c.localCenter  = { 0,0,0 };
        c.worldCenter  = { 0,0,0 };
        c.localExtents = { 1,1,1 };
        c.worldExtents = { 1,1,1 };
        c.radiusL      = 1.0f;
        c.radiusW      = 1.0f;
        c.type         = COLLIDER_BOX;
    }

    cvector<EntityID>     ids;
    cvector<ColliderData> data;
};


} // namespace ECS
