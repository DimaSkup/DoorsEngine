// =================================================================================
// Filename:      ui_ed_entt_particles_controller.cpp
// 
// Created:       04.08.2025  by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_entt_particles_controller.h"
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/IFacadeEngineToUI.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// Desc:   load params of particle emitter which is bound to entt by ID
//---------------------------------------------------------
void EnttParticlesController::LoadData(const EntityID id)
{
    assert(g_pFacade);

    if (!g_pFacade->GetEnttParticleEmitterData(
        id,
        model_.color,
        model_.externForce,
        model_.spawnNumPerSec,
        model_.lifespanMs,
        model_.mass,
        model_.size,
        model_.friction))
    {
        LogErr(LOG, "can't load particle emitter data for entt '%s' (id: %d)", g_pFacade->GetEnttNameById(id), id);
    }
}

//---------------------------------------------------------
// Desc:   execute the input command to change particles properties of entity by ID
//---------------------------------------------------------
void EnttParticlesController::ExecCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    switch (pCmd->type_)
    {
        case CHANGE_PARTICLES_COLOR:
        {
            if (g_pFacade->SetParticlesColor(id, pCmd->GetColorRGB()))
                model_.color = pCmd->GetColorRGB();
            break;
        }
        case CHANGE_PARTICLES_EXTERNAL_FORCE:
        {
            if (g_pFacade->SetParticlesExternForce(id, pCmd->GetVec3()))
                model_.externForce = pCmd->GetVec3();
            break;
        }
        case CHANGE_PARTICLES_SPAWN_NUM_PER_SECOND:
        {
            const int numParticlesPerSec = (int)pCmd->GetFloat();

            if (g_pFacade->SetParticlesSpawnRate(id, numParticlesPerSec))
                model_.spawnNumPerSec = numParticlesPerSec;
            break;
        }
        case CHANGE_PARTICLES_LIFESPAN_MS:
        {
            const int lifespanMs = (int)pCmd->GetFloat();

            if (g_pFacade->SetParticlesLifespanMs(id, lifespanMs))
                model_.lifespanMs = lifespanMs;
            break;
        }
        case CHANGE_PARTICLES_MASS:
        {
            if (g_pFacade->SetParticlesMass(id, pCmd->GetFloat()))
                model_.mass = pCmd->GetFloat();
            break;
        }
        case CHANGE_PARTICLES_SIZE:
        {
            if (g_pFacade->SetParticlesSize(id, pCmd->GetFloat()))
                model_.size = pCmd->GetFloat();
            break;
        }
        case CHANGE_PARTICLES_FRICTION:   // air resistance
        {
            if (g_pFacade->SetParticlesFriction(id, pCmd->GetFloat()))
                model_.friction = pCmd->GetFloat();
            break;
        }
    }
}

//---------------------------------------------------------
// Desc:   undo the input command to change back particles properties of entity by ID
//---------------------------------------------------------
void EnttParticlesController::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    assert(0 && "implement me!");
}

} // namespace
