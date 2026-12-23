// =================================================================================
// Filename:  ui_ed_sky.cpp
// Desc:      editing the sky
// Created:   30.09.2026 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_sky.h"
#include <UICommon/ui_ed_events_history.h>
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/IFacadeEngineToUI.h>
#include <imgui.h>

#pragma warning (disable : 4996)

namespace Editor
{

//---------------------------------------------------------
// show fields for the fog editing
//---------------------------------------------------------
void SkyEditor::Render(void)
{
    assert(g_pFacade);

    // gather sky related data
    const EntityID id = g_pFacade->GetEnttIdByName("sky");
    ColorRGB center;
    ColorRGB apex;
    Vec3 offset;

    if (!g_pFacade->GetSkyData(id, center, apex, offset))
    {
        const char* errMsg = "can't gather sky data";
        LogErr(LOG, errMsg);
        ImGui::TextColored(ImVec4(1,0,0,1), errMsg);
        return;
    }

    //----------------------------

    ImGui::Text("Entity ID:   %d", id);
    ImGui::Text("Entity name: sky");

    if (ImGui::ColorEdit3("Center color", center.rgb))
    {
        CmdChangeColor cmd(CHANGE_SKY_COLOR_CENTER, center);
        ExecCmd(&cmd);
    }

    if (ImGui::ColorEdit3("Apex color", apex.rgb))
    {
        CmdChangeColor cmd(CHANGE_SKY_COLOR_APEX, apex);
        ExecCmd(&cmd);
    }

    if (ImGui::DragFloat3("Sky offset", offset.xyz, 0.01f))
    {
        CmdChangeVec3 cmd(CHANGE_SKY_OFFSET, offset);
        ExecCmd(&cmd);
    }
}

//---------------------------------------------------------
// Desc:   execute a command and store this change into the events history
//---------------------------------------------------------
void SkyEditor::ExecCmd(const CmdBase* pCmd)
{
    assert(g_pFacade);
    assert(pCmd);

    // execute the sky changes according to the command type
    switch (pCmd->type_)
    {
        // change the sky horizon color
        case CHANGE_SKY_COLOR_CENTER:
        {
            const ColorRGB newColorCenter = pCmd->GetColorRGB();

            if (g_pFacade->SetSkyColorCenter(newColorCenter))
            {
                // TODO: store the command into the events history
            }
            break;
        }
        // change the sky top color
        case CHANGE_SKY_COLOR_APEX:
        {
            const ColorRGB newColorApex = pCmd->GetColorRGB();

            if (g_pFacade->SetSkyColorApex(newColorApex))
            {
                // TODO: store the command into the events history
            }
            break;
        }
        case CHANGE_SKY_OFFSET:
        {
            const Vec3 newOffset = pCmd->GetVec3();

            if (g_pFacade->SetSkyOffset(newOffset))
            {
                // TODO: store the command into the events history
            }
            break;
        }
        default:
        {
            LogErr(LOG, "Unknown cmd: %d", pCmd->type_);
        }
    }; // switch
}

//---------------------------------------------------------
// Desc:   undo/alt_undo an event (related to sky) from the events history
//---------------------------------------------------------
void SkyEditor::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    assert(0 && "IMPLEMENT ME!");
}


} // namespace
