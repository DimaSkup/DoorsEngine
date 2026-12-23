#pragma once

#include <types.h>
#include <cvector.h>
#include <ECS/Components/material.h>
#include <DirectXMath.h>


//---------------------------------------------------------
// transient data to prepare entity for rendering
//---------------------------------------------------------
struct EntityData
{
    EntityData() {}

    EntityData(
        const EntityID inEnttId,
        const MaterialID inMatId,
        const ModelID inModelId,
        const SubmeshID inMeshId)
        :
        enttId(inEnttId),
        matId(inMatId),
        modelId(inModelId),
        subsetId(inMeshId) {}


    EntityID   enttId = INVALID_ENTT_ID;
    MaterialID matId = INVALID_MAT_ID;
    ModelID    modelId = INVALID_MODEL_ID;
    SubmeshID  subsetId = 0;
    float      distSqr = 0;
};

//---------------------------------------------------------
// split all the entities into these geometry groups so we will be able to
// render them separately
//---------------------------------------------------------
enum eGeomGroup
{
    GEOM_MASKED,        // geometry with alpha testing: foliage, grass, wireframes, etc.
    GEOM_OPAQUE,        // fully opaque geometry
    GEOM_BLEND,         // blended geometry (but not translucent)
    GEOM_TRANSLUCENT,   // translucent geometry

    NUM_GEOM_GROUPS,
};

//---------------------------------------------------------
// types for sorting entities by distance relatively to the camera
//---------------------------------------------------------
enum eDistanceSortType
{
    DIST_FAR_TO_NEAR,   // for blended / transparent
    DIST_NEAR_TO_FAR,   // for opaque / masked
};

//---------------------------------------------------------
// comparator:  for sorting entities data by material id
//---------------------------------------------------------
static int CmpMaterialId(const void* a, const void* b)
{
    const EntityData& arg1 = *(EntityData*)(a);
    const EntityData& arg2 = *(EntityData*)(b);

    if (arg1.matId < arg2.matId)  return -1;
    if (arg1.matId > arg2.matId)  return 1;
    return 0;
}

//----------------------------------------------------------------------------------
// Desc:   sort input data by material id
// Args:   - data: in/out container of data to sort
//----------------------------------------------------------------------------------
static void SortEnttsByMaterials(cvector<EntityData>& data)
{
    std::qsort(data.data(), data.size(), sizeof(EntityData), CmpMaterialId);
}

//---------------------------------------------------------
// comparator: far -> near (descending order, largest first)
//---------------------------------------------------------
static int CmpFarToNear(const void* a, const void* b)
{
    const EntityData* arg1 = (const EntityData*)(a);
    const EntityData* arg2 = (const EntityData*)(b);

    // far -> near
    if (arg1->distSqr < arg2->distSqr)  return 1;
    if (arg1->distSqr > arg2->distSqr)  return -1;
    return 0;
}

//---------------------------------------------------------
// comparator:  near -> far (ascending order, smallest first)
//---------------------------------------------------------
static int CmpNearToFar(const void* a, const void* b)
{
    const EntityData* arg1 = (const EntityData*)(a);
    const EntityData* arg2 = (const EntityData*)(b);

    // near -> far
    if (arg1->distSqr < arg2->distSqr)  return -1;
    if (arg1->distSqr > arg2->distSqr)  return 1;
    return 0;
}

//---------------------------------------------------------

// static arrays for internal purposes
static cvector<EntityData> s_GeomGroups[NUM_GEOM_GROUPS];

static cvector<ECS::MaterialData> s_MaterialsDataPerEntt;
static cvector<ModelID>           s_ModelsIds;
static cvector<bool>              s_IsLod;          // flags to define if model by responsible index is some kind of lod or it is an original model

static cvector<EntityData>        s_Data;

// for sorting by distance
static cvector<DirectX::XMFLOAT3> s_Positions;
static cvector<EntityID>          s_EnttsIds;

static cvector<float>             s_SqrDistances;   // array of squared distanced from camera to entity


