/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_weapon.h
    Desc:     functional for loading ECS component: Weapon

    Created:  05.01.2026  by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Entity/entity_mgr.h"

namespace ECS
{

class ComponentLoaderWeapon
{
public:
    void Load(const char* filepath, EntityMgr* pEnttMgr);
};

} // namespace
