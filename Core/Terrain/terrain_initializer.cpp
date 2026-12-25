/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: terrain_initializer.cpp

    Created:  11.07.2025  by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "terrain_initializer.h"

#include "../Texture/texture_mgr.h"
#include "../Model/model_mgr.h"

#include "Terrain.h"


namespace Core
{

//---------------------------------------------------------
// prototypes of private internal helpers
//---------------------------------------------------------
bool TerrainInitHeight(Terrain& terrain, const TerrainConfig& terrainCfg);
bool TerrainInitTileMap(Terrain& terrain, const TerrainConfig& terrainCfg);
bool TerrainInitLightMap(Terrain& terrain, const TerrainConfig& terrainCfg);
bool TerrainInitDetailMap(Terrain& terrain, const char* texName);


//---------------------------------------------------------
// Desc:   MAIN FUNCTION:
//         create a terrain which will be used together with
//         geomipmapping CLOD algorithm
//      
// Args:   - cfgFilepath: path to a file with params for terrain
//         - cameraFarZ:  distance for far plane of the GAME camera
//                        (used to initialize LODs of the terrain)
//---------------------------------------------------------
bool TerrainInitializer::Init(const char* cfgFilepath, const float cameraFarZ)
{
    // check input args
    if (IsStrEmpty(cfgFilepath))
        LogFatal(LOG, ERR_EMPTY_PATH);


    Terrain& terrain = g_ModelMgr.GetTerrain();
    TerrainConfig terrainCfg;

    if (!terrain.LoadSetupFile(cfgFilepath, terrainCfg))
    {
        LogFatal(LOG, "can't load terrain's configs");
    }

    if (!TerrainInitHeight(terrain, terrainCfg))
    {
        LogErr(LOG, "can't init the terrain heights");
    }

    if (!TerrainInitTileMap(terrain, terrainCfg))
    {
        LogErr(LOG, "can't init the terrain's tile map");
    }

    if (!TerrainInitLightMap(terrain, terrainCfg))
    {
        LogErr(LOG, "can't init the terrain's light map");
    }

    if (!TerrainInitDetailMap(terrain, terrainCfg.texNameDetailMap))
    {
        LogErr(LOG, "can't init the terrain's detail map");
    }

    if (!terrain.LoadNatureDensityMap(terrainCfg.pathNatureDensityMap))
    {
        LogErr(LOG, "can't load nature density map for terrain");
    }
   
    if (!terrain.InitGeomipmapping(terrainCfg.patchSize, cameraFarZ))
    {
        LogFatal(LOG, "can't init the geomip terrain");
    }


    // setup distances to LODs (for instance: where we switch from LOD0 to LOD1)
    terrain.GetLodMgr().SetDistanceToLOD(0, terrainCfg.distToLod0);
    terrain.GetLodMgr().SetDistanceToLOD(1, terrainCfg.distToLod1);
    terrain.GetLodMgr().SetDistanceToLOD(2, terrainCfg.distToLod2);
    terrain.GetLodMgr().SetDistanceToLOD(3, terrainCfg.distToLod3);

    // compute terrain's axis-aligned bounding box
    terrain.CalcAABB();

    LogMsg(LOG, "terrain is created!");
    return true;
}


//==================================================================================
// PRIVATE INTERNAL HELPERS
//==================================================================================

//---------------------------------------------------------
// Desc:   generate terrain's height map or load it from file
// Args:   - terrain:    actual terrain's obj
//         - terrainCfg: container for different configs for terrain
// Ret:    true if we managed to successfully initialize a terrain's height map
//---------------------------------------------------------
bool TerrainInitHeight(Terrain& terrain, const TerrainConfig& terrainCfg)
{
    bool result = true;
   
    // if we want to generate heights
    if (terrainCfg.bGenerateHeights)
    {
        // use "Fault formation" algorithm
        if (terrainCfg.bUseGenFaultFormation)
        {
            result = terrain.GenHeightFaultFormation(
                terrainCfg.terrainLength,
                terrainCfg.numIterations,
                terrainCfg.minDelta,
                terrainCfg.maxDelta,
                terrainCfg.filter);
        }
        // use "midpoint displacement" for height generation
        else
        {
            result = terrain.GenHeightMidpointDisplacement(terrainCfg.terrainLength, terrainCfg.roughness);
        }

        if (!result)
        {
            LogErr(LOG, "can't generate heights for terrain");
            return false;
        }
    }

    // load a height map from the file
    else
    {
        if (!terrain.LoadHeightMap(terrainCfg.pathHeightMap))
        {
            LogErr(LOG, "can't load a height map for terrain: %s", terrainCfg.pathHeightMap);
            return false;
        }

        if (terrain.heightMap_.GetWidth() != terrainCfg.terrainLength)
        {
            LogErr(LOG, "dimensions of height map must == terrain's length (but %u != %d)", terrain.heightMap_.GetWidth(), terrainCfg.terrainLength);
            return false;
        }
    }

    if (terrainCfg.bSaveHeightMap)
        terrain.SaveHeightMap(terrainCfg.pathSaveHeightMap);

    return result;
}

//---------------------------------------------------------
// Desc:   generate terrain's tile map or load it from file
// Args:   - terrain:    actual terrain's obj
//         - terrainCfg: container for different configs for terrain
// Ret:    true if we managed to successfully initialize a terrain's tile map
//---------------------------------------------------------
bool TerrainInitTileMap(Terrain& terrain, const TerrainConfig& terrainCfg)
{
    // if we want to generate a new texture map
    if (terrainCfg.bGenerateTextureMap)
    {
        // load tiles which will be used to generate texture map for terrain
        terrain.LoadTile(LOWEST_TILE,  terrainCfg.pathLowestTile);
        terrain.LoadTile(LOW_TILE,     terrainCfg.pathLowTile);
        terrain.LoadTile(HIGH_TILE,    terrainCfg.pathHighTile);
        terrain.LoadTile(HIGHEST_TILE, terrainCfg.pathHighestTile);

        // generate texture map based on loaded tiles and height map
        if (!terrain.GenerateTextureMap(terrainCfg.textureMapSize))
        {
            LogErr(LOG, "can't generate a texture map for terrain");
            return false;
        }

        // create a texture resource
        constexpr bool mipMapped = true;

        const TexID tileMapTexId = g_TextureMgr.CreateTextureFromRawData(
            "terrain_tile_map",
            terrain.texture_.GetPixels(),
            terrain.texture_.GetWidth(),
            terrain.texture_.GetHeight(),
            terrain.texture_.GetBPP(),
            mipMapped);

        if (tileMapTexId)
        {
            LogDbg(LOG, "terrain_tile_map texture is created");
            terrain.texture_.SetId(tileMapTexId);
        }
        else
        {
            LogErr(LOG, "can't create texture resource for terrain's tile map");
            return false;
        }
    }

    // load texture map from file
    else
    {
        if (!terrain.LoadTextureMap(terrainCfg.texDiffName0))
        {
            LogErr(LOG, "can't load terrain's texture map: %s", terrainCfg.texDiffName0);
            return false;
        }
    }

    // save the tile map if we want
    if (terrainCfg.bSaveTextureMap)
        terrain.SaveTextureMap(terrainCfg.pathSaveTextureMap);

    return true;
}

//---------------------------------------------------------
// Desc:   generate lightmap or load it from file
// Args:   - terrain:    actual terrain's obj
//         - terrainCfg: container for different configs for terrain
// Ret:    true if we managed to successfully initialize a terrain's lightmap
//---------------------------------------------------------
bool TerrainInitLightMap(Terrain& terrain, const TerrainConfig& terrainCfg)
{
    // if we don't wan't to use any lightmaps
    if (!terrainCfg.bUseLightmap)
        return true;

    // if we want to generate a new light map
    if (terrainCfg.bGenerateLightMap)
    {
        // setup the terrain's lighting
        terrain.SetLightingType(terrainCfg.lightingType);

        terrain.CustomizeSlopeLighting(
            terrainCfg.lightDirX,
            terrainCfg.lightDirZ,
            terrainCfg.lightMinBrightness,
            terrainCfg.lightMaxBrightness,
            terrainCfg.shadowSoftness);

        // compute pixel raw data for the lightmap texture
        if (!terrain.CalculateLighting())
        {
            LogErr(LOG, "can't calculate a terrain's lightmap");
            return false;
        }
    }

    // load a light map from the file
    else
    {
        if (!terrain.LoadLightMap(terrainCfg.texNameLightmap))
        {
            LogErr(LOG, "failed to init lightmap: %s", terrainCfg.texNameLightmap);
            return false;
        }
    }

    // save the light map into file if we want
    if (terrainCfg.bSaveLightMap)
        terrain.SaveLightMap(terrainCfg.pathSaveLightMap);


    // create a lightmap's texture resource
    const int  bitsPerPixel = 8;
    const bool bGenerateMips = false;

    terrain.lightmap_.id = g_TextureMgr.CreateTextureFromRawData(
        "terrain_light_map",
        terrain.lightmap_.pData,
        terrain.lightmap_.size,
        terrain.lightmap_.size,
        bitsPerPixel,
        bGenerateMips);

    if (terrain.lightmap_.id == INVALID_TEX_ID)
    {
        LogErr(LOG, "can't create a texture resource for terrain's lightmap");
        return false;
    }

    LogDbg(LOG, "terrain_light_map texture is created");
    return true;
}

//---------------------------------------------------------
// Desc:   load a terrain's detail map from file
// Args:   - terrain:   actual terrain's obj
//         - texName:   a name of loaded detail texture
// 
// Ret:    true if we managed to successfully initialize a terrain's detail map
//---------------------------------------------------------
bool TerrainInitDetailMap(Terrain& terrain, const char* texName)
{
    if (IsStrEmpty(texName))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return false;
    }

    const TexID texId = g_TextureMgr.GetTexIdByName(texName);
    if (texId == INVALID_TEX_ID)
    {
        LogErr(LOG, ERR_NO_RESOURCE_BY_NAME, texName);
        return false;
    }

    const Texture& tex = g_TextureMgr.GetTexById(texId);

    // set params of texture
    terrain.detailMap_.SetId(texId);
    terrain.detailMap_.SetWidth(tex.GetWidth());
    terrain.detailMap_.SetHeight(tex.GetHeight());
    terrain.detailMap_.SetBPP(32);

    LogDbg(LOG, "terrain's detail map metadata is loaded");
    return true;
}

} // namespace
