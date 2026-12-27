/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_material.h
    Desc:     functional for loading ECS component: Material

    Created:  27.12.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Entity/entity_mgr.h"

namespace ECS
{

class ComponentLoaderMaterial
{
public:
    void Load(const char* filepath, EntityMgr* pEnttMgr);
};

} // namespace
