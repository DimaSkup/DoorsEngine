/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: sky_initializer.cpp
    Desc:     implementation of the SkyInitializer class

    Created:  02.04.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "sky_initializer.h"
#include <Core/Model/model_mgr.h>
#include <Core/Model/model_creator.h>
#include <Core/Texture/texture_mgr.h>
#include <Core/Mesh/material_mgr.h>
#include <Shared/parse_helpers.h>

#pragma warning (disable : 4996)


namespace Game
{

using SkyBoxParams   = Core::SkyModel::SkyBoxParams;
using SkyPlaneParams = Core::SkyPlane::SkyPlaneParams;

using Core::g_TextureMgr;
using Core::g_MaterialMgr;
using Core::g_ModelMgr;


//---------------------------------------------------------
// internal helper structures
//---------------------------------------------------------
struct SkyDomeParams
{
    Vec3 colorCenter;
    Vec3 colorApex;
    uint numSlices;
    uint numStacks;
};

//---------------------------------------------------------
// internal helpers
//---------------------------------------------------------
void CreateSkyBox  (FILE* fp, ECS::EntityMgr& enttMgr);
void CreateSkyPlane(FILE* fp);
void CreateSkyDome (FILE* fp);

void ReadSkyBoxParams  (FILE* fp, SkyBoxParams& params);
void ReadSkyPlaneParams(FILE* fp, SkyPlaneParams& params);
void ReadSkyDomeParams (FILE* fp, SkyDomeParams& params);


//---------------------------------------------------------
// Desc:  read in sky configs from a file by cfgFilepath
//        and create/initialize all the sky stuff: skybox, skydome, skyplane, etc.
//---------------------------------------------------------
bool SkyInitializer::Init(const char* filepath, ECS::EntityMgr& enttMgr)
{
    assert(filepath && filepath[0] != '\0');

    char buf[128];

    // open file for reading
    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // skip comments section
    do {
        fgets(buf, sizeof(buf), fp);
    } while (buf[0] == ';');

    // read in declarations of sky elements
    while (fgets(buf, sizeof(buf), fp))
    {
        if (strncmp(buf, "skybox", 6) == 0)
            CreateSkyBox(fp, enttMgr);

        else if (strncmp(buf, "skyplane", 8) == 0)
            CreateSkyPlane(fp);

        else if (strncmp(buf, "skydome", 7) == 0)
            CreateSkyDome(fp);
    }

    fclose(fp);
    return true;
}

//---------------------------------------------------------
// Desc:    load a sky params from config file,
//          create sky model, and create sky entity
//---------------------------------------------------------
void CreateSkyBox(FILE* fp, ECS::EntityMgr& enttMgr)
{
    using namespace Core;
    assert(fp);

    LogDbg(LOG, "create a skybox");

    ModelsCreator creator;
    Material* pMat = nullptr;
    TexID skyMapId = INVALID_TEX_ID;

    SkyBoxParams skyParams;
    memset(&skyParams, 0, sizeof(skyParams));

    // read init params from file
    ReadSkyBoxParams(fp, skyParams);

    // load a texture for the sky
    if (skyParams.bLoadCubeMap)
        skyMapId = g_TextureMgr.GetTexIdByName(skyParams.texName);

    else
        skyMapId = g_TextureMgr.CreateCubeMap(skyParams.texName, skyParams.cubeMapParams);


    // setup a sky material
    pMat = &g_MaterialMgr.GetMatByName(skyParams.materialName);
    pMat->SetTexture(TEX_TYPE_DIFFUSE, skyMapId);

    // create and setup a sky model
    creator.CreateSkyCube(skyParams.size);
    g_ModelMgr.GetSky().SetMaterialId(pMat->id);

    // create and setup a sky entity
    const EntityID             enttId = enttMgr.AddEntt("sky");
    const DirectX::XMFLOAT3 skyBoxPos = { 0, skyParams.offsetY,0 };

    enttMgr.AddTransformComponent(enttId, skyBoxPos);
    enttMgr.AddMaterialComponent(enttId, pMat->id);
}

//---------------------------------------------------------
// Desc:  read in params from file for a sky plane and initialize it
//---------------------------------------------------------
void CreateSkyPlane(FILE* fp)
{
    assert(fp);
    LogDbg(LOG, "create a skyplane");

    SkyPlaneParams params;
    memset(&params, 0, sizeof(params));

    ReadSkyPlaneParams(fp, params);

    if (!g_ModelMgr.GetSkyPlane().Init(params))
    {
        LogFatal(LOG, "can't init a sky plane");
    }
}

//---------------------------------------------------------
// Desc:  read in params from file for a sky dome and initialize it
//---------------------------------------------------------
void CreateSkyDome(FILE* fp)
{
    assert(fp);
}

//---------------------------------------------------------
// Desc:  read in sky box params from the config file
//---------------------------------------------------------
void ReadSkyBoxParams(FILE* fp, SkyBoxParams& params)
{
    assert(fp);

    FileReadInt   (fp, "load_cubemap_texture",  &params.bLoadCubeMap);
    FileReadStr   (fp, "material",              params.materialName);
    FileReadStr   (fp, "cubemap_texture",       params.texName);
    FileReadStr   (fp, "cubemap_dir",           params.cubeMapParams.directory);

    FileReadStr   (fp, "sky_pos_x",             params.cubeMapParams.texNames[0]);
    FileReadStr   (fp, "sky_neg_x",             params.cubeMapParams.texNames[1]);
    FileReadStr   (fp, "sky_pos_y",             params.cubeMapParams.texNames[2]);
    FileReadStr   (fp, "sky_neg_y",             params.cubeMapParams.texNames[3]);
    FileReadStr   (fp, "sky_pos_z",             params.cubeMapParams.texNames[4]);
    FileReadStr   (fp, "sky_neg_z",             params.cubeMapParams.texNames[5]);

    FileReadFloat (fp, "sky_box_size",          &params.size);
    FileReadFloat (fp, "sky_box_offset_y",      &params.offsetY);

    // check params
    assert(params.size > 0);
}

//---------------------------------------------------------
// Desc:  read in sky plane params from the config file
// Args:
//---------------------------------------------------------
void ReadSkyPlaneParams(FILE* fp, SkyPlaneParams& params)   
{
    assert(fp);

    FileReadInt     (fp, "sky_pl_resolution", &params.skyPlaneResolution);

    FileReadFloat   (fp, "sky_pl_length", &params.skyPlaneLength);
    FileReadFloat   (fp, "sky_pl_top",    &params.skyPlaneTop);
    FileReadFloat   (fp, "sky_pl_bottom", &params.skyPlaneBottom);
    FileReadInt     (fp, "tex_repeat",    &params.texRepeat);
    FileReadFloat   (fp, "brightness",    &params.brightness);


    FileReadFloat   (fp, "tex0_speed_x",  &params.translationSpeed[0]);
    FileReadFloat   (fp, "tex0_speed_z",  &params.translationSpeed[1]);
    FileReadFloat   (fp, "tex1_speed_x",  &params.translationSpeed[2]);
    FileReadFloat   (fp, "tex1_speed_z",  &params.translationSpeed[3]);
    FileReadStr     (fp, "material",      params.materialName);

    // check params
    assert(params.skyPlaneResolution > 0);
    assert(params.skyPlaneLength >= params.skyPlaneResolution);
    assert(params.skyPlaneBottom >= 0);
    assert(params.skyPlaneTop > params.skyPlaneBottom);

    assert(params.texRepeat > 0);
    assert(params.brightness >= 0 && params.brightness <= 1);
}

} // namespace
