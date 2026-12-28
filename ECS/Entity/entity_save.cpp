/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  entity_save.cpp
    Desc:      saving of entities and its components
    Created:   28.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "entity_save.h"
#include "../Systems/transform_system.h"
#include "../Systems/name_system.h"
#include <assert.h>
#pragma warning (disable : 4996)


namespace ECS
{

//---------------------------------------------------------
// forward declaration of private helpers
//---------------------------------------------------------



//---------------------------------------------------------
// Desc:  save entities and its components
// Args:  levelDir - store all the data into this directory
//
// NOTE:  components will be saved into a subdirectory 'components'
//---------------------------------------------------------
bool EntitySaver::Save(const char* levelDir, EntityMgr* pEnttMgr)
{
    assert(levelDir && levelDir[0] != '\0');
    assert(pEnttMgr);

    char filepath[128];
    snprintf(filepath, sizeof(filepath), "%s/entities.dentt", levelDir);

    FILE* fp = fopen(filepath, "w");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    fputs(";==========================================================\n", fp);
    fputs("; basic registration of entts\n", fp);
    fputs("; p - position, q - rotation quaternion, s - scale\n", fp);
    fputs(";==========================================================\n", fp);

    const cvector<EntityID>& ids = pEnttMgr->GetAllEnttsIDs();

    const TransformSystem& t = pEnttMgr->transformSys_;
    const NameSystem& nameSys = pEnttMgr->nameSys_;

    Vec3 p;
    Vec4 q;
    float s;

    // start from 1 to skip "invalid" entity by index 0
    for (index i = 1; i < ids.size(); ++i)
    {
        const EntityID id = ids[i];
        t.GetTransform(id, p, q, s);

        fprintf(fp, "entt %s {\n", nameSys.GetNameById(id));
        fprintf(fp, "\tp %.2f %.2f %.2f\n", p.x, p.y, p.z);
        fprintf(fp, "\tq %.3f %.3f %.3f %.3f\n", q.x, q.y, q.z, q.w);
        fprintf(fp, "\ts %.3f\n", s);
        fputs("}\n", fp);
    }

    LogMsg(LOG, "all the entities are saved into: %s", filepath);
    fclose(fp);
    return true;
}

} // namespace
