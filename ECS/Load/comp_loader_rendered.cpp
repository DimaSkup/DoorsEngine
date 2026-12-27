/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_rendered.cpp
    Desc:     functional for loading ECS component: Rendered

    Created:  27.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "comp_loader_rendered.h"
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// Desc:  load rendering data from a file,
//        and bind the Rendered component to related entities
//---------------------------------------------------------
void ComponentLoaderRendered::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    char buf[128];
    char enttName[MAX_LEN_ENTT_NAME];
    int count = 0;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // skip comments section
    do {
        fgets(buf, sizeof(buf), fp);
    } while (buf[0] == ';');


    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            break;

        count = sscanf(buf, "%s", enttName);
        assert(count == 1);

        // buffer already contains a name of entity
        const EntityID id = pEnttMgr->nameSys_.GetIdByName(enttName);
        if (id == INVALID_ENTT_ID)
            LogFatal(LOG, ERR_NO_ENTT_BY_NAME, enttName);

        pEnttMgr->AddRenderingComponent(id);
    }

    fclose(fp);
}

} // namespace
