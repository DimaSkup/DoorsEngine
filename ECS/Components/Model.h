// *********************************************************************************
// Filename:     Model.h
// Description:  an ECS component which constains relations 
//               between entities and models
// 
// Created:      16.05.24
// *********************************************************************************
#pragma once

#include <Types.h>
#include <cvector.h>

namespace ECS
{

struct Model
{
    Model()
    {
        // add a record for a "dummy/invalid" entity, so when we try to get
        // data of wrong entity we return this exact data
        enttsIds.push_back(INVALID_ENTT_ID);
        modelIds.push_back(INVALID_MODEL_ID);
    }

    cvector<EntityID> enttsIds;   // primary keys (can have only unique values)
    cvector<ModelID>  modelIds;   // there can be multiple the same values
};

}
