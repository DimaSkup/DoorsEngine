// =================================================================================
// Filename:      App.cpp
// 
// Created:       21.04.25  by DimaSkup
// =================================================================================
#include "../Common/pch.h"
#include "Application.h"
#include <Core/Texture/texture_mgr.h>
#include <Core/UI/Text/text_mgr.h>


namespace Game
{

App::App() : wndContainer_(mainHWND_)
{
}

App::~App()
{
}

//---------------------------------------------------------
// Desc:   do all the init stuff for the engine:
//         init window, init engine's modules, load scene elements, etc.
//---------------------------------------------------------
void App::Init()
{
    // compute duration of importing process
    const TimePoint initStartTime = g_Timer.GetTimePoint();

    // explicitly init Windows Runtime and COM
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr))
    {
        LogFatal(LOG, "can't explicitly initialize Windows Runtime and COM");
    }

    eventHandler_.AddEventListener(&engine_);        // set engine class as one of the window events listeners
    wndContainer_.SetEventHandler(&eventHandler_);   // set an event handler for the window container

    Render::CRender* pRender = &Render::g_Render;

    engine_.BindRender(pRender);
    engine_.BindECS(&entityMgr_);

    InitWindow();
    InitRender();
    InitEngine();

    Core::CGraphics&     graphics = engine_.GetGraphics();
    Core::SysState&      sysState = engine_.GetSysState();
    Render::D3DClass&    d3d      = pRender->GetD3D();
    ID3D11Device*        pDevice  = d3d.GetDevice();

    // after initialization of entine's modules we init the game related stuff
    // (model entities, light source, particle emitters, etc.)
    game_.Init(&engine_);

    InitGUI(pDevice, d3d.GetWndWidth(), d3d.GetWndHeight());

    engine_.SwitchToEditorMode();
 
    // for some textures do its binding only once
    engine_.BindBindlessTextures("data/bindless_textures.cfg");

    //
    // create a str with duration time about the engine initialization process
    //
    sysState.initTimeSec = g_Timer.GetSecondsSince(initStartTime);

    // print into console and log file info about duration of the initialization 
    SetConsoleColor(GREEN);
    LogMsg(" ");
    LogMsg("---------------------------------------------");
    LogMsg("Engine + game init time: %.2fsec", sysState.initTimeSec);
    LogMsg("---------------------------------------------");
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  initialize the main window
//---------------------------------------------------------
bool App::InitWindow()
{
    const Core::EngineConfigs& cfgs = engine_.GetConfigs();

    // get main params for the window initialization
    const bool isFullScreen     = cfgs.GetBool("FULL_SCREEN");
    const std::string wndTitle  = cfgs.GetStr("WINDOW_TITLE");
    const std::string wndClass  = "MyWindowClass";
    const int wndWidth          = cfgs.GetInt("WINDOW_WIDTH");
    const int wndHeight         = cfgs.GetInt("WINDOW_HEIGHT");
   
    bool result = wndContainer_.renderWindow_.Init(
        hInstance_,
        mainHWND_,
        isFullScreen,
        wndTitle,
        wndClass,
        wndWidth,
        wndHeight);

    if (!result)
        LogErr(LOG, "can't init the window");

    return result;
}

//---------------------------------------------------------
// init the engine (core)
//---------------------------------------------------------
void App::InitEngine()
{
    engine_.Init(hInstance_, mainHWND_);
}

//---------------------------------------------------------
// Desc:   prepare params for initialization of the "Render" module and init it
//---------------------------------------------------------
bool App::InitRender()
{
    Render::CRender* pRender = &Render::g_Render;
    const Core::EngineConfigs& cfgs = engine_.GetConfigs();

    // prepare WVO (world * base_view * ortho) matrix for 2D rendering
    const bool startInGameMode  = cfgs.GetBool("START_IN_GAME_MODE");
    const char* cameraEnttName  = (startInGameMode) ? "game_camera" : "editor_camera";
    const EntityID cameraId     = entityMgr_.nameSys_.GetIdByName(cameraEnttName);
 
    const DirectX::XMMATRIX& baseView = entityMgr_.cameraSys_.GetBaseView(cameraId);
    const DirectX::XMMATRIX& ortho    = entityMgr_.cameraSys_.GetOrtho(cameraId);
    const DirectX::XMMATRIX  WVO      = baseView * ortho;

    // setup initial params for the "Render" module
    Render::InitParams renderParams;

    renderParams.worldViewOrtho = DirectX::XMMatrixTranspose(WVO);

    // setup fog params
    renderParams.fogColor.x     = cfgs.GetFloat("FOG_RED");
    renderParams.fogColor.y     = cfgs.GetFloat("FOG_GREEN");
    renderParams.fogColor.z     = cfgs.GetFloat("FOG_BLUE");
    renderParams.fogStart       = cfgs.GetFloat("FOG_START");
    renderParams.fogRange       = cfgs.GetFloat("FOG_RANGE");

    renderParams.vsyncEnabled   = cfgs.GetBool("VSYNC_ENABLED");
    renderParams.fullscreen     = cfgs.GetBool("FULL_SCREEN");
    renderParams.enable4xMSAA   = cfgs.GetBool("ENABLE_4X_MSAA");


    // init the "Render" module
    if (!pRender->Init(mainHWND_, renderParams))
    {
        LogErr(LOG, "can't init the render module");
        return false;
    }

    // save info about GPU (we show it when render dbg text)
    Render::D3DClass& d3d = Render::g_Render.GetD3D();
    Core::SysState& sysState = engine_.GetSysState();
    d3d.GetVideoCardInfo(sysState.gpuName, sizeof(sysState.gpuName), sysState.vramSizeMb);

    return true;
}

//---------------------------------------------------------
// Desc: initialize the GUI stuff 
//---------------------------------------------------------
bool App::InitGUI(
    ID3D11Device* pDevice,
    const int wndWidth,
    const int wndHeight)
{
    assert(pDevice);
    assert(wndWidth > 0);
    assert(wndHeight > 0);

    using namespace Core;

    SetConsoleColor(YELLOW);
    LogMsg("");
    LogMsg("----------------------------------------------------------");
    LogMsg("                    INITIALIZATION: GUI                   ");
    LogMsg("----------------------------------------------------------\n");

    char dbgFontDataFilepath[64]{'\0'};
    char gameFontDataFilepath[64]{'\0'};
    char dbgFontTexName[MAX_LEN_TEX_NAME]{'\0'};
    char gameFontTexName[MAX_LEN_TEX_NAME]{'\0'};

    const Core::EngineConfigs& cfgs = engine_.GetConfigs();

    // generate paths to fonts texture and data file
    strcat(dbgFontDataFilepath, g_RelPathUIDataDir);
    strcat(dbgFontDataFilepath, cfgs.GetStr("DBG_FONT_DATA_PATH"));

    strcat(gameFontDataFilepath, g_RelPathUIDataDir);
    strcat(gameFontDataFilepath, cfgs.GetStr("GAME_FONT_DATA_PATH"));

    strcat(dbgFontTexName,  cfgs.GetStr("DBG_FONT_TEX_NAME"));
    strcat(gameFontTexName, cfgs.GetStr("GAME_FONT_TEX_NAME"));

    const TexID dbgFontTexId  = Core::g_TextureMgr.GetTexIdByName(dbgFontTexName);
    const TexID gameFontTexId = Core::g_TextureMgr.GetTexIdByName(gameFontTexName);

    // initialize fonts for the text manager
    Core::g_Text.InitFont(FONT_TYPE_DEBUG, dbgFontTexId, dbgFontDataFilepath);
    Core::g_Text.InitFont(FONT_TYPE_GAME, gameFontTexId, gameFontDataFilepath);

    return true;
}

//---------------------------------------------------------
// Desc:  run application's infinite/game loop
//---------------------------------------------------------
void App::Run()
{
    while (wndContainer_.renderWindow_.ProcessMessages(hInstance_, mainHWND_) == true)
    {
        if (!engine_.IsPaused())
        {
            g_Timer.Tick();

            game_.ProcessInput();
            engine_.ProcessInput();

            // update game and engine
            Update(
                g_Timer.GetDeltaTime(),
                g_Timer.GetGameTime());

            engine_.RenderFrame();
        }
        else
        {
            Sleep(100);
        }

        if (engine_.IsExit())
            break;
    }
}

//---------------------------------------------------------
// Desc:  update the game and then update the engine;
//        aslo calculate duration of updating process
//---------------------------------------------------------
void App::Update(const float dt, const float gameTime)
{
    // calc duration of updating process
    static int   numFramesHalfSec = 0;
    static float sumTime          = 0;
    static float sumUpdateTime    = 0;

    const TimePoint startTimestamp = g_Timer.GetTimePoint();

    game_.Update(dt, gameTime);
    const TimePoint gameUpdatedTimestamp = g_Timer.GetTimePoint();

    engine_.Update(dt, gameTime);

    // calc the duration of the whole update process and its stages
    const TimeDurationMs durEngineUpdate = g_Timer.GetTimePoint() - gameUpdatedTimestamp;
    const TimeDurationMs durGameUpdate   = gameUpdatedTimestamp - startTimestamp;
    const TimeDurationMs updateDuration  = durGameUpdate + durEngineUpdate;

    Core::SysState& sysState = engine_.GetSysState();
    sysState.updateTimeGame   = durGameUpdate.count();
    sysState.updateTimeEngine = durEngineUpdate.count();
    sysState.updateTime       = updateDuration.count();

    sumUpdateTime += sysState.updateTime;
    numFramesHalfSec++;
    sumTime += dt;

    // if time > 500 ms...
    if (sumTime > 0.5f)
    {
        // ... compute averaged updating time for last 0.5 seconds
        sysState.updateTimeAvg = sumUpdateTime / numFramesHalfSec;
        sumUpdateTime    = 0;
        numFramesHalfSec = 0;
        sumTime          = 0;
    }
}

//---------------------------------------------------------
// call all the rendering stuff here
//---------------------------------------------------------
void App::Render()
{
}

//---------------------------------------------------------

void App::Close()
{
    eventHandler_.DetachAllEventListeners();
    wndContainer_.renderWindow_.UnregisterWindowClass(hInstance_);
}

}; // namespace Game
