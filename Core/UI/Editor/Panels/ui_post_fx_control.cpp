/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_post_fx_control.cpp

    Created:  07.11.2025 by DimaSkup
\**********************************************************************************/
#include "ui_post_fx_control.h"
#include <UICommon/IFacadeEngineToUI.h>
#include <enum_pfx.h>
#include <imgui.h>

namespace Editor
{

//---------------------------------------------------------
// flags to define if we need to draw post effects control fields
//---------------------------------------------------------
bool s_ShowControl[NUM_POST_EFFECTS]{ 0 };

//---------------------------------------------------------
// Arr of pointers to post effect params controller [post_fx => func]
//---------------------------------------------------------
void (*FuncDrawControlPostFx[NUM_POST_EFFECTS])(void) { nullptr };


//---------------------------------------------------------
// Desc:  change a single post effect's parameter
//---------------------------------------------------------
inline void DragFloat(const char* label, const ePostFxParam param)
{
    assert(g_pFacade);
    assert(label && label[0] != '\0');

    float value = g_pFacade->GetPostFxParam(param);

    if (ImGui::DragFloat(label, &value, 0.01f))
        g_pFacade->SetPostFxParam(param, value);
}

//---------------------------------------------------------
// Desc:  change some post effect's color parameter (3 floats)
//---------------------------------------------------------
inline void DragColor(const char* label,
                      const ePostFxParam rParam,  // channel R
                      const ePostFxParam gParam,  // channel G
                      const ePostFxParam bParam)  // channel B
{
    assert(g_pFacade);
    assert(label && label[0] != '\0');

    float rgb[3] = {
        g_pFacade->GetPostFxParam(rParam),
        g_pFacade->GetPostFxParam(gParam),
        g_pFacade->GetPostFxParam(bParam),
    };

    if (ImGui::ColorEdit3(label, rgb))
    {
        g_pFacade->SetPostFxParam(rParam, rgb[0]);
        g_pFacade->SetPostFxParam(gParam, rgb[1]);
        g_pFacade->SetPostFxParam(bParam, rgb[2]);
    }
}

//===================================================================
// DRAW CONTROL FIELDS FOR POST EFFECTS
//===================================================================

void DrawControlPostFX_ShockwaveDistortion()
{
    DragFloat("centerX (0..1)", PFX_PARAM_SHOCKWAVE_DISTORT_CX);
    DragFloat("centerY (0..1)", PFX_PARAM_SHOCKWAVE_DISTORT_CY);
    DragFloat("speed",          PFX_PARAM_SHOCKWAVE_DISTORT_SPEED);
    DragFloat("thickness",      PFX_PARAM_SHOCKWAVE_DISTORT_THICKNESS);
    DragFloat("amplitude",      PFX_PARAM_SHOCKWAVE_DISTORT_AMPLITUDE);
    DragFloat("sharpness",      PFX_PARAM_SHOCKWAVE_DISTORT_SHARPNESS);
}

//---------------------------------------------------------

void DrawControlPostFx_Glitch()
{
    DragFloat("intensity (0..1)",    PFX_PARAM_GLITCH_INTENSITY);
    DragFloat("color split",         PFX_PARAM_GLITCH_COLOR_SPLIT);
    DragFloat("block size",          PFX_PARAM_GLITCH_BLOCK_SIZE);
    DragFloat("speed",               PFX_PARAM_GLITCH_SPEED);
    DragFloat("scanline (0..1)",     PFX_PARAM_GLITCH_SCANLINE);
    DragFloat("noise amount (0..1)", PFX_PARAM_GLITCH_NOISE_AMOUNT);
}

//---------------------------------------------------------

void DrawControlPostFx_Posterization()
{
    DragFloat("levels", PFX_PARAM_POSTERIZATION_LEVELS);
}

//---------------------------------------------------------

void DrawControlPostFx_BloomExtract()
{
    DragFloat("threshold", PFX_PARAM_BLOOM_THRESHOLD);
}

//---------------------------------------------------------

void DrawControlPostFx_BrightContrastAdj()
{
    DragFloat("brightness", PFX_PARAM_BRIGHTNESS);
    DragFloat("contrast",   PFX_PARAM_CONTRAST);
}

//---------------------------------------------------------

void DrawControlPostFx_SimpleChromaticAberraion()
{
    DragFloat("strength", PFX_PARAM_CHROMATIC_ABERRATION_STRENGTH);
}

//---------------------------------------------------------

void DrawControlPostFx_ColorShift()
{
    DragFloat("hue", PFX_PARAM_COLOR_SHIFT_HUE);
}

//---------------------------------------------------------

void DrawControlPostFx_ColorSplit()
{
    DragFloat("centerX (0..1)", PFX_PARAM_COLOR_SPLIT_CX);
    DragFloat("centerY (0..1)", PFX_PARAM_COLOR_SPLIT_CY);
    DragFloat("intensity",      PFX_PARAM_COLOR_SPLIT_INTENSITY);
    DragFloat("radial power",   PFX_PARAM_COLOR_SPLIT_RADIAL_POWER);

    DragColor("chromatic mul",
              PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_R,
              PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_G,
              PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_B);

    DragFloat("samples", PFX_PARAM_COLOR_SPLIT_SAMPLES);
}

//---------------------------------------------------------

void DrawControlPostFx_ColorTint()
{
    DragColor("color",
              PFX_PARAM_COLOR_TINT_R,
              PFX_PARAM_COLOR_TINT_G,
              PFX_PARAM_COLOR_TINT_B);

    DragFloat("intensity", PFX_PARAM_COLOR_TINT_INTENSITY);
}

//---------------------------------------------------------

void DrawControlPostFx_CrtCurvature()
{
    DragFloat("curvature", PFX_PARAM_CRT_CURVATURE);
}

//---------------------------------------------------------

void DrawControlPostFx_FilmGrain()
{
    DragFloat("strength", PFX_PARAM_FILM_GRAIN_STRENGTH);
}

//---------------------------------------------------------

void DrawControlPostFx_FrostGlassBlur()
{
    DragFloat("strength", PFX_PARAM_FROST_GLASS_BLUR_STRENGTH);
}

//---------------------------------------------------------

void DrawControlPostFx_HeatDistortion()
{
    DragFloat("strength", PFX_PARAM_HEAT_DISTORT_STRENGTH);
}

//---------------------------------------------------------

void DrawControlPostFx_NegativeGlow()
{
    DragFloat("strength",  PFX_PARAM_NEGATIVE_GLOW_STRENGTH);
    DragFloat("threshold", PFX_PARAM_NEGATIVE_GLOW_THRESHOLD);
}

//---------------------------------------------------------

void DrawControlPostFx_Pixelation()
{
    DragFloat("pixel size", PFX_PARAM_PIXELATION_PIXEL_SIZE);
}

//---------------------------------------------------------

void DrawControlPostFx_RadialBlur()
{
    DragFloat("centerX (0..1)", PFX_PARAM_RADIAL_BLUR_CX);
    DragFloat("centerY (0..1)", PFX_PARAM_RADIAL_BLUR_CY);
    DragFloat("samples",        PFX_PARAM_RADIAL_BLUR_SAMPLES);
    DragFloat("strength",       PFX_PARAM_RADIAL_BLUR_STRENGTH);
}

//---------------------------------------------------------

void DrawControlPostFx_Radiation()
{
    DragFloat("strength (0..1)",   PFX_RADIATION_STRENGTH);
    DragFloat("exposure",          PFX_RADIATION_EXPOSURE);
    DragFloat("contrast",          PFX_RADIATION_CONTRAST);
    DragFloat("saturation",        PFX_RADIATION_SATURATION);
    DragFloat("fog_amount (0..1)", PFX_RADIATION_FOG_AMOUNT);
    DragFloat("grain_strength",    PFX_RADIATION_GRAIN_STRENGTH);
    DragFloat("grain_scale",       PFX_RADIATION_GRAIN_SCALE);


    DragColor("radiation_color",
              PFX_RADIATION_COLOR_TINT_R,
              PFX_RADIATION_COLOR_TINT_G,
              PFX_RADIATION_COLOR_TINT_B);
}

//---------------------------------------------------------

void DrawControlPostFx_SwirlDistortion()
{
    DragFloat("centerX (0..1)",  PFX_PARAM_SWIRL_DISTORT_CX);
    DragFloat("centerY (0..1)",  PFX_PARAM_SWIRL_DISTORT_CY);
    DragFloat("radius (in UV)",  PFX_PARAM_SWIRL_DISTORT_RADIUS);
    DragFloat("angle (radians)", PFX_PARAM_SWIRL_DISTORT_ANGLE);
}

//---------------------------------------------------------

void DrawControlPostFx_OldTvDistortion()
{
    DragFloat("strength", PFX_PARAM_OLD_TV_DISTORT_STRENGTH);
}

//---------------------------------------------------------

void DrawControlPostFx_Vignette()
{
    DragFloat("strength", PFX_PARAM_VIGNETTE_STRENGTH);
}

//---------------------------------------------------------
// Desc:  render info about currenly used post effects
//---------------------------------------------------------
void DrawPostFxsQueueInfo(const ePostFx* fxsQueue)
{
    assert(g_pFacade);
    assert(fxsQueue);

    int numPostFxsInQueue = (int)g_pFacade->GetNumUsedPostFxs();

    ImGui::Text("POST FX QUEUE (%d / %d):", numPostFxsInQueue, MAX_NUM_POST_EFFECTS);

    for (int i = 0; i < numPostFxsInQueue; ++i)
    {
        const ePostFx type = fxsQueue[i];

        // remove this post fx from rendering queue
        ImGui::PushID(i);
        if (ImGui::Button("Remove"))
        {
            g_pFacade->RemovePostFx(i);
            numPostFxsInQueue--;
        }

        ImGui::SameLine();

        // show/hide control fields using an arrow
        ImGuiDir arrowDir = (!s_ShowControl[type]) ? ImGuiDir_Down : ImGuiDir_Up;

        if (ImGui::ArrowButton("", arrowDir))
            s_ShowControl[type] = !s_ShowControl[type];

        ImGui::SameLine();
        ImGui::Text("%d: %s", i, g_PostFxsNames[type]);

        // draw control fields
        if (s_ShowControl[type])
        {
            // call a handler for controlling the post effect
            if (FuncDrawControlPostFx[type] != nullptr)
                FuncDrawControlPostFx[type]();  
            else
                ImGui::Text("IMPLEMENT FUNC FOR: %s", g_PostFxsNames[type]);
        }
        ImGui::PopID();
    }
}

//---------------------------------------------------------
// Desc:  render a list of available post effects to push into the render queue
//---------------------------------------------------------
void DrawListOfAvailablePostFxs(const ePostFx* fxsQueue)
{
    assert(g_pFacade);
    assert(fxsQueue);

    const int numPostFxsInQueue = (int)g_pFacade->GetNumUsedPostFxs();

    int availablePostFxsIdxs[NUM_POST_EFFECTS];

    for (int i = 0; i < (int)NUM_POST_EFFECTS; ++i)
        availablePostFxsIdxs[i] = i;

    // remove currently used post fxs from the list of available ones
    for (int i = 0; i < numPostFxsInQueue; ++i)
    {
        ePostFx type = fxsQueue[i];
        availablePostFxsIdxs[type] = -1;
    }

    // render list of available post fxs
    for (int i = 0; i < NUM_POST_EFFECTS; ++i)
    {
        if (availablePostFxsIdxs[i] == -1)
            continue;

        ImGui::PushID(i);
        if (ImGui::Button("Add"))
            g_pFacade->PushPostFx(ePostFx(i));

        ImGui::PopID();
        ImGui::SameLine();
        ImGui::Text("%s", g_PostFxsNames[i]);
    }
}

//---------------------------------------------------------
// Desc:  default constructor
//---------------------------------------------------------
UI_PostFxControl::UI_PostFxControl()
{
    // bind effects control handlers
    FuncDrawControlPostFx[PFX_SHOCKWAVE_DISTORTION] = DrawControlPostFX_ShockwaveDistortion;
    FuncDrawControlPostFx[PFX_POSTERIZATION]        = DrawControlPostFx_Posterization;
    FuncDrawControlPostFx[PFX_BRIGHT_CONTRAST_ADJ]  = DrawControlPostFx_BrightContrastAdj;
    FuncDrawControlPostFx[PFX_BLOOM_BRIGHT_EXTRACT] = DrawControlPostFx_BloomExtract;
    FuncDrawControlPostFx[PFX_CHROMATIC_ABERRATION] = DrawControlPostFx_SimpleChromaticAberraion;
    FuncDrawControlPostFx[PFX_COLOR_SHIFT]          = DrawControlPostFx_ColorShift;
    FuncDrawControlPostFx[PFX_COLOR_SPLIT]          = DrawControlPostFx_ColorSplit;
    FuncDrawControlPostFx[PFX_COLOR_TINT]           = DrawControlPostFx_ColorTint;
    FuncDrawControlPostFx[PFX_CRT_SCANLINES]        = DrawControlPostFx_CrtCurvature;

    FuncDrawControlPostFx[PFX_FILM_GRAIN]           = DrawControlPostFx_FilmGrain;
    FuncDrawControlPostFx[PFX_FROST_GLASS_BLUR]     = DrawControlPostFx_FrostGlassBlur;
    FuncDrawControlPostFx[PFX_GLITCH]               = DrawControlPostFx_Glitch;
    FuncDrawControlPostFx[PFX_HEAT_DISTORTION]      = DrawControlPostFx_HeatDistortion;
    FuncDrawControlPostFx[PFX_NEGATIVE_GLOW]        = DrawControlPostFx_NegativeGlow;
    FuncDrawControlPostFx[PFX_PIXELATION]           = DrawControlPostFx_Pixelation;

    FuncDrawControlPostFx[PFX_RADIAL_BLUR]          = DrawControlPostFx_RadialBlur;
    FuncDrawControlPostFx[PFX_RADIATION]            = DrawControlPostFx_Radiation;
    FuncDrawControlPostFx[PFX_SWIRL_DISTORTION]     = DrawControlPostFx_SwirlDistortion;
    FuncDrawControlPostFx[PFX_OLD_TV_DISTORTION]    = DrawControlPostFx_OldTvDistortion;
    FuncDrawControlPostFx[PFX_VIGNETTE_EFFECT]      = DrawControlPostFx_Vignette;
}

//---------------------------------------------------------
// Desc:  draw GUI for work with post effects
//---------------------------------------------------------
void UI_PostFxControl::Render()
{
    assert(g_pFacade);

    // enable/disable depth visualization
    bool enableDepthVis = g_pFacade->IsEnabledDepthVisualize();

    if (ImGui::Checkbox("Enable depth visualization", &enableDepthVis))
    {
        g_pFacade->EnablePostFxs(false);
        g_pFacade->EnableDepthVisualize(enableDepthVis);
    }

    // enable/disable using of post effects
    bool enablePostFXs = g_pFacade->IsPostFxsEnabled();

    if (ImGui::Checkbox("Enable PostFX", &enablePostFXs))
    {
        g_pFacade->EnablePostFxs(enablePostFXs);
        g_pFacade->EnableDepthVisualize(false);
    }
    // show a list of enabled post effects from the rendering queue
    const ePostFx* fxsQueue = nullptr;
  

    g_pFacade->GetPostFxsQueue((const void**)&fxsQueue);
    ImGui::Separator();

    DrawPostFxsQueueInfo(fxsQueue);
    ImGui::Separator();

    if (ImGui::TreeNode("Available PostFx:"))
    {
        DrawListOfAvailablePostFxs(fxsQueue);
        ImGui::TreePop();
    }
}

} // namespace
