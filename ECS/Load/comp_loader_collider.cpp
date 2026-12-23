/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_collider.cpp
    Desc:     functional for loading ECS component: Collider

    Created:  07.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "comp_loader_collider.h"

namespace ECS
{


//---------------------------------------------------------
// Desc:  load colliders' data from a file,
//        and bind the Collider component to related entities
//---------------------------------------------------------
void Load(const char* filepath, EntityMgr* pEnttMgr);

} // namespace
