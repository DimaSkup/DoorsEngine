/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: color_pass.h
    Desc:     all the stuff related to creation and rendering of color and lighting

    Created:  15.05.2026 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "color_pass.h"
#include "transient_render_data.h"
#include "../Model/model_mgr.h"
#include "../Model/animation_mgr.h"
#include "../Model/grass_mgr.h"
#include "../Texture/texture_mgr.h"
#include "../Mesh/material_mgr.h"
#include <Render/CRender.h>
#include <Engine/gpu_profiler.h>


namespace Core
{

// internal aliases
using RenderCache = Render::RenderCacheColorPass;

// static pointer to ECS entity manager (for internal purposes)
static ECS::EntityMgr* s_pEnttMgr = nullptr;


//----------------------------------------------------------------------------------
// Desc:   prepare static instances data for rendering
//----------------------------------------------------------------------------------
void ColorPass::PrepareStatic(
    cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache)
{
    PrepareStaticHelper(entts, pEnttMgr, cache);
}

//----------------------------------------------------------------------------------
// Desc:   prepare dynamic instances data for rendering
//----------------------------------------------------------------------------------
void ColorPass::PrepareDynamic(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache)
{
    PrepareDynamicHelper(entts, pEnttMgr, cache);
}

//----------------------------------------------------------------------------------
// render a scene onto the screen
//----------------------------------------------------------------------------------
void ColorPass::Render(ECS::EntityMgr* pEnttMgr)
{
    RenderHelper(pEnttMgr);
}


//==================================================================================
// PRIVATE HELPERS
//==================================================================================

//----------------------------------------------------------------------------------
// forward declaration of internal helpers
//----------------------------------------------------------------------------------
void  CalcSqrDistCameraToEntts(const Vec3& camPos, const cvector<EntityID>& entts, cvector<float>& outSqrDistances);
void  LodsSwitch(cvector<EntityID>& enttsIds, cvector<ModelID>& modelsIds, cvector<float>& sqrDistances);

vsize PrepareCommonIds(const cvector<EntityID>& entts, cvector<EntityData>& outData);
void  SortByDistance(const eDistanceSortType sortType, cvector<EntityData>& data);

void  GroupEnttsByGeomTypes(const cvector<EntityData>& data);

void  PrepareInstances(int& instanceMatIdx, const cvector<EntityData>& renderGroup, Render::InstancesBuf& instancesBuf, cvector<Render::InstanceBatch>& instancesBatches);
void  PrepareBuffers(cvector<Render::InstanceBatch>& instancesBatches);

//----------------------------------------------------------------------------------
// Desc:   a helper to prepare static instances data for rendering
//
// Args:   - pEnttMgr:  a ptr to ECS entity manager
//         - entts:     static (not animated) entities
//         - cache:     storage for prepared data
//----------------------------------------------------------------------------------
void ColorPass::PrepareStaticHelper(
    cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    Render::RenderCacheColorPass& cache)
{
    // if we have no entities
    if (entts.empty())
        return;

    assert(pEnttMgr);
    s_pEnttMgr = pEnttMgr;

    // clear the render data storage before filling it with data
    cache.Clear();

    //------------------------------------------------

    pEnttMgr->modelSys_.GetModelsIdsPerEntts(entts.data(), entts.size(), s_ModelsIds);

    const EntityID camId = pEnttMgr->cameraSys_.GetActiveCamera();
    const Vec3 cameraPos = pEnttMgr->cameraSys_.GetPos(camId);

    // compute squared distance from camera to each entity
    CalcSqrDistCameraToEntts(cameraPos, entts, s_SqrDistances);

    // change lod of model if necessary
    LodsSwitch(entts, s_ModelsIds, s_SqrDistances);

    // create transient data for render items
    const vsize numRenderItems = PrepareCommonIds(entts, s_Data);
    cache.instancesBuf.Resize(numRenderItems);

    //------------------------------------------------

    // sort entities by materials (later we will split them into batches by materials)
    SortEnttsByMaterials(s_Data);

    // group entities by geometry type (masked, opaque, blended, etc.)
    GroupEnttsByGeomTypes(s_Data);

    //------------------------------------------------

    // sort instances by distance from the camera
    //SortByDistance(cameraPos, s_GeomGroups[GEOM_MASKED], DIST_NEAR_TO_FAR);
    //SortByDistance(cameraPos, s_GeomGroups[GEOM_OPAQUE], DIST_NEAR_TO_FAR);
    SortByDistance(DIST_FAR_TO_NEAR, s_GeomGroups[GEOM_BLEND]);
    SortByDistance(DIST_FAR_TO_NEAR, s_GeomGroups[GEOM_TRANSLUCENT]);

    // prepare materials for the instances buffer and each instances batch
    int instanceMatIdx = 0;
    PrepareInstances(instanceMatIdx, s_GeomGroups[GEOM_OPAQUE],      cache.instancesBuf, cache.opaque);
    PrepareInstances(instanceMatIdx, s_GeomGroups[GEOM_MASKED],      cache.instancesBuf, cache.masked);
    PrepareInstances(instanceMatIdx, s_GeomGroups[GEOM_BLEND],       cache.instancesBuf, cache.blended);
    PrepareInstances(instanceMatIdx, s_GeomGroups[GEOM_TRANSLUCENT], cache.instancesBuf, cache.translucent);

    //------------------------------------------------

    // prepare vertex/index buffers data for each instance batch
    PrepareBuffers(cache.masked);
    PrepareBuffers(cache.opaque);
    PrepareBuffers(cache.blended);
    PrepareBuffers(cache.translucent);

    //------------------------------------------------

    // gather entts ids from each render group into a single array
    s_EnttsIds.resize(numRenderItems);
    int instanceIdx = 0;


    for (const EntityData& data : s_GeomGroups[GEOM_OPAQUE])
        s_EnttsIds[instanceIdx++] = data.enttId;

    for (const EntityData& data : s_GeomGroups[GEOM_MASKED])
        s_EnttsIds[instanceIdx++] = data.enttId;

    for (const EntityData& data : s_GeomGroups[GEOM_BLEND])
        s_EnttsIds[instanceIdx++] = data.enttId;

    for (const EntityData& data : s_GeomGroups[GEOM_TRANSLUCENT])
        s_EnttsIds[instanceIdx++] = data.enttId;

    // prepare world matrix for each instance
    s_pEnttMgr->transformSys_.GetWorlds(s_EnttsIds.data(), s_EnttsIds.size(), cache.instancesBuf.worlds);
}

//----------------------------------------------------------------------------------
// Desc:   a helper to prepare dynamic instances data for rendering
//
// Args:   - pEnttMgr:  a ptr to ECS entity manager
//         - entts:     dynamic (animated) entities
//         - cache:     storage for prepared data
//----------------------------------------------------------------------------------
void ColorPass::PrepareDynamicHelper(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    Render::RenderCacheColorPass& cache)
{
    assert(0 && "IMPLEMENT ME!");
}

//----------------------------------------------------------------------------------
// Desc:  a helper to render a scene onto the screen
// Args:  - pEnttMgr:  a ptr to ECS entity manager
//----------------------------------------------------------------------------------
void ColorPass::RenderHelper(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    Render::CRender* pRender = &Render::g_Render;
    const RenderCache& cache = pRender->renderCacheColorPass_;
    UINT startInstanceLocation = 0;

    // check if we have any instances to render
    //if (cache.instancesBuf.GetSize() <= 0)
    //    return;


    // for post effects we have to render into another (non default) render target
    bool bUsePostFxs = (pRender->IsEnabledRenderPass(Render::PASS_POST_FX) ||
        pRender->GetD3D().IsEnabledFXAA());

    if (bUsePostFxs)
        pRender->PushRenderTargetsForPostFX();


    // first of all we render player's weapon
    //RenderPlayerWeapon(pEnttMgr);
    //g_GpuProfiler.Timestamp(GTS_RenderScene_Weapon);

    // render terrain
    g_GpuProfiler.RenderStatBegin(R_Terrain);
    RenderTerrain();
    g_GpuProfiler.Timestamp(R_Terrain);
    g_GpuProfiler.RenderStatEnd(R_Terrain);

    // render opaque geometry: solid objects
    g_GpuProfiler.RenderStatBegin(R_Opaque);
    RenderInstanceGroups(cache.opaque, startInstanceLocation);
    g_GpuProfiler.Timestamp(R_Opaque);
    g_GpuProfiler.RenderStatEnd(R_Opaque);

    // render masked geometry: tree branches, bushes, etc.
    g_GpuProfiler.RenderStatBegin(R_Masked);
    RenderInstanceGroups(cache.masked, startInstanceLocation);
    g_GpuProfiler.Timestamp(R_Masked);
    g_GpuProfiler.RenderStatEnd(R_Masked);

    // render grass
    g_GpuProfiler.RenderStatBegin(R_Grass);
    RenderGrass();
    g_GpuProfiler.Timestamp(R_Grass);
    g_GpuProfiler.RenderStatEnd(R_Grass);
    
#if 0

    // render each animated entity separately
    for (const EntityID id : pEnttMgr->animationSys_.GetEnttsIds())
    {
        // if is visible we render it
        if (pEnttMgr->renderSys_.HasEntity(id))
            RenderSkinnedModel(pEnttMgr, id);
    }
    g_GpuProfiler.Timestamp(GTS_RenderScene_SkinnedModels);
#endif

  

    // render 3d decals
    g_GpuProfiler.RenderStatBegin(R_Decals);
    RenderDecals();
    g_GpuProfiler.Timestamp(R_Decals);
    g_GpuProfiler.RenderStatEnd(R_Decals);

    // render sky and clouds
    g_GpuProfiler.RenderStatBegin(R_Sky);
    RenderSkyDome();
    g_GpuProfiler.Timestamp(R_Sky);
    g_GpuProfiler.RenderStatEnd(R_Sky);

    g_GpuProfiler.RenderStatBegin(R_SkyPlane);
    RenderSkyClouds();
    g_GpuProfiler.Timestamp(R_SkyPlane);
    g_GpuProfiler.RenderStatEnd(R_SkyPlane);

    // render blended geometry (but not transparent)
    g_GpuProfiler.RenderStatBegin(R_Blended);
    RenderInstanceGroups(cache.blended, startInstanceLocation);
    g_GpuProfiler.Timestamp(R_Blended);
    g_GpuProfiler.RenderStatEnd(R_Blended);

    // render translucent geometry
    g_GpuProfiler.RenderStatBegin(R_Translucent);
    RenderInstanceGroups(cache.translucent, startInstanceLocation);
    g_GpuProfiler.Timestamp(R_Translucent);
    g_GpuProfiler.RenderStatEnd(R_Translucent);

    // render billboards and particles
    g_GpuProfiler.RenderStatBegin(R_Particles);
    RenderParticles(pEnttMgr);
    g_GpuProfiler.Timestamp(R_Particles);
    g_GpuProfiler.RenderStatEnd(R_Particles);

    if (bUsePostFxs)
    {
        // remove from the stack render targets which were used as transient for post effects
        pRender->PopRenderTargets();
    }
}

//---------------------------------------------------------
// Desc:  compute squared distances from camera to entities
// Out:   outSqrDistances - array for distance values
//---------------------------------------------------------
void CalcSqrDistCameraToEntts(
    const Vec3& camPos,
    const cvector<EntityID>& entts,
    cvector<float>& outSqrDistances)
{
    assert(entts.size() > 0);
    assert(s_pEnttMgr);

    // gather positions in world of each input entity
    s_pEnttMgr->transformSys_.GetPositions(entts.data(), entts.size(), s_Positions);
    assert(entts.size() == s_Positions.size());

    // calc squared distances
    outSqrDistances.resize(entts.size(), FLT_MAX);

    for (index i = 0; const DirectX::XMFLOAT3& p : s_Positions)
    {
        outSqrDistances[i++] = (SQR(p.x-camPos.x) + SQR(p.y-camPos.y) + SQR(p.z-camPos.z));
    }
}

//----------------------------------------------------------------------------------
// Desc:  execute LODs "switching" here, we have 3 possible variants:
//        1. model is too close so don't use any of its LOD
//        2. see both model and its LOD1 (for smooth switching, prevent popping)
//        3. see only model's some LOD, and remove model by itself from render list
//----------------------------------------------------------------------------------
void LodsSwitch(
    cvector<EntityID>& enttsIds,
    cvector<ModelID>& modelsIds,
    cvector<float>& sqrDistances)
{
    const vsize numItems = enttsIds.size();

    if (numItems == 0)
        return;

    assert(numItems == modelsIds.size());
    assert(numItems == sqrDistances.size());

#if PRINT_DBG_DATA
    PrintEnttModelData(enttsIds, numEntts, s_ModelsIds, "BEFORE SORTING BY LODS");
#endif

    cvector<EntityID> enttsIdsTmp;
    cvector<ModelID>  modelsIdsTmp;
    cvector<float>    enttsSqrDistTmp;

    enttsIdsTmp.reserve(numItems + 100);
    modelsIdsTmp.reserve(numItems + 100);
    enttsSqrDistTmp.reserve(numItems + 100);

    // reset flags to define if we need to render
    // entity using model with lower detail level (higher LOD)
    s_IsLod.clear();


    ModelID modelId = -1;
    Model*  pModel = nullptr;
    constexpr uint16 lodSwitchRange = 15;

    ModelID lod1 = 0;
    ModelID lod2 = 0;
    uint16  lod1Dist = 0;
    uint16  lod2SqrDist = 0;
    float   sqrDistLodAppear = 0;
    float   sqrDistModelRemove = 0;
    bool    bModelHasLods = false;

    // for each entity: check if we need to switch models lods
    for (index i = 0; i < numItems; ++i)
    {
        // if need to switch model
        if (modelId != modelsIds[i])
        {
            modelId = modelsIds[i];
            pModel  = &g_ModelMgr.GetModelById(modelId);
            bModelHasLods = pModel->HasLods();

            // precompute some values for LODs
            if (bModelHasLods)
            {
                lod1 = pModel->GetLod(LOD_1);
                lod2 = pModel->GetLod(LOD_2);

                lod1Dist    = pModel->GetLodDistance(LOD_1);
                lod2SqrDist = SQR(pModel->GetLodDistance(LOD_2));

                sqrDistLodAppear   = (float)SQR(lod1Dist - lodSwitchRange);
                sqrDistModelRemove = (float)SQR(lod1Dist + lodSwitchRange);
            }
        }

        if (!bModelHasLods)
        {
            enttsIdsTmp.push_back(enttsIds[i]);
            modelsIdsTmp.push_back(modelsIds[i]);
            enttsSqrDistTmp.push_back(sqrDistances[i]);
            s_IsLod.push_back(false);
            continue;
        }
    

        // sqr distance to entity
        const float sqrDist = sqrDistances[i];

        //
        // SEE ONLY ORIGINAL GEOMETRY:
        // 
        // if currently don't need to use any LOD
        if (sqrDist < sqrDistLodAppear)
        {
            enttsIdsTmp.push_back(enttsIds[i]);
            modelsIdsTmp.push_back(modelsIds[i]);
            enttsSqrDistTmp.push_back(sqrDistances[i]);
            s_IsLod.push_back(false);
            continue;
        }
            

        // store original LOD only if it is closer than it's removing distance
        if (sqrDist < sqrDistModelRemove)
        {
            enttsIdsTmp.push_back(enttsIds[i]);
            modelsIdsTmp.push_back(modelsIds[i]);
            enttsSqrDistTmp.push_back(sqrDistances[i]);
            s_IsLod.push_back(false);
        }

        // if we need to use LOD2...
        if (lod2 && (sqrDist > lod2SqrDist))
        {
            enttsIdsTmp.push_back(enttsIds[i]);
            modelsIdsTmp.push_back(lod2);
            enttsSqrDistTmp.push_back(sqrDistances[i]);
            s_IsLod.push_back(true);
        }

        // use LOD1...
        else
        {
            enttsIdsTmp.push_back(enttsIds[i]);
            modelsIdsTmp.push_back(lod1);
            enttsSqrDistTmp.push_back(sqrDistances[i]);
            s_IsLod.push_back(true);
        }
    }

    enttsIds     = enttsIdsTmp;
    modelsIds    = modelsIdsTmp;
    sqrDistances = enttsSqrDistTmp;


#if PRINT_DBG_DATA
    PrintEnttModelData(enttsIds, numEntts, s_ModelsIds, "AFTER SORTING BY LODS");
#endif
}

//---------------------------------------------------------
// Desc:  prepare common data (only ids: entity, material, mesh, model)
//        for our render items (each separate instance of geometry)
// Ret:   number of render items
//---------------------------------------------------------
static vsize PrepareCommonIds(const cvector<EntityID>& enttsIds, cvector<EntityData>& outData)
{
    const cvector<float>& sqrDistances = s_SqrDistances;

    assert(!enttsIds.empty());
    assert(enttsIds.size() == sqrDistances.size());

    Model*  pModel = nullptr;
    ModelID modelId = -1;
    vsize   instanceIdx = 0;
    ECS::MaterialSystem& matSys = s_pEnttMgr->materialSys_;

    outData.clear();

    // get materials ids for each subset of each input entity
    //assert(0 && "next line: do I really need it?");
    //matSys.GetDataByEnttsIds(enttsIds.data(), enttsIds.size(), s_MaterialsDataPerEntt);
    
    for (int i = 0; i < enttsIds.size(); ++i)
    {
        // is this entity a LOD (lod1, lod2, etc.) ?
        if (s_IsLod[i])
        {
            if (modelId != s_ModelsIds[i])
            {
                modelId = s_ModelsIds[i];
                pModel = &g_ModelMgr.GetModelById(modelId);
            }

            outData.push_back(EntityData());
            EntityData& data = outData.back();

            data.enttId     = enttsIds[i];
            data.matId      = pModel->GetSubsets()[0].materialId;   // for LOD we have another material
            data.subsetId   = 0;                                    // LOD is supposed to have only one mesh (so its idx == 0)
            data.modelId    = modelId;
            data.distSqr    = sqrDistances[i];

            instanceIdx++;
            continue;
        }


        // this entity is a usual geometry (not a LOD)
        const ECS::MaterialData& matData = matSys.GetDataByEnttId(enttsIds[i]);

        for (int matIdx = 0; const MaterialID matId : matData.materialsIds)
        {
            outData.push_back(EntityData());
            EntityData& data = outData.back();

            data.enttId     = enttsIds[i];
            data.matId      = matId;
            data.subsetId   = matIdx;
            data.modelId    = s_ModelsIds[i];
            data.distSqr    = sqrDistances[i];

            matIdx++;
            instanceIdx++;
        }
    }

    return instanceIdx;
}

//---------------------------------------------------------
// sort input render items by distance (between item and camera)
// according to input type of sorting
//---------------------------------------------------------
void SortByDistance(const eDistanceSortType sortType, cvector<EntityData>& data)
{
    EntityData* arr      = data.data();
    const vsize numElems = data.size();

    // we have nothing to sort in this case
    if (numElems < 2)
        return;

    assert(arr);

    //
    // sort from near to far, used for masked/opaque geometry
    //
    if (sortType == DIST_NEAR_TO_FAR)
    {
        std::qsort(arr, numElems, sizeof(EntityData), CmpNearToFar);

        // check if we didn't fuck up
        assert(arr[0].distSqr <= arr[1].distSqr);

        assert(0 && "FIXME: it brokes grouping by materials so we will get no instancing/batching");
    }

    //
    // sort from far to near, used for blended/translucent geometry
    //
    else if (sortType == DIST_FAR_TO_NEAR)
    {
        std::qsort(arr, numElems, sizeof(EntityData), CmpFarToNear);

        // check if we didn't fuck up
        assert(arr[0].distSqr >= arr[1].distSqr);
    }

    else
    {
        LogFatal(LOG, "unknown sorting 8type for sorting by distance from camera (type: %d)", (int)sortType);
    }
}


//---------------------------------------------------------
// Desc:  group entities by geometry type (masked, opaque, blended, etc.)
//---------------------------------------------------------
static void GroupEnttsByGeomTypes(const cvector<EntityData>& data)
{
    assert(data.size() > 0);

    MaterialID                      matId = INVALID_MAT_ID;
    const Material*                  pMat = &g_MaterialMgr.GetMatById(matId);
    const Render::RenderStates& rndStates = Render::g_Render.GetRenderStates();

    s_GeomGroups[GEOM_MASKED].clear();
    s_GeomGroups[GEOM_OPAQUE].clear();
    s_GeomGroups[GEOM_BLEND].clear();
    s_GeomGroups[GEOM_TRANSLUCENT].clear();

    for (index i = 0; i < data.size(); ++i)
    {
        // if current material differs from the previous one we get another material
        if (data[i].matId != matId)
        {
            pMat = &g_MaterialMgr.GetMatById(data[i].matId);
            matId = data[i].matId;
        }

        //
        // define to which rendering group does this instance belongs to:
        //
        bool isBlended = false;
        bool isTranslucent = false;

        rndStates.IsBlendEnabled(pMat->bsId, isTranslucent, isBlended);

        //
        // push into a proper geometry group
        //
        if (isTranslucent)
            s_GeomGroups[GEOM_TRANSLUCENT].push_back(data[i]);

        else if (isBlended)
           s_GeomGroups[GEOM_BLEND].push_back(data[i]);

        else if (pMat->HasAlphaClip())
            s_GeomGroups[GEOM_MASKED].push_back(data[i]);

        else
            s_GeomGroups[GEOM_OPAQUE].push_back(data[i]);
    }
}

//----------------------------------------------------------------------------------
// Desc:  prepare instances buffer and instances batches
// Args:  - instanceMatIdx: index of material/color data in the materials
//                          common instanced buffer 
//        - renderGroup:    a container for ids of particular rendering group
//                          (masked, opaque, blended, etc.)
//        - instancesBuf:   buffer for instances data
//        - instaceBatches: output container for instance batches
//----------------------------------------------------------------------------------
void PrepareInstances(
    int& instanceMatIdx,
    const cvector<EntityData>& renderGroup,
    Render::InstancesBuf& instancesBuf,
    cvector<Render::InstanceBatch>& instanceBatches)
{
    MaterialID matId                  = -1;
    ModelID    modelId                = INVALID_MODEL_ID;
    SubmeshID  subsetId               = -1;
    Material*  pMat                   = nullptr;
    Render::InstanceBatch* pInstances = nullptr;

    for (const EntityData& data : renderGroup)
    {
        // if current material differs from the previous one we get another material
        // if model OR submesh was changed to another one
        const bool sameMaterial = data.matId == matId;
        const bool sameModel    = data.modelId == modelId;
        const bool sameMesh     = data.subsetId == subsetId;

        if (!sameMaterial || !sameModel || !sameMesh)
        {
            if (!sameMaterial)
            {
                matId = data.matId;
                pMat = &g_MaterialMgr.GetMatById(matId);
            }

            // add new empty instance batch and setup it
            instanceBatches.push_back(Render::InstanceBatch());

            pInstances               = &instanceBatches.back();
            pInstances->shaderId     = pMat->shaderId;
            pInstances->modelId      = data.modelId;
            pInstances->subsetId     = data.subsetId;
            pInstances->numInstances = 1;
            pInstances->rsId         = pMat->rsId;      // raster state id
            pInstances->bsId         = pMat->bsId;      // blend state id
            pInstances->dssId        = pMat->dssId;     // depth-stencil state id

            modelId                  = data.modelId;
            subsetId                 = data.subsetId;

            // get textures for the current instance batch
            g_TextureMgr.GetTexSRVs(pMat->texIds, NUM_TEX_TYPES, pInstances->textures);
        }

        // we have the same material/model/submesh (but another instance of another entt)
        else
        {
            pInstances->numInstances++;
        }


        // push material colors of this instance into the instances buffer
        instancesBuf.materials[instanceMatIdx] =
        {
            DirectX::XMFLOAT4(&pMat->ambient.x),
            DirectX::XMFLOAT4(&pMat->diffuse.x),
            DirectX::XMFLOAT4(&pMat->specular.x),
            DirectX::XMFLOAT4(&pMat->reflect.x),
        };

        ++instanceMatIdx;
    }
}

//---------------------------------------------------------
// Desc:   prepare VB/IB data for each input instance batch
//---------------------------------------------------------
void PrepareBuffers(cvector<Render::InstanceBatch>& instanceBatches)
{
    if (instanceBatches.empty())
        return;

    ModelID modelId = INVALID_MODEL_ID;
    Model*  pModel  = &g_ModelMgr.GetModelById(modelId);

    // prepare geometry data for each instance batch
    for (Render::InstanceBatch& batch : instanceBatches)
    {
        // if we switched to another model
        if (batch.modelId != modelId)
        {
            modelId = batch.modelId;
            pModel = &g_ModelMgr.GetModelById(modelId);
        }

        assert(pModel != nullptr);

        const MeshGeometry& meshes = pModel->GetMeshes();
        const Subset&       subset = meshes.subsets_[batch.subsetId];

        batch.primTopology = pModel->GetPrimTopology();

        // vertex/index buffers data
        batch.vertexStride = meshes.vb_.GetStride();
        batch.pVB          = meshes.vb_.Get();
        batch.pIB          = meshes.ib_.Get();

        // subset metadata
        batch.subset.vertexStart = subset.vertexStart;
        batch.subset.vertexCount = subset.vertexCount;
        batch.subset.indexStart  = subset.indexStart;
        batch.subset.indexCount  = subset.indexCount;
    }
}


//==================================================================================
// RENDERING FUNCTIONS
//==================================================================================

//---------------------------------------------------------
// find texture resource views by textures ids and bind them
//---------------------------------------------------------
inline void BindMaterialTextures(const Material& mat)
{
    ID3D11ShaderResourceView* texViews[NUM_TEX_TYPES]{ nullptr };
    g_TextureMgr.GetTexSRVs(mat.texIds, NUM_TEX_TYPES, texViews);
    Render::g_Render.SetTexturesPS(Render::TEX_START_SLOT, NUM_TEX_TYPES, texViews);
}

//---------------------------------------------------------
// setup render states by input material: rasterizer, blending, depth-stencil states
//---------------------------------------------------------
inline void BindMaterialRenderStates(const Material& mat)
{
    Render::g_Render.SetRenderStates(mat.rsId, mat.bsId, mat.dssId);
}

//---------------------------------------------------------
// Desc:   render currently selected player's weapon
//---------------------------------------------------------
void ColorPass::RenderPlayerWeapon(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);
    RenderSkinnedModel(pEnttMgr, pEnttMgr->playerSys_.GetActiveWeaponId());
}

//---------------------------------------------------------
// Desc:  render animated entity by input ID (using GPU vertex skinning)
//---------------------------------------------------------
void ColorPass::RenderSkinnedModel(ECS::EntityMgr* pEnttMgr, const EntityID enttId)
{
    assert(pEnttMgr);

    if (enttId == 0)
        return;

    Render::CRender*      pRender       = &Render::g_Render;
    ECS::TransformSystem& transformSys  = pEnttMgr->transformSys_;
    const char*           enttName      = pEnttMgr->nameSys_.GetNameById(enttId);

    if (!pEnttMgr->animationSys_.HasAnimation(enttId))
    {
        LogErr(LOG, "you try to render entity (id: %" PRIu32 ", name: %s) as skinned (animated) but there is no skeleton/animation for it", enttId, enttName);
        return;
    }

    // prepare model's instance
    const ModelID      modelId = pEnttMgr->modelSys_.GetModelIdRelatedToEntt(enttId);
    const Model&         model = g_ModelMgr.GetModelById(modelId);
    const MeshGeometry& meshes = model.GetMeshes();
    

    //---------------------------------

    // get animation data for current entity
    SkeletonID skeletonId = 0;
    AnimationID animationId = 0;
    float timePos = 0;
    pEnttMgr->animationSys_.GetData(enttId, skeletonId, animationId, timePos);

    // update bone transformations for this frame
    cvector<DirectX::XMMATRIX> boneTransforms;
    boneTransforms.resize(MAX_NUM_BONES_PER_CHARACTER);
    AnimSkeleton& skeleton = g_AnimationMgr.GetSkeleton(skeletonId);

    skeleton.GetFinalTransforms(animationId, timePos, boneTransforms);

    //---------------------------------

    const DirectX::XMMATRIX W = XMMatrixTranspose(transformSys.GetWorld(enttId));

    // update constant buffers
    pRender->UpdateCbBoneTransforms(boneTransforms);
    pRender->UpdateCbWorldInvTranspose(Math::InverseTranspose(W));
    pRender->UpdateCbWorld(W);

    // bind a shader, prepare AI for rendering
    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pRender->BindIB(meshes.ib_.Get(), DXGI_FORMAT_R32_UINT);

    ID3D11Buffer*   vbs[2] = { meshes.vb_.Get(),       skeleton.GetBonesVB() };
    const UINT  strides[2] = { meshes.vb_.GetStride(), skeleton.GetVertexStride() };
    const UINT  offsets[2] = { 0, 0 };

    pRender->BindVBs(0, 2, vbs, strides, offsets);

    //---------------------------------

    // render each mesh of the model separately so we will receive a complete image
    for (int i = 0; i < model.GetNumSubsets(); ++i)
    {
        // bind material and update a const buffer with colors
        const Subset& mesh  = meshes.subsets_[i];
        const Material& mat = g_MaterialMgr.GetMatById(mesh.materialId);

        pRender->BindShaderById(mat.shaderId);
        pRender->UpdateCbMaterialColors(mat.ambient, mat.diffuse, mat.specular, mat.reflect);

        BindMaterialTextures(mat);
        BindMaterialRenderStates(mat);


        pRender->DrawIndexed(mesh.indexCount, mesh.indexStart, mesh.vertexStart);
    }
}

//---------------------------------------------------------
// bind VB/IB for a grass model by id
//---------------------------------------------------------
void BindModelGrassFieldChannel(
    ModelID& modelId,
    Render::CRender* pRender,
    const GrassField& field,
    const int channel,
    UINT& indexCount)
{
    assert(pRender);

    modelId = field.grassModelId[channel];
    Model& grass = g_ModelMgr.GetModelById(modelId);

    const VertexBuffer<Vertex3D>* pVB = &grass.GetVB();
    const IndexBuffer<UINT>*      pIB = &grass.GetIB();

    // bind VB/IB and instanced buf
    ID3D11Buffer* const vbs[2] = { pVB->Get(), field.pInstancedBuf };
    const UINT      strides[2] = { pVB->GetStride(), sizeof(GrassInstance) };
    const UINT      offsets[2] = { 0, 0 };

    pRender->BindVBs(0, 2, vbs, strides, offsets);
    pRender->BindIB(pIB->Get(), DXGI_FORMAT_R32_UINT);

    indexCount = pIB->GetIndexCount();
}

//---------------------------------------------------------
// Desc:  render grass instances for a grass field by input index
//---------------------------------------------------------
void RenderGrassField(const index fieldIdx)
{
    assert(fieldIdx < g_GrassMgr.GetNumGrassFields());

    Render::CRender& render = Render::g_Render;
    ModelID currGrassModelId = INVALID_MODEL_ID;
    UINT    startInstanceLocation = 0;
    UINT    indexCount = 0;

    const GrassField& field = g_GrassMgr.GetGrassField(fieldIdx);

    // bind a material for the whole field
    const Material& mat = g_MaterialMgr.GetMatById(field.matId);

    render.BindShaderById(mat.shaderId);
    render.UpdateCbMaterialColors(mat.ambient, mat.diffuse, mat.specular, mat.reflect);

    BindMaterialTextures(mat);
    BindMaterialRenderStates(mat);
    
    // set how many billboard images we have horizontally and vertically for this field
    render.SetGrassTexRowsCols(field.texSlots, field.texRows);


    // render each channel of the grass field
    for (int ch = 0; ch < field.numChannels; ++ch)
    {
        // if we need to change geometry (grass model) for this channel
        if (currGrassModelId != field.grassModelId[ch])
        {
            BindModelGrassFieldChannel(currGrassModelId, &render, field, ch, indexCount);
        }

        // draw geometry
        render.DrawIndexedInstanced(
            indexCount,
            field.instancesBufCounts[ch],       // number of instances
            0, 0,                               // index and vertex start
            startInstanceLocation);             

        startInstanceLocation += field.instancesBufCounts[ch];
    }
}

//---------------------------------------------------------
// Desc:  just render grass planes
//---------------------------------------------------------
void ColorPass::RenderGrass()
{
    Render::g_Render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    for (const VisibleGrassField& visField : g_GrassMgr.GetVisibleFields())
        RenderGrassField(visField.fieldIdx);
}

//---------------------------------------------------------
// Desc:   render all the instances from the input array
// Args:   - batches:               array of instance batches
//                                  (one batch can represent many instances)
//         - startInstanceLocation: where start to get data in instances buffer
//                                  for currently rendered instances
//---------------------------------------------------------
void ColorPass::RenderInstanceGroups(
    const cvector<Render::InstanceBatch>& batches,
    UINT& startInstanceLocation)
{
    Render::CRender* pRender = &Render::g_Render;

    // render each batch of instances
    for (const Render::InstanceBatch& batch : batches)
    {
        pRender->SetRenderStates(batch.rsId, batch.bsId, batch.dssId);
        pRender->SetTexturesPS(Render::TEX_START_SLOT, NUM_TEX_TYPES, batch.textures);

        pRender->SetPrimTopology(batch.primTopology);
        pRender->BindShaderById(batch.shaderId);

        pRender->RenderInstances(batch, startInstanceLocation);

        // stride idx in the instances buffer and accumulate render statistic
        startInstanceLocation  += (UINT)batch.numInstances;
    }
}

//---------------------------------------------------------
// Desc:  render each terrain's patch (sector) by its index
//---------------------------------------------------------
void RenderTerrainPatches(Render::CRender* pRender, const cvector<int>& patchesIdxs)
{
    assert(pRender);

    Terrain& terrain                 = g_ModelMgr.GetTerrain();
    const TerrainLodMgr& lodMgr      = terrain.GetLodMgr();
    const int terrainLen             = terrain.GetTerrainLength();
    const int numPatchesPerSide      = terrain.GetNumPatchesPerSide();
    const float invNumPatchesPerSide = 1.0f / numPatchesPerSide;
    const int patchSize              = lodMgr.GetPatchSize();

    for (const int idx : patchesIdxs)
    {
        const TerrainLodMgr::PatchLod& plod = lodMgr.GetPatchLodInfo(idx);

        UINT baseIndex = 0;
        UINT indexCount = 0;
        terrain.GetLodInfoByPatch(plod, baseIndex, indexCount);

        const int patchZ = (int)(idx * invNumPatchesPerSide);  // const int patchZ = idx / numPatchesPerSide;
        const int patchX = idx & (numPatchesPerSide - 1);      // const int patchX = idx % numPatchesPerSide;
        const int z      = patchZ * (patchSize - 1);
        const int x      = patchX * (patchSize - 1);

        const UINT baseVertex = (UINT)(z * terrainLen + x);

        // draw a patch
        pRender->DrawIndexed(indexCount, baseIndex, baseVertex);
    }
}

//---------------------------------------------------------
// Desc:  render the terrain onto the screen
//---------------------------------------------------------
void ColorPass::RenderTerrain()
{
    Render::CRender* pRender = &Render::g_Render;
    const Terrain&   terrain = g_ModelMgr.GetTerrain();
    const Material&      mat = g_MaterialMgr.GetMatById(terrain.materialID_);

    //
    // bind terrain's material
    //
    ID3D11ShaderResourceView* texViews[NUM_TEX_TYPES]{ nullptr };
    g_TextureMgr.GetTexSRVs(mat.texIds, NUM_TEX_TYPES, texViews);

    // bind textures to VS as well (because we need to sample terrain's splat map in some vertex shaders)
    pRender->SetTexturesVS(Render::TEX_START_SLOT, NUM_TEX_TYPES, texViews);
    pRender->SetTexturesPS(Render::TEX_START_SLOT, NUM_TEX_TYPES, texViews);

    pRender->SetRenderStates(mat.rsId, mat.bsId, mat.dssId);
    pRender->UpdateCbMaterialColors(mat.ambient, mat.diffuse, mat.specular, mat.reflect);
    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // bind buffers
    pRender->BindVB(terrain.GetVbAddr(), terrain.GetVertexStride(), 0);
    pRender->BindIB(terrain.GetIB(), DXGI_FORMAT_R32_UINT);

    // indices to terrain patches split by detailization
    const cvector<int>& highLOD = terrain.GetHighDetailedPatches();
    const cvector<int>& midLOD  = terrain.GetMidDetailedPatches();
    const cvector<int>& lowLOD  = terrain.GetLowDetailedPatches();

    //
    // render with different geometry detalization and lighting complexity
    //
    pRender->BindShaderByName("TerrainShader");
    RenderTerrainPatches(pRender, highLOD);

    pRender->BindShaderByName("TerrainMidLodShader");
    RenderTerrainPatches(pRender, midLOD);

    pRender->BindShaderByName("TerrainLowLodShader");
    RenderTerrainPatches(pRender, lowLOD);
}

//---------------------------------------------------------
// Desc:  render all the 3d decals from the decals rendering list
//---------------------------------------------------------
void ColorPass::RenderDecals()
{
    Render::CRender& render = Render::g_Render;

    const uint32 numDecals = g_ModelMgr.GetNumDecals();

    if (numDecals == 0)
        return;

    render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // bind material
    const Material& mat = g_MaterialMgr.GetMatByName("wallmark");
    
    BindMaterialTextures(mat);
    BindMaterialRenderStates(mat);
    render.BindShaderById(mat.shaderId);
    render.UpdateCbMaterialColors(mat.ambient, mat.diffuse, mat.specular, mat.reflect);

    // update params which we will use to generate a 2D sprite (in geometry shader)
    const VertexBuffer<VertexDecal3D>& vb = g_ModelMgr.GetDecalsVB();
    const IndexBuffer<uint16>&         ib = g_ModelMgr.GetDecalsIB();

    render.BindVB(vb.GetAddrOf(), vb.GetStride(), 0);
    render.BindIB(ib.Get(), DXGI_FORMAT_R16_UINT);

    const UINT indexCount = ib.GetIndexCount();

    // render each decal
    for (uint32 i = 0; i < numDecals; ++i)
        render.DrawIndexed(indexCount, 0, i * NUM_VERTS_PER_DECAL);
}

//---------------------------------------------------------
// Desc:  render sky shape (skybox, skysphere, skydome) onto the screen
//---------------------------------------------------------
void ColorPass::RenderSkyDome()
{
    Render::CRender* pRender = &Render::g_Render;

    const SkyModel& sky = g_ModelMgr.GetSky();

    // bind sky material
    const Material& mat = g_MaterialMgr.GetMatById(sky.GetMaterialId());
    pRender->BindShaderById(mat.shaderId);
    pRender->SetRenderStates(mat.rsId, mat.bsId, mat.dssId);

    // setup input assembler (IA)
    pRender->BindVB(sky.GetVB().GetAddrOf(), sky.GetVertexStride(), 0);
    pRender->BindIB(sky.GetIB().Get(), DXGI_FORMAT_R16_UINT);
    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // draw the sky
    pRender->DrawIndexed(sky.GetNumIndices(), 0, 0);
}

//---------------------------------------------------------
// Desc:  render sky clouds onto the screen
//---------------------------------------------------------
void ColorPass::RenderSkyClouds()
{
    Render::CRender* pRender = &Render::g_Render;
    const SkyPlane& skyPlane = g_ModelMgr.GetSkyPlane();

    const VertexBuffer<VertexPosTex>& vb = skyPlane.GetVB();
    const IndexBuffer<uint16>&        ib = skyPlane.GetIB();

    // bind buffers
    pRender->BindVB(vb.GetAddrOf(), vb.GetStride(), 0);
    pRender->BindIB(ib.Get(), DXGI_FORMAT_R16_UINT);

    // bind material
    Material& mat = g_MaterialMgr.GetMatById(skyPlane.GetMaterialId());
    pRender->BindShaderById(mat.shaderId);
    pRender->SetRenderStates(mat.rsId, mat.bsId, mat.dssId);
    BindMaterialTextures(mat);

    // render
    pRender->DrawIndexed(skyPlane.GetNumIndices(), 0, 0);
}

//---------------------------------------------------------
// Desc:   render particles onto the screen
//---------------------------------------------------------
void ColorPass::RenderParticles(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    Render::CRender*                pRender       = &Render::g_Render;
    ECS::ParticleSystem&            particleSys   = pEnttMgr->particleSys_;
    const ECS::ParticlesRenderData& particlesData = particleSys.GetParticlesToRender();
    const int                       numParticles  = (int)particlesData.particles.size();

    if (numParticles == 0)
        return;

    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    // for particles we bind only vertex buffer
    const VertexBuffer<BillboardSprite>& vb = g_ModelMgr.GetBillboardsBuffer();
    pRender->BindVB(vb.GetAddrOf(), vb.GetStride(), 0);

    // go through particles emitters and render its particles
    for (index i = 0; i < particlesData.materialIds.size(); ++i)
    {
        const Material& mat = g_MaterialMgr.GetMatById(particlesData.materialIds[i]);
        BindMaterialRenderStates(mat);
        BindMaterialTextures(mat);

        pRender->BindShaderById(mat.shaderId);
        pRender->Draw(particlesData.numInstances[i], particlesData.baseInstance[i]);

        //numDrawnParticles += particlesData.numInstances[i];
    }
}

} // namespace
