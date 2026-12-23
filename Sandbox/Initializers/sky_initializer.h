/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: sky_initializer.h
    Desc:     functional for parsing sky parameters from a config file
              and create all the sky related stuff (sky box, sky dome, sky plane, etc.)

    Created:  02.04.2026  by DimaSkup
\**********************************************************************************/
#pragma once

#include <ECS/Entity/entity_mgr.h>

namespace Game
{

class SkyInitializer
{
public:
    bool Init(const char* cfgFilepath, ECS::EntityMgr& enttMgr);
};

}
