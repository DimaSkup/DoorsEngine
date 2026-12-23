/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_debug_control.cpp

    Created:  11.11.2025 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "ui_ed_debug_control.h"
#include <enum_rnd_debug_type.h>
#include "../../../Render/enum_r_stages.h"
#include <UICommon/IFacadeEngineToUI.h>
#include <UICommon/ui_ed_state.h>
#include <imgui.h>


namespace Editor
{

//---------------------------------------------------------
// private helpers
//---------------------------------------------------------
void DrawDbgShapesControl();


//---------------------------------------------------------
// Desc:  draw debug info and show fields to control the debugging
//---------------------------------------------------------
void DebugControl::Render()
{
    assert(g_pFacade);

    //---------------------------------
    // enable/disable locking of frustum culling
    // (so in editor we see the culling result from the game's camera)
    ImGui::Separator();

    bool bLockFrustumCulling = g_pFacade->IsLockedFrustumCulling();

    if (ImGui::Checkbox("Lock frustum culling", &bLockFrustumCulling))
        g_pFacade->LockFrustumCulling(bLockFrustumCulling);

    //---------------------------------
    // turn on/off fullscreen for the game mode
    ImGui::Separator();

    bool bFullscreenInGameMode = g_pFacade->IsFullscreenInGameMode();

    if (ImGui::Checkbox("Fullscreen in game mode", &bFullscreenInGameMode))
        g_pFacade->SetFullscreenInGameMode(bFullscreenInGameMode);

    ImGui::Separator();

    //---------------------------------

    DrawAntiAliasingSwitcher();
    DrawRenderPassesControl();
    DrawRndDebugTypesSwitcher();
    DrawDbgShapesControl();
    DrawSwitcherRenderStagesDataCollection();
}

//---------------------------------------------------------
// draw fields for switching current type of Anti-Aliasing
//---------------------------------------------------------
void DebugControl::DrawAntiAliasingSwitcher()
{
    if (ImGui::TreeNode("Anti aliasing"))
    {
        assert(g_pFacade);

        const uint8 currAA = g_pFacade->GetAntiAliasingType();
        bool enabledAA[3]{ false };
        enabledAA[currAA] = true;

        if (ImGui::Checkbox("NO AA", &enabledAA[0]))
            g_pFacade->SetAntiAliasingType(0);

        else if (ImGui::Checkbox("FXAA", &enabledAA[1]))
            g_pFacade->SetAntiAliasingType(1);

        else if (ImGui::Checkbox("MSAA", &enabledAA[2]))
            g_pFacade->SetAntiAliasingType(2);

        ImGui::Separator();
        ImGui::TreePop();
    }
}

//---------------------------------------------------------
// render fields/switchers for render passes
//---------------------------------------------------------
void DebugControl::DrawRenderPassesControl()
{
    if (ImGui::TreeNode("Enable/disable render pass"))
    {
        assert(g_pFacade);

        const char** passesNames = g_pFacade->GetRenderPassesNames();
        const int      numPasses = g_pFacade->GetNumRenderPasses();

        for (int i = 0; i < numPasses; ++i)
        {
            const char* passName = passesNames[i];
            bool        bEnabled = g_pFacade->IsEnabledRenderPass(passName);

            if (ImGui::Checkbox(passName, &bEnabled))
                g_pFacade->SwitchRenderPass(passName, bEnabled);
        }

        ImGui::Separator();
        ImGui::TreePop();
    }
}

//---------------------------------------------------------
// Desc:  draw a list of radio buttons for switching rendering debug states
//---------------------------------------------------------
void DebugControl::DrawRndDebugTypesSwitcher()
{
    if (ImGui::TreeNode("Debug render types"))
    {
        assert(g_pFacade);

        const char** items = g_RndDebugTypeNames;
        static int debugOption = 0;
        bool anyBtnWasPressed = false;

        for (int i = 0; i < NUM_RENDER_DEBUG_TYPES; ++i)
            anyBtnWasPressed |= ImGui::RadioButton(items[i], &debugOption, i);

        if (anyBtnWasPressed)
            g_pFacade->SwitchDebugState(debugOption);

        ImGui::Separator();
        ImGui::TreePop();
    }
}

//---------------------------------------------------------
// switchers of selected rendering stage for gathering pipeline statistics 
//---------------------------------------------------------
void DebugControl::DrawSwitcherRenderStagesDataCollection()
{
    if (ImGui::TreeNode("Collect pipeline statistics"))
    {
        assert(g_pFacade);

        const eRenderStage collectStatsFor = g_pFacade->GetRenderStageForStatsCollection();
        int selected = 0;

        // find an index of currently selected option
        for (int i = 0; i < ARRAYSIZE(s_AllowCollectRenderData); ++i)
        {
            if (collectStatsFor == s_AllowCollectRenderData[i])
            {
                selected = i;
                break;  // break the for-loop
            }
        }

        // render radio-buttons for switching the current option
        for (int i = 0; i < ARRAYSIZE(s_AllowCollectRenderData); ++i)
        {
            const eRenderStage stage = s_AllowCollectRenderData[i];
            const char*    stageName = s_GpuTimestampNames[stage];

            if (ImGui::RadioButton(stageName, &selected, i))
                g_pFacade->SwitchRenderStageForStatsCollection(stage);
        }

        ImGui::Separator();
        ImGui::TreePop();
    }
}

//---------------------------------------------------------
// Desc:  draw control checkboxes to turn on/off debug shapes rendering
//---------------------------------------------------------
inline bool CheckboxDbgShape(const eDbgShape type)
{
    assert(g_pFacade);

    // input type is invalid
    if (type < 0 || type >= NUM_DBG_SHAPES)
        return false;

    bool flag = g_pFacade->IsEnabledRenderDbgShapes(type);

    if (ImGui::Checkbox(s_DbgShapeNames[type], &flag))
    {
        g_pFacade->SwitchRenderDebugShape(type, flag);
        return true;
    }
    return false;
}

//---------------------------------------------------------
// Desc:  turn on/off rendering of debug shapes (AABB, OBB, spheres, frustum, etc.)
//---------------------------------------------------------
void DrawDbgShapesControl()
{
    if (ImGui::TreeNode("Debug shapes"))
    {
        assert(g_pFacade);

        const bool bEnabledDbgRender = g_pFacade->IsEnabledRenderPass("DebugPass");

        ImGui::Separator();

        // disable all the other checkboxes if rendering is turned off at all
        ImGui::BeginDisabled(!bEnabledDbgRender);

        for (int i = 0; i < NUM_DBG_SHAPES; ++i)
            CheckboxDbgShape(eDbgShape(i));

        ImGui::EndDisabled();
        ImGui::Separator();
        ImGui::TreePop();
    }
}

} // namespace
