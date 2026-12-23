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

    const Rect3d& lb = pData->localBox;
    ImGui::Text("Local box min P: %.2f, %.2f, %.2f", lb.x0, lb.y0, lb.z0);
    ImGui::Text("Local box max P: %.2f, %.2f, %.2f", lb.x1, lb.y1, lb.z1);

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
