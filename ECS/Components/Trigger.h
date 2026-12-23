// =================================================================================
// Filename:   Trigger.h
// Desc:       an ECS component for triggers
//             (if something intersects a trigger's volume then
//             we will do some event by name)
// 
// Created:    14.04.26   by DimaSkup
// =================================================================================
#pragma once
#include <types.h>
#include <cvector.h>
#include <math/vec3.h>

namespace ECS
{

// =================================================================================
// HELPER DATA TYPES
// =================================================================================

enum eTriggerShape : uint8
{
    TRIGGER_SHAPE_AABB,
    TRIGGER_SHAPE_SPHERE,

    NUM_TRIGGER_SHAPE_TYPES
};

enum eTriggerState : uint8
{
    TRIGGER_INACTIVE,
    TRIGGER_ON_ENTER,
    TRIGGER_ON_COLLIDE,
    TRIGGER_ON_LEAVE,
};

enum eTriggerType : uint8
{
    TRIGGER_INVALID,
    TRIGGER_ONCE,
    TRIGGER_MULTIPLE,

    NUM_TRIGGER_TYPES
};

//---------------------------------------------------------

struct TriggerInitData
{
    EventID         onEnter;
    EventID         onCollide;
    EventID         onLeave;
    eTriggerShape   shape;
    Vec3            pos;
    Vec3            ext;
};

//---------------------------------------------------------
// data used when trigger is activated
//---------------------------------------------------------
struct Triggered
{
    EntityID triggerId;
    EventID  eventId;
};

//---------------------------------------------------------
// a single trigger
//---------------------------------------------------------
struct Trigger
{
    EventID         onEnter;         // exec only once when entering into trigger
    EventID         onCollide;       // exec each time when entity in the trigger
    EventID         onLeave;         // exec only once when leaving the trigger
    eTriggerType    type;
    eTriggerState   state;
    eTriggerShape   shape;
    Vec3            pos;             // in world space
    Vec3            ext;             // if shapeType == SPHERE then x-component stores radius
};

// =================================================================================
// ECS COMPONENT
// =================================================================================
struct TriggerComp
{
    TriggerComp()
    {
        // create a "dummy" trigger
        Trigger dummy;
        memset(&dummy, 0, sizeof(dummy));

        ids.push_back(INVALID_ENTT_ID);
        triggers.push_back(dummy);
    }

    cvector<EntityID> ids;
    cvector<Trigger>  triggers;

    // currently active triggers
    cvector<Triggered> triggered;
};

} // namespace
