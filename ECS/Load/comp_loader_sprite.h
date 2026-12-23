/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_sprite.h
    Desc:     functional for loading ECS component: Sprite (2d sprites) 

    Created:  02.04.2026  by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Entity/entity_mgr.h"

namespace ECS
{

class ComponentLoaderSprite
{
public:
    void Load(const char* filepath, EntityMgr* pEnttMgr);
};

} // namespace
