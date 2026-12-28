/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  entity_save.h
    Desc:      saving of entities and its components
    Created:   28.12.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include "entity_mgr.h"

namespace ECS
{

class EntitySaver
{
public:
    bool Save(const char* levelDir, EntityMgr* pEnttMgr);
};

} // namespace
