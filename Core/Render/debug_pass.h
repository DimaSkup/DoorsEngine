/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: debug_pass.h
    Desc:     all the stuff related to creation and rendering of debug shapes

    Created:  17.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <ECS/Entity/entity_mgr.h>

namespace Core
{

class DebugPass
{
public:
    void Prepare(ECS::EntityMgr* pEnttMgr);
    void Render(ECS::EntityMgr* pEnttMgr);

private:
    void RenderEnttOutline(const ECS::EntityMgr* pEnttMgr, const EntityID id);
    void DrawLineFromEnttToMouse(const ECS::EntityMgr* pEnttMgr, const EntityID id);
    void PushDbgInfoToRender();

    void DrawAxis(const eEnttTransformMode mode, const ECS::EntityMgr* pEnttMgr);
};

} // namespace
