// *********************************************************************************
// Filename:     Material.h
// Description:  an ECS component which contains material data of entities;
//               each entity can have multiple subsets (meshes)
//               and each subset can have its own unique material;
//               so we create an array of materials IDs for each entity by ID;
// 
// Created:      28.06.24
// *********************************************************************************
#pragma once

#include <Types.h>
#include <cvector.h>

namespace ECS
{

//---------------------------------------------------------
// Desc:   set of materials per entity
//         (where each subset/mesh of the model has its own material)
//---------------------------------------------------------
struct MaterialData
{
    MaterialData() {}

    MaterialData(const MaterialID* ids, const size numMaterials)
    {
        assert(ids && numMaterials > 0);

        materialsIds.resize(numMaterials);
        std::copy(ids, ids + numMaterials, materialsIds.begin());
    }

    cvector<MaterialID> materialsIds;
};

//---------------------------------------------------------
// ECS component
//---------------------------------------------------------
struct Material
{
    Material()
    {
        // setup default (invalid) material which has ID == 0 for invalid entity
        const MaterialID materialsIds[1] = { INVALID_MAT_ID };
        MaterialData matData(materialsIds, 1);

        enttsIds.push_back(INVALID_ENTT_ID);
        data.push_back(std::move(matData));
    }

    cvector<EntityID>     enttsIds;
    cvector<MaterialData> data;
};

}
