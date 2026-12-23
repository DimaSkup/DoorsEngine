/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: model_screenshot.cpp
    Created:  04.11.2025 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "model_screenshot.h"
#include <UICommon/IFacadeEngineToUI.h>
#include "../Debug/ui_ed_debug_control.h"
#include <imgui.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// Desc:  do some initialization
//---------------------------------------------------------
void ModelScreenshot::Init()
{
    const uint w = 480;
    const uint h = 640;

    // init a frame buffer into which we will render a chosen model
    g_pFacade->SetModelPreviewParam(FRAME_BUF_WIDTH,  w);
    g_pFacade->SetModelPreviewParam(FRAME_BUF_HEIGHT, h);

    g_pFacade->InitModelPreviewImage({w, h});
}

//---------------------------------------------------------

void Checkbox(const char* label, const eModelPreviewParams param)
{
    assert(label && label[0] != '\0');

    bool flag = (bool)g_pFacade->GetModelPreviewParam(param);

    if (ImGui::Checkbox(label, &flag))
        g_pFacade->SetModelPreviewParam(param, (float)flag);
}

//---------------------------------------------------------

void DragFloat3(const char* label,
                const eModelPreviewParams param0,
                const eModelPreviewParams param1,
                const eModelPreviewParams param2,
                const float speed = 0.01f)
{
    assert(label && label[0] != '\0');

    Vec3 vec;
    vec.x = g_pFacade->GetModelPreviewParam(param0);
    vec.y = g_pFacade->GetModelPreviewParam(param1);
    vec.z = g_pFacade->GetModelPreviewParam(param2);

    if (ImGui::DragFloat3(label, vec.xyz, speed))
    {
        g_pFacade->SetModelPreviewParam(param0, vec.x);
        g_pFacade->SetModelPreviewParam(param1, vec.y);
        g_pFacade->SetModelPreviewParam(param2, vec.z);
    }


    // do some stuff according to specific value of input param
    if (param0 == CAMERA_POS_X)
    {
        // prevent crash when camera pos == <0,0,0>
        if (vec.x == 0 && vec.y == 0 && vec.z == 0)
            g_pFacade->SetModelPreviewParam(param2, vec.z + 0.01f);
    }
    else if (param0 == MODEL_ROT_X || param0 == CAMERA_ROT_X)
    {
        // draw helper buttons to rotate model/camera exactly by 45 degrees
        ImGui::PushID(label);

        if (ImGui::Button("rX -45"))
            g_pFacade->SetModelPreviewParam(param0, vec.x - DEG_TO_RAD(45));
        ImGui::SameLine();

        if (ImGui::Button("rX +45"))
            g_pFacade->SetModelPreviewParam(param0, vec.x + DEG_TO_RAD(45));
        ImGui::SameLine();

        if (ImGui::Button("rY -45"))
            g_pFacade->SetModelPreviewParam(param1, vec.y - DEG_TO_RAD(45));
        ImGui::SameLine();

        if (ImGui::Button("rY +45"))
            g_pFacade->SetModelPreviewParam(param1, vec.y + DEG_TO_RAD(45));

        ImGui::PopID();
    }
}

//---------------------------------------------------------

void DragFloat(const char* label,
               const eModelPreviewParams param,
               const float speed = 0.01f,
               const float minVal = EPSILON_E6)
{
    assert(label && label[0] != '\0');

    float val = g_pFacade->GetModelPreviewParam(param);

    if (ImGui::DragFloat(label, &val, speed, minVal))
        g_pFacade->SetModelPreviewParam(param, val);
}

//---------------------------------------------------------

inline void DragColor(const char* label,
                      const eModelPreviewParams rParam,  // channel R
                      const eModelPreviewParams gParam,  // channel G
                      const eModelPreviewParams bParam)  // channel B
{
    assert(label && label[0] != '\0');

    float rgb[3] = {
        g_pFacade->GetModelPreviewParam(rParam),
        g_pFacade->GetModelPreviewParam(gParam),
        g_pFacade->GetModelPreviewParam(bParam),
    };

    if (ImGui::ColorEdit3(label, rgb))
    {
        g_pFacade->SetModelPreviewParam(rParam, rgb[0]);
        g_pFacade->SetModelPreviewParam(gParam, rgb[1]);
        g_pFacade->SetModelPreviewParam(bParam, rgb[2]);
    }
}

//---------------------------------------------------------

bool DragUint(const char* label,
              const eModelPreviewParams param,
              const float speed = 0.01f)
{
    assert(label && label[0] != '\0');

    int val = (int)g_pFacade->GetModelPreviewParam(param);

    if (ImGui::DragInt(label, &val, speed))
    {
        g_pFacade->SetModelPreviewParam(param, (float)val);
        return true;
    }

    return false;
}

//---------------------------------------------------------

void RenderModelPreview(const float width, const float height)
{
    assert(width > 0);
    assert(height > 0);

    g_pFacade->RenderModelPreviewImage();

    SRV* pSRV = g_pFacade->GetModelPreviewImage();
    ImGui::Image((ImTextureID)pSRV, { width, height });
}

//---------------------------------------------------------
// Desc:  resize a preview frame buffer (where we see a model)
//---------------------------------------------------------
void ResizePreviewWnd()
{
    const int w = (int)g_pFacade->GetModelPreviewParam(FRAME_BUF_WIDTH);
    const int h = (int)g_pFacade->GetModelPreviewParam(FRAME_BUF_HEIGHT);
    g_pFacade->InitModelPreviewImage({w, h});
}

//---------------------------------------------------------
// Desc:  make a screenshot of a model from different views (or from only one)
//        and create a texture atlas of these screenshots
//
// Args:  - filename:  where to save a texture atlas
//---------------------------------------------------------
void MakeScreenshotAtlas(const char* filename, UINT frames)
{
    assert(filename && filename[0] != '\0');
    assert(frames > 0 && frames <= 16);

    const uint width  = (uint)g_pFacade->GetModelPreviewParam(FRAME_BUF_WIDTH);
    const uint height = (uint)g_pFacade->GetModelPreviewParam(FRAME_BUF_HEIGHT);

    // save for restoring after screenshot creation
    float prevRotation = g_pFacade->GetModelPreviewParam(CAMERA_ROT_Y);
    
    const float angleStep = 360.0f / frames;

    g_pFacade->CreateEmptyTexAtlas(width, height, frames);

    // render model from different views (rotate it)
    // and push each "screenshot" into atlas
    for (uint i = 0; i < frames; ++i)
    {
        const float angle = (i * angleStep);
                
        g_pFacade->SetModelPreviewParam(CAMERA_ROT_Y, DEG_TO_RAD(angle));
        g_pFacade->RenderModelPreviewImage();
        g_pFacade->PushTexIntoAtlas(g_pFacade->GetModelPreviewImage());
    }

    g_pFacade->SaveTexAtlasToFile(filename);
    g_pFacade->ClearTexAtlasMemory();

    // restore rotation
    g_pFacade->SetModelPreviewParam(CAMERA_ROT_Y, prevRotation);
}

//---------------------------------------------------------

void RenderEditingFields()
{
    // control fields
    Checkbox("Use ortho matrix", USE_ORTHO_MATRIX);

    ImGui::Text("Model");
    DragFloat3("pos",       MODEL_POS_X, MODEL_POS_Y, MODEL_POS_Z);
    DragFloat3("rot",       MODEL_ROT_X, MODEL_ROT_Y, MODEL_ROT_Z, DEG_TO_RAD(5));

    DragFloat ("scale",     MODEL_SCALE, 0.001f, 0.0001f);

    ImGui::Text("Camera");
    DragFloat3("cam pos",   CAMERA_POS_X, CAMERA_POS_Y, CAMERA_POS_Z, 0.05f);
    DragFloat3("cam rot",   CAMERA_ROT_X, CAMERA_ROT_Y, CAMERA_ROT_Z, DEG_TO_RAD(5));

    ImGui::Text("Frame buffer (and screenshot)");

    bool resizeFrameBuf = false;
    resizeFrameBuf |= DragUint("width",  FRAME_BUF_WIDTH);
    resizeFrameBuf |= DragUint("height", FRAME_BUF_HEIGHT);

    DragColor("bg color",  BG_COLOR_R, BG_COLOR_G, BG_COLOR_B);
    DragFloat("ortho view height", ORTHO_MATRIX_VIEW_HEIGHT, 0.001f, 0.001f);


    // handle resizing of the preview window
    if (resizeFrameBuf)
        ResizePreviewWnd();
}

//---------------------------------------------------------
// Desc:  render a selectable list of models names
//---------------------------------------------------------
void RenderModelsNamesList(int& selectedIdx)
{
    if (ImGui::TreeNode("Select model"))
    {
        constexpr ImGuiSelectableFlags_ flags = ImGuiSelectableFlags_DontClosePopups;
        const cvector<ModelName>&       names = *g_pFacade->GetModelsNamesArrPtr();

        for (int i = 0; const ModelName& name : names)
        {
            if (ImGui::Selectable(name.name, i == selectedIdx, flags))
            {
                selectedIdx = i;
                const ModelID modelId = g_pFacade->GetModelIdByName(name.name);

                g_pFacade->SetModelPreviewParam(MODEL_ID, (float)modelId);
            }

            ++i;
        }
        ImGui::TreePop();
    }
}

//---------------------------------------------------------
// Desc:  draw a list for rendering debug types selection
//        (for instance: show only diffuse tex, or normal vectors as colors, etc.)
//---------------------------------------------------------
inline void RenderDebugTypesList()
{
    if (ImGui::TreeNode("Select rendering debug"))
    {
        DebugControl::DrawRndDebugTypesSwitcher();
        ImGui::TreePop();
    }
}

//---------------------------------------------------------
// Desc:  render a window for making model's screenshots
//---------------------------------------------------------
void ModelScreenshot::Render(bool* pOpen)
{
    assert(pOpen);

    // always center this window when appearing
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    const float sizeX   = ImGui::GetMainViewport()->Size.x * 0.5f;
    const float sizeY   = ImGui::GetMainViewport()->Size.y * 0.66f;
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(sizeX, sizeY), ImGuiCond_Appearing);


    if (ImGui::Begin("Model screenshot", pOpen, ImGuiWindowFlags_NoScrollbar))
    {
        const float imgWidth     = g_pFacade->GetModelPreviewParam(FRAME_BUF_WIDTH);
        const float imgHeight    = g_pFacade->GetModelPreviewParam(FRAME_BUF_HEIGHT);

        const ImVec2 wndPos      = ImGui::GetWindowPos();
        const ImVec2 availReg    = ImGui::GetContentRegionAvail();
        const ImVec2 padding     = { imgWidth + 20.0f, 40.0f };

        // upper left corner and size for both sides
        const ImVec2 leftPos     = wndPos + ImVec2(0.0f, padding.y);
        const ImVec2 rightPos    = wndPos + padding;

        const ImVec2 leftSideSz  = { imgWidth, imgHeight };
        const ImVec2 rightSideSz = { availReg.x - padding.x, availReg.y };


        // LEFT side: model preview
        ImGui::SetNextWindowPos(leftPos);
        if (ImGui::BeginChild("Preview", leftSideSz))
        {
            RenderModelPreview(imgWidth, imgHeight);
        }
        ImGui::EndChild();


        // RIGHT side: control fields
        ImGui::SetNextWindowPos(rightPos);
        if (ImGui::BeginChild("Control fields", rightSideSz))
        {
            DrawNumFramesSelector();
            
            if (ImGui::Button("Make screenshot"))
                MakeScreenshotAtlas("screenshot.dds", frames_);

            ImGui::Separator();

            RenderEditingFields();
            RenderModelsNamesList(selectedModelIdx_);
            RenderDebugTypesList();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

//---------------------------------------------------------
// Desc:   draw a dropdown menu for screenshot frames number selection
//---------------------------------------------------------
void ModelScreenshot::DrawNumFramesSelector()
{
    ImGui::Text("Select num frames in screenshot");

    ImGui::PushItemWidth(-FLT_MIN);

    uint frames = frames_;
    char currNumFramesStr[] = { "16" };

    switch (frames_)
    {
        case 1:  strcpy(currNumFramesStr, "1");     break;
        case 4:  strcpy(currNumFramesStr, "4");     break;
        case 8:  strcpy(currNumFramesStr, "8");     break;
        case 16: strcpy(currNumFramesStr, "16");    break;
    }

    const char* optStr[4]    = { "1","4","8","16" };
    const uint framesOpts[4] = { 1,4,8,16 };

    if (ImGui::BeginCombo("select_num_frames", currNumFramesStr))
    {
        for (int i = 0; i < 4; ++i)
        {
            const bool isSelected = (frames == framesOpts[i]);

            if (ImGui::Selectable(optStr[i], isSelected))
                frames_ = framesOpts[i];

            if (isSelected)
                ImGui::SetItemDefaultFocus();
        }

        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
}


} // namespace
