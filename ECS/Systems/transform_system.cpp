/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  transform_system.cpp
    Desc:      an ECS system for handling transform data of entities
    Created:   20.05.2024 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "transform_system.h"
#include <math_dx_converters.h>

#pragma warning (disable : 4996)
using namespace DirectX;

namespace ECS
{

// static arrays for internal purposes
static cvector<index> s_Idxs;

//---------------------------------------------------------
// Desc:  transform input vector using quaternion
// Args:  - Q:         quaternion
//        - invQ:      inversed quaternion
//        - v:         in/out vector to transform
//---------------------------------------------------------
inline void TransformVecWithQuat(const XMVECTOR& Q, const XMVECTOR& invQ, XMVECTOR& v)
{
    // rotated_vector = inv_quat * orig_vec * quat; 
    v = XMQuaternionMultiply(XMQuaternionMultiply(invQ, v), Q);
}

//---------------------------------------------------------

inline XMVECTOR TransformVecWithQuat(const XMVECTOR& Q, const XMVECTOR& invQ, const XMVECTOR& v)
{
    // rotated_vector = inv_quat * orig_vec * quat; 
    return XMQuaternionMultiply(XMQuaternionMultiply(invQ, v), Q);
}

//---------------------------------------------------------
// Desc:  constructor and destructor
//---------------------------------------------------------
TransformSystem::TransformSystem(Transform* pTransform) : pTransform_(pTransform)
{
    assert(pTransform);
}

//---------------------------------------------------------

TransformSystem::~TransformSystem()
{
}

//---------------------------------------------------------
// FOR DEBUG: print a content of input matrix into console
//---------------------------------------------------------
void PrintMatrix(const char* msg, const XMMATRIX& M)
{
    assert(msg && msg[0] != '\0');

    const float* r0 = M.r[0].m128_f32;
    const float* r1 = M.r[1].m128_f32;
    const float* r2 = M.r[2].m128_f32;
    const float* r3 = M.r[3].m128_f32;

    printf("%s\n", msg);
    printf("    %.3f %.3f %.3f %.3f\n", r0[0], r0[1], r0[2], r0[3]);
    printf("    %.3f %.3f %.3f %.3f\n", r1[0], r1[1], r1[2], r1[3]);
    printf("    %.3f %.3f %.3f %.3f\n", r2[0], r2[1], r2[2], r2[3]);
    printf("    %.3f %.3f %.3f %.3f\n", r3[0], r3[1], r3[2], r3[3]);
}

//---------------------------------------------------------
// FOR DEBUG: print dump (into the console) of all the transformation data of entity by ID
//---------------------------------------------------------
void TransformSystem::Dump(const EntityID id) const
{
    const Vec3  p = GetPosVec3(id);
    const Vec4  q = ToVec4(GetRotationQuat(id));
    const float s = GetScale(id);

    const XMMATRIX& W    = GetWorld(id);
    const XMMATRIX& invW = GetInvWorld(id);

    printf("DUMP of entity: %d\n", id);
    printf("  position: <%.3f %.3f %.3f>\n", p.x, p.y, p.z);
    printf("  rotQuat:  <%.3f %.3f %.3f %.3f>\n", q.x, q.y, q.z, q.w);
    printf("  scale:    %.5f\n", s);

    PrintMatrix("world", W);
    PrintMatrix("inv_world", invW);
    printf("\n\n");
}

//*****************************************************************************
//*****************************************************************************
//                          ADD / REMOVE
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// Desc:  bind transformation for each input entity
// Ret:   false - if we fucked up
//---------------------------------------------------------
bool TransformSystem::AddRecords(
    const EntityID* ids,
    const XMFLOAT3* positions,
    const XMVECTOR* rotQuats,
    const float* uniformScales,
    const size numElems)
{
    return AddRecordsHelper(ids, positions, rotQuats, uniformScales, numElems);
}

//---------------------------------------------------------

void TransformSystem::RemoveRecords(const cvector<EntityID>& enttsIDs)
{
    assert("TODO: IMPLEMENT IT!" && 0);
}


//*****************************************************************************
//*****************************************************************************
//                    WORK WITH A SINGLE ENTITY
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// Desc:  get transformation data of entity by ID
// Out:   pos     - position
//        rotQuat - rotation quaternion
//        scale   - uniform scale
//---------------------------------------------------------
void TransformSystem::GetTransform(
    const EntityID id,
    Vec3& pos,
    Vec4& rotQuat,
    float& scale) const
{
    const index idx = GetIdx(id);
    rotQuat = ToVec4(pTransform_->rotQuats[idx]);

    const XMFLOAT4& p = pTransform_->posAndScale[idx];
    pos = { p.x, p.y, p.z };
    scale = p.w;
}

//---------------------------------------------------------
// get a position of entity by ID
//---------------------------------------------------------
Vec3 TransformSystem::GetPosVec3(const EntityID id) const
{
    const XMFLOAT4& p = pTransform_->posAndScale[GetIdx(id)];
    return Vec3(p.x, p.y, p.z);
}

XMFLOAT3 TransformSystem::GetPosFloat3(const EntityID id) const
{
    const XMFLOAT4& p = pTransform_->posAndScale[GetIdx(id)];
    return XMFLOAT3(p.x, p.y, p.z);
}

XMFLOAT4 TransformSystem::GetPosFloat4(const EntityID id) const
{
    const XMFLOAT4& p = pTransform_->posAndScale[GetIdx(id)];
    return XMFLOAT4(p.x, p.y, p.z, 1.0f);
}

XMVECTOR TransformSystem::GetPosXmVec(const EntityID id) const
{
    const XMFLOAT4& p = pTransform_->posAndScale[GetIdx(id)];
    return XMVECTOR{ p.x, p.y, p.z, 1.0f };
}

//---------------------------------------------------------
// get a direction of entity by ID
//---------------------------------------------------------
Vec3 TransformSystem::GetDirVec3(const EntityID id) const
{
    return ToVec3(GetDirXmVec(id));
}

XMVECTOR TransformSystem::GetDirXmVec(const EntityID id) const
{
    return GetDirByIdx(GetIdx(id));
}

XMFLOAT3 TransformSystem::GetDirFloat3(const EntityID id) const
{
    XMFLOAT3 dir;
    XMStoreFloat3(&dir, GetDirXmVec(id));
    return dir;
}

XMFLOAT4 TransformSystem::GetDirFloat4(const EntityID id) const
{
    XMFLOAT4 dir;
    XMStoreFloat4(&dir, GetDirXmVec(id));
    return dir;
}

//---------------------------------------------------------
// return a rotation quaternion of entity by ID
//---------------------------------------------------------
const DirectX::XMVECTOR& TransformSystem::GetRotationQuat(const EntityID id) const
{
    return pTransform_->rotQuats[GetIdx(id)];
}

Vec4 TransformSystem::GetRotQuatVec4(const EntityID id) const
{
    const DirectX::XMVECTOR& q = GetRotationQuat(id);
    return Vec4{
        DirectX::XMVectorGetX(q),
        DirectX::XMVectorGetY(q),
        DirectX::XMVectorGetZ(q),
        DirectX::XMVectorGetW(q)
    };
}

//---------------------------------------------------------
// get a uniform scale of entity by ID
//---------------------------------------------------------
float TransformSystem::GetScale(const EntityID id) const
{
    return pTransform_->posAndScale[GetIdx(id)].w;
}

//---------------------------------------------------------
// Desc:  get position and direction of entity by ID
//---------------------------------------------------------
void TransformSystem::GetPosAndDir(
    const EntityID id,
    XMVECTOR& outPos,
    XMVECTOR& outDir) const
{
    const index idx = GetIdx(id);
    const XMFLOAT4& p = pTransform_->posAndScale[idx];

    outPos = { p.x, p.y, p.z, 1.0f };
    outDir = GetDirByIdx(idx);
}

//---------------------------------------------------------
// Desc: adjust/offset the position of entity by ID
// Ret:  false if we didn't manage to do it (no entity by such ID, or something else)
//---------------------------------------------------------
bool TransformSystem::AdjustPos(const EntityID id, const XMFLOAT3& offset)
{
    return AdjustPositions(&id, 1, offset);
}

bool TransformSystem::AdjustPos(const EntityID id, const Vec3& offset)
{
    return AdjustPositions(&id, 1, { offset.x, offset.y, offset.z });
}

//---------------------------------------------------------
// Desc:  update position for entity by ID + rebuild a world matrix
// Ret:   true if we managed to do it
//---------------------------------------------------------
bool TransformSystem::SetPos(const EntityID id, float x, float y, float z)
{
    const index idx = GetIdx(id);

    if (idx == 0 || pTransform_->ids[idx] != id)
        return false;

    // update position
    pTransform_->posAndScale[idx].x = x;
    pTransform_->posAndScale[idx].y = y;
    pTransform_->posAndScale[idx].z = z;

    // update world matrix and its inverse
    pTransform_->worlds[idx].r[3]    = { x,  y,  z, 1 };
    pTransform_->invWorlds[idx].r[3] = {-x, -y, -z, 1 };

    return true;
}

//-------------------------------------

bool TransformSystem::SetPos(const EntityID id, const Vec3& p)
{
    return SetPos(id, p.x, p.y, p.z);
}

bool TransformSystem::SetPos(const EntityID id, const XMFLOAT3& p)
{
    return SetPos(id, p.x, p.y, p.z);
}

bool TransformSystem::SetPos(const EntityID id, const XMVECTOR& p_)
{
    XMFLOAT3 p;
    XMStoreFloat3(&p, p_);
    return SetPos(id, p.x, p.y, p.z);
}

//---------------------------------------------------------
// update direction of entity using input direction
//---------------------------------------------------------
bool TransformSystem::SetDir(const EntityID id, const XMVECTOR& dir)
{
    const index idx = GetIdx(id);

    if (idx == 0)
        return false;

    XMVECTOR forward = XMVector3Normalize(dir);
    XMVECTOR up = { 0, 1, 0, 0 };

    // avoid a degenerate basis when direction is parallel to up
    if (fabsf(XMVectorGetX(XMVector3Dot(forward, up))) > 0.999f)
        up = { 0, 0, 1, 0 };

    XMVECTOR right = XMVector3Cross(up, forward);
    up = XMVector3Cross(forward, right);

    XMMATRIX rotation = XMMATRIX(
        right,
        up,
        forward,
        { 0, 0, 0, 1 }
    );

    pTransform_->rotQuats[idx] = XMQuaternionNormalize(XMQuaternionRotationMatrix(rotation));
    return true;
}

bool TransformSystem::SetDir(const EntityID id, float x, float y, float z)
{
    return SetDir(id, XMVECTOR{ x,y,z,0.0f });
}

bool TransformSystem::SetDir(const EntityID id, const Vec3& dir)
{
    return SetDir(id, XMVECTOR{ dir.x, dir.y, dir.z, 0.0f });
}

//---------------------------------------------------------
// Desc:  set uniform scale for the entity by ID
//---------------------------------------------------------
bool TransformSystem::SetScale(const EntityID id, const float scale)
{
    const index idx = GetIdx(id);

    if (idx == 0)
        return false;

    if (scale <= 0.0f)
    {
        LogErr(LOG, "scale can't be <= 0");
        return false;
    }

    XMFLOAT4& p = pTransform_->posAndScale[idx];
    p.w = scale;

    RebuildWorldByIdx(idx);
    return true;
}

//---------------------------------------------------------
// Desc:  set rotation quaternion for entity by ID
// Ret:   false if there is no entity by such ID
//---------------------------------------------------------
bool TransformSystem::SetRotQuat(const EntityID id, const DirectX::XMVECTOR& q)
{
    const index idx = GetIdx(id);

    if (idx == 0)
        return false;

    pTransform_->rotQuats[idx] = XMQuaternionNormalize(q);
    RebuildWorldByIdx(idx);
    return true;
}

//---------------------------------------------------------
// rotate entity around itself using input rotation quaternion (axis, angle):
// 1. rotate the direction vector
// 2. update the world matrix using quaternion
// 3. recompute the world inverse matrix
//---------------------------------------------------------
bool TransformSystem::RotateLocalSpaceByQuat(const EntityID id, const XMVECTOR& quat)
{
    const size numEntts = 1;
    return RotateLocalSpacesByQuat(&id, numEntts, quat);
}


//*****************************************************************************
//*****************************************************************************
//                   WORK WITH MULTIPLE ENTITIES
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// Desc:  get positions of entities by input IDs
//---------------------------------------------------------
void TransformSystem::GetPositions(
    const EntityID* ids,
    const size numEntts,
    cvector<XMFLOAT3>& outPositions)
{
    assert(ids);
    assert(numEntts > 0);

    pTransform_->ids.get_idxs(ids, numEntts, s_Idxs);

    outPositions.resize(numEntts);
    const size numRecords = pTransform_->ids.size();

    // get positions by idxs
    for (int i = 0; const index idx : s_Idxs)
    {
        assert(idx > 0 && idx < numRecords);
        XMFLOAT4& p = pTransform_->posAndScale[idx];
        outPositions[i++] = { p.x, p.y, p.z };
    }
}

//---------------------------------------------------------
// Desc:  get arr of direction of entities by input IDs
//---------------------------------------------------------
void TransformSystem::GetDirections(
    const EntityID* ids,
    const size numEntts,
    cvector<XMVECTOR>& outDirections)
{
    assert(ids);
    assert(numEntts);

    pTransform_->ids.get_idxs(ids, numEntts, s_Idxs);

    outDirections.resize(numEntts);
    const size numRecords = pTransform_->ids.size();

    // get directions by idxs
    for (int i = 0; const index idx : s_Idxs)
    {
        assert(idx > 0 && idx < numRecords);
        outDirections[i++] = GetDirByIdx(idx);
    }
}

//---------------------------------------------------------
// Desc:  get arr of uniform scales of entities by input IDs
//---------------------------------------------------------
void TransformSystem::GetUniformScales(
    const EntityID* ids,
    const size numEntts,
    cvector<float>& outScales)
{
    assert(ids);
    assert(numEntts);

    pTransform_->ids.get_idxs(ids, numEntts, s_Idxs);

    outScales.resize(numEntts);
    const size numRecords = pTransform_->ids.size();

    // get uniform scales by idxs
    for (int i = 0; const index idx : s_Idxs)
    {
        assert(idx > 0 && idx < numRecords);
        outScales[i++] = pTransform_->posAndScale[idx].w;   // uniform scale values (float) is packed into float4 in the w-component
    }
}

//---------------------------------------------------------
// Desc:  get positions and directions as float3 of entities by input ids
//---------------------------------------------------------
void TransformSystem::GetPositionsAndDirections(
    const EntityID* ids,
    const size numEntts,
    cvector<XMFLOAT3>& outPositions,
    cvector<XMFLOAT3>& outDirections)
{
    assert(ids);
    assert(numEntts > 0);

    outPositions.resize(numEntts);
    outDirections.resize(numEntts);

    pTransform_->ids.get_idxs(ids, numEntts, s_Idxs);
    const size numRecords = pTransform_->ids.size();

    // get positions by idxs
    for (int i = 0; const index idx : s_Idxs)
    {
        assert(idx > 0 && idx < numRecords);
        const XMFLOAT4& p = pTransform_->posAndScale[idx];
        outPositions[i++] = { p.x, p.y, p.z };
    }

    for (int i = 0; const index idx : s_Idxs)
    {
        DirectX::XMStoreFloat3(&outDirections[i], GetDirByIdx(idx));
        ++i;
    }       
}

//---------------------------------------------------------
// Desc:  adjust position of each input entity by the same offset
//---------------------------------------------------------
bool TransformSystem::AdjustPositions(
    const EntityID* ids,
    const size numEntts,
    const XMFLOAT3& offset)
{
    assert(ids);
    assert(numEntts > 0);

    // get idxs by ids
    Transform& comp = *pTransform_;
    comp.ids.get_idxs(ids, numEntts, s_Idxs);

    const size numRecords = pTransform_->ids.size();

    // update positions by idxs
    for (const index idx : s_Idxs)
    {
        assert(idx > 0 && idx < numRecords);
        XMFLOAT4& p = comp.posAndScale[idx];
        p.x += offset.x;
        p.y += offset.y;
        p.z += offset.z;
    }

    // update worlds by idxs
    for (const index idx : s_Idxs)
    {
        float* posW = comp.worlds[idx].r[3].m128_f32;
        posW[0] += offset.x;
        posW[1] += offset.y;
        posW[2] += offset.z;
    }

    // update inverse worlds by idxs
    for (const index idx : s_Idxs)
    {
        comp.invWorlds[idx] = XMMatrixInverse(nullptr, comp.worlds[idx]);
#if 0
        float* invPosW = comp.invWorlds[idx].r[3].m128_f32;
        invPosW[0] -= offset.x;
        invPosW[1] -= offset.y;
        invPosW[2] -= offset.z;
#endif
    }

    return true;
}

//---------------------------------------------------------
// Desc:  update position for each input entity by ID
//---------------------------------------------------------
bool TransformSystem::SetPositions(
    const EntityID* ids,
    const size numEntts,
    const XMFLOAT3* positions)
{
    assert(ids);
    assert(numEntts > 0);
    assert(positions);

    // find idxs by ids
    Transform& comp = *pTransform_;
    comp.ids.get_idxs(ids, numEntts, s_Idxs);

    const size numRecords = pTransform_->ids.size();

    // update positions by idxs
    for (int i = 0; const index idx : s_Idxs)
    {
        assert(idx > 0 && idx < numRecords);

        XMFLOAT4& p = comp.posAndScale[idx];
        p.x = positions[i].x;
        p.y = positions[i].y;
        p.z = positions[i].z;
        i++;
    }

    // update world matrices and its inverses
    for (int i = 0; const index idx : s_Idxs)
    {
        const XMFLOAT3& p = positions[i];
        comp.worlds[idx].r[3]    = { p.x,  p.y,  p.z, 1.0f };
        comp.invWorlds[idx].r[3] = {-p.x, -p.y, -p.z, 1.0f };
    }

    return true;
}

//---------------------------------------------------------
// rotate each input entity around itself using input rotation quat(axis, angle)
// 1. rotate the direction vector
// 2. update the world matrix using quaternion
// 3. recompute the world inverse matrix
//---------------------------------------------------------
bool TransformSystem::RotateLocalSpacesByQuat(const EntityID* ids,
                                              const size numEntts,
                                              const XMVECTOR& quat)
{
    assert(ids);
    assert(numEntts > 0);

    Transform& comp = *pTransform_;
    comp.ids.get_idxs(ids, numEntts, s_Idxs);

    const XMVECTOR Q = XMQuaternionNormalize(quat);

    // update rotation quaternions
    for (const index idx : s_Idxs)
    {
        XMVECTOR& quatDst = pTransform_->rotQuats[idx];
        quatDst = XMQuaternionMultiply(quatDst, Q);
        XMQuaternionNormalize(quatDst);
    }

    // rotate the worlds (so entt rotates around itself)
    const XMMATRIX R = XMMatrixRotationQuaternion(Q);

    for (const index idx : s_Idxs)
    {
        XMMATRIX& W = comp.worlds[idx];
        const XMVECTOR t = W.r[3];          // store translation
                                            
        W.r[3] = { 0,0,0,1 };               // no translation
        W *= R;
        W.r[3] = t;                         // move to original position

        comp.invWorlds[idx] = XMMatrixInverse(nullptr, W);
    }

    return true;
}


//*****************************************************************************
//*****************************************************************************
//                   WORLD MATRIX: BUILD, GET, SET
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// Desc:  1. setup new transformation parameters for entity by ID
//        2. rebuild a world matrix + inverse world matrix for this entity
// Args:  p - position
//        q - rotation quaternion
//        s - uniform scale
//---------------------------------------------------------
void TransformSystem::BuildWorld(
    const EntityID id,
    const Vec3& p,
    const Vec4& q,
    const float s)
{
    const index idx = GetIdx(id);
    if (idx == 0)
        return;

    // update transformation data
    pTransform_->posAndScale[idx] = { p.x, p.y, p.z, s };
    pTransform_->rotQuats[idx] = XMQuaternionNormalize({ q.x, q.y, q.z, q.w });

    RebuildWorldByIdx(idx);
}

//---------------------------------------------------------
// rebuild a world matrix + inverse world matrix for entity by index
//---------------------------------------------------------
void TransformSystem::RebuildWorldByIdx(const index idx)
{
    assert(idx >= 0 && idx < pTransform_->ids.size());

    const XMFLOAT4& p = pTransform_->posAndScale[idx];
    XMMATRIX& W = pTransform_->worlds[idx];

    W = XMMatrixScaling(p.w, p.w, p.w) *
        XMMatrixRotationQuaternion(pTransform_->rotQuats[idx]) *
        XMMatrixTranslation(p.x, p.y, p.z);

    pTransform_->invWorlds[idx] = XMMatrixInverse(nullptr, W);
}

//---------------------------------------------------------
// Desc:  return a world matrix of entt by ID
//---------------------------------------------------------
const DirectX::XMMATRIX& TransformSystem::GetWorld(const EntityID id) const
{
    return pTransform_->worlds[GetIdx(id)];
}

//---------------------------------------------------------
// Desc:  return an inverse world matrix of entt by ID
//---------------------------------------------------------
const DirectX::XMMATRIX& TransformSystem::GetInvWorld(const EntityID id) const
{
    return pTransform_->invWorlds[GetIdx(id)];
}

//---------------------------------------------------------
// Desc:  get arr of world matrices by input entities IDs
//---------------------------------------------------------
void TransformSystem::GetWorlds(
    const EntityID* ids,
    const size numEntts,
    cvector<DirectX::XMMATRIX>& outWorlds)
{
    assert(ids);
    assert(numEntts > 0);

    pTransform_->ids.get_idxs(ids, numEntts, s_Idxs);
    pTransform_->worlds.get_data_by_idxs(s_Idxs, outWorlds);
}

//---------------------------------------------------------
// Desc:  get arr of inverse world matrices by input entities IDs
//---------------------------------------------------------
void TransformSystem::GetInverseWorlds(
    const EntityID* ids,
    const size numEntts,
    cvector<DirectX::XMMATRIX>& outInvWorlds)
{
    assert(ids);
    assert(numEntts);

    pTransform_->ids.get_idxs(ids, numEntts, s_Idxs);
    pTransform_->invWorlds.get_data_by_idxs(s_Idxs, outInvWorlds);
}


//*****************************************************************************
//*****************************************************************************
//                          PRIVATE HELPERS
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// Desc:  store transformation data of input entities into the Transform component
//---------------------------------------------------------
bool TransformSystem::AddRecordsHelper(
    const EntityID* ids,
    const XMFLOAT3* positions,
    const XMVECTOR* rotQuats,
    const float* scales,
    const size numEntts)
{
    assert(ids);
    assert(positions);
    assert(rotQuats);
    assert(scales);
    assert(numEntts > 0);

    Transform& comp = *pTransform_;

    if (comp.ids.binary_search(ids, numEntts))
    {
        LogErr(LOG, "there is already a record with some input ID");
        return false;
    }

    comp.ids.get_insert_idxs(ids, numEntts, s_Idxs);

    // execute indices correction (so we will insert data into proper positions)
    for (index i = 0; i < s_Idxs.size(); ++i)
        s_Idxs[i] += i;

    // store ids
    for (index i = 0; const index idx : s_Idxs)
        comp.ids.insert_before(idx, ids[i++]);

    // store positions + uniform scales:
    // x,y,z - pos; w - scale
    for (index i = 0; i < numEntts; ++i)
    {
        const XMFLOAT3& p = positions[i];
        comp.posAndScale.insert_before(s_Idxs[i], { p.x, p.y, p.z, scales[i] });
    }

    // normalize all the input rotation quaternions and store them into the component
    for (index i = 0; i < numEntts; ++i)
    {
        comp.rotQuats.insert_before(s_Idxs[i], XMQuaternionNormalize(rotQuats[i]));
    }
        

    // ----------------------------------------------------

    // compute a world matrix and store it
    // and also compute an inverse world matrix and store it as well
    for (index i = 0; i < numEntts; ++i)
    {
        const XMFLOAT3& p = positions[i];
        const XMVECTOR  q = XMQuaternionNormalize(rotQuats[i]);
        const float     s = scales[i];

        // world = S * R * T
        const XMMATRIX W = XMMatrixScaling(s, s, s) *
                           XMMatrixRotationQuaternion(q) *
                           XMMatrixTranslation(p.x, p.y, p.z);

        comp.worlds.insert_before(s_Idxs[i], W);
        comp.invWorlds.insert_before(s_Idxs[i], XMMatrixInverse(nullptr, W));
    }

    return true;
}

//---------------------------------------------------------
// return valid idx if there is an entity by such ID;
// or return 0 if there is no such entity (index to "invalid" data)
//---------------------------------------------------------
index TransformSystem::GetIdx(const EntityID id) const
{
    Transform& t = *pTransform_;
    const index idx = t.ids.get_idx(id);

    if (idx > 0 && idx < t.ids.size() && t.ids[idx] == id)
        return id;

    LogErr(LOG, ERR_INVALID_ID, id);
    return 0;       // index to "invalid" data
}

//---------------------------------------------------------
// get direction of an entity by index 
//---------------------------------------------------------
DirectX::XMVECTOR TransformSystem::GetDirByIdx(const index idx) const
{
    assert(idx >= 0 && idx < pTransform_->rotQuats.size());

    // apply rotation quaternion to the default direction (+Z-forward)
    const XMVECTOR& q = pTransform_->rotQuats[idx];
    return TransformVecWithQuat(q, XMQuaternionConjugate(q), { 0,0,1,0 });
}


} // namespace ECS
