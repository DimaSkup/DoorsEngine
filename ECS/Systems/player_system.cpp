/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  player_system.cpp
    Desc:      an ECS system to handle First-Person-Shooter (FPS) player's data
    Created:   by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "player_system.h"

using namespace DirectX;

namespace ECS
{

static Vec3 vel = { 0,0,0 };

// static array for internal purposes
static cvector<EntityID> s_Ids;

//---------------------------------------------------------
// just constructor
//---------------------------------------------------------
PlayerSystem::PlayerSystem(
    TransformSystem* pTransformSys,
    CameraSystem*    pCameraSys,
    HierarchySystem* pHierarchySys,
    WeaponSystem*    pWeaponSys)
    :
    pTransformSys_(pTransformSys),
    pHierarchySys_(pHierarchySys),
    pWeaponSys_(pWeaponSys),
    playerID_(INVALID_ENTT_ID),
    numWeapons_(0)
{
    assert(pTransformSys_);
    assert(pHierarchySys_);
    assert(pWeaponSys_);

    for (int i = 0; i < MAX_NUM_PLAYER_WEAPONS; ++i)
        weaponsIds_[i] = INVALID_ENTT_ID;

    // setup some player's params to default
    data_.speed[SPEED_CURR]     = 2.0f;
    data_.speed[SPEED_WALK]     = 2.0f;
    data_.speed[SPEED_RUN]      = 5.0f;
    data_.speed[SPEED_CRAWL]    = 0.5f;
    data_.speed[SPEED_FREE_FLY] = 20.0f;
}

//---------------------------------------------------------
// setup new movement direction, and update player's velocity
//---------------------------------------------------------
void PlayerSystem::SetMoveDir(const Vec3 direction)
{
    const int speedMul[2] = { 1, 10 };      // if free fly mode (no clip) then x10 to speed
    const float speed = data_.speed[SPEED_CURR] * speedMul[IsFreeFlyMode()];

    // normalize the movement direction vector and scale it according to player's speed
    Vec3Normalize(direction, data_.velocity);
    data_.velocity.x *= speed;
    data_.velocity.y *= speed;
    data_.velocity.z *= speed;

    vel = data_.velocity;

    //printf("SetMoveDir: vel: %.2f %.2f %.2f\n", data_.velocity.x, data_.velocity.y, data_.velocity.z);
}

//---------------------------------------------------------
// Desc:    update the player's states
// Args:    - deltaTime: the time since the prev frame
//---------------------------------------------------------
void PlayerSystem::Update(const float deltaTime)
{
    static float distInJump = 0;
    static bool  inJump   = false;
    static float jumpTime = 0;
    static float h0       = 0;

    const EntityID playerID = playerID_;

    Vec3 playerPos = pTransformSys_->GetPosVec3(playerID);
    const Vec3 look = pTransformSys_->GetDirVec3(playerID);

    //
    // calculate offset of the player for this frame according to its movement direction
    //
    Vec3 offset = { 0,0,0 };

    offset.x += (vel.z * look.x);
    offset.y += (vel.z * look.y);
    offset.z += (vel.z * look.z);

    offset.x += (vel.x * XMVectorGetX(data_.rightVec));
    offset.y += (vel.x * XMVectorGetY(data_.rightVec));
    offset.z += (vel.x * XMVectorGetZ(data_.rightVec));

    offset.y += vel.y;

    vel = { 0,0,0 };

    //
    // offset the player
    //
    playerPos.x += (offset.x * deltaTime);
    playerPos.y += (offset.y * deltaTime);
    playerPos.z += (offset.z * deltaTime);


    //
    // compute jump
    //
    if (data_.playerStates & JUMP)
    {
        // if we weren't in jump before
        if (!inJump)
        {
            inJump     = true;
            h0         = GetPosition().y;
            jumpTime   = 0;
            distInJump = 0;
        }
    }
    // we interrupted the jump or jump cycle is over
    else
    {
        data_.jumpOffset = 0.0f;
        inJump           = false;
        jumpTime         = 0.0f;
        distInJump       = 0;
    }

    if (inJump)
    {
        constexpr float th     = 0.3f;        // time to reach the peak height
        constexpr float invTH  = 1.0f / th;

        // derive gravity and init. velocity in terms of peak height and duration to peak
        const float g = -2 * data_.jumpMaxHeight * (invTH * invTH);
        const float v0 = 2 * data_.jumpMaxHeight * invTH;

        // increate the time in jump
        float t = jumpTime;
        jumpTime += deltaTime;

        // compute current jump offset
        data_.jumpOffset = 0.5f * g * (t * t) + v0 * t + h0;

        // if jump cycle is over
        if ((jumpTime >= 2 * th) && (data_.jumpOffset <= data_.minVerticalOffset))
        {
            // turn off the player's jump state
            StopJump();
            inJump = false;
            jumpTime = 0;
            distInJump = 0;
        }
    }
 

    if (inJump)
    {
        // prevent falling through the terrain when we jump from lower to higher part
        if (data_.minVerticalOffset >= data_.jumpOffset)
        {
            playerPos.y = data_.minVerticalOffset;
            data_.jumpOffset = data_.minVerticalOffset;
        }
        else
        {
            playerPos.y = data_.jumpOffset;
        }
    }

    if (!inJump && !IsFreeFlyMode())
        playerPos.y = data_.minVerticalOffset;
        

    // update player's postion
    pTransformSys_->SetPos(playerID, playerPos);

    // compute and set new position for each child
    pHierarchySys_->GetChildrenArr(playerID, s_Ids);

    for (const EntityID childID : s_Ids)
    {
        const XMFLOAT3 childRelPos = pHierarchySys_->GetRelPos(childID);
        const float posX = playerPos.x + childRelPos.x;
        const float posY = playerPos.y + childRelPos.y;
        const float posZ = playerPos.z + childRelPos.z;

        pTransformSys_->SetPos(childID, posX, posY, posZ);
    }

    // reset all the movement states
    //data_.playerStates &= ~(GetFlagsMove());
}

//---------------------------------------------------------
// Desc:   set a movement state for the player
// Args:   - state: expected to be some of the movement states
//---------------------------------------------------------
void PlayerSystem::Move(ePlayerState state)
{
    data_.playerStates |= state;
}

//---------------------------------------------------------
// Desc:   turn on/off the player's free fly mode
//---------------------------------------------------------
void PlayerSystem::SetFreeFlyMode(const bool mode)
{
    // turn on
    if (mode)
        data_.playerStates |= FREE_FLY;

    // turn off
    else
        data_.playerStates &= ~(FREE_FLY);
}

//---------------------------------------------------------
// Desc:   turn on/off the player's flashlight
//---------------------------------------------------------
void PlayerSystem::ToggleFlashLight()
{
    //data_.playerStates = ~data_.playerStates;
}

//---------------------------------------------------------
// get player's speed of particular type
//---------------------------------------------------------
float PlayerSystem::GetSpeed(const eSpeedType type) const
{
    assert(type >= 0 && type < NUM_SPEED_TYPES);
    return data_.speed[type];
}

//---------------------------------------------------------
// set player's speed of particular type
//---------------------------------------------------------
void PlayerSystem::SetSpeed(const eSpeedType type, const float speed)
{
    assert(type >= 0 && type < NUM_SPEED_TYPES);
    assert(speed > 0);
    data_.speed[type] = speed;
}

//---------------------------------------------------------
// Desc:   turn on/off the player's running state
//---------------------------------------------------------
void PlayerSystem::SetIsRunning(const bool bRunning)
{
    if (bRunning)
    {
        data_.playerStates |= RUN;
        data_.playerStates &= ~(WALK | CRAWL | IDLE);
        SetSpeed(SPEED_CURR, data_.speed[SPEED_RUN]);
    }
    else
    {
        data_.playerStates |= WALK;
        data_.playerStates &= ~(RUN | CRAWL | IDLE);
        SetSpeed(SPEED_CURR, data_.speed[SPEED_WALK]);
    }
}

//---------------------------------------------------------

void PlayerSystem::SetIsWalking(void)
{
    data_.playerStates |= WALK;
    data_.playerStates &= ~(RUN | CRAWL | IDLE);
    SetSpeed(SPEED_CURR, data_.speed[SPEED_WALK]);
}

//---------------------------------------------------------

void PlayerSystem::SetIsReloading(const bool reloading)
{
    if (reloading)
        data_.playerStates |= RELOADING;
    else
        data_.playerStates &= ~(RELOADING);
}

//---------------------------------------------------------

void PlayerSystem::SetIsShooting(const bool shooting)
{
    if (shooting && !IsReloading())
        data_.playerStates |= SHOOT;
    else
        data_.playerStates &= ~(SHOOT);
}

//---------------------------------------------------------

void PlayerSystem::SetIsIdle(void)
{
    data_.playerStates |= IDLE;
}

// =================================================================================
// Player rotation
// =================================================================================

//---------------------------------------------------------
// Desc:  rotate input vector using quaternion(axis, angle)
// 
//        NOTE!!!: input quat is supposed to be unit length
//---------------------------------------------------------
inline XMVECTOR RotateVecByQuat(const XMVECTOR& vec, const XMVECTOR& rotationQuat)
{
    // to help you to understand wtf is going on here :)
    // const XMVECTOR invQuat = XMQuaternionConjugate(rotationQuat);
    // const XMVECTOR tmpVec  = XMQuaternionMultiply(invQuat, vec);
    // const XMVECTOR resVec  = XMQuaternionMultiply(tmpVec, rotationQuat);
    // return resVec;

    // rotated_vec = inv_quat * orig_vec * quat; 
    return XMQuaternionMultiply(XMQuaternionMultiply(XMQuaternionConjugate(rotationQuat), vec), rotationQuat);
}

//---------------------------------------------------------

inline XMVECTOR RotateVecByQuat(const XMVECTOR& vec, const XMVECTOR& rotQuat, const XMVECTOR& invQuat)
{
    return XMQuaternionMultiply(XMQuaternionMultiply(invQuat, vec), rotQuat);
}

//---------------------------------------------------------

inline XMVECTOR QuatRotAxis(const XMVECTOR& axis, const float angle)
{
    return DirectX::XMQuaternionRotationAxis(axis, angle);
}

//---------------------------------------------------------
// Desc:  rotate the look vector about the view space right vector
// Args:  - angle:   pitch angle in RADIANS
//---------------------------------------------------------
void PlayerSystem::Pitch(float angle)
{
    data_.pitch += angle;
    ClampPitch(data_.pitch);


    const EntityID playerId = playerID_;

    // get arr of player's children entities
    pHierarchySys_->GetChildrenArr(playerId, s_Ids);

    // adjust position of each child relatively to the player
    const XMVECTOR playerPosW = pTransformSys_->GetPosXmVec(playerID_);
    const XMVECTOR rotQuat    = QuatRotAxis(data_.rightVec, angle);
    const XMVECTOR invQuat    = XMQuaternionConjugate(rotQuat);


    for (int i = 0; const EntityID childID : s_Ids)
    {
        const XMFLOAT3 oldRelPos = pHierarchySys_->GetRelPos(childID);
        const XMVECTOR relPosVec = { oldRelPos.x, oldRelPos.y, oldRelPos.z, 1.0f };
        const XMVECTOR newRelPos = RotateVecByQuat(relPosVec, rotQuat, invQuat);

        pTransformSys_->SetPos(childID, playerPosW + newRelPos);
        pHierarchySys_->SetRelPos(childID, newRelPos);
    }

    // adjust rotation of the player and its each child
    s_Ids.push_back(playerId);
    pTransformSys_->RotateLocalSpacesByQuat(s_Ids.data(), s_Ids.size(), rotQuat);
}

//---------------------------------------------------------
// Desc:  rotate the basis vectors about the world's y-axis
//---------------------------------------------------------
void PlayerSystem::RotateY(float angle)
{
    data_.yaw += angle;
    ClampYaw(data_.yaw);

    const EntityID playerId     = playerID_;


    const XMVECTOR rotQuat = QuatRotAxis({ 0,1,0 }, angle);
    data_.rightVec         = RotateVecByQuat(data_.rightVec, rotQuat);


    // get arr of player's children entities
    pHierarchySys_->GetChildrenArr(playerId, s_Ids);

    // adjust position of each child relatively to the player
    const XMVECTOR playerPosW   = pTransformSys_->GetPosXmVec(playerId);
    const XMVECTOR invQuat      = XMQuaternionConjugate(rotQuat);

    for (int i = 0; const EntityID childID : s_Ids)
    {
        const XMFLOAT3 oldRelPos = pHierarchySys_->GetRelPos(childID);
        const XMVECTOR relPosVec = { oldRelPos.x, oldRelPos.y, oldRelPos.z, 1.0f };
        const XMVECTOR newRelPos = RotateVecByQuat(relPosVec, rotQuat, invQuat);

        pTransformSys_->SetPos(childID, playerPosW + newRelPos);
        pHierarchySys_->SetRelPos(childID, newRelPos);
    }

    // adjust rotation of the player and its each child
    s_Ids.push_back(playerId);
    pTransformSys_->RotateLocalSpacesByQuat(s_Ids.data(), s_Ids.size(), rotQuat);
}

//---------------------------------------------------------
// set/get a weapon by particular slot
//---------------------------------------------------------
void PlayerSystem::BindWeapon(const uint slot, const EntityID wpnId)
{
    if (wpnId == INVALID_ENTT_ID)
    {
        LogErr(LOG, "invalid weapon to bind by slot: %u", slot);
        return;
    }
    if (slot >= MAX_NUM_PLAYER_WEAPONS)
    {
        LogErr(LOG, "invalid slot to bind a weapon (slot: %u, wpn_id: %d, limit: %d)", slot, (int)wpnId, MAX_NUM_PLAYER_WEAPONS);
        return;
    }

    weaponsIds_[slot] = wpnId;
}

//---------------------------------------------------------

EntityID PlayerSystem::GetWeapon(const uint slot)
{
    if (slot >= MAX_NUM_PLAYER_WEAPONS)
        return INVALID_ENTT_ID;

    return weaponsIds_[slot];
}

}; // namespace ECS
