/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_material.cpp
    Desc:     functional for loading ECS component: Material

    Created:  27.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "../Common/i_ecs_facade.h"
#include "comp_loader_material.h"
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// Desc:  load materials bindings from a file,
//        and bind the Material component to related entities
//---------------------------------------------------------
void ComponentLoaderMaterial::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    char buf[128];
    char enttName[MAX_LEN_ENTT_NAME];
    char materialName[MAX_LEN_MAT_NAME];
    int meshIdx = 0;
    int count = 0;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // skip comments section
    do {
        fgets(buf, sizeof(buf), fp);
    } while (buf[0] == ';');

    // read materials bindings
    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            break;

        count = sscanf(buf, "%s %d %s", enttName, &meshIdx, materialName);
        assert(count == 3);
        assert(meshIdx >= 0);

        const EntityID  enttId = pEnttMgr->nameSys_.GetIdByName(enttName);
        const MaterialID matId = pEnttMgr->GetFacade()->GetMaterialIdByName(materialName);

        if (enttId == INVALID_ENTT_ID)
            LogFatal(LOG, ERR_NO_ENTT_BY_NAME, enttName);

        if (matId == INVALID_MAT_ID)
            LogFatal(LOG, ERR_NO_RESOURCE_BY_NAME, materialName);

        if (!pEnttMgr->HasComponent(enttId, MaterialComponent))
        {
            pEnttMgr->AddMaterialComponent(enttId, matId);      // by default: set material for mesh by index 0

            // if we have to specify material for some particular mesh...
            if (meshIdx != 0)
                pEnttMgr->materialSys_.SetMaterial(enttId, meshIdx, matId);
        }
        else
        {
            pEnttMgr->materialSys_.SetMaterial(enttId, meshIdx, matId);
        }
    }

    fclose(fp);
}

} // namespace
