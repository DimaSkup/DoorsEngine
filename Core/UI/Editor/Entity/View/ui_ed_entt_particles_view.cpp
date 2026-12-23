//---------------------------------------------------------
// Desc:  (view: a part of MVC pattern)
//        draw a fields for controlling particles of the selected entity
//---------------------------------------------------------
#include <CoreCommon/pch.h>
#include "ui_ed_entt_particles_view.h"
#include <ui_ed_color.h>
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/ui_ieditor_controller.h>
#include "../Model/ui_ed_entt_particles_data.h"  // MVC model
#include <imgui.h>


namespace Editor
{


void EnttParticlesView::Render(
    IEditorController* pController,
    const EnttParticlesModel* pData)
{
    assert(pController);
    assert(pData);

    // make a local copy of data container to use it in the editor fields
    EnttParticlesModel data = *pData;

    if (ImGui::ColorEdit3("Color", data.color.rgb))
    {
        CmdChangeColor cmd(CHANGE_PARTICLES_COLOR, data.color);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::DragFloat3("External Force", data.externForce.xyz, 0.001f))
    {
        CmdChangeVec3 cmd(CHANGE_PARTICLES_EXTERNAL_FORCE, data.externForce);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::DragInt("Spawn number per sec", &data.spawnNumPerSec))
    {
        CmdChangeFloat cmd(CHANGE_PARTICLES_SPAWN_NUM_PER_SECOND, (float)data.spawnNumPerSec);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::DragInt("Lifespan (ms)", &data.lifespanMs, 10, 0))
    {
        CmdChangeFloat cmd(CHANGE_PARTICLES_LIFESPAN_MS, (float)data.lifespanMs);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::DragFloat("Mass", &data.mass, 0.001f, 0.0f))
    {
        CmdChangeFloat cmd(CHANGE_PARTICLES_MASS, data.mass);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::DragFloat("Size", &data.size, 0.001f, 0.0f))
    {
        CmdChangeFloat cmd(CHANGE_PARTICLES_SIZE, data.size);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::DragFloat("Friction (air resistance)", &data.friction, 0.001f, 0.0f))
    {
        CmdChangeFloat cmd(CHANGE_PARTICLES_FRICTION, data.friction);
        pController->ExecCmd(&cmd);
    }

    if (ImGui::Button("Change material"))
    {
        LogMsg("%sCHANGE MATERIAL%s", CYAN, RESET);
    }
}

} // namespace
