/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_particle_emitter.h
    Desc:     functional for loading ECS component: ParticleEmitter

    Created:  21.01.2025  by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Entity/entity_mgr.h"

namespace ECS
{

class ComponentLoaderParticleEmitter
{
public:
    void Load(const char* filepath, EntityMgr* pEnttMgr);
};

} // namespace
