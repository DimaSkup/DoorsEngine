/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  transform_system.h
    Desc:      an ECS system for handling transform data of entities
    Created:   20.05.2024 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Common/ECSTypes.h"
#include "../Components/transform.h"
#include <math/vec3.h>

namespace ECS
{

class TransformSystem
{
public:
    TransformSystem(Transform* pTransform);
    ~TransformSystem();

    // debug
    void Dump(const EntityID id) const;

    //*****************************************************
    // ADD / REMOVE
    //*****************************************************
    bool AddRecords(
        const EntityID* ids,
        const DirectX::XMFLOAT3* positions,
        const DirectX::XMVECTOR* rotQuats,
        const float* scales,
        const size numElems);

    void RemoveRecords(const cvector<EntityID>& enttsIDs);


    //*****************************************************
    // WORK WITH A SINGLE ENTITY
    //*****************************************************

    // GETTERS
    void GetTransform(const EntityID id, Vec3& pos, Vec4& rotQuat, float& scale) const;

    Vec3                     GetPosVec3     (const EntityID id) const;
    DirectX::XMVECTOR        GetPosXmVec    (const EntityID id) const;
    DirectX::XMFLOAT3        GetPosFloat3   (const EntityID id) const;
    DirectX::XMFLOAT4        GetPosFloat4   (const EntityID id) const;
                             
    Vec3                     GetDirVec3     (const EntityID id) const;
    DirectX::XMVECTOR        GetDirXmVec    (const EntityID id) const;
    DirectX::XMFLOAT3        GetDirFloat3   (const EntityID id) const;
    DirectX::XMFLOAT4        GetDirFloat4   (const EntityID id) const;

    const DirectX::XMVECTOR& GetRotationQuat(const EntityID id) const;
    Vec4                     GetRotQuatVec4 (const EntityID id) const;
    float                    GetScale       (const EntityID id) const;

    void GetPosAndDir(const EntityID id,
                      DirectX::XMVECTOR& outPos,
                      DirectX::XMVECTOR& outDir) const;


    // SETTERS
    bool AdjustPos(const EntityID id, const DirectX::XMFLOAT3& offset);
    bool AdjustPos(const EntityID id, const Vec3& offset);

    bool SetPos(const EntityID id, float x, float y, float z);
    bool SetPos(const EntityID id, const Vec3& pos);
    bool SetPos(const EntityID id, const DirectX::XMFLOAT3& pos);
    bool SetPos(const EntityID id, const DirectX::XMVECTOR& pos);

    bool SetDir(const EntityID id, const Vec3& dir);
    bool SetDir(const EntityID id, float x, float y, float z);
    bool SetDir(const EntityID id, const DirectX::XMVECTOR& dir);
    bool SetScale(const EntityID id, const float scale);

    bool SetRotQuat(const EntityID id, const DirectX::XMVECTOR& q);

    // rotate entity around itself using input rotation quaternion
    bool RotateLocalSpaceByQuat(const EntityID id, const DirectX::XMVECTOR& rotQuat);


    //*****************************************************
    // WORK WITH MULTIPLE ENTITIES
    //*****************************************************

    void GetPositions    (const EntityID* ids, const size numEntts, cvector<DirectX::XMFLOAT3>& outPositions);
    void GetDirections   (const EntityID* ids, const size numEntts, cvector<DirectX::XMVECTOR>& outDirections);
    void GetUniformScales(const EntityID* ids, const size numEntts, cvector<float>& outScales);

    // get position and direction for multiple entities / single entity
    void GetPositionsAndDirections(
        const EntityID* ids,
        const size numEntts,
        cvector<DirectX::XMFLOAT3>& outPositions,
        cvector<DirectX::XMFLOAT3>& outDirections);

    bool AdjustPositions(const EntityID* ids, const size numEntts, const DirectX::XMFLOAT3& offset);
    bool SetPositions   (const EntityID* ids, const size numEntts, const DirectX::XMFLOAT3* positions);

    bool RotateLocalSpacesByQuat(const EntityID* ids, const size numEntts, const DirectX::XMVECTOR& quat);


    //*****************************************************
    // WORLD MATRIX: build, get, set
    //*****************************************************

    void BuildWorld(const EntityID id, const Vec3& p, const Vec4& q, const float s);

    void TransformWorld(const EntityID id, const DirectX::XMMATRIX& M);

    const DirectX::XMMATRIX& GetWorld       (const EntityID id) const;
    const DirectX::XMMATRIX& GetInvWorld(const EntityID id) const;

    void GetWorlds(
        const EntityID* ids,
        const size numEntts,
        cvector<DirectX::XMMATRIX>& outWorlds);

    void GetInverseWorlds(
        const EntityID* ids,
        const size numEntts,
        cvector<DirectX::XMMATRIX>& outInvWorlds);


private:
    bool AddRecordsHelper(
        const EntityID* ids,
        const DirectX::XMFLOAT3* positions,
        const DirectX::XMVECTOR* directions,
        const float* uniformScales,
        const size numElems);

    index GetIdx(const EntityID id) const;
    DirectX::XMVECTOR GetDirByIdx(const index idx) const;

    void RebuildWorldByIdx(const index idx);


    void RecalcInvWorldMatrixByIdx(const index idx);

    DirectX::XMMATRIX GetMatTranslation        (const DirectX::XMFLOAT4& pos) const;
    DirectX::XMMATRIX GetMatRotation           (const DirectX::XMVECTOR& rotQuat) const;
    DirectX::XMMATRIX GetMatScaling            (const float scale) const;

private:
    Transform* pTransform_ = nullptr;   // a ptr to the Transform component
};

//==================================================================================
// inline functions
//==================================================================================
// 
//-----------------------------------------------------
// Desc:  recompute inverse world matrix based on world by array idx;
// NOTE:  expects the world matrix to be computed already!!!
//-----------------------------------------------------
inline void TransformSystem::RecalcInvWorldMatrixByIdx(const index idx)
{
    assert(idx >= 0 && idx < pTransform_->invWorlds.size());
    
}

//-----------------------------------------------------
// get matrices
//-----------------------------------------------------
inline DirectX::XMMATRIX TransformSystem::GetMatTranslation(const DirectX::XMFLOAT4& pos) const
{
    return DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);
}

inline DirectX::XMMATRIX TransformSystem::GetMatRotation(const DirectX::XMVECTOR& direction) const
{
    return DirectX::XMMatrixRotationQuaternion(direction);
}

inline DirectX::XMMATRIX TransformSystem::GetMatScaling(const float uScale) const
{
    return DirectX::XMMatrixScaling(uScale, uScale, uScale);
}

}
