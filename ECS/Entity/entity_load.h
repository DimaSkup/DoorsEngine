/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  entity_load.h
    Desc:      loading of entities and its components
    Created:   23.11.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include "entity_mgr.h"

namespace ECS
{

class EntityLoader
{
public:
    void Load(const char* dirPath, EntityMgr* pEnttMgr);
};

} // namespace

