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
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);
}

//---------------------------------------------------------
// Desc:  undo a command which modified a collider of entity by id
//---------------------------------------------------------
void EnttColliderController::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);
}

} // namespace
