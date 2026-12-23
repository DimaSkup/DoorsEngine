/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  model_system.cpp
    Desc:      an ECS system to work with models (bounded to entity)
    Created:   21.05.2024 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "model_system.h"

namespace ECS
{

// static cvectors for transient data
static cvector<index> s_Idxs;

//---------------------------------------------------------

ModelSystem::ModelSystem(Model* pModelComponent) : pModelComponent_(pModelComponent)
{
    assert(pModelComponent);
    assert(pModelComponent->enttsIds.empty());
    assert(pModelComponent->modelIds.empty());

    // add a record for a "dummy/invalid" entity, so when we try to get
    // data of wrong entity we return this exact data
    pModelComponent->enttsIds.push_back(INVALID_ENTT_ID);
    pModelComponent->modelIds.push_back(INVALID_MODEL_ID);
}

//---------------------------------------------------------
// Desc:   make relations one to one: 'entity_id' => 'model_id'
//         NOTE: enttsIds are supposed to be SORTED!
//---------------------------------------------------------
void ModelSystem::AddRecords(
    const EntityID* enttsIds,
    const ModelID modelID,
    const size numEntts)
{
    assert(enttsIds);
    assert(numEntts > 0);

    Model& comp = *pModelComponent_;
    const vsize newCapacity = comp.enttsIds.size() + numEntts;

    comp.enttsIds.get_insert_idxs(enttsIds, numEntts, s_Idxs);
    comp.enttsIds.reserve(newCapacity);

    // sort insert of entities IDs (primary keys)
    for (index i = 0; i < numEntts; ++i)
        comp.enttsIds.insert_before(s_Idxs[i] + i, enttsIds[i]);

    // insert of model ID
    for (index i = 0; i < numEntts; ++i)
        comp.modelIds.insert_before(s_Idxs[i] + i, modelID);
}

///////////////////////////////////////////////////////////

void ModelSystem::RemoveRecords(const EntityID* ids, const size numEntts)
{
    assert(0 && "IMPLEMENT ME!");
}

//---------------------------------------------------------
// return a model ID by related input entt ID
//---------------------------------------------------------
ModelID ModelSystem::GetModelIdRelatedToEntt(const EntityID id) const
{
    if (!HasModel(id))
        return INVALID_MODEL_ID;

    const index idx = pModelComponent_->enttsIds.get_idx(id);
    return pModelComponent_->modelIds[idx];
}

//---------------------------------------------------------
// in:  array of entities IDs
//
// out: array of related models IDs (1 model Id per one entt)
//---------------------------------------------------------
void ModelSystem::GetModelsIdsPerEntts(
    const EntityID* enttsIds,
    const size numEntts,
    cvector<ModelID>& outModelsIds)
{
    assert(enttsIds);
    assert(numEntts > 0);

    outModelsIds.clear();
    outModelsIds.resize(numEntts);

    const Model& comp = *pModelComponent_;
    comp.enttsIds.get_idxs(enttsIds, numEntts, s_Idxs);

    for (index i = 0; i < numEntts; ++i)
        outModelsIds[i] = comp.modelIds[s_Idxs[i]];
}

//---------------------------------------------------------
// in: array of entts IDs
// 
// out: 1) arr of models which are related to the input entities
//      2) arr of entts sorted by its models
//      3) arr of entts number per model
//---------------------------------------------------------
void ModelSystem::GetModelsIdsRelatedToEntts(
    const EntityID* enttsIds,                       
    const size numEntts,                            
    cvector<ModelID>& outModelsIDs,
    cvector<EntityID>& outEnttsSortByModels,
    cvector<size>& outNumInstancesPerModel)
{
    assert(enttsIds);
    assert(numEntts);

    const Model& comp = *pModelComponent_;
    std::map<ModelID, cvector<EntityID>> modelToEntts;

    comp.enttsIds.get_idxs(enttsIds, numEntts, s_Idxs);

    // get related models IDs and use them as keys
    // and group entities by these models IDs
    for (int i = 0; i < numEntts; ++i)
    {
        const ModelID modelID = comp.modelIds[s_Idxs[i]];
        const EntityID enttID = comp.enttsIds[s_Idxs[i]];
        modelToEntts[modelID].push_back(enttID);
    }

    // prepare memory
    const size numModels = std::ssize(modelToEntts);

    outModelsIDs.resize(numModels);
    outNumInstancesPerModel.resize(numModels);
    outEnttsSortByModels.resize(numEntts);

    // get models IDs
    for (int i = 0; const auto & it : modelToEntts)
        outModelsIDs[i++] = it.first;

    // compute the num of instances per each model
    for (int i = 0; const auto & it : modelToEntts)
        outNumInstancesPerModel[i++] = std::ssize(it.second);

    // sort entts by models: copy sorted entts IDs by model into output array
    for (index i = 0, offset = 0; const auto & it : modelToEntts)
    {
        std::copy(it.second.begin(), it.second.end(), outEnttsSortByModels.begin() + offset);
        offset += outNumInstancesPerModel[i++];
    }
}

} // namespace ECS
