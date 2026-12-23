/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: game_initializer.h
    Desc:     initialize scene elements
\**********************************************************************************/
#pragma once

#include <Core/Engine/engine.h>
//#include <Core/Engine/engine_configs.h>
#include <ECS/Entity/entity_mgr.h>

namespace Game
{

//---------------------------------------------------------
// paths to config files for initialization of different parts of the engine/game
//---------------------------------------------------------
struct GameInitPaths
{
    char levelName[64];
    char levelDir[64];                // path to directory of this level

    char materialsFilepath[64];
    char terrainFilepath[64];
    char skyFilepath[64];
    char skyPlaneFilepath[64];
    char modelsFilepath[64];
    char animationsFilepath[64];
    char entitiesFilepath[64];
    char natureGenFilepath[64];
    char grassFilepath[64];
    char texturesFilepath[64];
    char soundsFilepath[64];
};

///////////////////////////////////////////////////////////

class GameInitializer
{
public:
    void ReadGameInitPaths(const char* level, GameInitPaths& initPaths);
    void InitAssets(const GameInitPaths& paths, Core::Engine* pEngine);
    void InitTerrain(ECS::EntityMgr& mgr, const char* filepath);

    void InitEntities(ECS::EntityMgr& mgr, const GameInitPaths& paths);

    void InitGrass(ECS::EntityMgr& mgr, const char* filepath);
    void InitSky  (ECS::EntityMgr& mgr, const char* filepath);

    void InitShadowMap(Core::Engine* pEngine);
};

}
