/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  model_system.h
    Desc:      an ECS system to work with models (bounded to entity)
    Created:   21.05.2024 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Components/model.h"

namespace ECS
{

class ModelSystem
{
public:
    ModelSystem(Model* pModelComponent);
    ~ModelSystem() {}

    void AddRecords(
        const EntityID* enttsIDs,
        const ModelID modelID,
        const size numEntts);

    void RemoveRecords(const EntityID* ids, const size numEntts);

    ModelID GetModelIdRelatedToEntt(const EntityID enttID) const;

    void GetModelsIdsPerEntts(
        const EntityID* enttsIds,
        const size numEntts,
        cvector<ModelID>& outModelsIds);

    void GetModelsIdsRelatedToEntts(
        const EntityID* enttsIDs,
        const size numEntts,
        cvector<ModelID>& outModelsIDs,
        cvector<EntityID>& outEnttsSortByModels,
        cvector<size>& outNumInstancesPerModel);

    void GetAllEntts(const EntityID*& ids, size& numEntts);
    const cvector<EntityID>& GetEntts(void) const;

    bool HasModel(const EntityID id) const;

private:
    Model* pModelComponent_ = nullptr;
};

//---------------------------------------------------------
// INLINE FUNCTIONS
//---------------------------------------------------------
inline void ModelSystem::GetAllEntts(const EntityID*& ids, size& numEntts)
{
    ids      = pModelComponent_->enttsIds.data();
    numEntts = pModelComponent_->enttsIds.size();
}

inline const cvector<EntityID>& ModelSystem::GetEntts(void) const
{
    return pModelComponent_->enttsIds;
}

// check if entity by input ID has a model
inline bool ModelSystem::HasModel(const EntityID id) const
{
    return pModelComponent_->enttsIds.binary_search(id);
}

} // namespace ECS
