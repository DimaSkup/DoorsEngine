// 12.04.2026 by DimaSkup
#include "../Common/pch.h"
#include "event_handlers.h"
#include <Core/Model/animation_mgr.h>
#include <Core/Sound/sound_mgr.h>
#include <Core/Sound/sound.h>
#include <Core/Render/debug_draw_mgr.h>     // for drawing bullet's trace

#include <colors.h>

namespace Game
{

void OnEnterTrigger(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();
    EntityID triggerId = pData->senderId;
    const char* triggerName = pEnttMgr->nameSys_.GetNameById(triggerId);

    printf("\n\nentered into a trigger (id: %d, name: %s)\n\n\n", (int)triggerId, triggerName);
}

void OnCollideTrigger(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();
    EntityID triggerId = pData->enttId;
    const char* triggerName = pEnttMgr->nameSys_.GetNameById(triggerId);

    printf("\n\ncollide with a trigger (id: %d, name: %s)\n\n\n", (int)triggerId, triggerName);
}


void OnLeaveTrigger(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();
    EntityID triggerId = pData->enttId;
    const char* triggerName = pEnttMgr->nameSys_.GetNameById(triggerId);

    printf("\n\nleft a trigger (id: %d, name: %s)\n\n\n", (int)triggerId, triggerName);
}

//---------------------------------------------------------
// Desc:  start playing footsteps sound
//        (call it when player's position is changed)
//---------------------------------------------------------
void PlayerPlayFootstepSound(ECS::PlayerData& player, const float dt)
{
    if (!player.soundStepL_Playing)
    {
        player.stepTimer += dt;

        // if we can't change footstep sound (from left to right and vise versa)
        if (player.stepTimer <= player.currStepInterval)
            return;

        Core::g_SoundMgr.GetSound(player.soundStepL)->PlayTrack();

        player.soundStepL_Playing = true;
        player.soundStepR_Played = false;
        player.stepTimer = 0;
    }
}

//---------------------------------------------------------
// handle player's movement
//---------------------------------------------------------
void PlayerMove(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);
    assert(pData->deltaTime > 0.0f);

    ECS::EntityMgr*    pEnttMgr         = pEngine->GetECS();
    ECS::PlayerSystem& player           = pEnttMgr->playerSys_;
    ECS::eEventType    playerEventType  = (ECS::eEventType)pData->ix;

    switch (playerEventType)
    {
        case ECS::EVENT_PLAYER_JUMP:
        {
            player.Move(ECS::ePlayerState::JUMP);
            break;
        }
        case ECS::EVENT_PLAYER_MOVE_FORWARD:
        {
            player.Move(ECS::ePlayerState::MOVE_FORWARD);
            break;
        }
        case ECS::EVENT_PLAYER_MOVE_BACKWARD:
        {
            player.Move(ECS::ePlayerState::MOVE_BACK);
            break;
        }
        case ECS::EVENT_PLAYER_MOVE_RIGHT:
        {
            player.Move(ECS::ePlayerState::MOVE_RIGHT);
            break;
        }
        case ECS::EVENT_PLAYER_MOVE_LEFT:
        {
            player.Move(ECS::ePlayerState::MOVE_LEFT);
            break;
        }
        case ECS::EVENT_PLAYER_MOVE_UP:
        {
            player.Move(ECS::ePlayerState::MOVE_UP);
            break;
        }
        case ECS::EVENT_PLAYER_MOVE_DOWN:
        {
            player.Move(ECS::ePlayerState::MOVE_DOWN);
            break;
        }
        default:
        {
            LogErr(LOG, "invalid direction for the player movement: %d", (int)playerEventType);
            return;
        }
    }

    pEnttMgr->colliderSys_.UpdateWorldBoundings(player.GetPlayerID());
    PlayerPlayFootstepSound(player.GetData(), pData->deltaTime);
}


//**********************************************************************************
//                        PLAYER ANIMATIONS SWITCHERS
//**********************************************************************************

//---------------------------------------------------------
// Desc:  play weapon "appearing" animation
//---------------------------------------------------------
void PlayerPlayAnimWeaponDraw(Core::Engine* pEngine)
{
    assert(pEngine);
    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();

    ECS::PlayerSystem&  player      = pEnttMgr->playerSys_;
    const ECS::Weapon&  wpn         = player.GetActiveWeapon();
    const AnimationID   animId      = wpn.animIds[ECS::WPN_ANIM_TYPE_DRAW];

    Core::AnimSkeleton& skeleton    = Core::g_AnimationMgr.GetSkeleton(wpn.skeletonId);
    const float         animEndTime = skeleton.GetAnimation(animId).GetEndTime();

    player.SetCurrActTime(0);
    player.SetEndActTime(animEndTime);
    player.SetCurrAnimId(animId);

    pEnttMgr->animationSys_.SetAnimation(
        wpn.enttId,
        animId,
        animEndTime,
        ECS::ANIM_PLAY_ONCE);

    pEnttMgr->animationSys_.RestartAnimation(wpn.enttId);
}

//---------------------------------------------------------
// switch to "reloading" animation
//---------------------------------------------------------
void PlayerPlayAnimWeaponReload(Core::Engine* pEngine)
{
    assert(pEngine);
    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();

    ECS::PlayerSystem&  player      = pEnttMgr->playerSys_;
    const ECS::Weapon&  wpn         = player.GetActiveWeapon();
    const AnimationID   animId      = wpn.animIds[ECS::WPN_ANIM_TYPE_RELOAD];

    Core::AnimSkeleton& skeleton    = Core::g_AnimationMgr.GetSkeleton(wpn.skeletonId);
    const float         animEndTime = skeleton.GetAnimation(animId).GetEndTime();

    player.SetCurrActTime(0);
    player.SetEndActTime(animEndTime);
    player.SetCurrAnimId(animId);

    pEnttMgr->animationSys_.SetAnimation(
        wpn.enttId,
        animId,
        animEndTime,
        ECS::ANIM_PLAY_ONCE);
}

//---------------------------------------------------------
// switch to "shooting" animation
//---------------------------------------------------------
void PlayerPlayAnimWeaponShot(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData == nullptr);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();

    ECS::PlayerSystem&  player      = pEnttMgr->playerSys_;
    const ECS::Weapon&  wpn         = player.GetActiveWeapon();
    const AnimationID   animId      = wpn.animIds[ECS::WPN_ANIM_TYPE_SHOT];

    Core::AnimSkeleton& skeleton    = Core::g_AnimationMgr.GetSkeleton(wpn.skeletonId);
    const float         animEndTime = skeleton.GetAnimation(animId).GetEndTime();

    player.SetCurrActTime(0);
    player.SetEndActTime(animEndTime);
    player.SetCurrAnimId(animId);

    pEnttMgr->animationSys_.SetAnimation(
        wpn.enttId,
        animId,
        animEndTime,
        ECS::ANIM_PLAY_ONCE);

    pEnttMgr->animationSys_.RestartAnimation(wpn.enttId);
}

//---------------------------------------------------------
// switch to "run/sprint" animation
//---------------------------------------------------------
void PlayerPlayAnimWeaponRun(Core::Engine* pEngine)
{
    assert(pEngine);
    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();

    ECS::PlayerSystem&  player      = pEnttMgr->playerSys_;
    const ECS::Weapon&  wpn         = player.GetActiveWeapon();
    const AnimationID   animId      = wpn.animIds[ECS::WPN_ANIM_TYPE_RUN];

    Core::AnimSkeleton& skeleton    = Core::g_AnimationMgr.GetSkeleton(wpn.skeletonId);
    const float         animEndTime = skeleton.GetAnimation(animId).GetEndTime();

    player.SetCurrActTime(0);
    player.SetEndActTime(animEndTime);
    player.SetCurrAnimId(animId);

    pEnttMgr->animationSys_.SetAnimation(
        wpn.enttId,
        animId,
        animEndTime,
        ECS::ANIM_PLAY_ONCE);
}

//---------------------------------------------------------
// switch to "idle" animation
//---------------------------------------------------------
void PlayerPlayAnimWeaponIdle(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData == nullptr);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();

    ECS::PlayerSystem&  player      = pEnttMgr->playerSys_;
    const ECS::Weapon&  wpn         = player.GetActiveWeapon();
    const AnimationID   animId      = wpn.animIds[ECS::WPN_ANIM_TYPE_IDLE];

    Core::AnimSkeleton& skeleton    = Core::g_AnimationMgr.GetSkeleton(wpn.skeletonId);
    const float         animEndTime = skeleton.GetAnimation(animId).GetEndTime();

    player.SetCurrActTime(0);
    player.SetEndActTime(animEndTime);
    player.SetCurrAnimId(animId);

    pEnttMgr->animationSys_.SetAnimation(
        wpn.enttId,
        animId,
        animEndTime,
        ECS::ANIM_PLAY_LOOP);
}

//---------------------------------------------------------
// Desc:   switch on/off the player's flashlight
//---------------------------------------------------------
void PlayerToggleFlashLight(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData == nullptr);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();
    ECS::PlayerSystem& player = pEnttMgr->playerSys_;

    const bool isActive = !player.IsFlashLightActive();
    player.ToggleFlashLight();

    // update the state of the flashlight entity
    const EntityID flashlightId = player.GetFlashlightId();

    pEnttMgr->lightSys_.SetLightIsActive(flashlightId, isActive);
    pEngine->GetRender()->SwitchFlashLight(isActive);

    // if we just turned on the flashlight we update its position and direction
    if (isActive)
    {
        pEnttMgr->transformSys_.SetPos(flashlightId, player.GetPosition());
        pEnttMgr->transformSys_.SetDir(flashlightId, player.GetDirXmVec());
    }
}

//---------------------------------------------------------
// Desc:  start playing sound of shot by the player
//---------------------------------------------------------
void PlayerPlayShotSound(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData == nullptr);

    ECS::PlayerSystem&   player = pEngine->GetECS()->playerSys_;
    const ECS::Weapon&      wpn = player.GetActiveWeapon();
    //const bool bCanRestartSound = (wpn.type == ECS::WPN_TYPE_PISTOL);

    if (!player.IsSoundShotPlaying())
   // if (!player.IsSoundShotPlaying() || bCanRestartSound)
    {
        const SoundID shotSoundId = wpn.soundIds[ECS::WPN_SOUND_TYPE_SHOT];
        Core::g_SoundMgr.GetSound(shotSoundId)->PlayTrack();
        player.SetSoundShotPlaying(true);
    }
}

//---------------------------------------------------------
// Desc:  player decided to switch its weapon so handle this event:
//        1. bind another weapon as a current
//        2. play weapon's "switching/drawing" sound
//        3. play weapon's "switching/drawing" animation
//---------------------------------------------------------
void PlayerSwitchWeapon(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    ECS::EntityMgr*   pEnttMgr = pEngine->GetECS();
    ECS::PlayerSystem&  player = pEnttMgr->playerSys_;
    ECS::WeaponSystem& weapons = pEnttMgr->weaponSys_;

    // stop all the sounds for the previous weapon
    const ECS::Weapon& prevWpn = player.GetActiveWeapon();

    for (int i = 0; i < (int)ECS::NUM_WPN_SOUND_TYPES; ++i)
    {
        const SoundID id = prevWpn.soundIds[i];
        Core::g_SoundMgr.GetSound(id)->StopTrack();
    }
    
    // set another weapon
    const int   weaponSlot = pData->ix;
    const EntityID   wpnId = player.GetWeapon(weaponSlot);
    const ECS::Weapon& wpn = weapons.GetWeaponById(wpnId);

    player.SetActiveWeaponId(wpn.enttId);
    player.SetIsDrawWeapon(true);

    // play sound and switch animation
    const SoundID drawSoundId = wpn.soundIds[ECS::WPN_SOUND_TYPE_DRAW];
    Core::g_SoundMgr.GetSound(drawSoundId)->PlayTrack();
    PlayerPlayAnimWeaponDraw(pEngine);
}

//---------------------------------------------------------
// Desc:  reload our current weapon
//---------------------------------------------------------
void PlayerReloadWeapon(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData == nullptr);

    ECS::EntityMgr*       pEnttMgr = pEngine->GetECS();
    ECS::PlayerSystem&      player = pEnttMgr->playerSys_;
    const ECS::Weapon&         wpn = player.GetActiveWeapon();

    const AnimationID animIdReload = wpn.animIds[ECS::WPN_ANIM_TYPE_RELOAD];
    const AnimationID animIdDraw   = wpn.animIds[ECS::WPN_ANIM_TYPE_DRAW];

    // we can't reload if already reloading or weapon is drawing (appearing)
    if (player.GetCurrAnimId() == animIdReload ||
        player.GetCurrAnimId() == animIdDraw)
        return;

    player.SetIsReloading(true);

    const SoundID reloadSoundId = wpn.soundIds[ECS::WPN_SOUND_TYPE_RELOAD];
    Core::g_SoundMgr.GetSound(reloadSoundId)->PlayTrack();
    PlayerPlayAnimWeaponReload(pEngine);
}


//**********************************************************************************
//                             COLLISION STUFF
//**********************************************************************************

// forward declaration of collision helpers 
void HandleBulletHit(Core::Engine* pEngine, const IntersectionData& data);

#if 0
DirectX::XMVECTOR PixelCoordToRayDir(
    const Vec2i screenPos,
    const Vec2i wndSize,
    const EntityID cameraId,
    ECS::EntityMgr* pEnttMgr);
#endif

void EmitBulletHitParticles(ECS::EntityMgr* pEnttMgr, const IntersectionData& data);
void CreateBulletHitDecal(const IntersectionData& data);

//---------------------------------------------------------
// Desc:  execute a single shot by the player and handle collisions (if we have any)
//---------------------------------------------------------
void PlayerShot(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);

    const Core::CGraphics& graphics = pEngine->GetGraphics();
    ECS::EntityMgr*        pEnttMgr = pEngine->GetECS();
    Render::CRender*       pRender  = pEngine->GetRender();

    const EntityID            camId = pEnttMgr->cameraSys_.GetActiveCamera();
    const Vec3               camPos = pEnttMgr->cameraSys_.GetPos(camId);

    const ECS::PlayerSystem& player = pEnttMgr->playerSys_;

    const ECS::Weapon& wpn          = player.GetActiveWeapon();
    const AnimationID  animIdReload = wpn.animIds[ECS::WPN_ANIM_TYPE_RELOAD];
    const AnimationID  animIdDraw   = wpn.animIds[ECS::WPN_ANIM_TYPE_DRAW];

    // aren't able to shoot while reloading or drawing (appearing) weapon
    if (player.GetCurrAnimId() == animIdReload ||
        player.GetCurrAnimId() == animIdDraw)
        return;


    // restart shooting sound, animation, etc.
    PlayerPlayAnimWeaponShot(pEngine, pData);
    PlayerPlayShotSound(pEngine, pData);

    //DirectX::XMVECTOR rayOrigW = { camPos.x, camPos.y, camPos.z, 1 };
    //DirectX::XMVECTOR rayDirW;
    const Vec3 rayOrig = { camPos.x, camPos.y, camPos.z };

    const Core::Collisions* pCollision = pEngine->GetCollision();
    const Core::Terrain& terrain = Core::g_ModelMgr.GetTerrain();
    const Vec2i mouse = pEngine->GetMouse().GetPos();
    int numBullets = 1;

    // for shotgun we have multiple bullets, so execute multiple tests
    if (wpn.type == ECS::WPN_TYPE_SHOTGUN)
        numBullets = 10;

    // do collision tests for bullets
    for (int i = 0; i < numBullets; ++i)
    {
        IntersectionData intersectDataEntt;
        IntersectionData intersectDataTrn;

        memset(&intersectDataEntt, 0, sizeof(intersectDataEntt));
        memset(&intersectDataTrn,  0, sizeof(intersectDataTrn));

        Vec2i offset = { 0 };

        // if shotgun: generate random angle for each bullet
        if (wpn.type == ECS::WPN_TYPE_SHOTGUN)
        {
            const int rnd1 = rand() & 63;
            const int rnd2 = rand() & 63;
            offset = { rnd1 - 32, rnd2 - 32 };
        }

        // calc a direction vector by screen pixel coords
        const Vec2i scrPos = { mouse.x + offset.x, mouse.y + offset.y };

        DirectX::XMVECTOR rayOrigW, rayDirW;
        pEnttMgr->cameraSys_.ScreenToWorld(camId,
                                           mouse.x + offset.x,
                                           mouse.y + offset.y,
                                           rayOrigW,
                                           rayDirW);

        // test intersection with terrain and entities
        bool bIntersectTrn  = terrain.TestRayIntersection(rayOrig, ToVec3(rayDirW), intersectDataTrn);
        bool bIntersectEntt = pCollision->TestRayIntersectEntts(rayOrigW, rayDirW, pEnttMgr, intersectDataEntt);
        
        if (bIntersectEntt && bIntersectTrn)
        {
            // find closest intersection point
            if (intersectDataTrn.distToIntersect < intersectDataEntt.distToIntersect)
                HandleBulletHit(pEngine, intersectDataTrn);
            else
                HandleBulletHit(pEngine, intersectDataEntt);

            continue;
        }

        if (bIntersectEntt)
            HandleBulletHit(pEngine, intersectDataEntt);

        if (bIntersectTrn)
            HandleBulletHit(pEngine, intersectDataTrn);
    }
}

//---------------------------------------------------------
// Desc:  handle the case when LMB is down for several frames
//        so we do multiple shots (if our weapon is able to do so)
//---------------------------------------------------------
void PlayerMultipleShots(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    using namespace DirectX;

    const Core::CGraphics& graphics = pEngine->GetGraphics();
    ECS::EntityMgr*        pEnttMgr = pEngine->GetECS();
    Render::CRender*        pRender = pEngine->GetRender();

    const ECS::PlayerSystem& player = pEnttMgr->playerSys_;
    const ECS::Weapon&          wpn = player.GetActiveWeapon();

    // if current weapon can't do multiple shots...
    if (wpn.type == ECS::WPN_TYPE_PISTOL || wpn.type == ECS::WPN_TYPE_SHOTGUN)
        return;

    // we aren't able to shoot while reloading or drawing (appearing) weapon
    const AnimationID animIdReload = wpn.animIds[ECS::WPN_ANIM_TYPE_RELOAD];
    const AnimationID animIdDraw = wpn.animIds[ECS::WPN_ANIM_TYPE_DRAW];

    if (player.GetCurrAnimId() == animIdReload ||
        player.GetCurrAnimId() == animIdDraw)
        return;

    // if not each time spent since the previous shot...
    if (player.GetCurrActTime() < wpn.shotInterval)
        return;


    // restart shooting sound, animation, etc.
    PlayerPlayAnimWeaponShot(pEngine, pData);
    PlayerPlayShotSound(pEngine, pData);

    const EntityID camId  = pEnttMgr->cameraSys_.GetActiveCamera();
    const Vec3     camPos = pEnttMgr->cameraSys_.GetPos(camId);

    // calc a ray in world space (its origin and direction) by pixel coords
    const Vec2i m = pEngine->GetMouse().GetPos();
    DirectX::XMVECTOR rayOrigW, rayDirW;
    pEnttMgr->cameraSys_.ScreenToWorld(camId, m.x, m.y, rayOrigW, rayDirW);

    const Core::Collisions* pCollision = pEngine->GetCollision();
    const Core::Terrain& terrain = Core::g_ModelMgr.GetTerrain();

    IntersectionData collisionDataEntt;
    IntersectionData collisionDataTrn;

    memset(&collisionDataEntt, 0, sizeof(collisionDataEntt));
    memset(&collisionDataTrn, 0, sizeof(collisionDataTrn));


    // test intersection with terrain and entities
    bool bIntersectTrn = terrain.TestRayIntersection(ToVec3(rayOrigW), ToVec3(rayDirW), collisionDataTrn);
    bool bIntersectEntt = pCollision->TestRayIntersectEntts(rayOrigW, rayDirW, pEnttMgr, collisionDataEntt);

    if (bIntersectEntt && bIntersectTrn)
    {
        // find closest intersection point
        if (collisionDataTrn.distToIntersect < collisionDataEntt.distToIntersect)
            HandleBulletHit(pEngine, collisionDataTrn);
        else
            HandleBulletHit(pEngine, collisionDataEntt);

        return;
    }

    if (bIntersectEntt)
        HandleBulletHit(pEngine, collisionDataEntt);

    if (bIntersectTrn)
        HandleBulletHit(pEngine, collisionDataTrn);
}

//---------------------------------------------------------
// add a trace of bullet to debug rendering
//---------------------------------------------------------
void AddBulletTraceToRender(ECS::EntityMgr* pEnttMgr, const IntersectionData& data)
{
    assert(pEnttMgr);

    const EntityID           wpnId = pEnttMgr->playerSys_.GetActiveWeaponId();
    const DirectX::XMFLOAT3 relPos = pEnttMgr->hierarchySys_.GetRelPos(wpnId);

    const Vec3 rayOrig = { data.rayOrigX, data.rayOrigY, data.rayOrigZ };
    const Vec3 fromPos = { rayOrig.x + relPos.x, rayOrig.y + relPos.y, rayOrig.z + relPos.z };
    const Vec3 intersect = { data.px, data.py, data.pz };

    Core::g_DbgDrawMgr.AddLine3d(fromPos, intersect, COLOR_MAGENTA);
}

//---------------------------------------------------------
// handle intersection of bullet with some stuff on the scene
//---------------------------------------------------------
void HandleBulletHit(Core::Engine* pEngine, const IntersectionData& data)
{
    assert(pEngine);

    // add a line (bullet trace) for debug rendering
    if (pEngine->GetRender()->IsEnabledRenderPass(Render::PASS_DEBUG))
    {
        AddBulletTraceToRender(pEngine->GetECS(), data);
    }

    // generate some particles as a response of bullet hit
    EmitBulletHitParticles(pEngine->GetECS(), data);

    // create decal from bullet hit
    CreateBulletHitDecal(data);
}

#if 0
//---------------------------------------------------------
// 
//---------------------------------------------------------
DirectX::XMVECTOR PixelCoordToRayDir(
    const Vec2i screenPos,
    const Vec2i wndSize,
    const EntityID cameraId,
    ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);
    using namespace DirectX;

    const ECS::CameraData& camData = pEnttMgr->cameraSys_.GetCameraData(cameraId);

    // screen space -> NDC
    const float xndc = (+2.0f * screenPos.x / wndSize.w - 1.0f);
    const float yndc = (-2.0f * screenPos.y / wndSize.h + 1.0f);

    // NDC -> view space
    const float vx = xndc / camData.proj.r[0].m128_f32[0];
    const float vy = yndc / camData.proj.r[1].m128_f32[1];
    XMVECTOR rayDir = { vx, vy, 1, 0 };

    // view space -> world space
    rayDir = XMVector3TransformNormal(rayDir, camData.invView);

    // normalized ray direction in world space
    return XMVector3Normalize(rayDir);
}
#endif

//---------------------------------------------------------
// generate particles at the place where bullet hits
//---------------------------------------------------------
void EmitBulletHitParticles(ECS::EntityMgr* pEnttMgr, const IntersectionData& data)
{
    assert(pEnttMgr);

    ECS::ParticleSystem& particleSys = pEnttMgr->particleSys_;

    const char* emittersNames[] = {
        "shot_splash_0",
        "shot_splash_1",
        "shot_splash_2",
        "shot_splash_3",
        "shot_splash_smoke_0",
        "shot_splash_smoke_1",
        "shot_splash_smoke_2",
    };

    static const size_t numEmitters = ARRAYSIZE(emittersNames);

    EntityID emittersIds[numEmitters] = { 0 };
    pEnttMgr->nameSys_.GetIdsByNames(emittersNames, numEmitters, emittersIds);


    // relocate particle emitters
    const Vec3 intersectPoint = { data.px, data.py, data.pz };

    for (size_t i = 0; i < numEmitters; ++i)
        pEnttMgr->transformSys_.SetPos(emittersIds[i], intersectPoint);
    
    // translate AABB of each emitter to its new position
    for (size_t i = 0; i < numEmitters; ++i)
        pEnttMgr->colliderSys_.TranslateWorldBoundings(emittersIds[i]);

    // update emitters location within the quadtree
    for (size_t i = 0; i < numEmitters; ++i)
        pEnttMgr->UpdateQuadTreeMembership(emittersIds[i]);

    // push particles to make a splash
    for (size_t i = 0; i < numEmitters; ++i)
    {
        const ECS::EmitterData& data = particleSys.GetEmitterData(emittersIds[i]);
        particleSys.PushNewParticles(emittersIds[i], data.spawnRate);
    }

    // particles will go along a normal vector of the surface (where bullet hit)
    const Vec3 forceDir = { data.nx, data.ny, data.nz };
    const Vec3 extForce = (forceDir * 0.00005f);
    const Vec3 force0 = { extForce.x * 1.1f, extForce.y,        extForce.z };
    const Vec3 force1 = { extForce.x,        extForce.y * 0.7f, extForce.z };
    const Vec3 force2 = { extForce.x,        extForce.y * 0.9f, extForce.z * 1.1f };

    particleSys.SetExternForces(emittersIds[4], force0.x, force0.y, force0.z);
    particleSys.SetExternForces(emittersIds[5], force1.x, force1.y, force1.z);
    particleSys.SetExternForces(emittersIds[6], force2.x, force2.y, force2.z);
}

//---------------------------------------------------------
// place a new decal at point of bullet hit
//---------------------------------------------------------
void CreateBulletHitDecal(const IntersectionData& data)
{
    const Vec3 intersectPoint = { data.px, data.py, data.pz };
    const Vec3 v0             = { data.vx1, data.vy1, data.vz1 };
    const Vec3 decalTangent   = v0 - intersectPoint;
    const Vec3 decalNormal    = { data.nx, data.ny, data.nz };

    const float decalWidth       = 0.1f;
    const float decalHeight      = 0.1f;
    const float decalLifeTimeSec = 30.0f;

    Core::g_ModelMgr.AddDecal3D(
        intersectPoint,          // center of decal
        decalTangent,
        decalNormal,
        decalWidth,
        decalHeight,
        decalLifeTimeSec);
}

//---------------------------------------------------------
// if player near fire anomaly
//---------------------------------------------------------
void HandleFireAnomaly(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    ECS::EntityMgr*  pEnttMgr = pEngine->GetECS();
    Render::CRender* pRender = pEngine->GetRender();

    const EntityID anomalyId = pEnttMgr->nameSys_.GetIdByName("anomaly_flame_0");
    const Vec3    anomalyPos = pEnttMgr->transformSys_.GetPosVec3(anomalyId);
    const Vec3     playerPos = { pData->fx, pData->fy, pData->fz };

    const float anomDistSqr = Vec3SqrDist(anomalyPos, playerPos);
    const float anomalyRange = 10.0f;

    if (anomDistSqr < SQR(anomalyRange))
    {
        const float anomDist = sqrtf(anomDistSqr);
        const float colorVal = anomDist / anomalyRange;

        // closer to anomaly - more red the screen becomes
        pRender->DoRenderPass(Render::PASS_POST_FX, true);

        // enable post fx: color tint
        if (!pRender->IsPostFxEnabled(PFX_COLOR_TINT))
            pRender->PushPostFx(PFX_COLOR_TINT);

        // setup intensity of color tint
        pRender->SetPostFxParam(PFX_PARAM_COLOR_TINT_G, colorVal);
        pRender->SetPostFxParam(PFX_PARAM_COLOR_TINT_B, colorVal);
    }
    else
    {
        // disable post fx: color tint
        pRender->RemovePostFx(PFX_COLOR_TINT);

        if (pRender->GetNumUsedPostFxs() == 0)
            pRender->DoRenderPass(Render::PASS_POST_FX, false);
    }
}


//==================================================================================
// ANOMALY / RADIATION ZONES
//==================================================================================

//---------------------------------------------------------
// call when we came into a radiation zone
//---------------------------------------------------------
void OnEnterRadiationZone(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    // turn on post fxs
    Render::CRender* pRender = pEngine->GetRender();
    pRender->DoRenderPass(Render::PASS_POST_FX, true);
    pRender->PushPostFx(PFX_FILM_GRAIN);
   // pRender->PushPostFx(POST_FX_COLOR_TINT);

    

   pRender->PushPostFx(PFX_GRAYSCALE);

    // play sounds
    Core::g_SoundMgr.GetSound("dozimetr")->PlayTrack(DSBPLAY_LOOPING);

    printf("entered into a radiation zone!\n");
}

//---------------------------------------------------------
// handle player's being in a radioactive zone
//---------------------------------------------------------
void OnCollideRadiationZone(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);
    assert(pData->fx > 0);
    assert(pData->enttId != INVALID_ENTT_ID);

    const float gameTime = pData->fx;

    Render::CRender*    pRender    = pEngine->GetRender();
    ECS::EntityMgr*     pEnttMgr   = pEngine->GetECS();
    ECS::PlayerSystem&  player     = pEnttMgr->playerSys_;
    ECS::TriggerSystem& triggerSys = pEnttMgr->triggerSys_;

    const DirectX::XMFLOAT3 playerPos = player.GetPosition();

    const ECS::Trigger& trigger = triggerSys.GetTrigger(pData->enttId);
    float triggerRadius = 0;

    if (trigger.shape == ECS::TRIGGER_SHAPE_SPHERE)
    {
        triggerRadius = trigger.ext.x;
    }
    else if (trigger.shape == ECS::TRIGGER_SHAPE_AABB)
    {
        triggerRadius = Vec3Length(trigger.ext);
    }

    // calc distance from player to trigger's center
    const float distToTriggerCenter = sqrtf(SQR(trigger.pos.x - playerPos.x) +
                                            SQR(trigger.pos.y - playerPos.y) +
                                            SQR(trigger.pos.z - playerPos.z));

    float radiationIntensity = 1.0f - (distToTriggerCenter / triggerRadius);

    // play sounds
    long dozimetrSoundVolume = (long)lerp(-2000, 0, radiationIntensity);
    Core::g_SoundMgr.GetSound("dozimetr")->SetVolume(dozimetrSoundVolume);

    // draw the "radiation" icon
    EntityID radSpriteId = pEnttMgr->nameSys_.GetIdByName("radiation_sprite");
    pEnttMgr->spriteSys_.SetTranslucency(radSpriteId, (sinf(gameTime*3) + 1.0f) * 0.5f);

    // setup post fxs
    //pRender->SetPostFxParam(POST_FX_PARAM_FILM_GRAIN_STRENGTH, lerp(0.3f, 0.0f, radiationIntensity));
    pRender->SetPostFxParam(PFX_PARAMS_GRAYSCALE_INTENSITY, radiationIntensity);

    // setup intensity of color tint
    //pRender->SetPostFxParam(POST_FX_PARAM_COLOR_TINT_R, (float)(0x6D)/255.0f);
    //pRender->SetPostFxParam(POST_FX_PARAM_COLOR_TINT_G, (float)(0x27)/255.0f);
    //pRender->SetPostFxParam(POST_FX_PARAM_COLOR_TINT_B, (float)(0x08)/255.0f);

    printf("you're in a radiation zone! (intensity: %f, sound volume: %ld)\n", radiationIntensity, dozimetrSoundVolume);
}

//---------------------------------------------------------
// handle player leave a radioactive zone
//---------------------------------------------------------
void OnLeaveRadiationZone(Core::Engine* pEngine, const EventData* pData)
{
    assert(pEngine);
    assert(pData);

    ECS::EntityMgr* pEnttMgr = pEngine->GetECS();

    // turn off post fxs
    Render::CRender* pRender = pEngine->GetRender();
    pRender->RemovePostFx(PFX_FILM_GRAIN);
    pRender->RemovePostFx(PFX_GRAYSCALE);

    if (pRender->GetNumUsedPostFxs() == 0)
        pRender->DoRenderPass(Render::PASS_POST_FX, false);

    // stop playing radiation related sounds
    Core::Sound* pSound = Core::g_SoundMgr.GetSound("dozimetr");
    pSound->StopTrack();

    // stop drawing the "radiation" icon
    EntityID spriteId = pEnttMgr->nameSys_.GetIdByName("radiation_sprite");
    pEnttMgr->spriteSys_.SetTranslucency(spriteId, 0);

    printf("left a radiation zone!\n");
}

} // namespace
