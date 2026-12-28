/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_collider_controller.cpp
    Desc:     editor controller (MVC pattern) for execution/undoing of commands
              related to changing of entity collider (boundings)

    Created:  27.05.2026 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "ui_ed_entt_collider_controller.h"
#include "../Model/ui_ed_entt_collider_data.h"      // MVC model
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/IFacadeEngineToUI.h>
#include <assert.h>

namespace Editor
{

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
EnttColliderController::EnttColliderController()
{
    pData_ = NEW EnttColliderData();
    assert(pData_);
}

//---------------------------------------------------------
// destructor
//---------------------------------------------------------
EnttColliderController::~EnttColliderController()
{
    SafeDelete(pData_);
}

//---------------------------------------------------------
// Desc:  load collider's data related to entity by id
//---------------------------------------------------------
void EnttColliderController::LoadData(const EntityID id)
{
    assert(g_pFacade);
    assert(pData_);

    pData_->localBox    = g_pFacade->GetEnttColliderLocalBox(id);
    pData_->worldBox    = g_pFacade->GetEnttColliderWorldBox(id);
    pData_->localSphere = g_pFacade->GetEnttColliderLocalSphere(id);
    pData_->worldSphere = g_pFacade->GetEnttColliderWorldSphere(id);
}

//---------------------------------------------------------
// Desc:  return collider's data (used in the MVC view)
//---------------------------------------------------------
const EnttColliderData* EnttColliderController::GetData() const
{
    assert(pData_);
    return pData_;
}

//---------------------------------------------------------
// Desc:  execute a command to modify a collider of entity by id
//---------------------------------------------------------
void EnttColliderController::ExecCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    // prev data
    const Vec3 center = pData_->localBox.MidPoint();
    const Vec3 extents = pData_->localBox.Extents();
    const float radius = pData_->localSphere.radius;

    // update collider params according to the command type
    switch (pCmd->type_)
    {
        case CHANGE_COLLIDER_LOCAL_CENTER:
        {
            const Vec3 newCenter = pCmd->GetVec3();
            g_pFacade->SetEnttLocalCollider(id, newCenter, extents, radius);
            break;
        }
        case CHANGE_COLLIDER_LOCAL_BOX_EXTENTS:
        {
            const Vec3 newExtents = pCmd->GetVec3();
            g_pFacade->SetEnttLocalCollider(id, center, newExtents, radius);
            break;
        }
        case CHANGE_COLLIDER_LOCAL_SPHERE_RADIUS:
        {
            const float newRadius = pCmd->GetFloat();
            g_pFacade->SetEnttLocalCollider(id, center, extents, newRadius);
            break;
        }
        default:
            LogErr(LOG, "invalid cmd");
    }
}

//---------------------------------------------------------
// Desc:  undo a command which modified a collider of entity by id
//---------------------------------------------------------
void EnttColliderController::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);
}

} // namespace
