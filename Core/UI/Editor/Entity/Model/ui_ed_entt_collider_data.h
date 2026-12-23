/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_collider_data.h
    Desc:     (model: a part of the MVC pattern)
              holds entity's collider data

    Created:  27.05.2026  by DimaSkup
\**********************************************************************************/
#pragma once

#include <math/rect3d.h>
#include <math/sphere.h>

namespace Editor
{

struct EnttColliderData
{
    Rect3d localBox;
    Rect3d worldBox;
    Sphere localSphere;
    Sphere worldSphere;
};

} // namespace
