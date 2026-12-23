/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_light.cpp
    Desc:     functional for loading ECS component: Light

    Created:  06.03.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "comp_loader_light.h"
#include <parse_helpers.h>              // helpers for parsing string buffers, or reading data from file
#include <DirectXMath.h>
#pragma warning (disable : 4996)

namespace ECS
{

using DirectX::XMFLOAT3;
using DirectX::XMFLOAT4;
using DirectX::XMVECTOR;

//---------------------------------------------------------
// Helper structure for light sources initialization
//---------------------------------------------------------
struct LightInitParams
{
    char lightType[32];
    char enttName[MAX_LEN_ENTT_NAME];
    char parentEnttName[MAX_LEN_ENTT_NAME];

    XMFLOAT3 pos;               // position
    XMFLOAT3 dir;               // direction (for directed lights)
    XMFLOAT4 rotQuat;           // rotation quaternion
    int      bActive;           // 0 - inactive, 1 - active light source

    // color props
    XMFLOAT4 ambient;
    XMFLOAT4 diffuse;
    XMFLOAT4 specular;

    XMFLOAT3 attenuation;
    float    range;
    float    spotFallof;

    void Reset()
    {
        memset(lightType, 0, sizeof(lightType));
        memset(enttName, 0, sizeof(enttName));
        memset(parentEnttName, 0, sizeof(parentEnttName));

        pos      = { 0,0,0 };
        dir      = { 0,0,1 };
        rotQuat  = { 0,0,0,1 };
        bActive  = true;

        ambient  = { 0,0,0,1 };
        diffuse  = { 0,0,0,1 };
        specular = { 0,0,0,1 };
    }
};

//---------------------------------------------------------
// forward declaration of private helpers
//---------------------------------------------------------
void ReadParamsFromFile(FILE* fp, LightInitParams& initParams);
void BindDirectedLight (EntityMgr* pEnttMgr, LightInitParams& params);
void BindPointLight    (EntityMgr* pEnttMgr, LightInitParams& params);
void BindSpotlight     (EntityMgr* pEnttMgr, LightInitParams& params);


//---------------------------------------------------------
// extract color (RGBA) from input str buffer
//---------------------------------------------------------
inline void ReadColor(const char* buf, XMFLOAT4& c)
{
    assert(buf && buf[0] != '\0');

    char key[32];
    int count = sscanf(buf, "%s %f %f %f %f", key, &c.x, &c.y, &c.z, &c.w);
    if (count != 5)
    {
        LogErr(LOG, "failed to parse a str with light prop (color): %s", buf);
    }
}

//---------------------------------------------------------
// Desc:  load light sources params from a file
//        and bind a Light component to related entities
//---------------------------------------------------------
void ComponentLoaderLight::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    int count = 0;
    char buf[128];
    LightInitParams initParams;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);


    // read in declarations of light entities
    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comments and new lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        // reset initial params for the following light source
        initParams.Reset();

        // read in a type of the light source and its name
        count = sscanf(buf, "%s %s", initParams.lightType, initParams.enttName);
        assert(count == 2);


        ReadParamsFromFile(fp, initParams);

        //
        // bind a light source according to its type...
        //
        if (initParams.lightType[0] == 'd')             // ... directed light
        {
            BindDirectedLight(pEnttMgr, initParams);
        }
        else if (initParams.lightType[0] == 'p')        // ... point light
        {
            BindPointLight(pEnttMgr, initParams);
        }
        else if (initParams.lightType[0] == 's')        // ... spotlight
        {
            BindSpotlight(pEnttMgr, initParams);
        }
        else
            LogErr(LOG, "unknown light source type: %s", initParams.lightType);

    } // while fgets

    fclose(fp);
}

//---------------------------------------------------------
// Desc:  read in parameters of a light source from file
//        and store them into output argument (params)
//---------------------------------------------------------
void ReadParamsFromFile(FILE* fp, LightInitParams& params)
{
    assert(fp);

    int count = 0;
    char buf[128];
    char prop[32];

    memset(buf, 0, sizeof(buf));
    memset(prop, 0, sizeof(prop));


    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            return;

        count = sscanf(buf, "%s", prop);
        assert(count == 1);

        // read in a property according to the key
        if (strcmp(prop, "ambient") == 0)
            ReadColor(buf, params.ambient);

        else if (strcmp(prop, "diffuse") == 0)
            ReadColor(buf, params.diffuse);

        else if (strcmp(prop, "specular") == 0)
            ReadColor(buf, params.specular);

        else if (strcmp(prop, "is_active") == 0)
            ReadInt(buf+1, "is_active %d", &params.bActive);

        else if (strcmp(prop, "att") == 0)
            ReadFloat3(buf+1, "att %f %f %f", &params.attenuation.x);

        else if (strcmp(prop, "range") == 0)
            ReadFloat(buf+1, "range %f", &params.range);

        else if (strcmp(prop, "spot_fallof") == 0)
            ReadFloat(buf+1, "spot_fallof %f", &params.spotFallof);

        // ERROR
        else
            LogFatal(LOG, "invalid prop '%s' for light source '%s'", prop, params.enttName);
    }
}

//---------------------------------------------------------
// Desc:  bind a directed light source to entity by name
//---------------------------------------------------------
void BindDirectedLight(EntityMgr* pEnttMgr, LightInitParams& params)
{
    assert(pEnttMgr);
    assert(params.enttName && params.enttName[0] != '\0');

    DirLight light;
    light.ambient  = params.ambient;
    light.diffuse  = params.diffuse;
    light.specular = params.specular;

    const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(params.enttName);
    if (enttId == INVALID_ENTT_ID)
        LogFatal(LOG, "can't bind a light source, no entt by name: %s", params.enttName);

    pEnttMgr->AddLightComponent(enttId, light);
    pEnttMgr->lightSys_.SetLightIsActive(enttId, params.bActive);
}

//---------------------------------------------------------
// Desc:  bind a point light source to entity by name
//---------------------------------------------------------
void BindPointLight(EntityMgr* pEnttMgr, LightInitParams& params)
{
    assert(pEnttMgr);
    assert(params.enttName && params.enttName[0] != '\0');

    ECS::PointLight light;
    light.ambient  = params.ambient;
    light.diffuse  = params.diffuse;
    light.specular = params.specular;
    light.att      = params.attenuation;
    light.range    = params.range;

    const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(params.enttName);
    if (enttId == INVALID_ENTT_ID)
        LogFatal(LOG, "can't bind a light source, no entt by name: %s", params.enttName);

    pEnttMgr->AddLightComponent(enttId, light);
    pEnttMgr->lightSys_.SetLightIsActive(enttId, params.bActive);
}

//---------------------------------------------------------
// Desc:  bind a spotlight source to entity by name
//---------------------------------------------------------
void BindSpotlight(EntityMgr* pEnttMgr, LightInitParams& params)
{
    assert(pEnttMgr);
    assert(params.enttName && params.enttName[0] != '\0');

    ECS::SpotLight light;
    light.ambient  = params.ambient;
    light.diffuse  = params.diffuse;
    light.specular = params.specular;
    light.att      = params.attenuation;
    light.range    = params.range;
    light.spot     = params.spotFallof;

    const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(params.enttName);
    if (enttId == INVALID_ENTT_ID)
        LogFatal(LOG, "can't bind a light source, no entt by name: %s", params.enttName);

    pEnttMgr->AddLightComponent(enttId, light);
    pEnttMgr->lightSys_.SetLightIsActive(enttId, params.bActive);
}

} // namespace
