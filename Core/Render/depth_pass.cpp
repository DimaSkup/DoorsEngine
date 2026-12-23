#include <CoreCommon/pch.h>
#include "depth_pass.h"
#include <Render/CRender.h>
#include "../Model/model_mgr.h"
#include "../Mesh/material_mgr.h"
#include "transient_render_data.h"

namespace Core
{

//---------------------------------------------------------
// internal aliases
//---------------------------------------------------------
using RenderCache = Render::RenderCacheDepth;


//*****************************************************************************
//                            PUBLIC METHODS
//*****************************************************************************

//---------------------------------------------------------
// Desc:  gather all the data necessary for rendering static models
//---------------------------------------------------------
void DepthPass::PrepareStatic(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache,
    DirectX::XMMATRIX& viewProj)
{
    PrepareStaticHelper(entts, pEnttMgr, cache, viewProj);
}

//---------------------------------------------------------
// Desc:  gather all the data necessary for rendering dynamic (animated) models
//---------------------------------------------------------
void DepthPass::PrepareDynamic(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache)
{
    PrepareDynamicHelper(entts, pEnttMgr, cache);
}

//---------------------------------------------------------
// depth prepass: render the scene to a screen-size normal/depth texture map,
// where RGB stores the view space normal and the alpha channel stores the view
// space depth (z-coordinate);
// 1. normal/depth texture is used for SSAO
// 2. precomputed depth is used for early Z-test
//---------------------------------------------------------
void DepthPass::Render()
{
    RenderHelper();
}


//*****************************************************************************
//                             PRIVATE HELPERS
//*****************************************************************************

//-----------------------------------------------------------------------------
// Desc:  prepare common data (only ids: entity, material, mesh, model)
//        for our render items (each separate instance of geometry);
//        AND group entities by geometry types (only masked + opaque);
// Ret:   number of render items
//-----------------------------------------------------------------------------
static vsize PrepareIdsAndGroupByGeomTypes(
    ECS::EntityMgr* pEnttMgr,
    const cvector<EntityID>& enttsIds,
    cvector<EntityData>& outData)
{
    assert(pEnttMgr);
    assert(!enttsIds.empty());

    vsize                  numInstances = 0;
    MaterialID                    matId = INVALID_MAT_ID;
    const Material*                pMat = &g_MaterialMgr.GetMatById(matId);
    const Render::RenderStates& rStates = Render::g_Render.GetRenderStates();

    outData.clear();
    s_GeomGroups[GEOM_MASKED].clear();
    s_GeomGroups[GEOM_OPAQUE].clear();

    pEnttMgr->materialSys_.GetDataByEnttsIds(enttsIds, s_MaterialsDataPerEntt);

    //
    // for each entity we create a new render item (instance) per each mesh
    // and push it into related geometry group (masked, opaque)
    //
    for (index i = 0; i < enttsIds.size(); ++i)
    {
        const cvector<MaterialID>& matsIds = s_MaterialsDataPerEntt[i].materialsIds;

        for (int matIdx = 0; matIdx < matsIds.size(); ++matIdx, ++numInstances)
        {
            // if current material differs
            if (matsIds[matIdx] != matId)
            {
                matId = matsIds[matIdx];
                pMat = &g_MaterialMgr.GetMatById(matId);
            }

            // DISCARD any blended entities
            if (rStates.IsBlendEnabled(pMat->bsId))
                continue;

            EntityData data;
            data.enttId   = enttsIds[i];
            data.matId    = matId;
            data.subsetId = matIdx;
            data.modelId  = s_ModelsIds[i];
            //data.distSqr  = s_SqrDistances[i];

            // define to which rendering group does this instance belongs to:
            // 1. masked / alpha clipping group
            if (pMat->HasAlphaClip())
                s_GeomGroups[GEOM_MASKED].push_back(data);

            // 2. opaque group
            else
                s_GeomGroups[GEOM_OPAQUE].push_back(data);
        }
    }

    return numInstances;
}

//-----------------------------------------------------------------------------
// Desc:  prepare instances batches (so we will be able to use instancing)
// Args:  - renderGroup:     a container of items related to particular rendering group
//                           (masked, opaque)
//        - instanceBatches: output container for instance batches
//-----------------------------------------------------------------------------
static void PrepareInstances(
    const cvector<EntityData>& renderGroup,
    cvector<Render::InstanceBatchDepth>& instanceBatches)
{
    MaterialID matId    = -1;
    ModelID    modelId  = INVALID_MODEL_ID;
    SubmeshID  subsetId = -1;
    Render::InstanceBatchDepth* pInstances = nullptr;

        for (const EntityData& renderItem : renderGroup)
    {
        // if current material differs from the previous one we get another material
        // if model OR submesh was changed to another one
        const bool sameMaterial = (renderItem.matId == matId);
        const bool sameModel    = (renderItem.modelId == modelId);
        const bool sameMesh     = (renderItem.subsetId == subsetId);

        if (!sameMaterial || !sameModel || !sameMesh)
        {
            if (!sameMaterial)
                matId = renderItem.matId;

            // add new empty instance batch and setup it
            instanceBatches.push_back(Render::InstanceBatchDepth());

            pInstances               = &instanceBatches.back();
            pInstances->numInstances = 1;
            pInstances->modelId      = renderItem.modelId;
            pInstances->subsetId     = renderItem.subsetId;
            modelId                  = renderItem.modelId;
            subsetId                 = renderItem.subsetId;
        }

        // we have the same material/model/submesh (but another instance of another entt)
        else
        {
            pInstances->numInstances++;
        }
    }
}

//---------------------------------------------------------
// Desc:  prepare VB/IB data for each input instance batch
//---------------------------------------------------------
static void PrepareBuffers(cvector<Render::InstanceBatchDepth>& instancesBatches)
{
    assert(!instancesBatches.empty());

    ModelID modelId = INVALID_MODEL_ID;
    Model* pModel = &g_ModelMgr.GetModelById(modelId);

    // prepare geometry data for each batch of instances
    for (Render::InstanceBatchDepth& batch : instancesBatches)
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

//---------------------------------------------------------
// Desc:  gather all the data necessary for rendering static models
//---------------------------------------------------------
void DepthPass::PrepareStaticHelper(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache,
    DirectX::XMMATRIX& viewProj)
{
    // if we have no entities
    if (entts.empty())
        return;

    assert(pEnttMgr);

    cache.Clear();

    //-------------------------------------------

    pEnttMgr->modelSys_.GetModelsIdsPerEntts(entts.data(), entts.size(), s_ModelsIds);

    const vsize numRenderItems = PrepareIdsAndGroupByGeomTypes(pEnttMgr, entts, s_Data);
    cache.worlds.resize(numRenderItems);

    //-------------------------------------------

    // sort entities by materials
    SortEnttsByMaterials(s_GeomGroups[GEOM_MASKED]);
    SortEnttsByMaterials(s_GeomGroups[GEOM_OPAQUE]);

    //------------------------------------------------

    PrepareInstances(s_GeomGroups[GEOM_MASKED], cache.masked);
    PrepareInstances(s_GeomGroups[GEOM_OPAQUE], cache.opaque);

    //------------------------------------------------

    // prepare vertex/index buffers data for each instance batch
    PrepareBuffers(cache.masked);
    PrepareBuffers(cache.opaque);

    //------------------------------------------------

      // gather entts ids from each render group into a single array
    s_EnttsIds.resize(numRenderItems);
    int instanceIdx = 0;

    for (const EntityData& data : s_GeomGroups[GEOM_MASKED])
        s_EnttsIds[instanceIdx++] = data.enttId;

    for (const EntityData& data : s_GeomGroups[GEOM_OPAQUE])
        s_EnttsIds[instanceIdx++] = data.enttId;

    // prepare world-view-proj matrix for each instance
    pEnttMgr->transformSys_.GetWorlds(
        s_EnttsIds.data(),
        s_EnttsIds.size(),
        cache.worlds);

    //for (DirectX::XMMATRIX& m : cache.worlds)
    //    m *= viewProj;
}

//---------------------------------------------------------
// Desc:  gather all the data necessary for rendering dynamic (animated) models
//---------------------------------------------------------
void DepthPass::PrepareDynamicHelper(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache)
{
    assert(pEnttMgr);

    if (entts.empty())
        return;
}

//---------------------------------------------------------
// render masked instances (alpha tested: trees, bushes, wireframe gates, etc.)
//---------------------------------------------------------
void RenderInstancesMasked(
    const cvector<Render::InstanceBatchDepth>& instanceBatches,
    UINT& startInstanceLocation)
{
    Render::CRender& render = Render::g_Render;

    // for masked geometry we will use pixel shader for alpha tests
    render.BindShaderByName("DepthPrepassMaskedInstances");

    for (const Render::InstanceBatchDepth& batch : instanceBatches)
    {
        render.SetTexturesPS(Render::TEX_SLOT_DIFFUSE, 1, &batch.pDiffuseTex);

        render.RenderInstances(
            batch.pVB,
            batch.pIB,
            batch.vertexStride,
            DXGI_FORMAT_R32_UINT,       // index buffer format
            batch.subset.indexCount,
            batch.numInstances,
            batch.subset.indexStart,
            batch.subset.vertexStart,
            startInstanceLocation);

        // stride idx in the instances buffer
        startInstanceLocation += (UINT)batch.numInstances;
    }
}

//---------------------------------------------------------
// render opaque instances (no blending, no alpha testing)
//---------------------------------------------------------
void RenderInstancesOpaque(
    const cvector<Render::InstanceBatchDepth>& instanceBatches,
    UINT& startInstanceLocation)
{
    Render::CRender& render = Render::g_Render;

    // use this specific binding method so no pixel shader will be bound
    render.BindShaderByNameDepthPrepass("DepthPrepassOpaqueInstances");

    for (const Render::InstanceBatchDepth& batch : instanceBatches)
    {
        render.RenderInstances(
            batch.pVB,
            batch.pIB,
            batch.vertexStride,
            DXGI_FORMAT_R32_UINT,       // index buffer format
            batch.subset.indexCount,
            batch.numInstances,
            batch.subset.indexStart,
            batch.subset.vertexStart,
            startInstanceLocation);

        // stride idx in the instances buffer
        startInstanceLocation += (UINT)batch.numInstances;
    }
}

//---------------------------------------------------------
// depth-only writing for terrain's geometry
//---------------------------------------------------------
void RenderTerrain()
{
    Render::CRender& render = Render::g_Render;

    // prepare the terrain instance
    Terrain& terrain = g_ModelMgr.GetTerrain();

    // prepare IA stage and shaders
    render.BindShaderByNameDepthPrepass("DepthPrepassTerrain");
    render.BindVB(terrain.GetVbAddr(), terrain.GetVertexStride(), 0);
    render.BindIB(terrain.GetIB(), DXGI_FORMAT_R32_UINT);

    const TerrainLodMgr& lodMgr      = terrain.GetLodMgr();
    const int terrainLen             = terrain.GetTerrainLength();
    const int numPatchesPerSide      = terrain.GetNumPatchesPerSide();
    const float invNumPatchesPerSide = 1.0f / numPatchesPerSide;
    const int patchSize              = lodMgr.GetPatchSize();

    // render each visible patch (sector) of the terrain
    for (const int idx : terrain.GetAllVisiblePatches())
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
        render.DrawIndexed(indexCount, baseIndex, baseVertex);
    }
}


//---------------------------------------------------------
// a helper for depth-only rendering
//---------------------------------------------------------
void DepthPass::RenderHelper()
{
    UINT startInstanceLocation = 0;
    Render::CRender&    render = Render::g_Render;
    Render::D3DClass&      d3d = render.GetD3D();
    const RenderCache&   cache = render.renderCacheDepthPass_;

    // only depth writing
    render.PushRenderTargets(0, nullptr, d3d.pDepthStencilView_);
    render.ClearDepthStencilView(D3D11_CLEAR_DEPTH, 1.0f, 0);
    render.ResetRenderStates();
    render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // render geometry
    RenderInstancesMasked(cache.masked, startInstanceLocation);
    RenderInstancesOpaque(cache.opaque, startInstanceLocation);
    RenderTerrain();

    // bind back a swap chain's RTV
    render.PopRenderTargets();
}


} // namespace
