// =================================================================================
// Name:     IEvent.h
// Desc:     events stuff specific for ECS
// Created:  by DimaSkup
// =================================================================================
#pragma once
#include <types.h>

namespace ECS
{

enum eEventType
{
    EVENT_INVALID              = (1 << 0),

    // translate/rotate/scale entity
    EVENT_TRANSLATE            = (1 << 1),
    EVENT_ROTATE               = (1 << 2),
    EVENT_SET_ROTATION_QUAT    = (1 << 3),
    EVENT_SCALE                = (1 << 4),
};

// =================================================================================
// Basic event
// =================================================================================
struct Event
{
    eEventType type;
    EntityID enttId;
    float x;
    float y;
    float z;
    float w;
};

// =================================================================================
// Concrete events
// =================================================================================
struct EventTranslate : public Event
{
    EventTranslate(const EntityID id, const float _x, const float _y, const float _z)
    {
        type = EVENT_TRANSLATE;
        enttId = id;
        x = _x;
        y = _y;
        z = _z;
    }
};

} // namespace
