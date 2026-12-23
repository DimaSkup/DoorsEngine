// 25.04.2026 by DimaSkup
#include "../Common/pch.h"
#include "game_level_stalker.h"
#include "../Initializers/game_initializer.h"
#include <Core/Sound/sound_mgr.h>
#include <Core/Sound/sound.h>
#include "event_handlers.h"

namespace Game
{

//---------------------------------------------------------
// Desc:  initialize stuff which are specific for this level
//---------------------------------------------------------
bool GameLevelStalker::OnInit(
    const char* levelName,
    Core::Engine* pEngine,
    EventMgr* pEventMgr)
{
#if 0

    assert(levelName && levelName[0] != '\0');
    assert(strlen(levelName) < sizeof(levelName_));
    assert(pEngine);
    assert(pEventMgr);

    // store a name of this level
    strcpy(levelName_, levelName);

    pEngine_  = pEngine;
    pEnttMgr_ = pEngine->GetECS();
    pEventMgr_ = pEventMgr;

    assert(pEnttMgr_);
    assert(pEventMgr_);

    // get id of rain entity which is always over the player
    rainEnttId_ = pEnttMgr_->nameSys_.GetIdByName("rain_over_player");
    assert(rainEnttId_ != INVALID_ENTT_ID);

    SetupLevelSounds();

    // prevent lagging when we move player for the first time (because of sound)
    ECS::PlayerSystem& player = pEnttMgr_->playerSys_;
    PlayerPlayFootstepSound(player.GetData(), 0.1f);

    // by default play "idle"
    PlayerPlayAnimWeaponIdle(pEngine, nullptr);
#endif

    return true;
}

//---------------------------------------------------------
// Desc:  update the game level
// Args:  dt       - delta time
//        gameTime - time passed since the start of the game session
//---------------------------------------------------------
bool GameLevelStalker::OnUpdate(const float dt, const float gameTime)
{
    deltaTime_ = dt;
    gameTime_ = gameTime;

    UpdatePlayerActions(dt);
    UpdateShootSound(dt);
    UpdateThunderstorm(dt);
    UpdateRainbowAnomaly();
    UpdateRainPos();
    UpdatePlayerFootstepsSound(dt);

    if (!rainSoundIsPlaying_)
    {
        Core::Sound* pRainSound = Core::g_SoundMgr.GetSound(rainSoundId_);
        pRainSound->PlayTrack(DSBPLAY_LOOPING);
        rainSoundIsPlaying_ = true;
    }

    return true;
}

//---------------------------------------------------------
// Desc:  stop all the life on the level (sounds, simulations, etc.)
//---------------------------------------------------------
bool GameLevelStalker::OnStop()
{
    rainSoundIsPlaying_ = false;
    Core::Sound* pRainSound = Core::g_SoundMgr.GetSound(rainSoundId_);
    pRainSound->StopTrack();

    return true;
}

//---------------------------------------------------------
// Desc:  handle input from mouse
//---------------------------------------------------------
void GameLevelStalker::OnMouseEvent()
{
    // if LMB is currently pressed
    static bool bRepeat = false;
    bool bPressed = GetAsyncKeyState(VK_LBUTTON) & 0x8000;

    if (bPressed && !bRepeat)
    {
        // execute a single shot
        pEventMgr_->PostEvent("player_shot_single", NO_DELAY, NO_ADDITIONAL_DATA);
    }
    else if (bPressed)
    {
        // execute multiple shots (possible only for machine guns)
        pEventMgr_->PostEvent("player_shot_multiple", NO_DELAY, NO_ADDITIONAL_DATA);
    }

    bRepeat = bPressed;
}

//---------------------------------------------------------
// Desc:  handle input from keyboard
//---------------------------------------------------------
void GameLevelStalker::OnKeyboardEvent()
{
    Keyboard& keyboard = pEngine_->GetKeyboard();
    EventData eventData;
    Vec3 playerMoveDir = { 0,0,0 };

    // go through each currently pressed key and handle related events
    for (const eKeyCodes code : keyboard.GetPressedKeysList())
    {
        memset(&eventData, 0, sizeof(EventData));

        switch (code)
        {
            // switch weapon
            case KEY_1:
            case KEY_2:
            case KEY_3:
            case KEY_4:
            case KEY_5:
            case KEY_6:
            case KEY_7:
            case KEY_8:
            case KEY_9:
            {
                if (keyboard.WasPressedBefore(code))
                    break;

                // define a weapon index (slot)
                eventData.ix = code - KEY_1;

                // exec switch
                pEventMgr_->PostEvent("player_switch_weapon", NO_DELAY, &eventData);
                break;
            }
            case KEY_SHIFT:
            {
                // set player is running
                eventData.ix = true;
                pEventMgr_->PostEvent("player_run", NO_DELAY, &eventData);
                break;
            }
            case KEY_A:
            {
                playerMoveDir.x -= 1.0f;
                break;
            }
            case KEY_D:
            {
                playerMoveDir.x += 1.0f;
                break;
            }
            case KEY_L:
            {
                // switch the flashlight
                if (!keyboard.WasPressedBefore(KEY_L))
                    pEventMgr_->PostEvent("toggle_flashlight", NO_DELAY, NO_ADDITIONAL_DATA);
                break;
            }
            case KEY_R:
            {
                if (!keyboard.WasPressedBefore(KEY_R))
                    pEventMgr_->PostEvent("player_reload_weapon", NO_DELAY, NO_ADDITIONAL_DATA);
                break;
            }
            case KEY_S:
            {
                playerMoveDir.z -= 1.0f;
                break;
            }
            case KEY_W:
            {
                playerMoveDir.z += 1.0f;
                break;
            }
            case KEY_Z:
            {
                // move down when free fly (no_clip)
                if (pEnttMgr_->playerSys_.IsFreeFlyMode())
                    playerMoveDir.y -= 1.0f;
                break;
            }
            case KEY_SPACE:
            {
                if (pEnttMgr_->playerSys_.IsFreeFlyMode())
                    playerMoveDir.y += 1.0f;

                else
                    pEventMgr_->PostEvent("player_jump", NO_DELAY, NO_ADDITIONAL_DATA);
                
                break;
            }
        }
    }

    // if player moves in some direction...
    if (Vec3Dot(playerMoveDir, playerMoveDir) > 0)
    {
        EventData data;
        data.fx = playerMoveDir.x;
        data.fy = playerMoveDir.y;
        data.fz = playerMoveDir.z;
        pEventMgr_->PostEvent("player_move", NO_DELAY, &data);
    }

    //-------------------------------------------

    // handle released keys
    while (int key = keyboard.ReadReleasedKey())
    {
        switch (key)
        {
            case KEY_SHIFT:
            {
                // set player stop running (switch to walking mode)
                eventData.ix = false;
                pEventMgr_->PostEvent("player_run", NO_DELAY, &eventData);
                break;
            }
        }
    }
}

//**********************************************************************************

//---------------------------------------------------------
// Desc:  update player (movement, animations, etc.)
//---------------------------------------------------------
void GameLevelStalker::UpdatePlayerActions(const float dt)
{
    ECS::PlayerSystem& player = pEnttMgr_->playerSys_;
    float currActTime = player.GetCurrActTime();

    currActTime += dt;

    // if "act" is finished (we reloaded weapon, shoot, ect.) we switch to "idle" animation
    if (currActTime >= player.GetEndActTime())
    {
        player.SetCurrActTime(0);

        if (player.IsReloading())
            player.SetIsReloading(false);

        if (player.IsShooting())
            player.SetIsShooting(false);

        if (player.IsDrawWeapon())
            player.SetIsDrawWeapon(false);

        // switch to idle
        //PlayerPlayAnimWeaponIdle(pEngine_, nullptr);
    }
    else
    {
        player.SetCurrActTime(currActTime);
    }
}

//---------------------------------------------------------
// Desc:  update the rainbow anomaly (place point light near each rainbow particle)
//---------------------------------------------------------
void GameLevelStalker::UpdateRainbowAnomaly()
{
    ECS::EntityMgr& mgr = *pEngine_->GetECS();

    ECS::NameSystem&      nameSys      = mgr.nameSys_;
    ECS::ParticleSystem&  particleSys  = mgr.particleSys_;
    ECS::LightSystem&     lightSys     = mgr.lightSys_;

    const EntityID anomaly0 = nameSys.GetIdByName("anomaly_rainbow_0");
    const EntityID anomaly1 = nameSys.GetIdByName("anomaly_rainbow_1");

    const cvector<ECS::Particle>& particles0 = particleSys.GetParticlesOfEmitter(anomaly0);
    const cvector<ECS::Particle>& particles1 = particleSys.GetParticlesOfEmitter(anomaly1);
    const size                   numRainbows = particles0.size() + particles1.size();

    // we have no rainbow particles to update
    if (numRainbows == 0)
        return;

    constexpr size numPointL = 8;
    DirectX::XMFLOAT3 newPositions [numPointL];
    EntityID          pointLightIds[numPointL]{ INVALID_ENTT_ID };

    // we have 8 point lights for rainbows...
    const char* pointLightsNames[numPointL] =
    {
        "pointL_rainbow_1",
        "pointL_rainbow_2",
        "pointL_rainbow_3",
        "pointL_rainbow_4",
        "pointL_rainbow_5",
        "pointL_rainbow_6",
        "pointL_rainbow_7",
        "pointL_rainbow_8",
    };

    // ... find its IDs by names
    nameSys.GetIdsByNames((const char**)pointLightsNames, numPointL, pointLightIds);

    // activate point light for alive rainbows
    for (index i = 0; i < numRainbows; ++i)
        lightSys.SetLightIsActive(pointLightIds[i], true);

    // deactivate all the rest point lights
    for (index i = numRainbows; i < numPointL; ++i)
        lightSys.SetLightIsActive(pointLightIds[i], false);


    // gather positions of rainbows
    for (index i = 0; i < particles0.size(); ++i)
        XMStoreFloat3(&newPositions[i], particles0[i].pos);

    for (index posIdx = particles0.size(), i = 0; posIdx < numRainbows; ++posIdx, ++i)
        XMStoreFloat3(&newPositions[posIdx], particles1[i].pos);

    // place point light in exact position of related rainbow particle
    mgr.transformSys_.SetPositions(pointLightIds, numRainbows, newPositions);
}

//---------------------------------------------------------
// Desc:  init sounds related stuff for the scene
//---------------------------------------------------------
void GameLevelStalker::SetupLevelSounds()
{
    //
    // gather sounds ids (so we don't need to get it by names each time)
    //

    Core::SoundMgr& soundMgr = Core::g_SoundMgr;

    // get ids of thunder sounds
    thunderSoundIds_[0] = soundMgr.GetSoundIdByName("thunder_0");
    thunderSoundIds_[1] = soundMgr.GetSoundIdByName("thunder_1");
    thunderSoundIds_[2] = soundMgr.GetSoundIdByName("thunder_2");
    thunderSoundIds_[3] = soundMgr.GetSoundIdByName("thunder_3");

    // get id of the rain sound
    rainSoundId_ = soundMgr.GetSoundIdByName("ambient_rain");

    // get ids of actor's steps
    ECS::PlayerData& player = pEngine_->GetECS()->playerSys_.GetData();
    player.soundStepL = soundMgr.GetSoundIdByName("actor_stepL");
    player.soundStepR = soundMgr.GetSoundIdByName("actor_stepR");

    //
    // create event handler for some sounds so we will be able to know when
    // sound is over, or it is currently playing
    //
    Core::Sound* pSoundStepL = soundMgr.GetSound(player.soundStepL);
    IDirectSoundBuffer8* pSoundBufStepL = pSoundStepL->GetBuffer();

    // create notification event
    eventStepLDone = CreateEvent(NULL, FALSE, FALSE, NULL);

    // attach notification to the END of buffer
    IDirectSoundNotify8* pNotifyStep = nullptr;
    pSoundBufStepL->QueryInterface(IID_IDirectSoundNotify8, (void**)&pNotifyStep);

    DSBPOSITIONNOTIFY notify = {};
    notify.dwOffset     = DSBPN_OFFSETSTOP; // end of buffer
    notify.hEventNotify = eventStepLDone;

    pNotifyStep->SetNotificationPositions(1, &notify);
    pNotifyStep->Release();
}

//---------------------------------------------------------
// Desc:  update position of the rain so it is always over the player
//---------------------------------------------------------
void GameLevelStalker::UpdateRainPos()
{
    ECS::EntityMgr* pEnttMgr = pEngine_->GetECS();
    const DirectX::XMFLOAT3 p = pEnttMgr->playerSys_.GetPosition();
    pEnttMgr->PushEvent(ECS::EventTranslate(rainEnttId_, p.x, p.y, p.z));
}

//---------------------------------------------------------
// Desc:  play thunder sound
//---------------------------------------------------------
void GameLevelStalker::UpdateThunderstorm(const float dt)
{
    static float thunderTimer = 0;
    static int thunderSoundIdx = 0;

    thunderTimer += dt;

    // play thunder sound each "thunderInterval" seconds
    if (thunderTimer > thunderInterval_)
    {
        const SoundID id = thunderSoundIds_[thunderSoundIdx];
        Core::Sound* pThunderSound = Core::g_SoundMgr.GetSound(id);

        pThunderSound->PlayTrack();

        thunderTimer = 0;

        // switch to another type of thunder sound
        thunderSoundIdx++;
        thunderSoundIdx &= 3;   // idx % 4
    }
}

//---------------------------------------------------------
// Desc:  we will be able to restart shooting sound only after
//        a particular interval since the start
//---------------------------------------------------------
void GameLevelStalker::UpdateShootSound(const float dt)
{
    ECS::PlayerSystem& player = pEngine_->GetECS()->playerSys_;
    ECS::PlayerData& playerData = player.GetData();

    playerData.shotTimer += dt;

    if (playerData.soundShotPlaying)
    {
        if (playerData.shotTimer < player.GetActiveWeapon().shotInterval)
            return;

        playerData.soundShotPlaying = false;
        playerData.shotTimer = 0;
    }
}

//---------------------------------------------------------
// Desc:  call it each frame
//        update player's footsteps sounds: step right goes properly after step left
//---------------------------------------------------------
void GameLevelStalker::UpdatePlayerFootstepsSound(const float dt)
{
    ECS::PlayerData& player = pEngine_->GetECS()->playerSys_.GetData();

    // which stepL sound is playing...
    if (player.soundStepL_Playing && !player.soundStepR_Played)
    {
        player.stepTimer += dt;

        if (player.stepTimer <= player.currStepInterval)
            return;

        // check if stepL finished playing
        if (WaitForSingleObject(eventStepLDone, 0) != WAIT_OBJECT_0)
            return;

        // play another step sound
        Core::Sound* pSoundStepR = Core::g_SoundMgr.GetSound(player.soundStepR);

        pSoundStepR->PlayTrack();
        player.soundStepR_Played = true;
        player.soundStepL_Playing = false;
        player.stepTimer = 0;
    }
}

} // namespace
