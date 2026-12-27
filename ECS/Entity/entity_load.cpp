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
#include "../Common/pch.h"
#include "entity_load.h"
#include "../Load/comp_loader_model.h"
#include "../Load/comp_loader_particle_emitter.h"
#include "../Load/comp_loader_light.h"
#include "../Load/comp_loader_weapon.h"
#include "../Load/comp_loader_player.h"
#include "../Load/comp_loader_sprite.h"
#include "../Load/comp_loader_hierarchy.h"
#include "../Load/comp_loader_camera.h"
#include "../Load/comp_loader_collider.h"
#include "../Load/comp_loader_rendered.h"
#include "../Load/comp_loader_material.h"

#include <timer.h>
#include <DirectXMath.h>
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// private helpers
//---------------------------------------------------------
void RegEntts     (const char* filepath, EntityMgr* pEnttMgr);
void LoadCameras  (const char* filepath, EntityMgr* pEnttMgr);
void LoadModels   (const char* filepath, EntityMgr* pEnttMgr);
void LoadColliders(const char* filepath, EntityMgr* pEnttMgr);
void LoadParticles(const char* filepath, EntityMgr* pEnttMgr);
void LoadLights   (const char* filepath, EntityMgr* pEnttMgr);
void LoadWeapons  (const char* filepath, EntityMgr* pEnttMgr);
void LoadPlayer   (const char* filepath, EntityMgr* pEnttMgr);
void LoadSprites  (const char* filepath, EntityMgr* pEnttMgr);
void LoadHierarchy(const char* filepath, EntityMgr* pEnttMgr);
void LoadRendered (const char* filepath, EntityMgr* pEnttMgr);
void LoadMaterials(const char* filepath, EntityMgr* pEnttMgr);

//---------------------------------------------------------
// Desc:  load entities loading its data from files in directory 
//---------------------------------------------------------
void EntityLoader::Load(const char* dirPath, EntityMgr* pEnttMgr)
{
    assert(dirPath && dirPath[0] != '\0');
    assert(pEnttMgr);

    char filepath[128];

    // basic creation of entities
    snprintf(filepath, sizeof(filepath), "%s/entities.dentt", dirPath);
    RegEntts(filepath, pEnttMgr);

    // load components and bind them to entities
    snprintf(filepath, sizeof(filepath), "%s/components/camera.cfg", dirPath);
    LoadCameras(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/models.cfg", dirPath);
    LoadModels(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/collider.cfg", dirPath);
    LoadColliders(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/particles.cfg", dirPath);
    LoadParticles(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/light.cfg", dirPath);
    LoadLights(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/weapon.cfg", dirPath);
    LoadWeapons(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/player.cfg", dirPath);
    LoadPlayer(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/sprite2d.cfg", dirPath);
    LoadSprites(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/hierarchy.cfg", dirPath);
    LoadHierarchy(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/render.cfg", dirPath);
    LoadRendered(filepath, pEnttMgr);

    snprintf(filepath, sizeof(filepath), "%s/components/materials.cfg", dirPath);
    LoadMaterials(filepath, pEnttMgr);
}

//---------------------------------------------------------
// basic registration of entities: create it, give a name, and transformation
//---------------------------------------------------------
void RegEntts(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);
    
    cvector<EntityID>          ids;
    cvector<EnttName>          names;
    cvector<DirectX::XMFLOAT3> positions;
    cvector<DirectX::XMVECTOR> rotQuaternions;
    cvector<float>             scales;

    char buf[256];
    char enttName[MAX_LEN_ENTT_NAME];
    int count = 0;
    Vec3 p = { 0,0,0 };         // position
    Vec4 q = { 0,0,0,1 };       // rotation quaternion
    float scale = 0.0f;         // uniform scale
    FILE* fp = nullptr;

    //--------------------------

    fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comments and empty lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        // search for an entity declaration
        if (strncmp(buf, "entt", 4) != 0)
            continue;


        // read in a name of entity and its transformation in world space
        count = sscanf(buf, "entt %s", enttName);
        assert(count == 1);

        count = fscanf(fp, "\tpos %f %f %f\n", &p.x, &p.y, &p.z); 
        assert(count == 3);

        count = fscanf(fp, "\trot_quat %f %f %f %f\n", &q.x, &q.y, &q.z, &q.w);
        assert(count == 4);

        count = fscanf(fp, "\tscale %f\n", &scale);
        assert(count == 1);
        assert(scale > 0.0f);


        // skip the end of declaration (a new line with '{' symbol)
        fgets(buf, sizeof(buf), fp);
        assert(buf[0] == '}');


        // create an entity with name and set a transformation for it
        const EntityID enttId = pEnttMgr->AddEntt(enttName);
        pEnttMgr->AddTransformComponent(enttId, p, q, scale);
    }

#if 0
    pEnttMgr->AttachEnttsToQuadTree(ids.data(), ids.size());
#endif

    fclose(fp);
}

//---------------------------------------------------------
// Desc:  load data of cameras from a file,
//        and bind the Camera component to each related entity
//---------------------------------------------------------
void LoadCameras(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderCamera loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of cameras took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:   load data of models from a file,
//         and bind the Model component to each related entity
//---------------------------------------------------------
void LoadModels(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderModel loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of models took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load colliders' data from a file,
//        and bind the Collider component to related entities
//---------------------------------------------------------
void LoadColliders(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderCollider loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of colliders took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:   load data of particle emitters from a file,
//         and bind the ParticleEmitter component to each related entity
//---------------------------------------------------------
void LoadParticles(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderParticleEmitter loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of particles took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load light sources data from a file,
//        and bind the Light component to related entitites
//---------------------------------------------------------
void LoadLights(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderLight loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of light sources took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load weapons data from a file,
//        and bind the Weapon component to related entitites
//---------------------------------------------------------
void LoadWeapons(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderWeapon loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of weapons took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load player data from a file,
//        and bind the Player component to the player
//---------------------------------------------------------
void LoadPlayer(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderPlayer loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of player data took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load 2D sprites data from a file,
//        and bind the Sprite component to related entitites
//---------------------------------------------------------
void LoadSprites(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderSprite loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of sprites took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load entities hierarchy data from a file,
//        and bind the Hierarchy component to related entitites
//---------------------------------------------------------
void LoadHierarchy(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderHierarchy loader;
    loader.Load(filepath, pEnttMgr);
    
    SetConsoleColor(MAGENTA);
    LogMsg("Loading of hierarchy took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load entities rendering data from a file,
//        and bind the Rendered component to related entitites
//---------------------------------------------------------
void LoadRendered(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderRendered loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of rendered took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  load entities materials data from a file,
//        and bind the Material component to related entitites
//---------------------------------------------------------
void LoadMaterials(const char* filepath, EntityMgr* pEnttMgr)
{
    const TimePoint start = g_Timer.GetTimePoint();

    ComponentLoaderMaterial loader;
    loader.Load(filepath, pEnttMgr);

    SetConsoleColor(MAGENTA);
    LogMsg("Loading of materials (component) took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

} // namespace
