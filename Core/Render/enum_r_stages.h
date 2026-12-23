/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: enum_r_timestamps.h
    Desc:     enumeration + names of rendering timestamps
              (used for duration measurement of different rendering stages)

    Created:  14.10.2025 by DimaSkup
\**********************************************************************************/
#pragma once


enum eRenderStage : uint8
{
    R_BeginFrame,
    R_ClearFrame,

    // render passes (duration of each calculated btw the passes)
    R_ShadowPass,
    R_DepthPrepass,
    R_ColorPass,
    R_PostFXPass,       // duration of the post-effects computation
    R_DebugPass,

    // color pass related stages (duration of each calculated btw each timestamp)
    R_ColorPassBegin,
    R_Weapon,
    R_Grass,
    R_Masked,
    R_Opaque,
    R_SkinnedModels,
    R_Terrain,
    R_Decals,
    R_Sky,
    R_SkyPlane,
    R_Blended,
    R_Translucent,
    R_Particles,

    R_FullScene,        // rendering duration of the whole 3D scene
    R_RenderUI,         // rendering duration of the UI only
    R_FullFrame,        // rendering duration of the whole frame

    R_Max
};

const eRenderStage s_RenderPasses[] = {
    R_ShadowPass,
    R_DepthPrepass,
    R_ColorPass,
    R_PostFXPass,
    R_DebugPass,
};

// allow gathering of pipeline (rendering) statistics ONLY for these stages/passes
const eRenderStage s_AllowCollectRenderData[] = {

    R_ShadowPass,
    R_DepthPrepass,
    R_ColorPass,
    R_PostFXPass,       // duration of the post-effects computation
    R_DebugPass,

    R_Weapon,
    R_Grass,
    R_Masked,
    R_Opaque,
    R_SkinnedModels,
    R_Terrain,
    R_Decals,
    R_Sky,
    R_SkyPlane,
    R_Blended,
    R_Translucent,
    R_Particles,

    R_FullScene,        // rendering duration of the whole 3D scene
    R_RenderUI,         // rendering duration of the UI only
    R_FullFrame,        // rendering duration of the whole frame
};

static const char* s_GpuTimestampNames[] =
{
    "R_Begin",
    "R_Clear",

    "R_ShadowPass",
    "R_DepthPass",
    "R_ColorPass",
    "R_PFX_Pass",
    "R_DbgPass",

    "R_ColorPassBegin",
    "R_Weapon",
    "R_Grass",
    "R_Masked",
    "R_Opaque",
    "R_Skinned",
    "R_Terrain",
    "R_Decals",
    "R_Sky",
    "R_SkyPlane",
    "R_Blended",
    "R_Transluc",
    "R_Particle",

    "R_FullScene",
    "R_UI",
    "R_FullFrame"
};
