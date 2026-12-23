/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: shadow_pass.cpp
    Desc:     implementation of functional for the ShadowPass class

    Created:  15.05.2026 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "shadow_pass.h"
#include "transient_render_data.h"
#include "../Model/model_mgr.h"
#include "../Model/animation_mgr.h"
#include "../Mesh/material_mgr.h"
#include <Render/CRender.h>


namespace Core
{

// internal aliases
using RenderCache = Render::RenderCacheDepth;



//----------------------------------------------------------------------------------
// forward declaration of private helpers
//----------------------------------------------------------------------------------

vsize PrepareCommonIds(ECS::EntityMgr* pEnttMgr,
                       const cvector<EntityID>& enttsIds,
                       cvector<EntityData>& outData);

void GroupEnttsByGeomTypes(const cvector<EntityData>& data);

void PrepareInstances(
    const cvector<EntityData>& geomGroup,
    cvector<Render::InstanceBatchDepth>& instancesBatches);

void PrepareBuffers(cvector<Render::InstanceBatchDepth>& instancesBatches);


//---------------------------------------------------------
// destructor
//---------------------------------------------------------
ShadowPass::~ShadowPass()
{
    SafeDelete(pShadowMap_);
}

//---------------------------------------------------------
// create a shadow map: texture, depth-stencil view, shader resource view
//---------------------------------------------------------
void ShadowPass::InitShadowMap()
{
    pShadowMap_ = new Render::ShadowMap(shadowMapSize_, shadowMapSize_);
}

//---------------------------------------------------------
// setup bounding sphere around the scene
//---------------------------------------------------------
void ShadowPass::SetSceneBounds(const Vec3& center, const float radius)
{
    assert(center.x > 0 && center.y > 0 && center.z > 0);
    assert(radius > 0);

    sceneBounds_.Center = { center.x, center.y, center.z };
    sceneBounds_.Radius = radius;
}

//---------------------------------------------------------
// build matrices for transformation into light space and shadow map texture space
//---------------------------------------------------------
void ShadowPass::BuildShadowTransform(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);
    using namespace DirectX;

    // only the first "main" (SUN) light casts a shadow
    const EntityID sunId = pEnttMgr->nameSys_.GetIdByName("SUN");
    assert(sunId != INVALID_ENTT_ID);

    XMFLOAT4 lightDirection;
    XMVECTOR lightDir;
    XMVECTOR lightPos;
    XMVECTOR targetPos;
    XMVECTOR up;
    XMFLOAT3 sphereCenterLS;
    XMMATRIX V, P, T;

    lightDirection = pEnttMgr->lightSys_.GetDirLightProp(sunId, ECS::DIRECTION);
    lightDir = DirectX::XMLoadFloat4(&lightDirection);
    lightDir = DirectX::XMVector3Normalize(lightDir);

    lightPos = -2.0f * sceneBounds_.Radius * lightDir;
    targetPos = XMLoadFloat3(&sceneBounds_.Center);
    up = { 0.0f, 1.0f, 0.0f, 0.0f };

    V = XMMatrixLookAtLH(lightPos, targetPos, up);

    // transform bounding sphere to light space
    XMStoreFloat3(&sphereCenterLS, XMVector3TransformCoord(targetPos, V));

    // ortho frustum in light space encloses scene
    float l = sphereCenterLS.x - sceneBounds_.Radius;
    float b = sphereCenterLS.y - sceneBounds_.Radius;
    float n = sphereCenterLS.z - sceneBounds_.Radius;
    float r = sphereCenterLS.x + sceneBounds_.Radius;
    float t = sphereCenterLS.y + sceneBounds_.Radius;
    float f = sphereCenterLS.z + sceneBounds_.Radius;
    P = XMMatrixOrthographicOffCenterLH(l, r, b, t, n, f);

    // transform NDC space [-1,+1]^2 to texture space [0,1]^2
    T =
    {
        0.5f,  0.0f, 0.0f, 0.0f,
        0.0f, -0.5f, 0.0f, 0.0f,
        0.0f,  0.0f, 1.0f, 0.0f,
        0.5f,  0.5f, 0.0f, 1.0f
    };

    // store final matrices
    lightView_ = V;
    lightProj_ = P;
    shadowTransform_ = V * P * T;
}

//---------------------------------------------------------
// Desc:  gather and calculate all the data necessary for rendering static models
//---------------------------------------------------------
void ShadowPass::PrepareStatic(
    const cvector<EntityID>& entts,
    ECS::EntityMgr* pEnttMgr,
    RenderCache& cache)
{
    // if we have no entities
    if (entts.empty())
        return;

    assert(pEnttMgr);

    cache.Clear();

    //-------------------------------------------

    pEnttMgr->modelSys_.GetModelsIdsPerEntts(entts.data(), entts.size(), s_ModelsIds);

    const vsize numRenderItems = PrepareCommonIds(pEnttMgr, entts, s_Data);
    cache.worlds.resize(numRenderItems);

    //------------------------------------------------

    // sort entities by materials (later we will split them into batches by materials)
    SortEnttsByMaterials(s_Data);

    // group entities into masked/opaque geometry group (blended entts are discarded)
    GroupEnttsByGeomTypes(s_Data);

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

    // prepare world matrix for each instance
    pEnttMgr->transformSys_.GetWorlds(
        s_EnttsIds.data(),
        s_EnttsIds.size(),
        cache.worlds);
}

//---------------------------------------------------------
// Desc:  render a shadow map
//---------------------------------------------------------
void ShadowPass::Render()
{
    UINT startInstanceLocation    = 0;
    Render::CRender& render       = Render::g_Render;
    Render::RenderStates& rStates = render.GetRenderStates();
    const RenderCache& cache      = render.renderCacheDepthPass_;

    // check if we have any instances to render
    if (cache.worlds.size() <= 0)
        return;

    render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    rStates.SetRs(rStates.GetRsId("shadowMap"));
    rStates.ResetBs();
    rStates.ResetDss();
   
    pShadowMap_->BindDsvAndSetNullRenderTarget();

    RenderInstancesMasked(cache.masked, startInstanceLocation);
    RenderInstancesOpaque(cache.opaque, startInstanceLocation);
    RenderTerrain();

    // reset render targets and viewport to the previous ones
    pShadowMap_->Unbind();

    // bind a shadow map SRV so we will be able to sample it in the shaders
    ID3D11ShaderResourceView* pShadowMapSRV = pShadowMap_->DepthMapSRV();
    render.SetTexturesVS(Render::TEX_SLOT_SHADOW_MAP, 1, &pShadowMapSRV);
    render.SetTexturesPS(Render::TEX_SLOT_SHADOW_MAP, 1, &pShadowMapSRV);
}


//==================================================================================
// PRIVATE HELPERS IMPLEMENTATION
//==================================================================================

//---------------------------------------------------------
// Desc:  prepare common data (only ids: entity, material, mesh, model)
//        for our render items (each separate instance of geometry)
// Ret:   number of render items
//---------------------------------------------------------
static vsize PrepareCommonIds(ECS::EntityMgr* pEnttMgr,
                              const cvector<EntityID>& enttsIds,
                              cvector<EntityData>& outData)
{
    assert(pEnttMgr);
    assert(!enttsIds.empty());
    assert(enttsIds.size() == s_SqrDistances.size());

    vsize numInstances = 0;
    ECS::MaterialSystem& matSys = pEnttMgr->materialSys_;

    outData.clear();

    // get materials ids for each subset of each input entity
    assert(0 && "next line: do I really need it?");
    matSys.GetDataByEnttsIds(enttsIds, s_MaterialsDataPerEntt);
    
    for (int i = 0; i < enttsIds.size(); ++i)
    {
        const ECS::MaterialData& matData = matSys.GetDataByEnttId(enttsIds[i]);

        for (int matIdx = 0; const MaterialID matId : matData.materialsIds)
        {
            outData.push_back(EntityData());
            EntityData& data = outData.back();

            data.enttId     = enttsIds[i];
            data.matId      = matId;
            data.subsetId   = matIdx;
            data.modelId    = s_ModelsIds[i];
            data.distSqr    = s_SqrDistances[i];

            matIdx++;
            numInstances++;
        }
    }

    return numInstances;
}

//---------------------------------------------------------
// Desc:  group entities by geometry types (only masked + opaque)
//---------------------------------------------------------
static void GroupEnttsByGeomTypes(const cvector<EntityData>& data)
{
    assert(data.size() > 0);

    MaterialID                    matId = INVALID_MAT_ID;
    const Material*                pMat = &g_MaterialMgr.GetMatById(matId);
    const Render::RenderStates& rStates = Render::g_Render.GetRenderStates();

    s_GeomGroups[GEOM_MASKED].clear();
    s_GeomGroups[GEOM_OPAQUE].clear();

    for (index i = 0; i < data.size(); ++i)
    {
        // if current material differs from the previous one we get another material
        if (s_Data[i].matId != matId)
        {
            matId = s_Data[i].matId;
            pMat = &g_MaterialMgr.GetMatById(matId);
        }

        // DISCARD any blended entities
        if (rStates.IsBlendEnabled(pMat->bsId))
            continue;

        // define to which rendering group does this instance belongs to:
        // 1. masked / alpha clipping group
        if (pMat->HasAlphaClip())
            s_GeomGroups[GEOM_MASKED].push_back(s_Data[i]);

        // 2. opaque group
        else
            s_GeomGroups[GEOM_OPAQUE].push_back(s_Data[i]);
    }
}

//----------------------------------------------------------------------------------
// Desc:  prepare instances batches (so we will be able to use instancing)
// Args:  - renderGroup:    a container of items related to particular rendering group
//                           (masked, opaque)
//        - instanceBatches: output container for instance batches
//----------------------------------------------------------------------------------
void PrepareInstances(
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
void PrepareBuffers(cvector<Render::InstanceBatchDepth>& instancesBatches)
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


//==================================================================================
// RENDERING INTO THE SHADOW MAP
//==================================================================================

//---------------------------------------------------------
// render masked instances (alpha tested: trees, bushes, wireframe gates, etc.)
//---------------------------------------------------------
void ShadowPass::RenderInstancesMasked(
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
void ShadowPass::RenderInstancesOpaque(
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
// Desc:  execute depth-only writing of terrain's geometry for the shadow map
//---------------------------------------------------------
void ShadowPass::RenderTerrain()
{
    Render::CRender& render = Render::g_Render;

    // prepare the terrain instance
    Terrain& terrain = g_ModelMgr.GetTerrain();

    // prepare IA stage and shaders
    render.BindShaderByNameDepthPrepass("DepthPrepassTerrain");
    render.BindVB(terrain.GetVbAddr(), terrain.GetVertexStride(), 0);
    render.BindIB(terrain.GetIB(), DXGI_FORMAT_R32_UINT);

    const int   terrainLen           = terrain.GetTerrainLength();
    const int   numPatchesPerSide    = terrain.GetNumPatchesPerSide();
    const float invNumPatchesPerSide = 1.0f / numPatchesPerSide;
    const int   patchSize            = terrain.GetLodMgr().GetPatchSize();

    const TerrainLodMgr::PatchLod plod = { 2,0,0,0,0 };

    UINT baseIndex = 0;
    UINT indexCount = 0;
    terrain.GetLodInfoByPatch(plod, baseIndex, indexCount);

    // render each patch (sector) of the terrain
    for (int idx = 0; idx < terrain.GetNumAllPatches(); ++idx)
    {
        // calc base vertex index for this terrain's patch
        const int patchZ = (int)(idx * invNumPatchesPerSide);  // const int patchZ = idx / numPatchesPerSide;
        const int patchX = idx & (numPatchesPerSide - 1);      // const int patchX = idx % numPatchesPerSide;
        const int z = patchZ * (patchSize - 1);
        const int x = patchX * (patchSize - 1);

        const UINT baseVertex = (UINT)(z * terrainLen + x);

        // draw a patch
        render.DrawIndexed(indexCount, baseIndex, baseVertex);
    }
}

//---------------------------------------------------------
// depth-only writing of the animated (vertex skinning) entities
//---------------------------------------------------------
void ShadowPass::RenderAnimatedEntts(const EntityID enttId, ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    if (enttId == 0)
        return;

    Render::CRender*           pRender = &Render::g_Render;
    ECS::TransformSystem& transformSys = pEnttMgr->transformSys_;
    const char*               enttName = pEnttMgr->nameSys_.GetNameById(enttId);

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
    pRender->UpdateCbWorld(W);

    // bind a shader, prepare AI for rendering
    pRender->BindIB(meshes.ib_.Get(), DXGI_FORMAT_R32_UINT);

    ID3D11Buffer*   vbs[2] = { meshes.vb_.Get(), skeleton.GetBonesVB() };
    const UINT  strides[2] = { meshes.vb_.GetStride(), skeleton.GetVertexStride() };
    const UINT  offsets[2] = { 0, 0};

    pRender->BindVBs(0, 2, vbs, strides, offsets);

    //---------------------------------

    // render each mesh of the model separately so we will receive a complete image
    pRender->BindShaderByNameDepthPrepass("AnimEnttDepthPrepassShader");

    for (int i = 0; i < model.GetNumSubsets(); ++i)
    {
        const Subset& mesh = meshes.subsets_[i];
        pRender->DrawIndexed(mesh.indexCount, mesh.indexStart, mesh.vertexStart);
    }
}

} // namespace
