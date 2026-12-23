// ====================================================================================
// Filename:     system_state.h
// Description:  global container for the information
//               about the current state of the engine/game
// Revising:     25.11.22
// ====================================================================================
#pragma once

#include <types.h>
#include <DirectXMath.h>
#include <math/vec2.h>
#include <math/vec3.h>
#include <intsafe.h>
#include "../Render/enum_r_stages.h"

namespace Core
{

//---------------------------------------------------------

struct RenderStats
{
    UINT64 IAVertices;
    UINT64 IAPrimitives;
    UINT64 VSInvocations;
    UINT64 GSInvocations;
    UINT64 GSPrimitives;
    UINT64 CInvocations;
    UINT64 CPrimitives;
    UINT64 PSInvocations;
    UINT64 HSInvocations;
    UINT64 DSInvocations;
    UINT64 CSInvocations;
};

//---------------------------------------------------------

struct SysState
{
    // GPU info
    char gpuName[32];
    int  vramSizeMb = 0;

    Vec2i mousePos = { 0,0 };               // the mouse cursor's position
    int fps = 0;                             // framerate
    int cpu = 0;                             // cpu performance
    Vec2i wndSize = { 800, 600 };               // current size of the window
                
    //-----------------------------------------------------
    // this frame render stats
    //-----------------------------------------------------
    eRenderStage renderStageToObserve;          // for which rendering stage we will gather pipeline statistics
    RenderStats renderStageStats;               // pipeline statistics for selected rendering stage

    uint32 numDrawnTrnCell          = 0;        // how many terrain patches (cells) did we render
    uint32 numCullTrnCell           = 0;        // how many terrain patches (cells) were culled

    uint32 numVisDirLight           = 0;        // number of visible light sources
    uint32 numVisPointLight         = 0;
    uint32 numVisSpotLight          = 0;

    uint32 numDrawnEnttsInstances   = 0;        // the number of rendered entities instances
    uint32 numDrawCallsEnttsInstances = 0;      // the number of draw calls for all entities

    float gameTime    = 0.0f;                     // time passed since the start of the app
    float deltaTime   = 0.0f;                     // seconds per last frame

    float updateTime        = 0;                // duration time of the whole update process
    float updateTimeAvg     = 0;                // (ms) average time of update for last 0.5 sec
    float updateTimeGame    = 0;                // duration (ms) of game updating
    float updateTimeEngine  = 0;                // duration (ms) of engine updating

    float initTimeSec = 0;                      // duration in seconds of the engine + game level initialization 

    float msRenderTimings   [R_Max]{ 0.0f };
    float msRenderTimingsAvg[R_Max]{ 0.0f };

    eRenderStage executedRenderStages[R_Max];
    int          numExecRenderStagesColorPass = 0;  // number of executed stages related only to the color pass

    //-----------------------------------------------------

    Vec3 cameraPos;             // the current position of the currently main camera
    Vec3 cameraDir;             // the current rotation of the currently main camera
    DirectX::XMMATRIX cameraView;            // view matrix of the currently main camera
    DirectX::XMMATRIX cameraProj;            // projection matrix of the currently main camera

    //-----------------------------------------------------

    bool isEditorMode       = true;          // if == false, then we are in the "game mode"
    bool isShowDbgInfo      = false;         // show/hide debug text info in the game mode
    bool intersect          = false;         // the flag to define if we clicked on some model or not
    bool collectGpuMetrics  = false;         // do we want to gather GPU metrics or not?
};

//---------------------------------------------------------
// global instance of the system/engine/app state
//---------------------------------------------------------
extern SysState g_SysState;

} // namespace Core
