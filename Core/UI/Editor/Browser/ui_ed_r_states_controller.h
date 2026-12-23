/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_r_states_controller.h
    Desc:     editor's functional for runtime modification of material's render states
              (rasterizer state, blending state, depth-stencil state, etc.)

    Created:  20.01.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include <types.h>


namespace Editor
{

class UIRenderStatesController
{
public:
    // render states switching/editing
    void DrawRasterParamsControl        (const RsID rsId);
    void DrawBlendParamsControl         (const BsID bsId);
    void DrawDepthStencilParamsControl  (const DssID dssId);

    bool DrawRasterStatesSelectors      (const RsID rsId,   MaterialID matId);
    bool DrawBlendStatesSelectors       (const BsID bsId,   MaterialID matId);
    bool DrawDepthStencilStatesSelectors(const DssID dssId, MaterialID matId);
};

} // namespace
