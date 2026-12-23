/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: trigger_system.cpp
    Desc:     ECS system to handle triggers
    Created:  22.12.2025  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "trigger_system.h"
#include <math/intersection_tests.h>
#include <math/sphere.h>

namespace ECS
{

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
TriggerSystem::TriggerSystem(TriggerComp* pTriggerComp) : pTriggerComp_(pTriggerComp)
{
    assert(pTriggerComp);
}

//---------------------------------------------------------
// called each frame
//---------------------------------------------------------
void TriggerSystem::Update()
{
    // remove all the activated triggers with type TRIGGER_ONCE
    for (const Triggered& data : pTriggerComp_->triggered)
    {
        const Trigger& trigger = GetTrigger(data.triggerId);

        if (GetTriggerType(data.triggerId) == TRIGGER_ONCE)
            RemoveTrigger(data.triggerId);
    }
}

//---------------------------------------------------------
// Desc:  return an arr of all the triggers
//---------------------------------------------------------
const cvector<Trigger>& TriggerSystem::GetTriggers() const
{
    return pTriggerComp_->triggers;
}

//---------------------------------------------------------
// Desc:  get a trigger by input id
//---------------------------------------------------------
const Trigger& TriggerSystem::GetTrigger(const EntityID triggerId) const
{
    const int idx = GetTriggerIndex(triggerId);

    if (idx == -1)
    {
        LogErr(LOG, "no trigger by id: %d", (int)triggerId);
        return pTriggerComp_->triggers[0];
    }

    return pTriggerComp_->triggers[idx];
}

//---------------------------------------------------------
// create a trigger according to input type
//---------------------------------------------------------
bool TriggerSystem::AddRecord(
    const EntityID id,
    const eTriggerType type,
    const TriggerInitData& initData)
{
    cvector<EntityID>& ids      = pTriggerComp_->ids;
    cvector<Trigger>&  triggers = pTriggerComp_->triggers;

    // check input args
    if (id == INVALID_ENTT_ID)
    {
        LogErr(LOG, "invalid entt id");
        return false;
    }
    if (type >= NUM_TRIGGER_TYPES)
    {
        LogErr(LOG, "unknown type of trigger: %d", (int)type);
        return false;
    }

    bool bUniqueTrigger = !ids.binary_search(id);
    if (!bUniqueTrigger)
    {
        LogErr(LOG, "there is already a trigger by id: %d (type: %d)", (int)id, (int)type);
        return false;
    }


    // sorted insertion
    const index idx = ids.get_insert_idx(id);

    ids.insert_before(idx, id);
    triggers.insert_before(idx, Trigger());

    // setup the trigger
    Trigger& trigger = triggers[idx];

    trigger.onEnter     = initData.onEnter;
    trigger.onCollide   = initData.onCollide;
    trigger.onLeave     = initData.onLeave;

    trigger.type        = type;
    trigger.state       = TRIGGER_INACTIVE;
    trigger.shape       = initData.shape;

    trigger.pos         = initData.pos;
    trigger.ext         = initData.ext;

    assert(ids.size() == triggers.size());
    return true;
}

//---------------------------------------------------------
// Desc:  check intersection of sphere with trigger
//---------------------------------------------------------
inline bool CheckTriggerIntersect(const Sphere& sphere, const Trigger& trigger)
{
    // test sphere/AABB
    if (trigger.shape == TRIGGER_SHAPE_AABB)
    {
        const Rect3d rect = { trigger.pos, trigger.ext};
        return IntersectRectSphere(rect, sphere);
    }

    // test sphere/sphere
    else if (trigger.shape == TRIGGER_SHAPE_SPHERE)
    {
        const float radius = trigger.ext.x;
        const Sphere triggerSphere = { trigger.pos, radius };
        return IntersectSphereSphere(triggerSphere, sphere);
    }

    // ERROR
    LogErr(LOG, "unknown shape type (%d) for trigger", (int)trigger.shape);
    return false;
}

//---------------------------------------------------------
// Desc:  get all the triggered triggers intersected by input sphere
//---------------------------------------------------------
const cvector<Triggered>& TriggerSystem::GetTriggered(const Sphere* sph)
{
    assert(sph);

    const cvector<EntityID>&  ids = pTriggerComp_->ids;
    cvector<Trigger>&    triggers = pTriggerComp_->triggers;
    cvector<Triggered>& triggered = pTriggerComp_->triggered;

    triggered.clear();
    Triggered data;

    for (index i = 0; i < triggers.size(); ++i)
    {
        Trigger& trigger = triggers[i];

        if (CheckTriggerIntersect(*sph, trigger))
        {
            data.triggerId = ids[i];

            // if we just come into trigger
            if (trigger.state == TRIGGER_INACTIVE)
            {
                trigger.state = TRIGGER_ON_ENTER;
                data.eventId = trigger.onEnter;
                triggered.push_back(data);
            }

            // if we already handeled entering into this trigger
            else if (trigger.state == TRIGGER_ON_ENTER)
            {
                trigger.state = TRIGGER_ON_COLLIDE;
                data.eventId = trigger.onCollide;
                triggered.push_back(data);
            }

            else if (trigger.state == TRIGGER_ON_COLLIDE)
            {
                data.eventId = trigger.onCollide;
                triggered.push_back(data);
            }
        }

        else
        {
            // we just left the trigger
            if (trigger.state == TRIGGER_ON_COLLIDE)
            {
                trigger.state   = TRIGGER_ON_LEAVE;
                data.triggerId  = ids[i];
                data.eventId    = trigger.onLeave;
                triggered.push_back(data);
            }

            // trigger was left before so not it is inactive
            else if (trigger.state == TRIGGER_ON_LEAVE)
            {
                trigger.state = TRIGGER_INACTIVE;
            }
        }
    }

    return triggered;
}

//---------------------------------------------------------
// Desc:  remove a trigger
//---------------------------------------------------------
void TriggerSystem::RemoveTrigger(const EntityID triggerId)
{
    if (triggerId == INVALID_ENTT_ID)
        return;

    const int idx = GetTriggerIndex(triggerId);

    if (idx == -1)
    {
        LogErr(LOG, "no trigger by id: %d", (int)triggerId);
        return;
    }

    LogDbg(LOG, "remove a trigger by id: %d", (int)triggerId);
    pTriggerComp_->ids.erase(idx);
    pTriggerComp_->triggers.erase(idx);
}

//---------------------------------------------------------
// Desc:  return an index of trigger by id
//---------------------------------------------------------
int TriggerSystem::GetTriggerIndex(const EntityID triggerId) const
{
    const cvector<EntityID>& ids = pTriggerComp_->ids;

    for (int i = 0; i < (int)ids.size(); ++i)
    {
        if (ids[i] == triggerId)
            return i;
    }

    return -1;
}

//---------------------------------------------------------
// Desc:  get a type (TRIGGER_ONCE, TRIGGER_MULTIPLE, etc.) of trigger by id
//---------------------------------------------------------
eTriggerType TriggerSystem::GetTriggerType(const EntityID triggerId) const
{
    const int idx = GetTriggerIndex(triggerId);

    if (idx == -1)
    {
        LogErr(LOG, "no trigger by id: %d", (int)triggerId);
        return TRIGGER_INVALID;
    }

    return  pTriggerComp_->triggers[idx].type;
}

//---------------------------------------------------------
// Desc:  print data of all the triggers into console
//---------------------------------------------------------
void TriggerSystem::PrintDump(void) const
{
    const cvector<EntityID>& ids      = pTriggerComp_->ids;
    const cvector<Trigger>&  triggers = pTriggerComp_->triggers;

    SetConsoleColor(CYAN);
    printf("Print dump of all TRIGGERS:\n");
    SetConsoleColor(RESET);

    for (index i = 0; i < ids.size(); ++i)
    {
        printf("\t[%tu]  id: %d,  type: %d\n", i, (int)ids[i], (int)triggers[i].type);
    }
    printf("\n");
}

} // namespace
