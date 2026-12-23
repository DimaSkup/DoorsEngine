/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: game_initializer.cpp
    Desc:     initialize scene elements
\**********************************************************************************/
#include "../Common/pch.h"
#include "game_initializer.h"

#include <Render/d3dclass.h>

#include <Core/Terrain/terrain_initializer.h>
#include <Core/Model/grass_mgr.h>
#include <Core/Model/animation_mgr.h>
#include <Core/Sound/sound_mgr.h>
#include <Core/Texture/texture_mgr.h>
#include <Core/Model/model_mgr.h>

#include <Shared/parse_helpers.h>

// initializers of specific entities
#include "grass_initializer.h"
#include "sky_initializer.h"

#include <inttypes.h>                   // for using PRIu32, SCNu32, etc.
#include <math/random.h>

using namespace Core;
using namespace DirectX;

namespace Game
{

//---------------------------------------------------------
// Desc:  read in paths to files with declarations of textures, materials, models, sounds, etc.
//        so we will register each resource in separate way;
//---------------------------------------------------------
void GameInitializer::ReadGameInitPaths(const char* levelName, GameInitPaths& paths)
{
    assert(levelName && levelName[0] != '\0');

    snprintf(paths.levelName, sizeof(paths.levelName), levelName);

    // generate a path to level's directory
    memset(paths.levelDir, 0, sizeof(paths.levelDir));
    snprintf(paths.levelDir, sizeof(paths.levelDir), "data/levels/%s/", levelName);

    // generate full path to files
    snprintf(paths.materialsFilepath,  sizeof(paths.materialsFilepath),  "%s%s", paths.levelDir, "materials.demat");
    snprintf(paths.terrainFilepath,    sizeof(paths.terrainFilepath),    "%s%s", paths.levelDir, "terrain.cfg");
    snprintf(paths.skyFilepath,        sizeof(paths.skyFilepath),        "%s%s", paths.levelDir, "sky.cfg");
    snprintf(paths.modelsFilepath,     sizeof(paths.modelsFilepath),     "%s%s", paths.levelDir, "models.demdl");
    snprintf(paths.animationsFilepath, sizeof(paths.animationsFilepath), "%s%s", paths.levelDir, "animations.cfg");
    snprintf(paths.entitiesFilepath,   sizeof(paths.entitiesFilepath),   "%s%s", paths.levelDir, "entities.dentt");
    snprintf(paths.natureGenFilepath,  sizeof(paths.natureGenFilepath),  "%s%s", paths.levelDir, "nature_gen.cfg");
    snprintf(paths.grassFilepath,      sizeof(paths.grassFilepath),      "%s%s", paths.levelDir, "grass.cfg");
    snprintf(paths.texturesFilepath,   sizeof(paths.texturesFilepath),   "%s%s", paths.levelDir, "textures.cfg");
    snprintf(paths.soundsFilepath,     sizeof(paths.soundsFilepath),     "%s%s", paths.levelDir, "sounds.cfg");
}

//---------------------------------------------------------
// initialize all the assets (textures, materials, models, sounds, etc)
//---------------------------------------------------------
void GameInitializer::InitAssets(const GameInitPaths& paths, Core::Engine* pEngine)
{
    assert(pEngine);

    g_AnimationMgr.Init(paths.animationsFilepath);
    g_TextureMgr.Init(paths.texturesFilepath);
    g_MaterialMgr.Init(paths.materialsFilepath);

    if (!g_ModelMgr.Init(paths.modelsFilepath))
        LogFatal(LOG, "can't init a model manager");

    if (!g_SoundMgr.Init(paths.soundsFilepath, pEngine->GetHWND()))
        LogFatal(LOG, "can't init a sound manager");
}

//---------------------------------------------------------
// Desc:   create and setup a terrain
// Args:   - mgr:          ECS entities manager
//         - cfgFilepath:  a path to terrain config file
//---------------------------------------------------------
void GameInitializer::InitTerrain(ECS::EntityMgr& mgr, const char* filepath)
{
    assert(filepath && filepath[0] != '\0');

    const TimePoint start = g_Timer.GetTimePoint();

    // dist to far plane is used to init LODs of the terrain (split into LOD-regions)
    const EntityID camId = mgr.nameSys_.GetIdByName("game_camera");
    const float camFarZ = mgr.cameraSys_.GetFarZ(camId);
    assert(camFarZ > 0);

    TerrainInitializer trnInitializer;
    trnInitializer.Init(filepath, camFarZ);

    Core::Terrain& terrain = g_ModelMgr.GetTerrain();
    Core::TerrainConfig cfg;

    // load terrain configs (we do it again since we need some params here)
    if (!terrain.LoadSetupFile(filepath, cfg))
    {
        LogFatal(LOG, "can't load terrain's configs");
    }

    // create and setup material for terrain (geomipmap)
    Material& mat = g_MaterialMgr.AddMaterial("terrain_mat");

    const TexID texIdMap1     = g_TextureMgr.GetTexIdByName(cfg.texDiffName1);
    const TexID texIdMap2     = g_TextureMgr.GetTexIdByName(cfg.texDiffName2);
    const TexID texIdMap3     = g_TextureMgr.GetTexIdByName(cfg.texDiffName3);
    const TexID texIdAlphaMap = g_TextureMgr.GetTexIdByName(cfg.texAlphaName);

    const TexID texIdNorm0    = g_TextureMgr.GetTexIdByName(cfg.texNormName0);
    const TexID texIdNorm1    = g_TextureMgr.GetTexIdByName(cfg.texNormName1);
    const TexID texIdNorm2    = g_TextureMgr.GetTexIdByName(cfg.texNormName2);
    const TexID texIdNorm3    = g_TextureMgr.GetTexIdByName(cfg.texNormName3);

    const TexID texIdSpec0    = g_TextureMgr.GetTexIdByName(cfg.texSpecName0);
    const TexID texIdSpec1    = g_TextureMgr.GetTexIdByName(cfg.texSpecName1);
    const TexID texIdSpec2    = g_TextureMgr.GetTexIdByName(cfg.texSpecName2);
    const TexID texIdSpec3    = g_TextureMgr.GetTexIdByName(cfg.texSpecName3);

    const Vec4 amb(cfg.ambient);
    const Vec4 diff(cfg.diffuse);
    const Vec3 spec(cfg.specular);
    const Vec4 refl(cfg.reflect);

    mat.SetAmbient   (amb.r, amb.g, amb.b, amb.a);
    mat.SetDiffuse   (diff.r, diff.g, diff.b, diff.a);
    mat.SetSpecular  (spec.r, spec.g, spec.b);
    mat.SetGlossiness(cfg.glossiness);
    mat.SetReflection(refl.r, refl.g, refl.b, refl.a);


    // bind maps to texture types
    // (so later we bind them to texture slots in shader)
    mat.SetTexture(eTexType(1), terrain.texture_.GetId());
    mat.SetTexture(eTexType(2), texIdMap1);
    mat.SetTexture(eTexType(3), texIdMap2);
    mat.SetTexture(eTexType(4), texIdMap3);

    mat.SetTexture(eTexType(5), texIdNorm0);
    mat.SetTexture(eTexType(6), texIdNorm1);
    mat.SetTexture(eTexType(7), texIdNorm2);
    mat.SetTexture(eTexType(8), texIdNorm3);

    mat.SetTexture(eTexType(9),  texIdSpec0);
    mat.SetTexture(eTexType(10), texIdSpec1);
    mat.SetTexture(eTexType(11), texIdSpec2);
    mat.SetTexture(eTexType(12), texIdSpec3);

    mat.SetTexture(eTexType(13), texIdAlphaMap);

    mat.SetTexture(TEX_TYPE_DIFFUSE_ROUGHNESS, terrain.detailMap_.GetId());
    //mat.SetTexture(TEX_TYPE_LIGHTMAP,          terrain.lightmap_.id);

    terrain.materialID_ = mat.id;

    // update constant buffer to hold terrain's material colors
    Render::g_Render.UpdateCbTerrainMaterial(mat.ambient,
                                             mat.diffuse,
                                             mat.specular,
                                             mat.reflect);

    // create and setup a terrain entity
    const EntityID enttId = mgr.AddEntt("terrain");

    // setup bounding params
    const Vec3 c = terrain.GetAABB().MidPoint();  // center
    const Vec3 e = terrain.GetAABB().Extents();
    const DirectX::BoundingBox aabb = { ToFloat3(c), ToFloat3(e) };

    mgr.AddTransformComponent(enttId, DirectX::XMFLOAT3{0, 0, 0});
    mgr.AddColliderComponent (enttId, aabb, aabb);
    mgr.AddMaterialComponent (enttId, terrain.materialID_);

    terrain.GetLodMgr().SetDistanceToLOD(2, 300);

    // init a quad tree
    Rect3d worldBox = terrain.GetAABB();
    const float maxWorldHeight = 160;
    const int quadTreeDepth = 6;
    worldBox.y1 = Max(worldBox.y1, maxWorldHeight);
    mgr.quadTree_.Init(worldBox, quadTreeDepth);

    SetConsoleColor(MAGENTA);
    LogMsg("Init of terrain took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:   initialize all the entities on the scene
//---------------------------------------------------------
void GameInitializer::InitEntities(ECS::EntityMgr& mgr, const GameInitPaths& paths)
{
    const TimePoint start = g_Timer.GetTimePoint();

    mgr.LoadEntts(paths.levelDir);

    SetConsoleColor(MAGENTA);
    LogMsg("Init of entities took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);

}

//---------------------------------------------------------
// Desc:  create and setup all the grass on the scene
// Args:  - filepath:  a file with grass fields' declarations
//---------------------------------------------------------
void GameInitializer::InitGrass(ECS::EntityMgr& mgr, const char* filepath)
{
    const TimePoint start = g_Timer.GetTimePoint();
    GrassInitializer initializer;

    if (!initializer.Init(filepath, mgr))
        LogFatal(LOG, "can't init grass");

    // push grass distances into GPU
    const float fullSizeDist = Core::g_GrassMgr.GetGrassDistFullSize();
    const float visRange     = Core::g_GrassMgr.GetGrassVisibilityRange();

    Render::g_Render.SetGrassDistFullSize(fullSizeDist);
    Render::g_Render.SetGrassDistVisible(visRange);

    SetConsoleColor(MAGENTA);
    LogMsg("Init of grass took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// initialize skybox, skyplane, skydome
//---------------------------------------------------------
void GameInitializer::InitSky(ECS::EntityMgr& mgr, const char* filepath)
{
    const TimePoint start = g_Timer.GetTimePoint();

    SkyInitializer skyInit;
    skyInit.Init(filepath, mgr);

    // setup horizon and apex (top) color of the sky
  //const Core::SkyModel&   sky            = Core::g_ModelMgr.GetSky();
    const DirectX::XMFLOAT3 skyColorCenter = { 1,0,0 };// sky.GetColorCenter();
    const DirectX::XMFLOAT3 skyColorApex = { 0,1,0 };// sky.GetColorApex();
    Render::g_Render.SetSkyGradient(skyColorCenter, skyColorApex);

    SetConsoleColor(MAGENTA);
    LogMsg("Init of sky took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// create and setup a shadow map
//---------------------------------------------------------
void GameInitializer::InitShadowMap(Core::Engine* pEngine)
{
    assert(pEngine);

    // Estimate the scene bounding sphere manually since we know how the scene was constructed.
    // The terrain is the "widest object", with bottom left point at world origin. In general,
    // you need to loop over every world space vertex position and calc the bounding sphere.

    // calc a bounding sphere around the terrain
    const Terrain& trn = g_ModelMgr.GetTerrain();
    const Rect3d terrainAABB = trn.GetAABB();

    const Vec3 sceneCenter  = terrainAABB.MidPoint();
    const float sceneRadius = Vec3Length(terrainAABB.Extents());

    pEngine->GetGraphics().SetSceneBounds(sceneCenter, sceneRadius);
    pEngine->GetGraphics().InitShadowMap();
}














//---------------------------------------------------------
// declare some helper structures
//---------------------------------------------------------
struct NatureParams
{
    char modelName[MAX_LEN_MODEL_NAME]{ "" };

    // tree params
    int numEntts = 0;
    float treeScale = 1.0f;
    Vec3 rotAxis = { 0,0,0 };
    float angleAroundAxis = 1.0f;
};

//---------------------------------------------------------
// Desc:  generate trees entities at random places and based on input model
//---------------------------------------------------------
void CreateTreesEntities(
    ECS::EntityMgr& mgr,
    Render::CRender& render,
    const char* modelName,
    const uint numEntts,
    const float scale,
    const XMVECTOR rotQuat)
{
    using namespace DirectX;

    if (IsStrEmpty(modelName))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return;
    }
    if (numEntts == 0)
    {
        LogErr(LOG, "num of entities == 0, why do you call me?");
        return;
    }

    LogDbg(LOG, "create trees based on model: %s", modelName);

    // find a model which will be used as trees
    const Model& tree = g_ModelMgr.GetModelByName(modelName);
    if (tree.GetId() == INVALID_MODEL_ID)
    {
        LogErr(LOG, ERR_NO_RESOURCE_BY_NAME, modelName);
        return;
    }

    const cvector<EntityID> entities = mgr.CreateEntities(numEntts);
    const EntityID*         enttsIds = entities.data();

    cvector<std::string> names(numEntts);
    cvector<XMFLOAT3>    positions(numEntts);
    cvector<float>       scales(numEntts);
    cvector<XMVECTOR>    rotationQuats(numEntts);

    // generate names
    for (uint i = 0; i < numEntts; ++i)
    {
        char tmpName[MAX_LEN_ENTT_NAME]{ '\0' };
        snprintf(tmpName, MAX_LEN_ENTT_NAME, "%s_%" PRIu32, modelName, enttsIds[i]);
        names[i] = tmpName;
    }

    // set heights according to the terrain's landscape
    Terrain& terrain = g_ModelMgr.GetTerrain();

    const float     maxPosHeight        = 150;      // max height where tree can appear
    const float     range               = (float)terrain.heightMap_.GetWidth();
    constexpr float gndSlopeMaxAngle    = DEG_TO_RAD(45);
    constexpr float offsetUnderGnd      = 0.25f;
    constexpr uint8 minNatureDensity    = 1;

    //
    // generate RANDOM position for each tree
    //
    for (uint i = 0; i < numEntts; ++i)
    {
        XMFLOAT3& pos    = positions[i];
        float slopeAngle = 0;
        uint8 density    = 0;
        bool bSharpSlope = true;
        bool bLowDensity = true;

        do
        {
            // regenerate position each time when we got at area with no/low
            // nature density or angle of ground surface is too sharp
            do
            {
                pos.x = RandF(0, range-5);
                pos.z = RandF(0, range-5);

                slopeAngle = terrain.GetSlopeAngleAtPoint(pos.x, pos.z);
                density    = terrain.GetNatureDensityAtPoint(pos.x, pos.z);

                bSharpSlope = (slopeAngle > gndSlopeMaxAngle);
                bLowDensity = (density < minNatureDensity);

            } while (bSharpSlope || bLowDensity);

            // now we have proper x,z coords so find height at this point
            pos.y = terrain.GetScaledInterpolatedHeightAtPoint(pos.x, pos.z) - offsetUnderGnd;

        } while (pos.y > maxPosHeight);   // limit height for trees
    }

    // calc quaternions
    for (uint i = 0; i < numEntts; ++i)
    {
        const float angle = DEG_TO_RAD(RandUint(0, 360));
        const XMVECTOR yRotQuat = DirectX::XMQuaternionRotationAxis({ 0,1,0 }, angle);
        rotationQuats[i] = XMQuaternionMultiply(rotQuat, yRotQuat);
    }
        
    // generate uniform scales
    for (uint i = 0; i < numEntts; ++i)
        scales[i] = scale;


    // prepare data for material component
    const Core::Subset* subsets = tree.GetSubsets();
    const size       numSubsets = tree.GetNumSubsets();
    cvector<MaterialID> matsIds(numSubsets);

    for (index i = 0; i < numSubsets; ++i)
        matsIds[i] = subsets[i].materialId;


    // add component to each tree entity
    mgr.AddTransformComponent(
        enttsIds,
        numEntts,
        positions.data(),
        rotationQuats.data(),
        scales.data());

    mgr.AddNameComponent(enttsIds, names.data(), numEntts);
    mgr.AddModelComponent(enttsIds, tree.GetId(), numEntts);
    mgr.AddRenderingComponent(enttsIds, numEntts);

    for (index i = 0; i < numEntts; ++i)
        mgr.AddMaterialComponent(enttsIds[i], matsIds.data(), numSubsets);


#if 0
    // rotate each tree using a quaternion
    if (rotQuat != XMVECTOR{ 0,0,0,1 })
        mgr.transformSys_.RotateLocalSpacesByQuat(enttsIds, numEntts, rotQuat);

    // rotate each tree around Y-axis by random angle
    for (uint i = 0; i < numEntts; ++i)
        mgr.transformSys_.RotateLocalSpaceByQuat(enttsIds[i], yRotationQuats[i]);
#endif


    // setup boundings 
    BoundingBox localBox = tree.GetModelAABB();
    cvector<BoundingBox> worldBoxes(numEntts);

    for (index i = 0; i < numEntts; ++i)
    {
        const XMVECTOR vPos = XMLoadFloat3(&positions[i]);
        localBox.Transform(worldBoxes[i], scales[i], rotationQuats[i], vPos);
    }

    mgr.AddColliderComponent(enttsIds, numEntts, localBox, worldBoxes.data());

#if ATTACH_TREES_TO_QT
    mgr.AttachEnttsToQuadTree(enttsIds, numEntts);
#endif
}

//---------------------------------------------------------
// Desc:  handler for entity name to make it proper and unique
//---------------------------------------------------------
void HandleName(
    const char* inName,
    char* outName,
    const EntityID id,
    const Model& model,
    ECS::EntityMgr& mgr)
{
    if (IsStrEmpty(inName))
    {
        // model_name + entt_id
        LogErr(LOG, "input entt's name is empty, so we will generate a new one");
        snprintf(outName, MAX_LEN_ENTT_NAME, "%s_%" PRIu32, model.GetName(), id);
        return;
    }

    if (!mgr.nameSys_.IsUnique(inName))
    {
        // in_name + entt_id
        LogErr(LOG, "input entt's name (%s) isn't unique, we will generate a new one", inName);
        snprintf(outName, MAX_LEN_ENTT_NAME, "%s_%" PRIu32, inName, id);
        return;
    }

    strncpy(outName, inName, MAX_LEN_ENTT_NAME);
}

//---------------------------------------------------------
// Desc:  read in some trees parameter from input buffer
//---------------------------------------------------------
void ReadTreesParams(const char* buf, NatureParams& params)
{
    int count = 0;

    if (strncmp(buf, "newtree", 7) == 0)
        ReadStr(buf, "newtree %s", params.modelName);

    else if (strncmp(buf, "count", 5) == 0)
        ReadInt(buf, "count %d", &params.numEntts);

    else if (strncmp(buf, "scale", 5) == 0)
        ReadFloat(buf, "scale %f", &params.treeScale);

    else if (strncmp(buf, "quat_rot_axis", 13) == 0)
    {
        int count = sscanf(buf, "quat_rot_axis %f %f %f %f",
            &params.rotAxis.x,
            &params.rotAxis.y,
            &params.rotAxis.z,
            &params.angleAroundAxis);
        assert(count == 4);
    }
}

//---------------------------------------------------------
// Desc:  generate/initialize nature elements
//---------------------------------------------------------
void CreateNature(const char* filename, ECS::EntityMgr& enttMgr, Render::CRender& render)
{
    assert(filename && filename[0] != '\0');
    LogDbg(LOG, "generate nature: trees, bushes, etc.");

    char buf[128]{ '\0' };
    NatureParams params;

    // open config file
    FILE* fp = fopen(filename, "r");
    if (!fp)
    {
        LogFatal(LOG, "can't open a config file for nature generation: %s", filename);
    }

    while (fgets(buf, sizeof(buf), fp))
    {
        if (strcmp(buf, "\n") != 0)
        {
            ReadTreesParams(buf, params);
            continue;
        }

        // if we didn't read any data for tree
        if (IsStrEmpty(params.modelName))
            continue;

        XMVECTOR rotQuat = { 0,0,0,1 };

        // calc rotation quat around axis
        if (!Vec3Eq(params.rotAxis, { 0,0,0 }))
        {
            const XMVECTOR axisVec = { params.rotAxis.x, params.rotAxis.y, params.rotAxis.z };
            rotQuat = QuatRotAxis(axisVec, params.angleAroundAxis);
        }

        CreateTreesEntities(
            enttMgr,
            render,
            params.modelName,
            params.numEntts,
            params.treeScale,
            rotQuat);

        // reset some params
        params.numEntts = 0;
        params.treeScale = 1.0f;
        params.rotAxis = { 0,0,0 };
        params.angleAroundAxis = 1.0f;
        memset(params.modelName, 0, MAX_LEN_MODEL_NAME);
    }

    if (fp)
        fclose(fp);

    LogDbg(LOG, "nature initialization is finished\n");
}

//---------------------------------------------------------
// Desc:  1. load/import models
//        2. create relative entities
//---------------------------------------------------------
void LoadModelsAndEntities(
    const char* modelsFilepath,
    const char* animationsFilepath,
    const char* entitiesFilepath,
    const char* natureFilepath,
    ECS::EntityMgr& enttMgr,
    Render::CRender& render,
    const EngineConfigs& cfgs)
{
#if 0
    TimePoint       start;
    TimePoint       end;
    TimeDurationMs  dur;

    ImportModels();

    //SaveImportedModel("ak_74_hud");
    SaveImportedModel("wpn_bm-16_hud");
    SaveImportedModel("wpn_pm_hud");
    SaveImportedModel("boblampclean");

    //--------------------------------

    start = GetTimePoint();

    SaveSkeletonAnimations("ak_74_hud",     "data/animations/wpn_ak74_hud.anim");
    SaveSkeletonAnimations("wpn_bm-16_hud", "data/animations/wpn_bm-16_hud.anim");
    SaveSkeletonAnimations("wpn_pm_hud",    "data/animations/wpn_pm_hud.anim");
    SaveSkeletonAnimations("boblampclean",  "data/animations/boblampclean.anim");

    end = GetTimePoint();
    dur = end - start;

    SetConsoleColor(MAGENTA);
    LogMsg("------------------------------------------------");
    LogMsg("saving of animations took:  %f sec", dur.count() * 0.001f);
    LogMsg("------------------------------------------------\n");

#endif

#if 1
    //---------------------------------

    Model& treeSpruce   = g_ModelMgr.GetModelByName("tree_spruce");
    Model& treePine     = g_ModelMgr.GetModelByName("tree_pine");


    const DirectX::BoundingBox& treePineAABB   = treePine.GetModelAABB();
    const DirectX::BoundingBox& treeSpruceAABB = treeSpruce.GetModelAABB();

    //---------------------------------

    const float treePineWidth       = treePineAABB.Extents.x * 3.5f * 0.8f * 0.95f;
    const float treePineHeight      = treePineAABB.Extents.z * 2.0f;

    const float treeSpruceWidth     = treeSpruceAABB.Extents.z * 2.0f;
    const float treeSpruceHeight    = treeSpruceAABB.Extents.y * 2.0f * 1.05f;

    const bool originAtBottom       = true;
    const float rotatePineAroundX   = -90.0f;
    const float rotateSpruceAroundX = 0.0f;

    //---------------------------------

#if 0
    ModelsCreator creator;

    // create lod models
    const ModelID idTreePineLod1   = creator.CreatePlaneLod(treePineWidth, treePineHeight);
    const ModelID idTreeSpruceLod1 = creator.CreatePlaneLod(treeSpruceWidth, treeSpruceHeight);

    const ModelID idTreePineLod2   = creator.CreatePlaneLod(treePineWidth, treePineHeight);
    const ModelID idTreeSpruceLod2 = creator.CreatePlaneLod(treeSpruceWidth, treeSpruceHeight);

    // get lod models
    Model& treePineLod1   = g_ModelMgr.GetModelById(idTreePineLod1);
    Model& treeSpruceLod1 = g_ModelMgr.GetModelById(idTreeSpruceLod1);

    Model& treePineLod2   = g_ModelMgr.GetModelById(idTreePineLod2);
    Model& treeSpruceLod2 = g_ModelMgr.GetModelById(idTreeSpruceLod2);

    // get materials for lods
    const MaterialID treePineLod1MatId   = g_MaterialMgr.GetMatIdByName("tree_pine_lod_1");
    const MaterialID treeSpruceLod1MatId = g_MaterialMgr.GetMatIdByName("tree_spruce_lod_1");

    const MaterialID treePineLod2MatId   = g_MaterialMgr.GetMatIdByName("tree_pine_lod_2");
    const MaterialID treeSpruceLod2MatId = g_MaterialMgr.GetMatIdByName("tree_spruce_lod_2");

    // setup lod models
    treePineLod1.SetMaterialForSubset(0, treePineLod1MatId);
    treePineLod1.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    treeSpruceLod1.SetMaterialForSubset(0, treeSpruceLod1MatId);
    treeSpruceLod1.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    treePineLod2.SetMaterialForSubset(0, treePineLod2MatId);
    treePineLod2.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    treeSpruceLod2.SetMaterialForSubset(0, treeSpruceLod2MatId);
    treeSpruceLod2.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    // bind LODs
    treeSpruce.SetLod(LOD_1, idTreeSpruceLod1);
    treeSpruce.SetLodDistance(LOD_1, 50);

    treePine.SetLod(LOD_1, idTreePineLod1);
    treePine.SetLodDistance(LOD_1, 50);

    treeSpruce.SetLod(LOD_2, idTreeSpruceLod2);
    treeSpruce.SetLodDistance(LOD_2, 100);

    treePine.SetLod(LOD_2, idTreePineLod2);
    treePine.SetLodDistance(LOD_2, 100);
#endif

    CreateNature(natureFilepath, enttMgr, render);
#endif
}



} // namespace
