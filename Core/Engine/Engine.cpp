/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: engine.cpp
    Created:  05.10.2022 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "engine.h"

#include "gpu_profiler.h"
#include "dump_generator.h"
#include "ImGuizmo.h"
#include "ecs_facade.h"

#include "../Texture/texture_mgr.h"
#include "../Model/model_mgr.h"
#include "../Sound/sound_mgr.h"
#include "../UI/Editor/UICommon/FacadeEngineToUI.h"
#include "../UI/Text/text_mgr.h"

#include "../Render/debug_draw_mgr.h"

#include <psapi.h>

#pragma warning (disable : 4996)


namespace Core
{

//---------------------------------------------------------
// Default constructor / destructor
//---------------------------------------------------------
Engine::Engine()
{
    LogDbg(LOG, "init");
    g_Timer.Reset();       // reset the engine/game timer
}

//---------------------------------------------------------

Engine::~Engine()
{
    SetConsoleColor(YELLOW);
    LogMsg("\n");
    LogMsg("-------------------------------------------------");
    LogMsg("            START OF THE DESTROYMENT:            ");
    LogMsg("-------------------------------------------------");
    LogMsg("\n");
    SetConsoleColor(RESET);


    // unregister the window class, destroys the window,
    // reset the responsible members;
    if (hwnd_ != NULL)
    {
        ChangeDisplaySettings(NULL, 0);  // before destroying the window we need to set it to the windowed mode
        DestroyWindow(hwnd_);            // Remove the window
        hwnd_ = NULL;
        hInstance_ = NULL;

        LogDbg(LOG, "engine desctuctor");
    }

    imGuiLayer_.Shutdown();

    LogMsg(LOG, "the engine is shut down successfully");
}


// =================================================================================
//                            public methods
// =================================================================================

void Engine::BindRender(Render::CRender* pRender)
{
    assert(pRender);
    pRender_ = pRender;
}

void Engine::BindECS(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);
    pEnttMgr_ = pEnttMgr;
}

//---------------------------------------------------------
// Desc:  initialize all the main parts of the engine's Core
//---------------------------------------------------------
void Engine::Init(HINSTANCE hInstance, HWND mainWnd)
{
    // assert that all the necessary modules are already bounded
    assert(pRender_  && "did you forget to bind the render?");
    assert(pEnttMgr_ && "did you forget to bind the ECS?");

    // check support for SSE2 (Pentium4, AMD K8, and above)
    assert(DirectX::XMVerifyCPUSupport() && "XNA math not supported");

    // stuff for debug dumps generation (in case of crash)
    if (!IsDebuggerPresent())
        SetUnhandledExceptionFilter(UnhandleExceptionFilter);

    // WINDOW: store a handle to the application instance
    hInstance_   = hInstance;  
    hwnd_        = mainWnd;
    windowTitle_ = engineCfg_.GetStr("WINDOW_TITLE");

    graphics_.BindRender(pRender_);
    graphics_.BindECS(pEnttMgr_);

    // setup a facade for ECS (ECS uses it to get different data from other parts of the engine)
    pIECSFacade_ = new ECSFacade();
    pEnttMgr_->SetFacade(pIECSFacade_);

    // GRAPHICS SYSTEM: initialize the core's graphics system
    graphics_.Init(hwnd_);

    // initialize the 

    // push default render targets, depth-stencil view and vieport onto stack
    Render::D3DClass& d3d = pRender_->GetD3D();
    pRender_->PushRenderTargets(1, &d3d.pSwapChainRTV_, d3d.pDepthStencilView_);
    pRender_->PushViewport(&d3d.viewport_);

    g_SysState.wndSize = GetWndSize();
    g_SysState.renderStageToObserve = R_FullFrame;

    // TIMERS: (game timer, CPU)
    g_Timer.Tick();
    //cpu_.Init();

    // init ImGui stuff
    imGuiLayer_.Init(hwnd_, Render::GetD3dDevice(), Render::GetD3dContext());

    //
    // initialize the editor
    //

    // create a facade btw the UI and the engine parts
    pFacadeEngineToEditor_ = new Editor::FacadeEngineToUI(
        this,
        pRender_,
        pEnttMgr_,
        &graphics_,
        &Core::g_ModelMgr.GetTerrain());

    pEditor_ = new Editor::UI_Editor(pFacadeEngineToEditor_);

    EnableRenderingDebugStuff(true);


    LogMsg(LOG, "ENGINE is initialized!");
}

//---------------------------------------------------------
// Desc:   for some textures we do binding only once, so we do it here
// Args:   - cfgPath:  a path to configuration file
//---------------------------------------------------------
bool Engine::BindBindlessTextures(const char* cfgPath)
{
    if (!cfgPath || cfgPath[0] == '\0')
    {
        LogErr(LOG, "empty filepath");
        return false;
    }

    FILE* pFile = fopen(cfgPath, "r");
    if (!pFile)
    {
        LogErr(LOG, "can't open file: %s", cfgPath);
        return false;
    }

    int count = 0;
    int texSlot = 0;
    char buf[128]{ '\0' };
    char texName[128]{ '\0' };

    while (fgets(buf, sizeof(buf), pFile))
    {
        // skip comments and new lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        count = sscanf(buf, "%d %s\n", &texSlot, texName);
        assert(count == 2);

        //
        // check some semantic names to handle it separately or
        // just search for texture by its name
        //
        if (strcmp(texName, "depth_tex") == 0)
        {
            // check if we bind to the proper texture slot
            assert(Render::TEX_SLOT_DEPTH == texSlot);

            // bind a depth tex (shader resource view)
            ID3D11ShaderResourceView* pDepthSRV = nullptr;

            if (GetD3D().IsEnabled4xMSAA())
                pDepthSRV = GetD3D().GetResolvedDepthSRV();
            else
                pDepthSRV = GetD3D().GetDepthSRV();

            pRender_->SetTexturesPS((UINT)texSlot, 1U, &pDepthSRV);
        }

        else if (strcmp(texName, "depth_tex_4x_msaa") == 0)
        {
            // check if we bind to the proper texture slot
            assert(Render::TEX_SLOT_DEPTH_MSAA == texSlot);

            // bind a depth tex (shader resource view) in case when we use 4xMSAA
            ID3D11ShaderResourceView* pDepthSrv4xMSAA = GetD3D().GetDepthSRV();
            pRender_->SetTexturesPS((UINT)texSlot, 1U, &pDepthSrv4xMSAA);
        }

        else
        {
            // get a texture by its name (texture must be alrady loaded)
            TexID texId = g_TextureMgr.GetTexIdByName(texName);

            if (texId == INVALID_TEX_ID)
            {
                LogErr(LOG, "can't find a texture to bind as bindless: %s", texName);
                continue;
            }

            // bind a texture to particular slot for vertex and pixel shader 
            const Texture& tex = g_TextureMgr.GetTexById(texId);
            pRender_->SetTexturesVS((UINT)texSlot, 1U, tex.GetResourceViewAddr());
            pRender_->SetTexturesPS((UINT)texSlot, 1U, tex.GetResourceViewAddr());
        }
    }

    // great success!
    fclose(pFile);
    return true;
}

//---------------------------------------------------------
// process input from the mouse and keyboard
//---------------------------------------------------------
void Engine::ProcessInput()
{
    if (g_SysState.isEditorMode && keyboard_.HasEvents())
        HandleEditorEventKeyboard();

    keyboard_.Update();
}

//---------------------------------------------------------
// Desc:   update the engine state
//---------------------------------------------------------
void Engine::Update(const float dt, const float gameTime)
{
    // get the time which passed since the previous frame
    deltaTime_ = dt;

    g_SysState.deltaTime = dt;
    g_SysState.gameTime = gameTime;

    // compute fps and frame time (ms)
    CalculateFrameStats();

    pEnttMgr_->Update(g_Timer.GetGameTime(), dt);
    pEditor_->Update();
    graphics_.Update(dt, gameTime);
    g_ModelMgr.Update(dt);
    g_Text.Update(deltaTime_);
}

//---------------------------------------------------------
// Desc:  update rendering timings info
//---------------------------------------------------------
void Engine::UpdateRenderTimingStat(SysState& sysState)
{
    // Draw performance readout - at end of CPU frame, so hopefully the previous frame
    // (whose data we're getting) will have finished on the GPU by now.
    g_GpuProfiler.WaitForDataAndUpdate(g_Timer.GetGameTime());

    //
    // store pipeline statistics of the chosen rendering stage
    //
    const D3D11_QUERY_DATA_PIPELINE_STATISTICS& stat = g_GpuProfiler.GetRenderStats();
    g_SysState.renderStageStats.IAVertices    = stat.IAVertices;
    g_SysState.renderStageStats.IAPrimitives  = stat.IAPrimitives;
    g_SysState.renderStageStats.VSInvocations = stat.VSInvocations;
    g_SysState.renderStageStats.GSInvocations = stat.GSInvocations;
    g_SysState.renderStageStats.GSPrimitives  = stat.GSPrimitives;
    g_SysState.renderStageStats.CInvocations  = stat.CInvocations;
    g_SysState.renderStageStats.CPrimitives   = stat.CPrimitives;
    g_SysState.renderStageStats.PSInvocations = stat.PSInvocations;
    g_SysState.renderStageStats.HSInvocations = stat.HSInvocations;
    g_SysState.renderStageStats.DSInvocations = stat.DSInvocations;
    g_SysState.renderStageStats.CSInvocations = stat.CSInvocations;

    const Terrain& trn = g_ModelMgr.GetTerrain();
    g_SysState.numDrawnTrnCell = (uint32)trn.GetNumDrawnPatches();
    g_SysState.numCullTrnCell = (uint32)trn.GetNumCulledPatches();

    //
    // calculate timings (durations) of active rendering stages
    //
    memset(sysState.msRenderTimings,    0, sizeof(sysState.msRenderTimings));
    memset(sysState.msRenderTimingsAvg, 0, sizeof(sysState.msRenderTimingsAvg));

    const eRenderStage* stages = g_GpuProfiler.GetUsedTimestamps();
    const int numExecRenderStages = g_GpuProfiler.GetNumRenderTimings();
    sysState.numExecRenderStagesColorPass = 0;

    // ...for a single frame
    for (int i = 1; i < numExecRenderStages; ++i)
    {
        const eRenderStage stage = stages[i];
        sysState.msRenderTimings[stage] = g_GpuProfiler.GetDeltaTime(stage);
    }

    // ...averaged rendering timings (for last 0.5 seconds)
    if (g_GpuProfiler.IsAvgTimingsWasUpdated())
    {
        for (int i = 0; i < numExecRenderStages; ++i)
            sysState.msRenderTimingsAvg[i] = g_GpuProfiler.GetDeltaTimeAvg(stages[i]);
    }

    // gather render stages related to color pass or UI pass
    for (int i = 0; i < numExecRenderStages; ++i)
    {
        switch (stages[i])
        {
            case R_Weapon:
            case R_Grass:
            case R_Masked:
            case R_Opaque:
            case R_SkinnedModels:
            case R_Terrain:
            case R_Decals:
            case R_Sky:
            case R_SkyPlane:
            case R_Blended:
            case R_Translucent:
            case R_Particles:
            case R_RenderUI:
            {
                const int idx = sysState.numExecRenderStagesColorPass++;
                sysState.executedRenderStages[idx] = stages[i];
            }
        }
    }
}

//---------------------------------------------------------
// measure the number of frames being rendered per second (FPS);
// this method would be called every frame in order to count the frame
//
// code computes the avetage frames per second, and also the average time it takes
// to render one frame. These stats are appended to the window caption bar
//---------------------------------------------------------
void Engine::CalculateFrameStats()
{
    static int frameCount = 0;
    static int timeElapsed = 0;
    
    frameCount++;

    // compute averages over one second period
    if ((g_Timer.GetGameTime() - timeElapsed) >= 1.0f)
    {
        // store the fps value for later using (for example: render this value as text onto the screen)
        g_SysState.fps = frameCount;
   
        // reset for next average
        frameCount = 0;
        ++timeElapsed;

        // if fullscreen we don't see window caption so no need to do further calculations 
        if (isFullscreenInGameMode_)
            return;

        // print FPS, frame_time, used RAM as the window caption
        PROCESS_MEMORY_COUNTERS pmc;
        DWORD processID;
        GetWindowThreadProcessId(hwnd_, &processID);

        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processID);
        CAssert::True(hProcess != NULL, "can't get a process handle of the window");
        
        GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc));

        // in MB
        const size_t usageRAM = pmc.WorkingSetSize / 1024 / 1024;

        char buf[256]; 
        sprintf(buf, "%s  FPS: %d  Frame time: %f (ms)   RAM Usage:  %zu (mb)",
            windowTitle_.c_str(),
            Sys_GetFps(),
            Sys_GetFrameTimeMs(),
            usageRAM);

        SetWindowTextA(hwnd_, buf);		
    }
}

//---------------------------------------------------------
// Desc:   do rendering shit here
//---------------------------------------------------------
void Engine::RenderFrame()
{
    try
    {
        // begin disjoint query, and timestamp the beginning of the frame
        if (g_SysState.collectGpuMetrics)
        {
            g_GpuProfiler.SetRenderStageForStatsCollection(g_SysState.renderStageToObserve);
            g_GpuProfiler.BeginFrame();
            g_GpuProfiler.RenderStatBegin(R_FullFrame);
        }

        assert(pRender_->GetNumRenderTargetsOnStack() == 1);
        pRender_->AssertIsValidRTV();

        // Clear all the buffers before rendering
        pRender_->ClearRenderTargets();
        pRender_->ClearDepthStencilView(D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

        if (!Sys_IsGameMode())
            RenderInEditorMode();
        else  
            RenderInGameMode();

        pRender_->Update();

        // display frame on-screen and finish up queries
        GetD3D().EndScene();

        if (g_SysState.collectGpuMetrics)
        {
            g_GpuProfiler.Timestamp(R_FullFrame);
            g_GpuProfiler.RenderStatEnd(R_FullFrame);
            UpdateRenderTimingStat(g_SysState);
            g_GpuProfiler.EndFrame();
        }
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't render a frame");
        isExit_ = true;                   // exit after it (shutdown the engine)
    }
}

//---------------------------------------------------------
// Desc:   render scene + engine's editor
//---------------------------------------------------------
void Engine::RenderInEditorMode()
{
    g_GpuProfiler.Timestamp(R_ClearFrame);

    graphics_.Render3D();
    g_GpuProfiler.Timestamp(R_FullScene);

    // begin rendering of the editor elements
    imGuiLayer_.Begin();
    RenderUI();
    g_GpuProfiler.Timestamp(R_RenderUI);

    ImGui::End();
    imGuiLayer_.End();
}

//---------------------------------------------------------
// Desc:   render only scene
//---------------------------------------------------------
void Engine::RenderInGameMode()
{
    g_GpuProfiler.Timestamp(R_ClearFrame);

    graphics_.Render3D();
    g_GpuProfiler.Timestamp(R_FullScene);

    // render game UI
    RenderUI();
    g_GpuProfiler.Timestamp(R_RenderUI);
}

//---------------------------------------------------------
// Desc:  render graphics user interface
//---------------------------------------------------------
void Engine::RenderUI()
{
    // preparation before 2D rendering
    Render::D3DClass&         d3d = GetD3D();
    Render::RenderStates& rStates = d3d.GetRenderStates();
    rStates.ResetDss();
    d3d.TurnZBufferOff();
    d3d.TurnOnRSfor2Drendering();

    if (!Sys_IsGameMode())
    {
        rStates.SetBs("enabled");

        pRender_->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // all render the scene view space and gizmos (if any entt is selected)
        pEditor_->RenderSceneViewport();

        // HACK: we set background color for ImGui elements (except of scene windows)
        //       each fucking time because if we don't do it we will have 
        //       scene objects which are using blending to be mixed with 
        //       ImGui bg color; so we want to have proper scene colors;
        ImVec4* colors = ImGui::GetStyle().Colors;
        colors[ImGuiCol_WindowBg] = imGuiLayer_.GetBgColor();

        pEditor_->Render();

        // reset: ImGui window bg color to fully invisible since we
        //        want to see the scene through the window
        colors[ImGuiCol_WindowBg] = { 0,0,0,0 };
    }
    else
    {
        rStates.SetBs("sprites");
        pRender_->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
        pRender_->Render2dSprites();

        rStates.SetBs("text");
        pRender_->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_Text.Render();
    }

    // reset after 2D rendering
    GetD3D().TurnZBufferOn();
    rStates.ResetBs();
}

//---------------------------------------------------------
// Desc:  turn on/off gathering of GPU rendering metrics
//---------------------------------------------------------
void Engine::SwitchGpuMetricsCollection(const bool state)
{
    g_GpuProfiler.SwitchMetricsCollection(state);
}

// =================================================================================
// Window events handlers 
// =================================================================================

//---------------------------------------------------------
// Desc:  define that the app is curretly running or paused
//---------------------------------------------------------
void Engine::EventActivate(const APP_STATE state)
{
    if (state == APP_STATE::ACTIVATED)
    {
        isPaused_ = false;
        g_Timer.Start();
    }
    else if (state == APP_STATE::DEACTIVATED)
    {
        isPaused_ = true;
        g_Timer.Stop();
    }
}

//---------------------------------------------------------
// Desc:  handle the window movement
//---------------------------------------------------------
void Engine::EventWindowMove(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{

}

//---------------------------------------------------------
// Desc:  handle the WM_SIZE event
//---------------------------------------------------------
void Engine::EventWindowResize(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    const UINT width  = (UINT)LOWORD(lParam);
    const UINT height = (UINT)HIWORD(lParam);

    assert(pRender_ != nullptr);

    if (!pRender_->ResizeSwapChain(hwnd, width, height))
        PostQuitMessage(0);

    g_SysState.wndSize = Vec2i(width, height);

    // update all the cameras according to new dimensions
    if (pEnttMgr_)
    {
        pEnttMgr_->cameraSys_.SetAspectRatioForEachCamera(ToVec2(g_SysState.wndSize));
    }

    pRender_->UpdateCbWindowSize((float)width, (float)height);
}

//---------------------------------------------------------
// Desc:  handle the WM_SIZING event
//---------------------------------------------------------
void Engine::EventWindowSizing(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    RECT wndRect;
    GetWindowRect(hwnd, &wndRect);   // get the window dimensions

    const int posX   = wndRect.left;
    const int posY   = wndRect.top;
    const int width  = wndRect.right - posX;
    const int height = wndRect.bottom - posY;

    switch (wParam)
    {
        case WMSZ_LEFT:
        case WMSZ_RIGHT:
        case WMSZ_TOP:
        case WMSZ_BOTTOM:
        {
            // Set new dimensions
            SetWindowPos(hwnd, NULL, posX, posY, width, height, SWP_NOMOVE | SWP_NOZORDER);

            g_SysState.wndSize = { width, height };
            break;
        }
    }

    pRender_->UpdateCbWindowSize((float)width, (float)height);
}

//---------------------------------------------------------
// Desc:   handle camera movement when we're in the editor mode
//---------------------------------------------------------
void HandleEditorCameraMovement(
    const eKeyCodes code,
    const float deltaTime,
    const Keyboard& keyboard,
    ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    ECS::CameraSystem& camSys = pEnttMgr->cameraSys_;
    const EntityID      camID = pEnttMgr->nameSys_.GetIdByName("editor_camera");
    const float   cameraSpeed = 3;
    const float      speedMul = keyboard.IsPressed(KEY_SHIFT) ? 10.0f : 1.0f;
    const float         speed = cameraSpeed * speedMul * deltaTime;

    switch (code)
    {
        case KEY_SPACE:   camSys.MoveUp(camID, +speed);     break;
        case KEY_A:       camSys.Strafe(camID, -speed);     break;
        case KEY_D:       camSys.Strafe(camID, +speed);     break;
        case KEY_S:       camSys.Walk  (camID, -speed);     break;
        case KEY_W:       camSys.Walk  (camID, +speed);     break;
        case KEY_X:       camSys.MoveUp(camID, -speed);     break;
    }
}

//---------------------------------------------------------
// Desc:   a handler for keyboard events when we're in the editor mode
//---------------------------------------------------------
void Engine::HandleEditorEventKeyboard(void)
{
    for (const eKeyCodes keyCode : keyboard_.GetPressedKeysList())
    {
        switch (keyCode)
        {
            // case (keys 0-3): switch the number of directional lights
            case KEY_0:
            case KEY_1:
            case KEY_2:
            case KEY_3:
            {
                int numDirLights = keyCode - (int)(KEY_0);
                pRender_->UpdateCbDirLightsCount((uint)numDirLights);

                break;
            }
            case KEY_RETURN:   // ENTER
            {
                if (!keyboard_.WasPressedBefore(KEY_RETURN))
                    pEditor_->CreateHistoryItem();
                break;
            }
            case KEY_A:
            case KEY_D:
            case KEY_W:
            case KEY_SPACE:
            {
                if (pEditor_->IsCameraNoClip())
                    HandleEditorCameraMovement(keyCode, deltaTime_, keyboard_, pEnttMgr_);
                break;
            }

            case KEY_S:
            {
                if (pEditor_->IsCameraNoClip())
                {
                    HandleEditorCameraMovement(keyCode, deltaTime_, keyboard_, pEnttMgr_);
                    continue;
                }

                if (keyboard_.WasPressedBefore(KEY_S))
                    break;

                if (!pEditor_->IsAnyEnttSelected())
                    continue;

                // shift + S: enable gizmo for scaling
                if (keyboard_.IsPressed(KEY_SHIFT))
                {
                    pEditor_->SetGizmoOperation(ImGuizmo::OPERATION::SCALE);
                    break;
                }

                // or use default functional for scaling of the selected entt
                pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));

                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_SCALE)
                    pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_SCALE);

                break;
            }

            // grab/move a selected entity
            case KEY_G:
            {
                if (keyboard_.WasPressedBefore(KEY_G))
                    continue;

                if (!pEditor_->IsAnyEnttSelected())
                    continue;

                // shift + G: enable gizmo for translation
                if (keyboard_.IsPressed(KEY_SHIFT))
                {
                    pEditor_->SetGizmoOperation(ImGuizmo::OPERATION::TRANSLATE);
                    break;
                }

                // or switch to default functional for grabbing/moving of the selected entt
                pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));

                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_MOVE)
                    pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE);

                break;
            }

            case KEY_X:
            {
                if (pEditor_->IsCameraNoClip())
                {
                    HandleEditorCameraMovement(keyCode, deltaTime_, keyboard_, pEnttMgr_);
                    continue;
                }

                if (keyboard_.WasPressedBefore(KEY_X))
                    continue;

                // if we're currently transforming the selected entity
                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_NONE)
                {
                    const eEnttTransformMode mode = pEditor_->GetSelectedEnttTransformMode();

                    // switch from common translation to some its specific sub-type
                    if (mode & ENTT_TRANSFORM_TRANSLATION)
                    {
                        if (keyboard_.IsPressed(KEY_SHIFT))
                            pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE_ZY);
                        else
                            pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE_X);
                    }

                    // switch from common rotation to some its specific sub-type
                    else if (mode & ENTT_TRANSFORM_ROTATION)
                    {
                        pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_ROTATE_X);
                    }
                }
                break;
            }

            case KEY_Y:
            {
                if (keyboard_.WasPressedBefore(KEY_Y))
                    continue;

                // if we're currently transforming the selected entt
                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_NONE)
                {
                    const eEnttTransformMode mode = pEditor_->GetSelectedEnttTransformMode();

                    // switch from common translation to some its specific sub-type
                    if (mode & ENTT_TRANSFORM_TRANSLATION)
                    {
                        if (keyboard_.IsPressed(KEY_SHIFT))
                            pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE_XZ);
                        else
                            pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE_Y);
                    }

                    // switch from common rotation to some its specific sub-type
                    else if (mode & ENTT_TRANSFORM_ROTATION)
                    {
                        pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_ROTATE_Y);
                    }
                }
                break;
            }

            case KEY_Z:
            {
                if (keyboard_.WasPressedBefore(KEY_Z))
                    continue;

                // switch to some mode for transformation of selected entt
                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_NONE)
                {
                    const eEnttTransformMode mode = pEditor_->GetSelectedEnttTransformMode();

                    // switch from common translation to some its specific sub-type
                    if (mode & ENTT_TRANSFORM_TRANSLATION)
                    {
                        if (keyboard_.IsPressed(KEY_SHIFT))
                            pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE_XY);
                        else
                            pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_MOVE_Z);
                    }

                    // switch from common rotation to some its specific sub-type
                    else if (mode & ENTT_TRANSFORM_ROTATION)
                    {
                        pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_ROTATE_Z);
                    }
                }

                // undo the last operation in editor
                else if (keyboard_.IsPressed(KEY_CONTROL))
                    pEditor_->UndoLastEvent();

                // toggle "no_clip" mode but in the edit
                else
                {
                    pEditor_->ToggleCameraNoClip();

                    if (pEditor_->IsCameraNoClip())
                    {
                        TurnOnClipCursorMode(hwnd_);
                        ShowSysCursor(false);
                    }
                    else
                    {
                        ClipCursor(nullptr);
                        ShowSysCursor(true);

                        ECS::CameraSystem& camSys = pEnttMgr_->cameraSys_;
                        const EntityID camId = camSys.GetActiveCamera();

                        // set a look_at point at some distance before the camera
                        const Vec3 camPos = camSys.GetPos(camId);
                        const Vec3 dir = Vec3Normalize(camSys.GetLookDir(camId));
                        const float dist = 20.0f;

                        camSys.SetLookAtPoint(camId, camPos + dir * dist);
                    }
                }
                break;
            }
            case KEY_Q:
            {
                // guizmo: turn OFF any operation
                if (keyboard_.IsPressed(KEY_CONTROL))
                    pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));
                break;
            }
            case KEY_R:
            {
                if (keyboard_.WasPressedBefore(KEY_R))
                    break;

                if (!pEditor_->IsAnyEnttSelected())
                    break;

                // shift + R: enable gizmo for rotation
                if (keyboard_.IsPressed(KEY_SHIFT))
                {
                    pEditor_->SetGizmoOperation(ImGuizmo::OPERATION::ROTATE);
                    break;
                }

                // or switch to default function for rotation of the selected ett
                pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));

                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_ROTATE)
                    pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_ROTATE);

                break;
            }
            case KEY_F1:
            {
                // switch to the game mode
                if (!keyboard_.WasPressedBefore(KEY_F1))
                    SwitchToGameMode();
                break;
            }
            case KEY_F2:
            {
                // switch btw cameras modes (free / game)
                if (!keyboard_.WasPressedBefore(KEY_F2))
                {
                    ECS::PlayerSystem& player = pEnttMgr_->playerSys_;
                    player.SetFreeFlyMode(!player.IsFreeFlyMode());
                }
                break;
            }
            case KEY_F3:
            {
                // shaders hot reload
                if (!keyboard_.WasPressedBefore(KEY_F3))
                    pRender_->ShadersHotReload();
                break;
            }
            case KEY_F4:
            {
                if (keyboard_.WasPressedBefore(KEY_F4))
                    break;

                // recompute light map for the terrain
                Terrain& terrain = g_ModelMgr.GetTerrain();
                TerrainConfig terrainCfg;

                const char* configPath = "data/terrain/terrain.cfg";
                terrain.LoadSetupFile(configPath, terrainCfg);

                // setup the terrain's lighting system
                terrain.SetLightingType(terrainCfg.lightingType);

                terrain.CustomizeSlopeLighting(
                    terrainCfg.lightDirX,
                    terrainCfg.lightDirZ,
                    terrainCfg.lightMinBrightness,
                    terrainCfg.lightMaxBrightness,
                    terrainCfg.shadowSoftness);

                terrain.UnloadLightMap();

                //terrain.UnloadLightMap();
                terrain.CalculateLighting();

                const int bitsPerPixel = 8;
                const LightmapData& lightmap = terrain.lightmap_;
                Texture& tex = g_TextureMgr.GetTexById(lightmap.id);
                

                g_TextureMgr.RecreateTextureFromRawData(
                    "terrain_light_map",
                    lightmap.pData,
                    lightmap.size,
                    lightmap.size,
                    bitsPerPixel,
                    false,
                    tex);

                // unload lightmap raw data since we're already created a texture resource with it
                terrain.UnloadLightMap();

                break;
            }

            case VK_ESCAPE:
            {
                if (keyboard_.WasPressedBefore(KEY_ESCAPE))
                    break;

                // 1. turn off any transformation of selected entity
                // 2. reject temporal transformation of selected entity 
                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_NONE)
                {
                    pEditor_->FlushTempHistory();
                    pEditor_->RestoreSelectedEnttOrigTransform();
                    pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_NONE);
                    break;
                }

                // deselect entity
                if (pEditor_->GetSelectedEnttId() != INVALID_ENTT_ID)
                {
                    pEditor_->SetSelectedEntt(0);
                    break;
                }

                // if we pressed the ESC button we exit from the application
                LogDbg(LOG, "Esc is pressed");
                isExit_ = true;
                break;
            }

            // numpad's decimal (dot): fix the view at selected entity
            case KEY_DECIMAL:
            {
                if (keyboard_.WasPressedBefore(KEY_DECIMAL))
                    continue;

                const EntityID camId = pEnttMgr_->cameraSys_.GetActiveCamera();
                pEnttMgr_->cameraSys_.FocusOnEntity(camId, pEditor_->GetSelectedEnttId());
            }
        }
    }

    // handle released keys
    while (int key = keyboard_.ReadReleasedKey())
    {
        switch (key)
        {
            case KEY_SHIFT:
            {
                pEditor_->UseSnapping(false);
                break;
            }
        }
    }
}

//---------------------------------------------------------
// Desc:   a handler for all the keyboard events
//---------------------------------------------------------
void Engine::EventKeyboard(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    inputMgr_.HandleKeyboardMessage(keyboard_, uMsg, wParam, lParam);
}

//---------------------------------------------------------
// Desc:   handle mouse events when we're in the editor mode
//---------------------------------------------------------
void Engine::HandleEditorEventMouse(void)
{
    using enum MouseEvent::EventType;
    static bool isMouseMiddlePressed = false;

    while (!mouse_.EventBufferIsEmpty())
    {
        mouseEvent_ = mouse_.ReadEvent();

        switch (mouseEvent_.GetEventType())
        {
            case Move:
            {
                const MousePoint m = mouseEvent_.GetPos();
                g_SysState.mousePos = { m.x, m.y };

                if (GetEditor()->IsCameraNoClip())
                {
                    // prevent the cursor to get out of the window
                    const Vec2i wndSz = GetWndSize();
                    SetCursorPos(wndSz.w / 2, wndSz.h / 2);
                }

                break;
            }
            case RAW_MOVE:
            {
                const int deltaX = mouseEvent_.GetPosX();
                const int deltaY = mouseEvent_.GetPosY();

                if (deltaX == 0 && deltaY == 0)
                    continue;

                if (pEditor_->IsCameraNoClip())
                {
                    const EntityID camId = pEnttMgr_->cameraSys_.GetActiveCamera();
                    pEnttMgr_->cameraSys_.RotateY(camId, (float)deltaX * deltaTime_);
                    pEnttMgr_->cameraSys_.Pitch  (camId, (float)deltaY * deltaTime_);
                }

                // are we currently transforming the selected entity
                else if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_NONE)
                {
                    pEditor_->HandleSelectedEnttTransform(deltaX, deltaY);
                }

                // rotate/move the editor's camera
                else if (isMouseMiddlePressed)
                {
                    if (keyboard_.IsPressed(KEY_SHIFT))
                        pEditor_->MoveEditorCamera(deltaX, deltaY);
                    
                    else
                        pEditor_->RotateEditorCamera(deltaX, deltaY);
                }
                break;
            }
            case LPress:
            {
                // if we currenly hovering the scene window with our mouse
                if (!pEditor_->IsSceneWndHovered())
                    continue;

                // apply the current transformation of selected entity
                if (pEditor_->GetSelectedEnttTransformMode() != ENTT_TRANSFORM_NONE)
                {
                    const EntityID id = pEditor_->GetSelectedEnttId();
                    assert(id != INVALID_ENTT_ID);

                    pEditor_->SetSelectedEnttTransformMode(ENTT_TRANSFORM_NONE);
                    pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));  // turn off the gizmo

                    pEditor_->CreateHistoryItem();
                }
              
                // we don't hover any gizmo we execute entity picking (selection) test
                else if (!pEditor_->IsGizmoHovered())
                {
                    const EntityID selectedEnttId = GetCollision()->TestEnttSelection(
                        pEnttMgr_,
                        mouseEvent_.GetPosX(),
                        mouseEvent_.GetPosY());

                    // update the UI about selection of the entity
                    if (selectedEnttId)
                    {
                        pEditor_->SetSelectedEntt(selectedEnttId);
                        pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));  // turn off the gizmo
                    }
                    else
                    {
                        pEditor_->SetSelectedEntt(0);
                        pEditor_->SetGizmoOperation(ImGuizmo::OPERATION(-1));  // turn off the gizmo
                    }
                }
                break;
            }
            case LRelease:
            {
                pEditor_->CreateHistoryItem();
                break;
            }
            case WheelUp:
            {
                // move forward
                if (pEditor_->IsSceneWndHovered() && !keyboard_.IsPressed(KEY_SHIFT))
                    pEditor_->MoveEditorCameraForward(true);

                break;
            }
            case WheelDown:
            {
                // move backward
                if (pEditor_->IsSceneWndHovered() && !keyboard_.IsPressed(KEY_SHIFT))
                    pEditor_->MoveEditorCameraForward(false);

                break;
            }
            case MPress:
                isMouseMiddlePressed = true;
                break;

            case MRelease:
                isMouseMiddlePressed = false;
                break;

            case LeftDoubleClick:
            {
                break;
            }
        } // switch
    } // while
}

//---------------------------------------------------------
// Desc:   handler for all the mouse events
//---------------------------------------------------------
void Engine::EventMouse(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    inputMgr_.HandleMouseMessage(mouse_, uMsg, wParam, lParam);

    if (!Sys_IsGameMode())
        HandleEditorEventMouse();
}

//---------------------------------------------------------
// Desc:   switch from the game to the editor mode
//---------------------------------------------------------
void Engine::SwitchToEditorMode()
{
    Render::D3DClass& d3d = pRender_->GetD3D();
    d3d.ToggleFullscreen(hwnd_, false);

    // escape from the "clip cursor" mode so that users can choose to interact
    // with other windows if desired; Note: During the game we may also use such call
    // when go to a 'pause' to get out of 'mouse-look' behavior like this.
    ClipCursor(nullptr);
    ShowSysCursor(true);

    // switch to editor's camera
    const EntityID           camId = pEnttMgr_->nameSys_.GetIdByName("editor_camera");
    const ECS::CameraData& camData = pEnttMgr_->cameraSys_.GetData(camId);

    pEnttMgr_->cameraSys_.SetActiveCamera(camId);
    pRender_->UpdateCbWorldViewOrtho(camData.baseView * camData.ortho);

    const Vec2 wndSz = { (float)d3d.GetWndWidth(), (float)d3d.GetWndHeight() };
    pRender_->UpdateCbWindowSize(wndSz.w, wndSz.h);

    g_SysState.isEditorMode = true;

    keyboard_.Update();
}

//---------------------------------------------------------
// Desc:   switch from the editor to the game mode
//---------------------------------------------------------
void Engine::SwitchToGameMode()
{
    Render::D3DClass& d3d = pRender_->GetD3D();

    d3d.ToggleFullscreen(hwnd_, isFullscreenInGameMode_);
    ShowSysCursor(false);
    TurnOnClipCursorMode(hwnd_);

    // switch to game's camera
    const EntityID           camId = pEnttMgr_->nameSys_.GetIdByName("game_camera");
    const ECS::CameraData& camData = pEnttMgr_->cameraSys_.GetData(camId);

    pEnttMgr_->cameraSys_.SetActiveCamera(camId);
    pRender_->UpdateCbWorldViewOrtho(camData.baseView * camData.ortho);

    const Vec2 wndSz = ToVec2(d3d.GetWndSize());
    pRender_->UpdateCbWindowSize(wndSz.w, wndSz.h);

    g_SysState.isEditorMode = false;
    keyboard_.Update();
}

//---------------------------------------------------------
// Desc:   limit the cursor to the be always in the window rectangle
//         (when we're in the game mode)
//---------------------------------------------------------
void Engine::TurnOnClipCursorMode(HWND hwnd)
{
    RECT rect;
    GetClientRect(hwnd, &rect);

    POINT ul{ rect.left,  rect.top };        // upper left corner
    POINT lr{ rect.right, rect.bottom };      // lower right corner

    MapWindowPoints(hwnd, nullptr, &ul, 1);
    MapWindowPoints(hwnd, nullptr, &lr, 1);

    // update: left/top/right/bottom
    rect = { ul.x, ul.y, lr.x, lr.y };

    ClipCursor(&rect);
}

//---------------------------------------------------------
// show/hide the system/OS mouse cursor (use only this function, not ShowCursor directly)
//---------------------------------------------------------
void Engine::ShowSysCursor(const bool bShow)
{
    const bool bVisible = GetEditor()->IsCursorVisible();

    // not_visible => visible
    if (!bVisible && bShow)
    {
        GetEditor()->ShowCursor(true);
        ShowCursor(TRUE);
    }

    // visible => not_visible
    else if (bVisible && !bShow)
    {
        GetEditor()->ShowCursor(false);
        ShowCursor(FALSE);
    }
}

//---------------------------------------------------------
// turn on/off rendering of debug shapes (AABBs, spheres, frustum, text, etc.)
//---------------------------------------------------------
void Engine::EnableRenderingDebugStuff(const bool onOff)
{
    assert(pRender_);
    pRender_->DoRenderPass(Render::PASS_DEBUG, onOff);

    // we want to turn off rendering...
    if (onOff == false)
    {
        g_ModelMgr.ShutdownDebugLinesBuffers();
        pRender_->DoRenderPass(Render::PASS_DEBUG, false);
        return;
    }

    // we want to turn on rendering...
    if (!g_ModelMgr.InitDebugLinesBuffers())
    {
        LogErr(LOG, "can't init buffers for debug lines");
        return;
    }

    g_DbgDrawMgr.Init();
    pRender_->DoRenderPass(Render::PASS_DEBUG, true);
}

} // namespace Core


