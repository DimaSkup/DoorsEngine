/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: trigger_system.h
    Desc:     ECS system to handle triggers
    Created:  22.12.2025  by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Components/trigger.h"


// forward declaration (pointer use only)
class Sphere;

//---------------------------------------------------------

namespace ECS
{

class TriggerSystem
{
public:
    TriggerSystem(TriggerComp* pTriggerComp);

    void Update();

    const cvector<Trigger>& GetTriggers() const;

    const Trigger& GetTrigger(const EntityID triggerId) const;

    bool AddRecord(
        const EntityID id,
        const eTriggerType type,
        const TriggerInitData& initData);

    const cvector<Triggered>& GetTriggered(const Sphere* sphere);

    void RemoveTrigger(const EntityID triggerId);

private:
    int          GetTriggerIndex(const EntityID triggerId) const;
    eTriggerType GetTriggerType(const EntityID triggerId) const;
    void         PrintDump(void) const;

private:
    // ptr to component
    TriggerComp* pTriggerComp_;
};

} // namespace
