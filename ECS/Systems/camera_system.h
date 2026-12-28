/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: camera_system.h
    Desc:     ECS system to handle cameras
    Created:  14.01.25 by DimaSkup
\**********************************************************************************/
#pragma once

#include <math/vec2.h>
#include "../Components/camera.h"
#include <camera_params.h>
#include "../Systems/transform_system.h"
#include "../Systems/collider_system.h"

namespace ECS
{

class CameraSystem
{
public:
    CameraSystem(Camera* pCameraComponent,
                 TransformSystem* pTransformSys,
                 ColliderSystem* pColliderSys);

    ~CameraSystem();

    const DirectX::XMMATRIX& UpdateView(const EntityID id);

    void GetCameraParams(const EntityID camId, CameraParams& outParams) const;

    void     SetActiveCamera(const EntityID id);
    EntityID GetActiveCamera() const;

    void FocusOnEntity(const EntityID camId, const EntityID targetId);

    bool AddRecord   (const EntityID id, const CameraData& data);
    void RemoveRecord(const EntityID id);

    void Strafe      (const EntityID id, const float dist);
    void Walk        (const EntityID id, const float dist);
    void MoveUp      (const EntityID id, const float dist);

    void Pitch       (const EntityID id, const float angle);
    void RotateY     (const EntityID id, const float angle);

    //----------------------------------------------------
    // transformation between spaces
    //----------------------------------------------------
    Vec2 WorldToScreen(const EntityID camId, const Vec3& worldPos) const;

    void ScreenToView(const EntityID camId,
                      const int screenX,
                      const int screenY,
                      DirectX::XMVECTOR& outRayOrigin,
                      DirectX::XMVECTOR& outRayDir) const;

    void ScreenToWorld(const EntityID camId,
                       const int screenX,
                       const int screenY,
                       DirectX::XMVECTOR& outRayOrigin,
                       DirectX::XMVECTOR& outRayDir) const;

    //----------------------------------------------------
    // getters
    //----------------------------------------------------

    const CameraData& GetData(const EntityID id) const
    {
        return (HasEntt(id)) ? pCamera_->data[id] : pCamera_->data[0];
    }

    const DirectX::XMMATRIX& GetBaseView   (const EntityID id) const; 
    const DirectX::XMMATRIX& GetView       (const EntityID id) const; 
    const DirectX::XMMATRIX& GetInverseView(const EntityID id) const; 
    const DirectX::XMMATRIX& GetProj       (const EntityID id) const; 
    const DirectX::XMMATRIX& GetOrtho      (const EntityID id) const; 

    const DirectX::XMMATRIX  GetViewProj   (const EntityID id) const;

    // get camera basis vectors
    const DirectX::XMVECTOR  GetPosVec     (const EntityID id) const; 
    const DirectX::XMVECTOR  GetLookVec    (const EntityID id) const; 
    const DirectX::XMVECTOR  GetRightVec   (const EntityID id) const; 

    void SetPos               (const EntityID id, const Vec3& p);     
    Vec3 GetPos               (const EntityID id) const;              
    Vec3 GetLookDir           (const EntityID id) const;

    // get frustum properties
    float GetAspect                  (const EntityID id) const;
    float GetNearZ                   (const EntityID id) const;
    float GetFarZ                    (const EntityID id) const;
    float GetFovY                    (const EntityID id) const;
    float GetFovX                    (const EntityID id) const;

    // get near and far plane dimensions in view space coordinates
    float GetNearWndWidth            (const EntityID id) const;
    float GetFarWndWidth             (const EntityID id) const;
    float GetNearWndHeight           (const EntityID id) const;
    float GetFarWndHeight            (const EntityID id) const;


    //----------------------------------------------------
    // setters
    //----------------------------------------------------
    void SetAspectRatioForEachCamera(const Vec2 viewportSize);
    void SetAspectRatio   (const EntityID id, const Vec2 viewportSize);
    void SetBaseViewMatrix(const EntityID id, const DirectX::XMMATRIX& baseView);

    void SetupProjection(
        const EntityID id,
        const float fovY,
        const float viewportWidth,
        const float viewportHeight,
        const float nearZ,
        const float farZ);

    void SetupOrthographicMatrix(
        const EntityID id,
        const float viewWidth,
        const float viewHeight,
        const float nearZ,
        const float farZ);
  
    void SetRightVec       (const EntityID id, const DirectX::XMVECTOR& right);
    void UseLookAtPoint    (const EntityID id, const bool onOff);
    bool IsUsingLookAtPoint(const EntityID id) const;

    void SetLookAtPoint(const EntityID id, float x, float y, float z);
    void SetLookAtPoint(const EntityID id, const Vec3 lookAt);
    Vec3 GetLookAtPoint(const EntityID id) const;

private:

    bool HasEntt(const EntityID id) const;

private:
    Camera*          pCamera_          = nullptr;
    TransformSystem* pTransformSys_    = nullptr;
    ColliderSystem*  pColliderSys_     = nullptr;
    EntityID         activeCamId_      = INVALID_ENTT_ID;   // currently active camera (it can be player's camers, editor's camera, etc.)
};


//---------------------------------------------------------
// INLINE FUNCTIONS
//---------------------------------------------------------
inline void CameraSystem::SetActiveCamera(const EntityID id)
{
    if (HasEntt(id))
        activeCamId_ = id;
}

inline EntityID CameraSystem::GetActiveCamera() const
{
    return activeCamId_;
}

inline const DirectX::XMMATRIX& CameraSystem::GetBaseView(const EntityID id) const
{
    return GetData(id).baseView;
}

inline const DirectX::XMMATRIX& CameraSystem::GetView(const EntityID id) const
{
    return GetData(id).view;
}

inline const DirectX::XMMATRIX& CameraSystem::GetInverseView(const EntityID id) const
{
    return GetData(id).invView;
}

inline const DirectX::XMMATRIX& CameraSystem::GetProj(const EntityID id) const
{
    return GetData(id).proj;
}

inline const DirectX::XMMATRIX& CameraSystem::GetOrtho(const EntityID id) const
{
    return GetData(id).ortho;
}

inline const DirectX::XMMATRIX CameraSystem::GetViewProj(const EntityID id) const
{
    if (!HasEntt(id))
        DirectX::XMMatrixIdentity();

    return (pCamera_->data[id].view * pCamera_->data[id].proj);
}

// get camera basis vectors
inline const DirectX::XMVECTOR CameraSystem::GetPosVec(const EntityID id) const
{
    return pTransformSys_->GetPosXmVec(id);
}

inline const DirectX::XMVECTOR CameraSystem::GetLookVec(const EntityID id) const
{
    return pTransformSys_->GetDirXmVec(id);
}

inline const DirectX::XMVECTOR CameraSystem::GetRightVec(const EntityID id) const
{
    return GetData(id).right;
}

inline void CameraSystem::SetPos(const EntityID id, const Vec3& p)
{
    pTransformSys_->SetPos(id, p);
}

inline Vec3 CameraSystem::GetPos(const EntityID id) const
{
    return pTransformSys_->GetPosVec3(id);
}

inline float CameraSystem::GetNearZ(const EntityID id) const
{
    return GetData(id).nearZ;
}

inline float CameraSystem::GetFarZ(const EntityID id) const
{
    return GetData(id).farZ;
}

inline float CameraSystem::GetFovY(const EntityID id) const
{
    return GetData(id).fovY;
}

inline float CameraSystem::GetFovX(const EntityID id) const
{
    return 2.0f * atanf(0.5f * GetNearWndWidth(id) / GetNearZ(id));
}

// get near and far plane dimensions in view space coordinates
inline float CameraSystem::GetNearWndWidth(const EntityID id) const
{
    return GetAspect(id) * GetNearWndHeight(id);
}

inline float CameraSystem::GetFarWndWidth(const EntityID id) const
{
    return GetAspect(id) * GetFarWndHeight(id);
}

inline float CameraSystem::GetNearWndHeight(const EntityID id) const
{
    return GetData(id).nearWndHeight;
}

inline float CameraSystem::GetFarWndHeight(const EntityID id) const
{
    return GetData(id).farWndHeight;
}

//---------------------------------------------------------
// return true if there is a camera with ID or false in another case
//---------------------------------------------------------
inline bool CameraSystem::HasEntt(const EntityID id) const
{
    if (pCamera_->data.contains(id) && id != INVALID_ENTT_ID)
        return true;

    LogErr(LOG, "no camera with ID: %d", id);
    return false;
}

} // namespace
