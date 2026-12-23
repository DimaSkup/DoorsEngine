/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_debug_control.h

    Desc:     in-editor functional for debugging

    Created:  01.01.25 by DimaSkup
\**********************************************************************************/
#pragma once


namespace Editor
{

class DebugControl
{
public:
    void Render();

    static void DrawRndDebugTypesSwitcher();

private:
    void DrawAntiAliasingSwitcher();
    void DrawRenderPassesControl();
    void DrawSwitcherRenderStagesDataCollection();
};

} // namespace
