// =================================================================================
// Filename:       ui_ed_fog.h
// Description:    handle all the fog editor events and executes changes
// Created:        30.09.2026 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_fog.h"
#include <UICommon/IFacadeEngineToUI.h>
#include <UICommon/ui_ed_cmd.h>
#include <imgui.h>

namespace Editor
{

//---------------------------------------------------------
// show fields for the fog editing
//---------------------------------------------------------
void FogEditor::Render()
{
    assert(g_pFacade);

    //
    // gather fog related data
    //
    ColorRGB fogColor;
    float    fogStart = 5.0f;       // fog starts at this dist from the camera
    float    fogRange = 100.0f;     // distance from the start until the end (start <---- range ----> end)
    bool     fogEnabled = true;

    if (!g_pFacade->GetFogData(fogColor, fogStart, fogRange, fogEnabled))
    {
        LogErr(LOG, "can't gather data for the fog editor :(");
    }

    //
    // draw editor fields
    //
    if (ImGui::Checkbox("Enable fog", &fogEnabled))
    {
        CmdChangeFloat cmd(CHANGE_FOG_ENABLED, (float)fogEnabled);
        ExecCmd(&cmd);
    }

    if (ImGui::ColorEdit3("Fog color", fogColor.rgb))
    {
        CmdChangeColor cmd(CHANGE_FOG_COLOR, fogColor);
        ExecCmd(&cmd);
    }

    if (ImGui::DragFloat("Fog start", &fogStart))
    {
        CmdChangeFloat cmd(CHANGE_FOG_START, fogStart);
        ExecCmd(&cmd);
    }

    if (ImGui::DragFloat("Fog range", &fogRange))
    {
        CmdChangeFloat cmd(CHANGE_FOG_RANGE, fogRange);
        ExecCmd(&cmd);
    }
}

//---------------------------------------------------------
// 1. execute input command to change some property of the fog
// 2. save it into the editor's events history
//---------------------------------------------------------
void FogEditor::ExecCmd(const CmdBase* pCmd)
{
    assert(g_pFacade);
    assert(pCmd);

    switch (pCmd->type_)
    {
        case CHANGE_FOG_ENABLED:
        {
            // enable/disable the scene fog
            const bool newFogState = (bool)pCmd->GetFloat();

            if (g_pFacade->SetFogEnabled(newFogState))
            {
                // TODO: store the command into the events history
            }
            break;
        }
        case CHANGE_FOG_COLOR:
        {
            const ColorRGB newFogColor = pCmd->GetColorRGB();

            if (g_pFacade->SetFogColor(newFogColor))
            {
                // TODO: store the command into the events history
            }
            break;
        }

        // distance where for starts
        case CHANGE_FOG_START:
        {
            const float newFogStart = pCmd->GetFloat();

            if (g_pFacade->SetFogStart(newFogStart))
            {
                // TODO: store the command into the events history
            }
            break;
        }

        // distance after which the objects are fully fogged
        case CHANGE_FOG_RANGE:
        {
            const float newFogRange = pCmd->GetFloat();

            if (g_pFacade->SetFogRange(newFogRange))
            {
                // TODO: store the command into the events history
            }
            break;
        }
    }
}

//---------------------------------------------------------
// undo/alt_undo an event (related to fog) from the events history
//---------------------------------------------------------
void FogEditor::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(0 && "TODO: implement it, dickhead!");
}

} // namespace
