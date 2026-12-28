
/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  move_system.h
    Desc:      an ECS system for controlling of the entities movement
    Created:   23.05.2024 by DimaSkup
\**********************************************************************************/
#pragma once

#include "../Components/movement.h"
#include "../Components/transform.h"
#include "transform_system.h"

namespace ECS
{

class MoveSystem
{
public:
	MoveSystem(
		Transform* pTransformComponent,
		Movement* pMoveComponent);
	~MoveSystem() {}

	void Update(const float deltaTime);

    bool AddRecords(
        const EntityID* ids,
        const DirectX::XMFLOAT3* translations,
        const DirectX::XMVECTOR* rotationQuats,
        const float* uniformScaleFactors,
        const size numEntts);

	void RemoveRecords(const cvector<EntityID>& enttsIDs);

	void GetEnttsIDsFromMoveComponent(cvector<EntityID>& outEnttsIDs)
    {
        outEnttsIDs = pMoveComponent_->ids_;
    }

private:
	Transform* pTransformComponent_ = nullptr;
	Movement*  pMoveComponent_ = nullptr;
};

}
