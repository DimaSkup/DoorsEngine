
/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  move_system.cpp
    Desc:      an ECS system for controlling of the entities movement
    Created:   23.05.2024 by DimaSkup
\**********************************************************************************/
// Created:       23.05.24
// ================================================================================
#include "../Common/pch.h"
#include "move_system.h"


namespace ECS
{
 
MoveSystem::MoveSystem(Transform* pTransformComponent, Movement* pMoveComponent) :
    pTransformComponent_(pTransformComponent),
    pMoveComponent_(pMoveComponent)
{
    assert(pTransformComponent);
    assert(pMoveComponent);
}

// ================================================================================
//                              PUBLIC UPDATING API
// ================================================================================
void MoveSystem::Update(const float deltaTime)
{
    const cvector<EntityID>& enttsToMove = pMoveComponent_->ids_;

    // if we don't have any entities to move we just go out
    if (enttsToMove.size() == 0)
        return;
}

// ================================================================================
//                      PUBLIC CREATION / DELETING API
// ================================================================================

//---------------------------------------------------------
// Desc:  add a Movement component to each input entity
// Ret:   false - if we fucked up
//---------------------------------------------------------
bool MoveSystem::AddRecords(
    const EntityID* ids,
    const DirectX::XMFLOAT3* translations,
    const DirectX::XMVECTOR* rotationQuats,
    const float* uniformScaleFactors,
    const size numEntts)
{
    assert(ids);
    assert(translations);
    assert(rotationQuats);
    assert(uniformScaleFactors);
    assert(numEntts > 0);

    Movement& comp = *pMoveComponent_;
    cvector<DirectX::XMFLOAT4> packedTrScales(numEntts);
    cvector<DirectX::XMVECTOR> normRotQuats(numEntts);
    const DirectX::XMFLOAT3* tr = translations;

    // pack translation and uniformScale into a single XMFLOAT4
    for (index i = 0; i < numEntts; ++i)
    {
        const DirectX::XMFLOAT3& t = translations[i];
        packedTrScales[i] = { t.x, t.y, t.z, 1.0f };
    }

    for (index i = 0; i < numEntts; ++i)
        packedTrScales[i].w = uniformScaleFactors[i];

    // normalize each input rotation quaternion
    for (index i = 0; i < numEntts; ++i)
        normRotQuats[i] = DirectX::XMQuaternionNormalize(rotationQuats[i]);


    cvector<index> idxs;
    comp.ids_.get_insert_idxs(ids, numEntts, idxs);


    // allocate ahead more memory
    const size newCapacity = comp.ids_.size() + numEntts;
    comp.ids_.reserve(newCapacity);
    comp.translationAndUniScales_.reserve(newCapacity);
    comp.rotationQuats_.reserve(newCapacity);


    // execute sorted insertion into the data arrays
    for (index i = 0; i < numEntts; ++i)
        comp.ids_.insert_before(idxs[i] + i, ids[i]);

    for (index i = 0; i < numEntts; ++i)
        comp.translationAndUniScales_.insert_before(idxs[i] + i, packedTrScales[i]);

    for (index i = 0; i < numEntts; ++i)
        comp.rotationQuats_.insert_before(idxs[i] + i, normRotQuats[i]);

    return true;
}

///////////////////////////////////////////////////////////

void MoveSystem::RemoveRecords(const cvector<EntityID>& enttsIDs)
{
    assert(0 && "IMPLEMENT ME!");
}

} // namespace
