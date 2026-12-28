/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: camera_system.cpp
    Desc:     ECS system to handle cameras
    Created:  14.01.25 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "math_dx_converters.h"
#include "camera_system.h"
#include <math/vec_functions.h>

#pragma warning (disable : 4996)
using namespace DirectX;


namespace ECS
{

//---------------------------------------------------------
// default constructor / destructor
//---------------------------------------------------------
CameraSystem::CameraSystem(
    Camera* pCameraComponent,
    TransformSystem* pTransformSys,
    ColliderSystem* pColliderSys)
    :
    pCamera_(pCameraComponent),
    pTransformSys_(pTransformSys),
    pColliderSys_(pColliderSys)
{
    assert(pCameraComponent);
    assert(pTransformSys);
    assert(pColliderSys);
}

CameraSystem::~CameraSystem() 
{
}

//---------------------------------------------------------
// Desc:  collect params of the camera by id
//---------------------------------------------------------
void CameraSystem::GetCameraParams(const EntityID camId, CameraParams& outParams) const
{
    memset(&outParams, 0, sizeof(outParams));

    const XMFLOAT3&   pos  = pTransformSys_->GetPosFloat3(camId);
    const CameraData& data = GetData(camId);

    const float* viewMat = data.view.r[0].m128_f32;
    const float* invView = data.invView.r[0].m128_f32;
    const float* projMat = data.proj.r[0].m128_f32;

    outParams.posX           = pos.x;
    outParams.posY           = pos.y;
    outParams.posZ           = pos.z;

    outParams.viewportWidth  = data.viewportWidth;
    outParams.viewportHeight = data.viewportHeight;
    outParams.zn             = data.nearZ;
    outParams.zf             = data.farZ;

    const float ratio = data.viewportWidth / data.viewportHeight;
    outParams.fov = 2.0f * atanf(0.5f * ratio * data.nearWndHeight / data.nearZ);

    memcpy(outParams.view,    viewMat, sizeof(float) * 16);
    memcpy(outParams.invView, invView, sizeof(float) * 16);
    memcpy(outParams.proj,    projMat, sizeof(float) * 16);
}

//---------------------------------------------------------
// focus the camera (by camId) on entity (by targetId)
//---------------------------------------------------------
void CameraSystem::FocusOnEntity(const EntityID camId, const EntityID targetId)
{
    if (!HasEntt(camId))
        return;

    const Sphere& sph = pColliderSys_->GetWorldSphere(targetId);

    // rotate the camera towards the selected entt
    const Vec3 lookAt = sph.center;
    SetLookAtPoint(camId, lookAt);

    // place the camera at some distance from the selected entt
    const Vec3          camPos = GetPos(camId);
    const Vec3         lookDir = Vec3Normalize(lookAt - camPos);
    const float distFromLookAt = sph.radius * 2.0f;

    SetPos(camId, lookAt - lookDir * distFromLookAt);
    pTransformSys_->SetDir(camId, lookDir);
}

// =================================================================================
//                        public API: add / remove
// =================================================================================

//---------------------------------------------------------
// Desc:  bind a camera for entity by ID
// Ret:   false - if we fucked up
//---------------------------------------------------------
bool CameraSystem::AddRecord(const EntityID id, const CameraData& data)
{
    if (pCamera_->data.contains(id))
    {
        LogErr(LOG, "can't add a new record; there is already such by ID: %ud", id);
        return false;
    }

    // make a record and setup proj matrix
    pCamera_->data.emplace(id, data);
    SetupProjection(id, data.fovY, data.viewportWidth, data.viewportHeight, data.nearZ, data.farZ);

    // setup the "base view matrix" which is used for 2D rendering
    const DirectX::XMMATRIX& editorCamView = UpdateView(id);
    SetBaseViewMatrix(id, editorCamView);

    return true;
}

///////////////////////////////////////////////////////////

void CameraSystem::RemoveRecord(const EntityID id)
{
    if (pCamera_->data.erase(id) == 0)
    {
        LogErr(LOG, "can't remove (there is no camera by ID: %ld)", id);
    }
}

//---------------------------------------------------------
// offset the camera along its "right" vector;
// go right if positive distance, or left if negative distance
//---------------------------------------------------------
void CameraSystem::Strafe(const EntityID id, const float d)
{
    const XMVECTOR  s   = XMVectorReplicate(d);
    const XMVECTOR& R   = GetRightVec(id);
    const XMVECTOR& pos = pTransformSys_->GetPosXmVec(id);

    // pos += d * right_vec
    pTransformSys_->SetPos(id, XMVectorMultiplyAdd(s, R, pos));
}

//---------------------------------------------------------
// offset the camera along its direction vector
// forward (positive distance) or backward (negative distance)
//---------------------------------------------------------
void CameraSystem::Walk(const EntityID id, const float d)
{
    const XMVECTOR s = XMVectorReplicate(d);
    XMVECTOR pos;
    XMVECTOR look;

    // pos += d * look_vec
    pTransformSys_->GetPosAndDir(id, pos, look);
    pTransformSys_->SetPos(id, XMVectorMultiplyAdd(s, look, pos));
}

//---------------------------------------------------------
// move the camera up/down by distance d
//---------------------------------------------------------
void CameraSystem::MoveUp(const EntityID id, const float d)
{
    const XMVECTOR s   = XMVectorReplicate(d);
    const XMVECTOR pos = pTransformSys_->GetPosXmVec(id);

    // pos_ += d * world_up_vec
    pTransformSys_->SetPos(id, XMVectorMultiplyAdd(s, { 0,1,0 }, pos));
}

//---------------------------------------------------------
// rotate the look vector about the view space right vector
//---------------------------------------------------------
void CameraSystem::Pitch(const EntityID id, const float angle)
{
    const XMVECTOR Q = DirectX::XMQuaternionRotationAxis(GetRightVec(id), angle);
    pTransformSys_->RotateLocalSpaceByQuat(id, Q);
}

//---------------------------------------------------------
// rotate the basis vectors (right and look) about the world's y-axis
//---------------------------------------------------------
void CameraSystem::RotateY(const EntityID id, const float angle)
{
    const XMVECTOR Q    = DirectX::XMQuaternionRotationAxis({ 0,1,0 }, angle);
    const XMVECTOR invQ = DirectX::XMQuaternionConjugate(Q);

    // update right vector of the camera: rotated_vec = inv_quat * vec * quat
    const XMVECTOR tmpVec = XMQuaternionMultiply(invQ, GetRightVec(id));
    SetRightVec(id, XMQuaternionMultiply(tmpVec, Q));

    // update look vector (direction)
    pTransformSys_->RotateLocalSpaceByQuat(id, Q);
}


//*****************************************************************************
//*****************************************************************************
//                   TRANSFORMATION BETWEEN SPACES
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// convert a 3D world point into 2D screen coords
// (with applying projection matrix + perspective division)
//---------------------------------------------------------
Vec2 CameraSystem::WorldToScreen(const EntityID camId, const Vec3& worldPos) const
{
    if (!HasEntt(camId))
        return Vec2(-1, -1);

    // world space => clip space
    const CameraData&  data = GetData(camId);
    const XMVECTOR p        = { worldPos.x, worldPos.y, worldPos.z, 1.0f };
    const XMVECTOR clipPos  = XMVector4Transform(p, data.view * data.proj);

    // clip space => NDC
    XMFLOAT3 ndc;
    XMStoreFloat3(&ndc, XMVectorDivide(clipPos, XMVectorSplatW(clipPos)));

    // NDC => screen pixels
    return {
        (ndc.x + 1.0f) * 0.5f * data.viewportWidth,
        (1.0f - ndc.y) * 0.5f * data.viewportHeight
    };
}

//---------------------------------------------------------
// convert a 2D screen coords into  a3D ray in view space (of camera by camId)
//---------------------------------------------------------
void CameraSystem::ScreenToView(
    const EntityID camId,
    const int screenX,
    const int screenY,
    DirectX::XMVECTOR& outRayOrigin,
    DirectX::XMVECTOR& outRayDir) const
{
    const ECS::CameraData& camData = GetData(camId);

    // clamp input coordinates to the viewport area
    const float sx = clampf((float)screenX, 0.0f, camData.viewportWidth);
    const float sy = clampf((float)screenY, 0.0f, camData.viewportHeight);

    // screen -> NDC
    const Vec2 ndc = {
        (+2.0f * sx / camData.viewportWidth  - 1.0f),
        (-2.0f * sy / camData.viewportHeight + 1.0f)
    };

    // NDC -> view space
    const float vx = ndc.x / XMVectorGetX(camData.proj.r[0]);
    const float vy = ndc.y / XMVectorGetY(camData.proj.r[1]);

    // ray definition in view space
    outRayOrigin = { 0,0,0,1 };
    outRayDir    = { vx, vy, 1, 0 };
}

//---------------------------------------------------------
// convert a 2D screen coords into a 3D ray in world space (of camera by camId)
//---------------------------------------------------------
void CameraSystem::ScreenToWorld(
    const EntityID camId,
    const int screenX,
    const int screenY,
    DirectX::XMVECTOR& outRayOrigin,
    DirectX::XMVECTOR& outRayDir) const
{
    // get ray in view space
    ScreenToView(camId, screenX, screenY, outRayOrigin, outRayDir);

    // transform ray into world space
    const ECS::CameraData& camData = GetData(camId);
    outRayOrigin = XMVector3TransformCoord(outRayOrigin, camData.invView);
    outRayDir    = XMVector3Normalize(XMVector3TransformNormal(outRayDir, camData.invView));
}

//---------------------------------------------------------
// update aspect ratio and perspective projection for all the cameras
// (we do it when resize the window)
//---------------------------------------------------------
void CameraSystem::SetAspectRatioForEachCamera(const Vec2 viewportSize)
{
    for (auto& it : pCamera_->data)
    {
        if (it.first != INVALID_ENTT_ID)
            SetAspectRatio(it.first, viewportSize);
    }
}

//---------------------------------------------------------
// update aspect ratio and perspective projection of camera by ID
//---------------------------------------------------------
void CameraSystem::SetAspectRatio(const EntityID id, const Vec2 viewportSize)
{
    assert(viewportSize.w > 0);
    assert(viewportSize.h > 0);

    if (!HasEntt(id))
        return;

    CameraData& data = pCamera_->data.at(id);
    data.viewportWidth = viewportSize.w;
    data.viewportHeight = viewportSize.h;

    const float aspect = viewportSize.w / viewportSize.h;

    // update the projection and orthographic matrices
    data.proj  = XMMatrixPerspectiveFovLH(data.fovY, aspect, data.nearZ, data.farZ);
    data.ortho = XMMatrixOrthographicLH(viewportSize.w, viewportSize.h, data.nearZ, data.farZ);
}

//---------------------------------------------------------
// setup a view matrix which is used for 2D rendering
//---------------------------------------------------------
void CameraSystem::SetBaseViewMatrix(const EntityID id, const XMMATRIX& baseView)
{
    if (HasEntt(id))
        pCamera_->data[id].baseView = baseView;
}

//---------------------------------------------------------
// setup the projection matrix and frustum properties
//---------------------------------------------------------
void CameraSystem::SetupProjection(
    const EntityID id,
    const float fovY,
    const float viewportWidth,
    const float viewportHeight,
    const float nearZ,
    const float farZ)
{
    assert(id != INVALID_ENTT_ID);
    assert(fovY >= 0);
    assert(viewportWidth > 0);
    assert(viewportHeight > 0);
    assert(nearZ >= 0);
    assert(farZ > nearZ);

    if (!HasEntt(id))
        return;

    CameraData& data = pCamera_->data[id];
    data.nearZ          = nearZ;
    data.farZ           = farZ;
    data.viewportWidth  = viewportWidth;
    data.viewportHeight = viewportHeight;
    data.fovY           = fovY;

    const float aspect = viewportWidth / viewportHeight;
    data.proj = XMMatrixPerspectiveFovLH(fovY, aspect, nearZ, farZ);

    data.nearWndHeight = 2.0f * nearZ * tanf(0.5f * fovY);
    data.farWndHeight  = 2.0f * farZ  * tanf(0.5f * fovY);
}

//---------------------------------------------------------
// Init the orthographic matrix for 2D rendering
//---------------------------------------------------------
void CameraSystem::SetupOrthographicMatrix(
    const EntityID id,
    const float viewportW,      // viewport width
    const float viewportH,      // viewport height
    const float zn,             // near Z
    const float zf)             // far Z
{
    assert(id != INVALID_ENTT_ID);
    assert(viewportW > 0 && viewportH > 0);
    assert(zn >= 0);
    assert(zf > zn);

    if (!HasEntt(id))
        return;

    pCamera_->data[id].ortho = XMMatrixOrthographicLH(viewportW, viewportH, zn, zf);
}

//---------------------------------------------------------
// Desc:   recompute view matrix based on camera position, direction, up vector
// Args:   - id:  camera's view matrix of this entity will be updated
//---------------------------------------------------------
const XMMATRIX& CameraSystem::UpdateView(const EntityID id)
{
    if (!HasEntt(id))
        return pCamera_->data[0].view;

    CameraData& camData = pCamera_->data[id];

    // view matrix is calculated using a specific look at world-space point
    if (camData.bUseLookAtPoint)
    {
        const XMVECTOR eye = pTransformSys_->GetPosXmVec(id);
        camData.view = XMMatrixLookAtLH(eye, camData.target, camData.up);
    }

    // view matrix is calculated using position, look direction, and up vector
    else
    {

        XMVECTOR P;   // camera's position
        XMVECTOR L;   // camera's direction

        pTransformSys_->GetPosAndDir(id, P, L);

        // make look vector unit length
        L = XMVector3Normalize(L);

        // camera's up vector: by default 
        XMVECTOR U = { 0,1,0,0 };

        // compute camera's right vector (cross: look X world_up)
        XMVECTOR R = XMVector3Normalize(XMVector3Cross(U, L));

        // camera's up vector: L, R already ortho-normal, so no need to normalize cross product
        U = XMVector3Cross(L, R);


        // fill in the view matrix entries
        float x = -XMVectorGetX(XMVector3Dot(P, R));
        float y = -XMVectorGetX(XMVector3Dot(P, U));
        float z = -XMVectorGetX(XMVector3Dot(P, L));

        XMFLOAT3 right;
        XMFLOAT3 up;
        XMFLOAT3 look;
        XMStoreFloat3(&right, R);
        XMStoreFloat3(&up, U);
        XMStoreFloat3(&look, L);

        camData.right = R;

        camData.view =
        {
            right.x,   up.x,   look.x,    0,
            right.y,   up.y,   look.y,    0,
            right.z,   up.z,   look.z,    0,
                  x,      y,        z,    1
        };
    }

    // compute inverse view matrix
    camData.invView = XMMatrixInverse(nullptr, camData.view);

    return camData.view;
}

// =================================================================================
// Get camera's position/direction/vectors data
// =================================================================================

//---------------------------------------------------------
// get direction vector of the camera
//---------------------------------------------------------
Vec3 CameraSystem::GetLookDir(const EntityID id) const
{
    return pTransformSys_->GetDirVec3(id);
}

//---------------------------------------------------------
// setup the right vector of a camera by ID
//---------------------------------------------------------
void CameraSystem::SetRightVec(const EntityID id, const XMVECTOR& right)
{
    if (HasEntt(id))
        pCamera_->data[id].right = DirectX::XMVector3Normalize(right);
}

//---------------------------------------------------------
// enable/disable using look_at point for camera by ID
// (the way for building the view matrix will differ for each case)
//---------------------------------------------------------
void CameraSystem::UseLookAtPoint(const EntityID id, const bool onOff)
{
    if (HasEntt(id))
        pCamera_->data[id].bUseLookAtPoint = onOff;
}

//---------------------------------------------------------
// are we using a look_at point for camera by ID ?
//---------------------------------------------------------
bool CameraSystem::IsUsingLookAtPoint(const EntityID id) const
{
    if (HasEntt(id))
        return pCamera_->data[id].bUseLookAtPoint;

    return false;
}

//---------------------------------------------------------
// setup a look_at point in world space for camera by input ID
//---------------------------------------------------------
void CameraSystem::SetLookAtPoint(const EntityID id, float x, float y, float z)
{
    if (HasEntt(id))
        pCamera_->data[id].target = { x,y,z };
}

//---------------------------------------------------------

void CameraSystem::SetLookAtPoint(const EntityID id, const Vec3 lookAt)
{
    SetLookAtPoint(id, lookAt.x, lookAt.y, lookAt.z);
}

//---------------------------------------------------------
// return a look_at point in world space for camera by input ID
//---------------------------------------------------------
Vec3 CameraSystem::GetLookAtPoint(const EntityID id) const
{
    if (!HasEntt(id))
        return Vec3{ 0,0,1 };

    const CameraData& data = pCamera_->data[id];
    return ToVec3(data.target);
}

//---------------------------------------------------------
// get aspect ratio of the camera's viewport
//---------------------------------------------------------
float CameraSystem::GetAspect(const EntityID id) const
{
    const CameraData& data = GetData(id);
    return data.viewportWidth / data.viewportHeight;
}


} // namespace



