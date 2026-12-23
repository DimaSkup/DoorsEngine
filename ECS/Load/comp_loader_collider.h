/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_collider.h
    Desc:     functional for loading ECS component: Collider

    Created:  07.12.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Entity/entity_mgr.h"

namespace ECS
{

class ComponentLoaderCollider
{
public:
    void Load(const char* filepath, EntityMgr* pEnttMgr);
};


}
