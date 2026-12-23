/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_camera.cpp
    Desc:     functional for loading ECS component: Camera

    Created:  29.11.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "comp_loader_camera.h"
#include "../Common/i_ecs_facade.h"
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// parameters for camera initialization
//---------------------------------------------------------
struct CameraInitParams
{
    float nearZ = -1;
    float farZ = -1;
    float fovInRad = -1;            // vertical field of view in radians 
    Vec2  viewport = { 800, 600 };  // size of viewport
    Vec3  pos = { 0,0,0 };          // pos in world
};

//---------------------------------------------------------
// private helpers
//---------------------------------------------------------
void ReadCameraInitParams(FILE* fp, CameraInitParams* pParams, IECSFacade* pFacade);
void BindCamera(EntityMgr* pEnttMgr, const char* enttName, const CameraInitParams* pParams);

//---------------------------------------------------------
// Desc:  load cameras' data from a file,
//        and bind the Camera component to related entities
//---------------------------------------------------------
void ComponentLoaderCamera::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    char buf[256];
    char enttName[MAX_LEN_ENTT_NAME];
    int count = 0;
    CameraInitParams params;


    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // read in declaration of each camera
    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comments
        if (buf[0] == ';')
            continue;

        // expect a beginning of the camera's declaration
        if (strncmp(buf, "camera", 6) != 0)
            continue;

        
        count = sscanf(buf, "camera %s", enttName);
        assert(count == 1);

        ReadCameraInitParams(fp, &params, pEnttMgr->GetFacade());
        BindCamera(pEnttMgr, enttName, &params);
    }

    fclose(fp);
}

//---------------------------------------------------------
// Desc:  read parameters of a camera from a file;
// Out:   pParams - write data into this structure
//---------------------------------------------------------
void ReadCameraInitParams(FILE* fp, CameraInitParams* pParams, IECSFacade* pFacade)
{
    assert(fp);
    assert(pParams);
    assert(pFacade);

    char buf[128];
    char key[64];
    char val[64];
    int count = 0;


    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            return;

        count = sscanf(buf, "%s %s", key, val);
        assert(count == 2);

        // viewport width
        if (strcmp(key, "width") == 0)
        {
            if (strcmp(val, "wndX") == 0)
                pParams->viewport.w = (float)pFacade->GetWndSizeWindowed().w;

            else if (strcmp(val, "scrX") == 0)
                pParams->viewport.w = (float)pFacade->GetWndSizeFullscreen().w;

            else
                pParams->viewport.w = (float)atof(val);
        }

        // viewport height
        else if (strcmp(key, "height") == 0)
        {
            if (strcmp(val, "wndY") == 0)
                pParams->viewport.h = (float)pFacade->GetWndSizeWindowed().w;

            else if (strcmp(val, "scrY"))
                pParams->viewport.h = (float)pFacade->GetWndSizeFullscreen().h;

            else
                pParams->viewport.h = (float)atof(val);
        }

        // distance to near/far plane
        else if (strcmp(key, "nearZ") == 0)
        {
            pParams->nearZ = (float)atof(val);
        }
        else if (strcmp(key, "farZ") == 0)
        {
            pParams->farZ = (float)atof(val);
        }

        else if (strcmp(key, "fovInRad") == 0)
        {
            pParams->fovInRad = (float)atof(val);
        }
    }
}

//---------------------------------------------------------
// Desc:  bind a Camera component to entity by name
//---------------------------------------------------------
void BindCamera(
    EntityMgr* pEnttMgr,
    const char* enttName,
    const CameraInitParams* pInitParams)
{
    assert(pEnttMgr);
    assert(enttName && enttName[0] != '\0');
    assert(pInitParams);
    assert(pInitParams->viewport.w > 0 && pInitParams->viewport.h > 0);
    assert(pInitParams->nearZ > 0);
    assert(pInitParams->farZ > pInitParams->nearZ);
    assert(pInitParams->fovInRad > 0);

    //-------------------------------------------

    const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(enttName);
    if (enttId == INVALID_ENTT_ID)
    {
        LogErr(LOG, "can't bind a Camera component to entt: %s", enttName);
        return;
    }

     // setup params for components
    CameraData camData;
    camData.fovY           = pInitParams->fovInRad;
    camData.viewportWidth  = pInitParams->viewport.w;
    camData.viewportHeight = pInitParams->viewport.h;
    camData.nearZ          = pInitParams->nearZ;
    camData.farZ           = pInitParams->farZ;

    pEnttMgr->AddCameraComponent(enttId, camData);

    pEnttMgr->cameraSys_.SetupOrthographicMatrix(
        enttId,
        pInitParams->viewport.w,
        pInitParams->viewport.h,
        pInitParams->nearZ,
        pInitParams->farZ);

#if 0

    // bounding spheres around this camera
    const DirectX::XMFLOAT3       center = { 0, 0, 0 };
    const DirectX::BoundingSphere localSphere = { center, camData.farZ };
    const DirectX::BoundingSphere worldSphere = { center, camData.farZ };
    pEnttMgr->AddBoundingComponent(camId, localSphere, worldSphere);

#endif
}

} // namespace
