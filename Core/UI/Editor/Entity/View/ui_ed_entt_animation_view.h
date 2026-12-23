/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_animation_view.h
    Desc:     (MVC view)
              editor's fields  for control of entities animations

    Created:  24.12.2025  by DimaSkup
\**********************************************************************************/
#pragma once

namespace Editor
{

// forward declarations (pointer use only)
class IEditorController;
class EnttAnimationData;

//---------------------------------------------------------

class EnttAnimationView
{
public:
    void Render(IEditorController* pController, const EnttAnimationData* pData);
};

} // namespace
