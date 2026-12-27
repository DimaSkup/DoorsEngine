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
#include <parse_helpers.h>
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// Desc:  load colliders' data from a file,
//        and bind the Collider component to related entities
//---------------------------------------------------------
void ComponentLoaderCollider::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    int count = 0;
    char buf[128];
    char enttName[MAX_LEN_ENTT_NAME];
    char colliderTypeName[16];
    Vec3 center = { 0,0,0 };
    Vec3 extents = { 1,1,1 };
    float radius = 1.0f;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // read declaration of each collider
    while (fgets(buf, sizeof(buf), fp))
    {
        // expect beginning of a declaration...
        if (strncmp(buf, "collider", 8) != 0)
            continue;

        count = sscanf(buf, "collider %s", enttName);
        assert(count == 1);

        const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(enttName);
        if (enttId == INVALID_ENTT_ID)
            LogFatal(LOG, ERR_NO_ENTT_BY_NAME, enttName);

        //---------------------------------------
        // read collider's params

        FileReadStr   (fp, "type:", colliderTypeName);
        FileReadFloat3(fp, "localCenter:", &center.x);
        FileReadFloat3(fp, "localExtents:", &extents.x);
        FileReadFloat (fp, "localRadius:", &radius);

        //---------------------------------------
        // add component

        const eColliderType type = pEnttMgr->colliderSys_.GetColliderTypeByName(colliderTypeName);
        assert(type != NUM_COLLIDER_TYPES);
        assert(radius > 0.0f);

        const DirectX::BoundingSphere localSph({ center.x, center.y, center.z }, radius);
        const DirectX::BoundingBox    localBox({ center.x, center.y, center.z},
                                               { extents.x, extents.y, extents.z} );

        pEnttMgr->AddColliderComponent(enttId, localSph, localBox, type);

        pEnttMgr->AttachEnttsToQuadTree(&enttId, 1);
    }


    fclose(fp);
}

} // namespace
