//==================================================================================
// Filename:   Game.cpp
// Created:    25.07.2025  by DimaSkup
//==================================================================================
#include "../Common/pch.h"
#include "game.h"
#include <types.h>
#include <ECS/Entity/entity_mgr.h>

#include <Core/Engine/engine.h>
#include <Core/Model/model_mgr.h>

//#include <Render/debug_draw_manager.h>
#include <Core/Model/animation_mgr.h>
#include <Core/Input/keyboard.h>
#include <Core/Sound/sound_mgr.h>
#include <Core/Sound/sound.h>
#include <Core/Terrain/terrain.h>

//#include <Model/model_importer.h>
//#include <Model/ufbx.h>

#include <Core/UI/Text/text_mgr.h>

#include "../Initializers/game_initializer.h"

#include "game_level_test.h"
#include "game_level_stalker.h"
#include "game_level_new.h"
#include "event_handlers.h"

// LUA stuff
#include "../Lua/lua_stuff.h"
#include "../Lua/lua_lib_event.h"
#include "../Lua/lua_lib_player.h"

using namespace Core;


//---------------------------------------------------------
// Game is a singleton;
// so return a ptr to its only one instance
//---------------------------------------------------------
CGame* CGame::Instance()
{
    static CGame instance;
    return &instance;
}

//---------------------------------------------------------
//---------------------------------------------------------
CGame::~CGame()
{
}

//---------------------------------------------------------
// Desc:    init all the game related stuff
//---------------------------------------------------------
bool CGame::Init(Core::Engine* pEngine)
{
    assert(pEngine);
    assert(pEngine->GetECS());

    pEngine_ = pEngine;
    pEnttMgr_ = pEngine_->GetECS();

    LogMsg(LOG, "game scene initialization: start");

    const TimePoint initStartTime = g_Timer.GetTimePoint();

    const Core::EngineConfigs& engineCfgs = pEngine->GetConfigs();
    const char* levelName = engineCfgs.GetStr("LOAD_LEVEL");

    GameInitializer gameInit;
    GameInitPaths initPaths;


#if 1
    // init a quad tree
    Rect3d worldBox = { 0,512, 1, 127, 0,512 };
    const float maxWorldHeight = 160;
    const int quadTreeDepth = 6;
    worldBox.y1 = Max(worldBox.y1, maxWorldHeight);
    pEnttMgr_->quadTree_.Init(worldBox, quadTreeDepth);
#endif

    gameInit.ReadGameInitPaths(levelName, initPaths);
    gameInit.InitAssets(initPaths, pEngine_);
    gameInit.InitEntities(*pEnttMgr_, initPaths);
    gameInit.InitTerrain(*pEnttMgr_, initPaths.terrainFilepath);
    gameInit.InitGrass(*pEnttMgr_, initPaths.grassFilepath);
    gameInit.InitSky(*pEnttMgr_, initPaths.skyFilepath);


    // create and setup a specific level
    if (strcmp(levelName, "test") == 0)
    {
        pCurrLevel_ = new GameLevelTest();
    }
    else if (strcmp(levelName, "stalker") == 0)
    {
        pCurrLevel_ = new GameLevelStalker();
    }
    else if (strcmp(levelName, "new") == 0)
    {
        pCurrLevel_ = new GameLevelNew();
    }
    else
    {
        LogFatal(LOG, "unknown level: %s", levelName);
    }

    // init all the stuff specific for this level
    if (!pCurrLevel_->OnInit(levelName, pEngine, &eventMgr_))
    {
        LogFatal(LOG, "your level fucked up");
    }


    //
    // set the current (active) camera
    //
    const EntityID camIdGame   = pEnttMgr_->nameSys_.GetIdByName("game_camera");
    const EntityID camIdEditor = pEnttMgr_->nameSys_.GetIdByName("editor_camera");

    // these two cameras are required in any case
    assert(camIdGame != INVALID_ENTT_ID);
    assert(camIdEditor != INVALID_ENTT_ID);
   
    if (pEngine->GetConfigs().GetBool("START_IN_GAME_MODE"))
        pEngine->GetECS()->cameraSys_.SetActiveCamera(camIdGame);
    else
        pEngine->GetECS()->cameraSys_.SetActiveCamera(camIdEditor);


    //-----------------------------------------------------

    RegEvents();
    InitLua();

    //-----------------------------------------------------

    LogMsg(LOG, "game scene is initialized");
    SetConsoleColor(MAGENTA);
    LogMsg("-------------------------------");
    LogMsg("init of the \"%s\" level took:  %.2f sec", levelName, g_Timer.GetSecondsSince(initStartTime));
    LogMsg("-------------------------------\n\n");
    SetConsoleColor(RESET);

    return true;
}

//---------------------------------------------------------
// for testing text rendering 
//---------------------------------------------------------
void TestText(const float gameTime, Core::Engine* pEngine)
{
    using namespace Core;

    const int wndWidth = Render::g_Render.GetD3D().GetWndWidth();
    const int px = (wndWidth >> 1) + (int)(cosf(gameTime * 5.0f) * 5.0f) - 100;
    const int py = 100 + (int)(sinf(gameTime * 10.0f) * 10.0f);
    const char* msg = "HELLO, NICE COCK!";

    float rf = 0.5f * (cosf(gameTime) + 1.0f);
    float gf = 0.5f * (cosf(gameTime + 6.28f * 0.33f) + 1.0f);
    float bf = 0.5f * (cosf(gameTime + 6.28f * 0.66f) + 1.0f);

    uint8 r = (uint8)(255 * rf);
    uint8 g = (uint8)(255 * gf);
    uint8 b = (uint8)(255 * bf);

    const float s = sinf(gameTime) + 2.0f;

    g_Text.SetFontType(FONT_TYPE_GAME);
    g_Text.FlushAttr();
    g_Text.SetTextColor(r, g, b, 255);
    g_Text.SetFontScale(s);
    g_Text.SetPos(px, py);
    g_Text.Draw(msg);

    g_Text.SetAttr(TEXT_ATTR_SHADOW);
    g_Text.SetTextColor(255, 255, 255, 255);
    g_Text.SetFontScale(1.5f);
    g_Text.SetShadowOffset(2, -2);

    g_Text.SetShadowColor(202, 0, 4, 255);
    g_Text.SetPos(wndWidth - 200, 700);
    g_Text.Draw("HP: 100");

    g_Text.SetShadowColor(41, 135, 49, 255);
    g_Text.SetPos(wndWidth - 200, 750);
    g_Text.Draw("STAMINA: 100");

    g_Text.SetShadowColor(2, 87, 138, 255);
    g_Text.SetPos(wndWidth - 200, 800);
    g_Text.Draw("MANA: 100");

    const uint8 alpha = (uint8)((sinf(gameTime) + 1.0f) * 0.5f * 255.0f);
    g_Text.SetTextColor(255, 255, 255, alpha);
    g_Text.SetPos(wndWidth - 200, 850);
    g_Text.Draw("ALPHA TEST");
}

//---------------------------------------------------------
// process input from keyboard and mouse
//---------------------------------------------------------
void CGame::ProcessInput()
{
    if (!pEngine_->IsGameMode())
        return;

    HandleGameEventKeyboard();
    HandleGameEventMouse();
}

//---------------------------------------------------------
// Desc:    update the game
// Args:    dt       - the time passed since the previous frame
//          gameTime - time passed since the start of the game session
//---------------------------------------------------------
bool CGame::Update(const float dt, const float gameTime)
{
    // update timings
    deltaTime_ = dt;
    gameTime_ = gameTime;

    if (!pEngine_->IsGameMode())
        return true;

    pCurrLevel_->OnUpdate(dt, gameTime);

    // after handling of the keyboard event we may have switched to the editor mode
    if (!pEngine_->IsGameMode())
        return true;


    HandleTriggers(dt, gameTime);

    // handle events from the events bus
    while (const Event* e = eventMgr_.GetNextEvent())
    {
        assert(e->id != INVALID_EVENT_ID);
        eventMgr_.TriggerEvent(e->id, &e->data);
    }

    //TestText(gameTime, pEngine_);

    return true;
}


//---------------------------------------------------------
// Desc:  check intersection of entities with triggers
// Args:  dt       - delta time
//        gameTime - time passed since start of the game session 
//---------------------------------------------------------
void CGame::HandleTriggers(const float dt, const float gameTime)
{
    // check intersection of the player with triggers
    ECS::EntityMgr*                 pEnttMgr = pEngine_->GetECS();
    const EntityID                  playerId = pEnttMgr->playerSys_.GetPlayerID();
    const Sphere                 colliderSph = pEnttMgr->colliderSys_.GetWorldSphere(playerId);
    const cvector<ECS::Triggered>& triggered = pEnttMgr->triggerSys_.GetTriggered(&colliderSph);

    EventData eventData;

    for (index i = 0; i < triggered.size(); ++i)
    {
        eventData.senderId = triggered[i].triggerId;
        eventMgr_.TriggerEvent(triggered[i].eventId, &eventData);
    }
}


//*****************************************************************************
//*****************************************************************************
//                            PRIVATE HELPERS
//*****************************************************************************
//*****************************************************************************


//---------------------------------------------------------
// Desc:   handle events from keyboard when we are int the game mode
//---------------------------------------------------------
void CGame::HandleGameEventKeyboard()
{
    Keyboard& keyboard = pEngine_->GetKeyboard();

    // go through each currently pressed key and handle related events
    for (const eKeyCodes code : keyboard.GetPressedKeysList())
    {
        switch (code)
        {
            case KEY_TAB:
            {
                break;
            }

            case VK_ESCAPE:
            {
                // if we pressed the ESC button we exit from the application
                LogDbg(LOG, "Esc is pressed");
                pEngine_->DoExit();
                break;
            }
            case KEY_F1:
            {
                // switch from game to the editor mode
                if (!keyboard.WasPressedBefore(KEY_F1))
                {
                    pCurrLevel_->OnStop();
                    pEngine_->SwitchToEditorMode();
                }
                break;
            }
            case KEY_F2:
            {
                // switch btw cameras modes (free / game)
                if (!keyboard.WasPressedBefore(KEY_F2))
                {
                    ECS::PlayerSystem& player = pEngine_->GetECS()->playerSys_;
                    player.SetFreeFlyMode(!player.IsFreeFlyMode());
                }
                break;
            }
            case KEY_F3:
            {
                // toggle showing of the debug info
                if (!keyboard.WasPressedBefore(KEY_F3))
                {
                    SysState& sysState = pEngine_->GetSysState();
                    sysState.isShowDbgInfo = !sysState.isShowDbgInfo;
                }
                break;
            }
            case KEY_F4:
            {
                // toggle gathering of the GPU metrics
                if (!keyboard.WasPressedBefore(KEY_F4))
                {
                    SysState& state = pEngine_->GetSysState();
                    state.collectGpuMetrics = !state.collectGpuMetrics;
                    pEngine_->SwitchGpuMetricsCollection(state.collectGpuMetrics);
                }
                break;
            }
        };
    }

    // handle keyboard events which are specific for the current level
    pCurrLevel_->OnKeyboardEvent();
}

//---------------------------------------------------------
// Desc:   hangle mouse input events
// Args:   dt - delta time
//---------------------------------------------------------
void CGame::HandleGameEventMouse()
{
    Mouse& mouse = pEngine_->GetMouse();

    // handle mouse event in a common way (common for all the levels)
    while (!mouse.EventBufferIsEmpty())
    {
        MouseEvent mouseEvent = mouse.ReadEvent();

        switch (mouseEvent.GetEventType())
        {
            case MouseEvent::EventType::Move:
            {
                MousePoint m = mouseEvent.GetPos();
                g_SysState.mousePos = { m.x, m.y };

                // prevent the cursor to get out of the window
                const Vec2i wndSz = pEngine_->GetWndSize();
                SetCursorPos(wndSz.w / 2, wndSz.h / 2);

                break;
            }

            // update the rotation of the player
            case MouseEvent::EventType::RAW_MOVE:
            {
                const float yaw   = mouseEvent.GetPosX() * g_Timer.GetDeltaTime();
                const float pitch = mouseEvent.GetPosY() * g_Timer.GetDeltaTime();

                ECS::PlayerSystem& player = pEngine_->GetECS()->playerSys_;
                player.RotateY(yaw);
                player.Pitch(pitch);

                break;
            }
            case MouseEvent::EventType::LPress:
            {
                break;
            }
            case MouseEvent::EventType::LRelease:
            {
                break;
            }
        }
    }

    // handle events in a specific way for the current level
    pCurrLevel_->OnMouseEvent();
}

//---------------------------------------------------------
// initialize all the LUA related stuff
//---------------------------------------------------------
void CGame::InitLua()
{
    g_pLuaState = luaL_newstate();
    lua_State* L = g_pLuaState;

    // load scripts by itself
    LoadLuaScripts();

    luaL_openlibs(L);           // opens the std libs

    LuaLoadPlayerLib(L);           // opens custom libs
    LuaLoadEventLib(L);           

#if 0
    {
        { "PLAYER_JUMP", ECS::ePlayerState::JUMP },
        { "PLAYER_MOVE", ECS::ePlayerState::}
    }
#endif
}

//---------------------------------------------------------
// register events and bind handlers/listeners (Lua-functions) to them
//---------------------------------------------------------
void CGame::RegEvents()
{
    eventMgr_.Subscribe("toggle_flashlight",       "PlayerToggleFlashLight");
    eventMgr_.Subscribe("player_single_shot",      "PlayerShot");
    eventMgr_.Subscribe("player_single_shot",      "PlayerPlayShotSound");
    eventMgr_.Subscribe("player_single_shot",      "PlayerPlayAnimWeaponShot");
    eventMgr_.Subscribe("player_switch_weapon",    "PlayerSwitchWeapon");
    eventMgr_.Subscribe("player_reload_weapon",    "PlayerReloadWeapon");


    eventMgr_.Subscribe("player_move",             "PlayerMove");
    eventMgr_.Subscribe("player_run",              "PlayerRun");
    eventMgr_.Subscribe("player_jump",             "PlayerJump");

    eventMgr_.Subscribe("player_shot_single",      "PlayerShot");
    eventMgr_.Subscribe("player_shot_multiple",    "PlayerMultipleShots");
    eventMgr_.Subscribe("fire_anomaly",            "HandleFireAnomaly");
    eventMgr_.Subscribe("on_enter_trigger",        "OnEnterTrigger");
    eventMgr_.Subscribe("enter_radiation_zone",    "OnEnterRadiationZone");
    eventMgr_.Subscribe("collide_radiation_zone",  "OnCollideRadiationZone");
    eventMgr_.Subscribe("leave_radiation_zone",    "OnLeaveRadiationZone");
}
