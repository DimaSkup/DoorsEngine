/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  player_system.h
    Desc:      an ECS system to handle First-Person-Shooter (FPS) player's data
    Created:   by DimaSkup
\**********************************************************************************/
#pragma once

#include "../Components/player.h"
#include "../Systems/transform_system.h"
#include "../Systems/camera_system.h"
#include "../Systems/hierarchy_system.h"
#include "../Systems/weapon_system.h"
#include <assert.h>

namespace ECS
{
   
class PlayerSystem
{
private:
    static const uint MAX_NUM_PLAYER_WEAPONS = 8;

public:

    void SetMoveDir(const Vec3 direction);

public:
    PlayerSystem(
        TransformSystem* pTransformSys,
        CameraSystem*    pCameraSys,
        HierarchySystem* pHierarchySys,
        WeaponSystem*    pWeaponSys);

    void Update(const float deltaTime);

    PlayerData& GetData() { return data_; }
    void SetPlayer(const EntityID id) { playerID_ = id; }

    

    void          SetActiveWeaponId(const EntityID id)       { data_.activeWeaponId = id; }
    EntityID      GetActiveWeaponId()                  const { return data_.activeWeaponId; }
    const Weapon& GetActiveWeapon()                    const { return pWeaponSys_->GetWeaponById(GetActiveWeaponId()); }

    EntityID          GetPlayerID()  const { return playerID_; }
    DirectX::XMFLOAT3 GetPosition()  const { return pTransformSys_->GetPosFloat3(playerID_); }
    DirectX::XMFLOAT3 GetDirection() const { return pTransformSys_->GetDirFloat3(playerID_); }
    DirectX::XMVECTOR GetPosXmVec()  const { return pTransformSys_->GetPosXmVec(playerID_); }
    DirectX::XMVECTOR GetDirXmVec()  const { return pTransformSys_->GetDirXmVec(playerID_); }

    

    // setup jump
    float    GetJumpOffset()         const { return data_.jumpOffset; }
    float    GetOffsetOverTerrain()  const { return data_.offsetOverTerrain; }
    float    GetJumpMaxHeight()      const { return data_.jumpMaxHeight; }

    constexpr uint64 GetFlagsMove() const { return (MOVE_FORWARD | MOVE_BACK | MOVE_RIGHT | MOVE_LEFT | MOVE_UP | MOVE_DOWN); }

    float    GetCurrActTime() const { return data_.currActTime; }
    float    GetEndActTime()  const { return data_.endActTime; }

    void            SetCurrActTime(const float time);
    void            SetEndActTime(const float time);

    AnimationID     GetCurrAnimId(void) const;
    void            SetCurrAnimId(const AnimationID animId);

    // player's weapons
    void     BindWeapon(const uint slot, const EntityID wpnId);
    EntityID GetWeapon (const uint slot);

    // set movement state
    void Move(ePlayerState movementState);

    // rotate the player
    void Pitch  (float angle);
    void RotateY(float angle);

    // get/set movement speed
    float GetSpeed(const eSpeedType type) const;
    void SetSpeed(const eSpeedType type, const float speed);
    

    // setup height/jump
    void SetMinVerticalOffset(const float minOffset) { data_.minVerticalOffset = minOffset; }
    void SetOffsetOverTerrain(const float offset)    { data_.offsetOverTerrain = offset; }
    void SetJumpMaxHeight    (const float maxH)      { data_.jumpMaxHeight = maxH; }

    uint64 GetPlayerStates() const { return data_.playerStates; }

    void StopJump()
    {
        data_.playerStates &= ~(JUMP);
        data_.jumpOffset = 0;
    }

    bool IsSoundShotPlaying(void) const { return data_.soundShotPlaying; }
    void SetSoundShotPlaying(const bool onOff) { data_.soundShotPlaying = onOff; }


    void SetIsReloading(const bool reloading);
    void SetIsShooting (const bool shoot);
    void SetIsWalking  (void);
    void SetIsRunning  (const bool running);
    void SetIsMoving   (const bool moving) { isMoving = moving; }
    void SetIsIdle     (void);
    void SetIsDrawWeapon(const bool drawing) { isDrawWeapon = drawing; }


    bool IsReloading()        const { return data_.playerStates & RELOADING; }
    bool IsShooting()         const { return data_.playerStates & SHOOT; }
    bool IsMoving()           const { return isMoving; }
    bool IsWalking()          const { return data_.playerStates & WALK; }
    bool IsRunning()          const { return data_.playerStates & RUN; }
    bool IsIdle()             const { return data_.playerStates & IDLE; }
    bool IsDrawWeapon()       const { return isDrawWeapon; }

    bool IsFreeFlyMode()      const { return data_.playerStates & FREE_FLY; }
    bool IsJump()             const { return data_.playerStates & JUMP; }

    void SetFreeFlyMode  (const bool mode);

    // flashlight
    bool     IsFlashLightActive() const { return data_.playerStates & TURNED_FLASHLIGHT; }
    void     ToggleFlashLight();
    void     SetFlashlight(const EntityID id) { flashlightId_ = id; }
    EntityID GetFlashlightId() const { assert(flashlightId_ != INVALID_ENTT_ID);  return flashlightId_; }

    // camera
    void SetCamera(const EntityID id) { cameraId_ = id; }

private:
    PlayerData       data_;

    TransformSystem* pTransformSys_ = nullptr;
    HierarchySystem* pHierarchySys_ = nullptr;
    WeaponSystem*    pWeaponSys_    = nullptr;

    EntityID         playerID_     = INVALID_ENTT_ID;
    EntityID         flashlightId_ = INVALID_ENTT_ID;   // bounded flashlight
    EntityID         cameraId_     = INVALID_ENTT_ID;   // bounded camera 

    EntityID         weaponsIds_[MAX_NUM_PLAYER_WEAPONS];
    size             numWeapons_;

    bool             isMoving = false;
    bool             isDrawWeapon = false;
};


//==================================================================================
// INLINE FUNCTIONS
//==================================================================================
inline void PlayerSystem::SetCurrActTime(const float time)
{
    if (time >= 0)
        data_.currActTime = time;
}

inline void PlayerSystem::SetEndActTime(const float time)
{
    if (time >= 0)
        data_.endActTime = time;
}

//---------------------------------------------------------
// get/set current animation for the player
//---------------------------------------------------------
inline AnimationID PlayerSystem::GetCurrAnimId() const
{
    return data_.currAnimId;
}

inline void PlayerSystem::SetCurrAnimId(const AnimationID animId)
{
    data_.currAnimId = animId;
}

} // namespace ECS
