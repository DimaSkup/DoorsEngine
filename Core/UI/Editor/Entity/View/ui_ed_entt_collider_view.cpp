/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_collider_view.cpp
    Desc:     (MVC view)
              fields for setup a collider of the selected entity

    Created:  27.05.2026  by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/ui_ieditor_controller.h>
#include "ui_ed_entt_collider_view.h"
#include "../Model/ui_ed_entt_collider_data.h"
#include <imgui.h>

namespace Editor
{

//---------------------------------------------------------
// Desc:   show editor's fields to control collider properties
//         of the currently selected entity
//---------------------------------------------------------
void EnttColliderView::Render(
    IEditorController* pController,
    const EnttColliderData* pData)
{
    assert(pController);
    assert(pData);

    Vec3 center = pData->localBox.MidPoint();
    Vec3 extents = pData->localBox.Extents();
    float radius = pData->localSphere.radius;

    ImGui::Text("Local center");
    ImGui::SameLine();
    if (ImGui::DragFloat3("##center", &center.x, 0.01f))
    {
        CmdChangeVec3 cmd(CHANGE_COLLIDER_LOCAL_CENTER, center);
        pController->ExecCmd(&cmd);
    }

    ImGui::Text("Local extents");
    ImGui::SameLine();
    if (ImGui::DragFloat3("##extents", &extents.x, 0.01f))
    {
        CmdChangeVec3 cmd(CHANGE_COLLIDER_LOCAL_BOX_EXTENTS, extents);
        pController->ExecCmd(&cmd);
    }

    ImGui::Text("Local radius");
    ImGui::SameLine();
    if (ImGui::DragFloat("##radius", &radius, 0.01f))
    {
        if (radius > 0)
        {
            CmdChangeFloat cmd(CHANGE_COLLIDER_LOCAL_SPHERE_RADIUS, radius);
            pController->ExecCmd(&cmd);
        }
    }

    const Rect3d& wb = pData->worldBox;
    ImGui::Text("World box min P: %.2f, %.2f, %.2f", wb.x0, wb.y0, wb.z0);
    ImGui::Text("World box max P: %.2f, %.2f, %.2f", wb.x1, wb.y1, wb.z1);

    const Sphere& ls = pData->localSphere;
    ImGui::Text("Local sphere center: %.2f %.2f %.2f", ls.center.x, ls.center.y, ls.center.z);
    ImGui::Text("Local sphere radius: %.2f", ls.radius);

    const Sphere& ws = pData->worldSphere;
    ImGui::Text("World sphere center: %.2f %.2f %.2f", ws.center.x, ws.center.y, ws.center.z);
    ImGui::Text("World sphere radius: %.2f", ws.radius);
}

} // namespace
