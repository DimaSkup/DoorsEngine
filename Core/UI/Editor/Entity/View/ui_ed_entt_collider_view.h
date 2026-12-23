/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_collider_view.h
    Desc:     (MVC view)
              fields for setup a collider of the selected entity

    Created:  27.05.2026  by DimaSkup
\**********************************************************************************/
#pragma once


namespace Editor
{

//---------------------------------------------------------
// forward declarations (pointer use only)
//---------------------------------------------------------
class IEditorController;
struct EnttColliderData;

//---------------------------------------------------------

class EnttColliderView
{
public:
    void Render(IEditorController* pController, const EnttColliderData* pData);
};

} // namespace
