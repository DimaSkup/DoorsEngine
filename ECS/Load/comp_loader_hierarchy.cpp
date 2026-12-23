/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_hierarchy.cpp
    Desc:     functional for loading ECS component: Hierarchy

    Created:  04.12.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "comp_loader_hierarchy.h"
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// private helpers
//---------------------------------------------------------
void ReadAndBindChildren(FILE* fp, EntityMgr* pEnttMgr, const EntityID parentId);

//---------------------------------------------------------
// Desc:  load entities hierarchy data from a file,
//        and bind the Hierarchy component to related entitites
//---------------------------------------------------------
void ComponentLoaderHierarchy::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    int count = 0;
    char buf[128];
    char parentName[MAX_LEN_ENTT_NAME];
    EntityID parentId = INVALID_ENTT_ID;


    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // read declarations
    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comments and empty lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        if (strncmp(buf, "parent", 6) != 0)
            continue;

        // get parent's name
        count = sscanf(buf, "parent %s", parentName);
        assert(count == 1);

        parentId = pEnttMgr->nameSys_.GetIdByName(parentName);
        if (parentId == INVALID_ENTT_ID)
        {
            LogFatal(LOG, "can't find an entt to be a parent: %s", parentName);
        }

        // read in all the children for this parent
        ReadAndBindChildren(fp, pEnttMgr, parentId);
    }
}

//---------------------------------------------------------
// read children from a file for entity by parentId
//---------------------------------------------------------
void ReadAndBindChildren(FILE* fp, EntityMgr* pEnttMgr, const EntityID parentId)
{
    assert(fp);
    assert(pEnttMgr);

    int count = 0;
    char buf[128];
    char childName[MAX_LEN_ENTT_NAME];
    Vec3 relPos;                         // relative position of a child to its parent


    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            return;

        count = sscanf(buf, "%s %f %f %f", childName, &relPos.x, &relPos.y, &relPos.z);
        assert(count == 4);

        const EntityID childId = pEnttMgr->nameSys_.GetIdByName(childName);
        if (childId == INVALID_ENTT_ID)
        {
            LogFatal(LOG, "can't find an entt to be a child: %s", childName);
        }

        pEnttMgr->hierarchySys_.AddChild(parentId, childId);
        pEnttMgr->hierarchySys_.SetRelPos(childId, relPos);
    }
}

} // namespace
